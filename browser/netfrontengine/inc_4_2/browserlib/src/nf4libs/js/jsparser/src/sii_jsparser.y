%{
/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2008 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/memory.h>
#include <sii/string.h>
#include <sii/jsparser.h>
#include "sii_jsparser.h"

#define YYDEBUG 0

#define YYPARSE_PARAM self
#define YYLEX_PARAM self
#define YYMALLOC sii_memory_alloc
#define YYFREE sii_memory_free

void yyerror(void *self, char const *);

%}

%union {
    jsFSyntaxNode *fSynNode;
    sii_double fNumber;
    jsFCellString *fString;
    jsFCellObject *fRegExp;
    sii_int fPos;
}

%pure_parser

%token jsFParser_TOKEN_THIS jsFParser_TOKEN_VAR jsFParser_TOKEN_NEW jsFParser_TOKEN_DELETE jsFParser_TOKEN_VOID
%token jsFParser_TOKEN_TYPEOF jsFParser_TOKEN_INSTANCEOF
%token jsFParser_TOKEN_THROW jsFParser_TOKEN_TRY jsFParser_TOKEN_CATCH jsFParser_TOKEN_FINALLY
%token jsFParser_TOKEN_FUNCTION
%token jsFParser_TOKEN_IF jsFParser_TOKEN_ELSE jsFParser_TOKEN_DO jsFParser_TOKEN_WHILE jsFParser_TOKEN_FOR
%token jsFParser_TOKEN_CONTINUE jsFParser_TOKEN_BREAK jsFParser_TOKEN_RETURN
%token jsFParser_TOKEN_WITH jsFParser_TOKEN_SWITCH jsFParser_TOKEN_CASE jsFParser_TOKEN_DEFAULT
%token jsFParser_TOKEN_OP_LINETERMINATOR_PLUSPLUS jsFParser_TOKEN_OP_PLUSPLUS jsFParser_TOKEN_OP_LINETERMINATOR_MINUSMINUS jsFParser_TOKEN_OP_MINUSMINUS jsFParser_TOKEN_OP_PLUS jsFParser_TOKEN_OP_MINUS
%token jsFParser_TOKEN_OP_TILDE jsFParser_TOKEN_OP_BANG
%token jsFParser_TOKEN_OP_SLASH jsFParser_TOKEN_OP_PERCENT jsFParser_TOKEN_OP_IN
%token jsFParser_TOKEN_OP_GT jsFParser_TOKEN_OP_LT
%token jsFParser_TOKEN_OP_LTLT jsFParser_TOKEN_OP_GTGT jsFParser_TOKEN_OP_GTGTGT
%token jsFParser_TOKEN_OP_EQEQ jsFParser_TOKEN_OP_BANGEQ jsFParser_TOKEN_OP_EQEQEQ jsFParser_TOKEN_OP_BANGEQEQ
%token jsFParser_TOKEN_OP_AMP jsFParser_TOKEN_OP_HAT jsFParser_TOKEN_OP_BAR
%token jsFParser_TOKEN_OP_AMPAMP jsFParser_TOKEN_OP_BARBAR
%token jsFParser_TOKEN_OP_EQ
%token jsFParser_TOKEN_OP_STAREQ jsFParser_TOKEN_OP_SLASHEQ jsFParser_TOKEN_OP_PERCENTEQ
%token jsFParser_TOKEN_OP_PLUSEQ jsFParser_TOKEN_OP_MINUSEQ jsFParser_TOKEN_OP_LTLTEQ
%token jsFParser_TOKEN_OP_GTGTEQ jsFParser_TOKEN_OP_GTGTGTEQ
%token jsFParser_TOKEN_OP_AMPEQ jsFParser_TOKEN_OP_HATEQ jsFParser_TOKEN_OP_BAREQ
%token jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_STRINGLITERAL jsFParser_TOKEN_NUMERICLITERAL
%token jsFParser_TOKEN_REGEXPLITERAL
%token jsFParser_TOKEN_NULL jsFParser_TOKEN_TRUE jsFParser_TOKEN_FALSE
%token jsFParser_TOKEN_DEBUGGER

%token jsFParser_SYM_QUESTION jsFParser_SYM_SEMI jsFParser_SYM_COLON jsFParser_SYM_COMMA jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE jsFParser_SYM_RBRACE jsFParser_SYM_LBRACKET jsFParser_SYM_RBRACKET jsFParser_SYM_DOT

%left jsFParser_TOKEN_OP_BARBAR
%left jsFParser_TOKEN_OP_AMPAMP
%left jsFParser_TOKEN_OP_AMP jsFParser_TOKEN_OP_HAT jsFParser_TOKEN_OP_BAR
%left jsFParser_TOKEN_OP_EQEQ jsFParser_TOKEN_OP_BANGEQ jsFParser_TOKEN_OP_EQEQEQ jsFParser_TOKEN_OP_BANGEQEQ
%left jsFParser_TOKEN_OP_LT jsFParser_TOKEN_OP_GT jsFParser_TOKEN_OP_LTEQ jsFParser_TOKEN_OP_GTEQ jsFParser_TOKEN_INSTANCEOF jsFParser_TOKEN_OP_IN
%left jsFParser_TOKEN_OP_LTLT jsFParser_TOKEN_OP_GTGT jsFParser_TOKEN_OP_GTGTGT
%left jsFParser_TOKEN_OP_PLUS jsFParser_TOKEN_OP_MINUS
%left jsFParser_TOKEN_OP_STAR jsFParser_TOKEN_OP_SLASH jsFParser_TOKEN_OP_PERCENT

%type <fSynNode> Block SourceElements ElementList Expression ExpressionNoIn Expression_opt StatementList Statement IfStatement IterationStatement SwitchStatement TryStatement
%type <fSynNode> VariableDeclarationList VariableDeclaration VariableDeclarationListNoIn VariableDeclarationNoIn AssignmentExpression AssignmentExpressionNoIn
%type <fSynNode> FunctionDeclaration FormalParameterList Elision
%type <fSynNode> MemberExpression LeftHandSideExpression PostfixExpression
%type <fSynNode> CaseClauses DefaultClause
%type <fSynNode> NewExpression CallExpression ArrayLiteral PropertyNameAndValueList PropertyGetSetFunc
%type <fSynNode> Arguments ArgumentList UnaryExpression BinaryExpression BinaryExpressionNoIn
%type <fString> jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_STRINGLITERAL
%type <fNumber> jsFParser_TOKEN_NUMERICLITERAL
%type <fRegExp> jsFParser_TOKEN_REGEXPLITERAL
%type <fPos> FunctionBodyStart FunctionBodyEnd

%nonassoc U_PREINC U_PREDEC
%nonassoc U_POSTINC U_POSTDEC
%nonassoc U_POSITIVE U_NEGATIVE
%nonassoc U_LOWER_THAN_ELSE
%nonassoc jsFParser_TOKEN_ELSE

%destructor { if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ($$));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ($$));} } Block SourceElements ElementList Expression ExpressionNoIn Expression_opt StatementList Statement IfStatement IterationStatement SwitchStatement TryStatement VariableDeclarationList VariableDeclaration VariableDeclarationListNoIn VariableDeclarationNoIn AssignmentExpression AssignmentExpressionNoIn FunctionDeclaration FormalParameterList Elision MemberExpression LeftHandSideExpression PostfixExpression CaseClauses DefaultClause NewExpression CallExpression ArrayLiteral PropertyNameAndValueList Arguments ArgumentList UnaryExpression BinaryExpression BinaryExpressionNoIn PropertyGetSetFunc
%parse-param {jsFParser *self}

%%

/* 14 Program */
Program:
{
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_PROGRAM);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), node);
}
|SourceElements {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_PROGRAM, $1);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), node);
}
;

SourceElements:
FunctionDeclaration {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, $1);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node_list;
}
|Statement {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, $1);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node_list;
}
|SourceElements FunctionDeclaration {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, $2);
    $$ = node_list;
}
|SourceElements Statement {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, $2);
    $$ = node_list;
}
;


/* 12.1 Block */
Block:
jsFParser_SYM_LBRACE jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_BLOCK);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    /* TODO: Is this needed? */
    $$ = node;
}
|jsFParser_SYM_LBRACE StatementList jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_BLOCK, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    /* TODO: Is this needed? */
    $$ = node;
}
;

StatementList:
FunctionDeclaration {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT_LIST, $1);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|Statement {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT_LIST, $1);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|StatementList FunctionDeclaration {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, $2);
    $$ = node_list;
}
|StatementList Statement {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, $2);
    $$ = node_list;
}
;

FunctionBodyStart: jsFParser_SYM_LBRACE {
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    if (!self->fFunctionSourceCodeBuffer) {
        self->fFunctionSourceCodeBuffer = jsFState_AllocGlobalItem(self->fState, sii_sizeof(sii_wchar) * jsFParser_FUNCTION_SOURCECODE_BUFSIZE);
        if (!self->fFunctionSourceCodeBuffer) {
            jsFParser_AbortWithMemoryError(self);
        }
        if (!FStringBuilder_EnsureCapacity(&self->fFunctionSourceCodeBuilder, jsFParser_FUNCTION_SOURCECODE_BUFSIZE)) {
            jsFParser_AbortWithMemoryError(self);
        }
    }
    $$ = jsFParser_EnterFunction(self);
#else
    $$ = 0;
#endif
}
;

FunctionBodyEnd: jsFParser_SYM_RBRACE {
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    $$ = jsFParser_ExitFunction(self);
#else
    $$ = 1;
#endif
}
;

/* 13 Function Definition */
FunctionDeclaration:
jsFParser_TOKEN_FUNCTION jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN FunctionBodyStart FunctionBodyEnd {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), $5, $6);
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_FUNC_DEF, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_FUNCTION jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN FunctionBodyStart SourceElements FunctionBodyEnd {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), $5, $7);
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_FUNC_DEF, $6, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_FUNCTION jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_LPAREN FormalParameterList jsFParser_SYM_RPAREN FunctionBodyStart FunctionBodyEnd {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), $6, $7);
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_FUNC_DEF, $4, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_FUNCTION jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_LPAREN FormalParameterList jsFParser_SYM_RPAREN FunctionBodyStart SourceElements FunctionBodyEnd {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), $6, $8);
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_FUNC_DEF, $4, $7, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}

FormalParameterList:
jsFParser_TOKEN_IDENTIFIER {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $1);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_FPARAM);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_FPARAM_LIST, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node_list;
}
|FormalParameterList jsFParser_SYM_COMMA jsFParser_TOKEN_IDENTIFIER {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $3);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_FPARAM);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    node->fNodeValue = &token->b;
    $$ = node_list;
}
;


/* 11 Expressions */

/* 11.1.4 Array Initialiser */
ArrayLiteral:
jsFParser_SYM_LBRACKET jsFParser_SYM_RBRACKET {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_ARRAY_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_SYM_LBRACKET Elision jsFParser_SYM_RBRACKET {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_ARRAY_LITERAL, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_SYM_LBRACKET ElementList jsFParser_SYM_RBRACKET {$$ = $2;}
|jsFParser_SYM_LBRACKET ElementList jsFParser_SYM_COMMA jsFParser_SYM_RBRACKET {$$ = $2;}
|jsFParser_SYM_LBRACKET ElementList jsFParser_SYM_COMMA Elision jsFParser_SYM_RBRACKET {
    jsFSyntaxNode *node, *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $2);
    node = sii_reint_cast(jsFSyntaxNode *, $4);
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    $$ = node_list;
}
;

ElementList:
AssignmentExpression {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_ARRAY_LITERAL, $1);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node_list;
}
|Elision AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ARRAY_LITERAL, $1, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|ElementList jsFParser_SYM_COMMA AssignmentExpression {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, $3);
    $$ = node_list;
}
|ElementList jsFParser_SYM_COMMA Elision AssignmentExpression {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    jsFSyntaxTree_ChainChildren2(jsFParser_SyntaxTree(self), node_list, $3, $4);
    $$ = node_list;
}
;

Elision:
jsFParser_SYM_COMMA {
    jsFSyntaxNode *node, *node_list;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_ELISION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_ELISION_LIST, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node_list;
}
|Elision jsFParser_SYM_COMMA {
    jsFSyntaxNode *node, *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_ELISION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    $$ = node_list;
}
;

PropertyGetSetFunc:
jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    if (!jsFParser_NewGetSetFunctionNode(self, $1, &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE SourceElements jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    if (!jsFParser_NewGetSetFunctionNode1(self, $1, $6, &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_LPAREN FormalParameterList jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    if (!jsFParser_NewGetSetFunctionNode1(self, $1, $4, &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_LPAREN FormalParameterList jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE SourceElements jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    if (!jsFParser_NewGetSetFunctionNode2(self, $1, $4, $7, &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_STRINGLITERAL jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    jsFSyntaxTokenString *token;
    if (!jsFParser_NewGetSetFunctionNode(self, $1, &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_STRINGLITERAL jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE SourceElements jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    jsFSyntaxTokenString *token;
    if (!jsFParser_NewGetSetFunctionNode1(self, $1, $6, &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_STRINGLITERAL jsFParser_SYM_LPAREN FormalParameterList jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    jsFSyntaxTokenString *token;
    if (!jsFParser_NewGetSetFunctionNode1(self, $1, $4, &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_STRINGLITERAL jsFParser_SYM_LPAREN FormalParameterList jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE SourceElements jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    jsFSyntaxTokenString *token;
    if (!jsFParser_NewGetSetFunctionNode2(self, $1, $4, $7, &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_NUMERICLITERAL jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    jsFSyntaxTokenNumber *token;
    if (!jsFParser_NewGetSetFunctionNode(self, $1, &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_NUMERICLITERAL jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE SourceElements jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    jsFSyntaxTokenNumber *token;
    if (!jsFParser_NewGetSetFunctionNode1(self, $1, $6, &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_NUMERICLITERAL jsFParser_SYM_LPAREN FormalParameterList jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    jsFSyntaxTokenNumber *token;
    if (!jsFParser_NewGetSetFunctionNode1(self, $1, $4, &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_NUMERICLITERAL jsFParser_SYM_LPAREN FormalParameterList jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE SourceElements jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    jsFSyntaxTokenNumber *token;
    if (!jsFParser_NewGetSetFunctionNode2(self, $1, $4, $7, &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
;

/* Extra comma (not in ECMA-262 3rd) */
Comma_opt:
/* empty */ {
}
|jsFParser_SYM_COMMA {
}
;

/* 11.3 Postfix Expressions */
PostfixExpression:
LeftHandSideExpression {$$ = $1;}
|LeftHandSideExpression jsFParser_TOKEN_OP_PLUSPLUS %prec U_POSTINC /* TODO: [no LineTerminator here] */ {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_POSTEXP_PLUSPLUS_EXPRESSION, $1);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_MINUSMINUS %prec U_POSTDEC /* TODO: [no LineTerminator here] */ {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_POSTEXP_MINUSMINUS_EXPRESSION, $1);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
;

 /* 11.4 Unary Operators */
UnaryExpression:
PostfixExpression {$$ = $1;}
|jsFParser_TOKEN_DELETE UnaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_DELETE_EXPRESSION, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_VOID UnaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_VOID_EXPRESSION, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_TYPEOF UnaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_TYPEOF_EXPRESSION, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_OP_LINETERMINATOR_PLUSPLUS UnaryExpression %prec U_PREINC {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_PLUSPLUS_EXPRESSION, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_OP_PLUSPLUS UnaryExpression %prec U_PREINC {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_PLUSPLUS_EXPRESSION, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_OP_LINETERMINATOR_MINUSMINUS UnaryExpression %prec U_PREDEC {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_MINUSMINUS_EXPRESSION, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_OP_MINUSMINUS UnaryExpression %prec U_PREDEC {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_MINUSMINUS_EXPRESSION, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_OP_PLUS UnaryExpression %prec U_POSITIVE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_PLUS_EXPRESSION, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_OP_MINUS UnaryExpression %prec U_NEGATIVE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_MINUS_EXPRESSION, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_OP_TILDE UnaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_TILDE_EXPRESSION, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_OP_BANG UnaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_BANG_EXPRESSION, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
;

BinaryExpression:
UnaryExpression {$$ = $1;}
        /* 11.5 Multiplicative Operators */
|BinaryExpression jsFParser_TOKEN_OP_STAR BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_STAR_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_SLASH BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_SLASH_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_PERCENT BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_PERCENT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
/* 11.6 Additive Operators */
|BinaryExpression jsFParser_TOKEN_OP_PLUS BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_PLUS_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_MINUS BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_MINUS_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
/* 11.7 Bitwise Shift Operators */
|BinaryExpression jsFParser_TOKEN_OP_LTLT BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_LTLT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_GTGT BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GTGT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_GTGTGT BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GTGTGT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
/* 11.4 Relational Operators */
|BinaryExpression jsFParser_TOKEN_OP_LT BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_LT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_GT BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_LTEQ BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_LTEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_GTEQ BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GTEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_INSTANCEOF BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_INSTANCEOF_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_IN BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_IN_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_EQEQ BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_EQEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_BANGEQ BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BANGEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_EQEQEQ BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_EQEQEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_BANGEQEQ BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BANGEQEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_AMP BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_AMP_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_HAT BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_HAT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_BAR BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BAR_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_BARBAR BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BARBAR_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpression jsFParser_TOKEN_OP_AMPAMP BinaryExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_AMPAMP_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
;

BinaryExpressionNoIn:
UnaryExpression {$$ = $1;}
        /* 11.5 Multiplicative Operators */
|BinaryExpressionNoIn jsFParser_TOKEN_OP_STAR BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_STAR_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_SLASH BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_SLASH_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_PERCENT BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_PERCENT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
/* 11.6 Additive Operators */
|BinaryExpressionNoIn jsFParser_TOKEN_OP_PLUS BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_PLUS_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_MINUS BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_MINUS_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
/* 11.7 Bitwise Shift Operators */
|BinaryExpressionNoIn jsFParser_TOKEN_OP_LTLT BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_LTLT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_GTGT BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GTGT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_GTGTGT BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GTGTGT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
        /* 11.4 Relational Operators */
|BinaryExpressionNoIn jsFParser_TOKEN_OP_LT BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_LT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_GT BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_LTEQ BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_LTEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_GTEQ BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GTEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_INSTANCEOF BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_INSTANCEOF_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_EQEQ BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_EQEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_BANGEQ BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BANGEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_EQEQEQ BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_EQEQEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_BANGEQEQ BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BANGEQEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_AMP BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_AMP_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_HAT BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_HAT_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_BAR BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BAR_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_BARBAR BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BARBAR_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|BinaryExpressionNoIn jsFParser_TOKEN_OP_AMPAMP BinaryExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_AMPAMP_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
;


/* 11.14 Comma Operator */
Expression_opt:
/* empty */ {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_EMPTY_EXPRESSION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|Expression {$$ = $1;}
;

Expression:
AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_EXPRESSION, $1);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|Expression jsFParser_SYM_COMMA AssignmentExpression {
    jsFSyntaxNode *node;
    node = sii_reint_cast(jsFSyntaxNode *, $1);
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node, $3);
    $$ = node;
}
;

ExpressionNoIn:
AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_EXPRESSION, $1);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|ExpressionNoIn jsFParser_SYM_COMMA AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = sii_reint_cast(jsFSyntaxNode *, $1);
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node, $3);
    $$ = node;
}
;


/* 12.2 Variable statement */
VariableDeclarationList:
VariableDeclaration {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_VAR_DECL_LIST, $1);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node_list;
}
|VariableDeclarationList jsFParser_SYM_COMMA VariableDeclaration {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, $3);
    $$ = node_list;
}
;

VariableDeclarationListNoIn:
 VariableDeclarationNoIn {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_VAR_DECL_LIST, $1);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node_list;
}
|VariableDeclarationListNoIn jsFParser_SYM_COMMA VariableDeclarationNoIn {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, $3);
    $$ = node_list;
}
;

VariableDeclaration:
jsFParser_TOKEN_IDENTIFIER {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $1);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_VAR_DECL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
/* Initialiser */
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_OP_EQ AssignmentExpression {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $1);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_VAR_DECL, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
;

VariableDeclarationNoIn:
jsFParser_TOKEN_IDENTIFIER {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $1);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_VAR_DECL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
/* InitialiserNoIn */
|jsFParser_TOKEN_IDENTIFIER jsFParser_TOKEN_OP_EQ AssignmentExpressionNoIn  {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $1);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_VAR_DECL, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
;

IfStatement:
jsFParser_TOKEN_IF jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN Statement jsFParser_TOKEN_ELSE Statement {
    jsFSyntaxNode *node, *child1, *child2;
    child1 = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $5);
    if (!child1) {
        jsFParser_AbortWithMemoryError(self);
    }
    child2 = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $7);
    if (!child2) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_IF_STATEMENT, $3, child1, child2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_IF jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN Statement %prec U_LOWER_THAN_ELSE {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $5);
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_IF_STATEMENT, $3, child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
;

IterationStatement:
jsFParser_TOKEN_DO Statement jsFParser_TOKEN_WHILE jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN error {jsFParser_ForceSemiIns(self);} jsFParser_SYM_SEMI {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $2);
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_DO_STATEMENT, child, $5);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_DO Statement jsFParser_TOKEN_WHILE jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN jsFParser_SYM_SEMI {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $2);
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_DO_STATEMENT, child, $5);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_WHILE jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN Statement {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $5);
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_WHILE_STATEMENT, $3, child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_FOR jsFParser_SYM_LPAREN jsFParser_SYM_SEMI Expression_opt jsFParser_SYM_SEMI Expression_opt jsFParser_SYM_RPAREN Statement {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $8);
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_FOR_STATEMENT, $4, $6, child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_FOR jsFParser_SYM_LPAREN ExpressionNoIn jsFParser_SYM_SEMI Expression_opt jsFParser_SYM_SEMI Expression_opt jsFParser_SYM_RPAREN Statement {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $9);
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode4(self, jsFSyntaxNode_TYPE_FOR_STATEMENT, $3, $5, $7, child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_FOR jsFParser_SYM_LPAREN jsFParser_TOKEN_VAR VariableDeclarationListNoIn jsFParser_SYM_SEMI Expression_opt jsFParser_SYM_SEMI Expression_opt jsFParser_SYM_RPAREN Statement {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $10);
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode4(self, jsFSyntaxNode_TYPE_FOR_STATEMENT, $4, $6, $8, child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_FOR jsFParser_SYM_LPAREN LeftHandSideExpression jsFParser_TOKEN_OP_IN Expression jsFParser_SYM_RPAREN Statement {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $7);
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_FOR_IN_STATEMENT, $3, $5, child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_FOR jsFParser_SYM_LPAREN jsFParser_TOKEN_VAR VariableDeclarationNoIn jsFParser_TOKEN_OP_IN Expression jsFParser_SYM_RPAREN Statement {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $8);
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_FOR_VAR_IN_STATEMENT, $4, $6, child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
;

SwitchStatement:
jsFParser_TOKEN_SWITCH jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_SWITCH_STATEMENT, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_SWITCH jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE CaseClauses jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_SWITCH_STATEMENT, $3, $6);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_SWITCH jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE DefaultClause jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_SWITCH_STATEMENT, $3, $6);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_SWITCH jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE CaseClauses DefaultClause jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_SWITCH_STATEMENT, $3, $6, $7);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_SWITCH jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE DefaultClause CaseClauses jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_SWITCH_STATEMENT, $3, $6, $7);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_SWITCH jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN jsFParser_SYM_LBRACE CaseClauses DefaultClause CaseClauses jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode4(self, jsFSyntaxNode_TYPE_SWITCH_STATEMENT, $3, $6, $7, $8);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
;

CaseClauses:
jsFParser_TOKEN_CASE Expression jsFParser_SYM_COLON {
    jsFSyntaxNode *node, *node_list;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_CASE_CLAUSE, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_CASE_CLAUSE_LIST, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node_list;
}
|jsFParser_TOKEN_CASE Expression jsFParser_SYM_COLON StatementList {
    jsFSyntaxNode *node, *node_list;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_CASE_CLAUSE, $2, $4);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_CASE_CLAUSE_LIST, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node_list;
}
|CaseClauses jsFParser_TOKEN_CASE Expression jsFParser_SYM_COLON {
    jsFSyntaxNode *node, *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_CASE_CLAUSE, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    $$ = $1;
}
|CaseClauses jsFParser_TOKEN_CASE Expression jsFParser_SYM_COLON StatementList {
    jsFSyntaxNode *node, *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_CASE_CLAUSE, $3, $5);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    $$ = $1;
}
;

DefaultClause:
jsFParser_TOKEN_DEFAULT jsFParser_SYM_COLON {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_DEFAULT_CLAUSE);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_DEFAULT jsFParser_SYM_COLON StatementList {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_DEFAULT_CLAUSE, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
;

TryStatement:
jsFParser_TOKEN_TRY Block jsFParser_TOKEN_CATCH jsFParser_SYM_LPAREN jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_RPAREN Block {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $5);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_TRY_CATCH_STATEMENT, $2, $7);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_TRY Block jsFParser_TOKEN_FINALLY Block {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_TRY_FINALLY_STATEMENT, $2, $4);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_TRY Block jsFParser_TOKEN_CATCH jsFParser_SYM_LPAREN jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_RPAREN Block jsFParser_TOKEN_FINALLY Block {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $5);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_TRY_CATCH_FINALLY_STATEMENT, $2, $7, $9);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
;


/* 12 Statements */
Statement:
Block {$$ = $1;}
/* VariableStatement */
|jsFParser_TOKEN_VAR VariableDeclarationList
error {jsFParser_AutoSemiIns(self);}
jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_VAR_STATEMENT, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_VAR VariableDeclarationList
jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_VAR_STATEMENT, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
/* EmptyStatement */
|jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_EMPTY_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
/* ExpressionStatement */
|Expression jsFParser_SYM_SEMI {$$ = $1;}
|Expression error {jsFParser_AutoSemiIns(self);} jsFParser_SYM_SEMI {$$ = $1;}
|IfStatement {$$ = $1;}
|IterationStatement { $$ = $1;}
|jsFParser_TOKEN_CONTINUE jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_CONTINUE_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_CONTINUE error {jsFParser_AutoSemiIns(self);} jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_CONTINUE_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_CONTINUE jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_CONTINUE_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_CONTINUE jsFParser_TOKEN_IDENTIFIER error {jsFParser_AutoSemiIns(self);} jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_CONTINUE_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_BREAK jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_BREAK_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_BREAK error {jsFParser_AutoSemiIns(self);} jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_BREAK_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_BREAK jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_BREAK_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_BREAK jsFParser_TOKEN_IDENTIFIER error {jsFParser_AutoSemiIns(self);} jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_BREAK_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_RETURN Expression_opt jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_RETURN_STATEMENT, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_RETURN Expression_opt error {jsFParser_AutoSemiIns(self);} jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_RETURN_STATEMENT, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_WITH jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN Statement /* WithStatement */ {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $5);
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_WITH_STATEMENT, $3, child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_COLON Statement /* LabelledStatement */ {
    jsFSyntaxNode *node, *child;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $1);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $3);
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_LABELLED_STATEMENT, child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|SwitchStatement {$$ = $1;}
|jsFParser_TOKEN_THROW Expression jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_THROW_STATEMENT, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_THROW Expression error {jsFParser_AutoSemiIns(self);} jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_THROW_STATEMENT, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|TryStatement {$$ = $1;}
/* Special case: '{' Idenfier ':' Expression '}' -> Block (PIERIS: 0136528) */
|jsFParser_SYM_LBRACE jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_COLON Expression jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node_block, *node_labelled_statement, *node_expression_statement;
    jsFSyntaxTokenIdentifier *token;

    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_expression_statement = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, $4);
    if (!node_expression_statement) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_labelled_statement = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_LABELLED_STATEMENT, node_expression_statement);
    if (!node_labelled_statement) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_labelled_statement->fNodeValue = &token->b;
    node_block = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_BLOCK, node_labelled_statement);
    if (!node_block) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node_block;
}
/* PIERIS: 0222865 DebuggerStatement (Non-standard) */
|jsFParser_TOKEN_DEBUGGER jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_EMPTY_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_DEBUGGER error {jsFParser_AutoSemiIns(self);} jsFParser_SYM_SEMI {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_EMPTY_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
;


/* 11.13 Assignment Operators */
AssignmentExpression:
LeftHandSideExpression jsFParser_TOKEN_OP_EQ AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_STAREQ AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_STAREQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_SLASHEQ AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_SLASHEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_PERCENTEQ AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_PERCENTEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_PLUSEQ AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_PLUSEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_MINUSEQ AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_MINUSEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_LTLTEQ AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_LTLTEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_GTGTEQ AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_GTGTEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_GTGTGTEQ AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_GTGTGTEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_AMPEQ AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_AMPEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_HATEQ AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_HATEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_BAREQ AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_BAREQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
/* 11.12 Conditional Operator ( ?: ) */
|BinaryExpression { $$ = $1;}
|BinaryExpression jsFParser_SYM_QUESTION AssignmentExpression jsFParser_SYM_COLON AssignmentExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_ASSIGN_COND_EXPRESSION, $1, $3, $5);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
;

AssignmentExpressionNoIn:
 LeftHandSideExpression jsFParser_TOKEN_OP_EQ AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_STAREQ AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_STAREQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_SLASHEQ AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_SLASHEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_PERCENTEQ AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_PERCENTEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_PLUSEQ AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_PLUSEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_MINUSEQ AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_MINUSEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_LTLTEQ AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_LTLTEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_GTGTEQ AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_GTGTEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_GTGTGTEQ AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_GTGTGTEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_AMPEQ AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_AMPEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_HATEQ AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_HATEQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|LeftHandSideExpression jsFParser_TOKEN_OP_BAREQ AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_BAREQ_EXPRESSION, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
/* 11.12 Conditional Operator ( ?: ) */
|BinaryExpressionNoIn {$$ = $1;}
|BinaryExpressionNoIn jsFParser_SYM_QUESTION AssignmentExpressionNoIn jsFParser_SYM_COLON AssignmentExpressionNoIn {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_ASSIGN_COND_EXPRESSION, $1, $3, $5);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
;

/* 11.2 Left-Hand-Side Expressions */
MemberExpression:
/* 13 Function Definition */
/* FunctionExpression */
jsFParser_TOKEN_FUNCTION jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN FunctionBodyStart FunctionBodyEnd {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), $4, $5);
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_FUNCTION jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN FunctionBodyStart SourceElements FunctionBodyEnd {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), $4, $6);
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, $5, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_FUNCTION jsFParser_SYM_LPAREN FormalParameterList jsFParser_SYM_RPAREN FunctionBodyStart FunctionBodyEnd {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), $5, $6);
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, $3, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_FUNCTION jsFParser_SYM_LPAREN FormalParameterList jsFParser_SYM_RPAREN FunctionBodyStart SourceElements FunctionBodyEnd {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), $5, $7);
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, $3, $6, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_FUNCTION jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN FunctionBodyStart FunctionBodyEnd {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), $5, $6);
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_FUNCTION jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN FunctionBodyStart SourceElements FunctionBodyEnd {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), $5, $7);
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, $6, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_FUNCTION jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_LPAREN FormalParameterList jsFParser_SYM_RPAREN FunctionBodyStart FunctionBodyEnd {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), $6, $7);
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, $4, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_FUNCTION jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_LPAREN FormalParameterList jsFParser_SYM_RPAREN FunctionBodyStart SourceElements FunctionBodyEnd {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), $6, $8);
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $2);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, $4, $7, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|MemberExpression jsFParser_SYM_LBRACKET Expression jsFParser_SYM_RBRACKET {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BRACKET_PROPERTY, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|MemberExpression jsFParser_SYM_DOT jsFParser_TOKEN_IDENTIFIER {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $3);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_DOT_PROPERTY, $1);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_NEW MemberExpression Arguments {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_NEW_EXPRESSION, $2, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
/* 11.1 Primary Expressions */
|jsFParser_TOKEN_THIS {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_THIS_KEYWORD);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_IDENTIFIER {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $1); /* TODO */
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_MEMBER_EXPRESSION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
/* 7.8 Literal */
|jsFParser_TOKEN_NULL {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_NULL_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_TRUE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_TRUE_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_FALSE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_FALSE_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_TOKEN_NUMERICLITERAL {
    jsFSyntaxNode *node;
    jsFSyntaxTokenNumber *token;
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), $1);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_MEMBER_EXPRESSION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_STRINGLITERAL {
    jsFSyntaxNode *node;
    jsFSyntaxTokenString *token;
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), $1);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_MEMBER_EXPRESSION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_OP_SLASH {if (!jsFParser_StartRegExp(self)){YYABORT;}} jsFParser_TOKEN_REGEXPLITERAL {
    jsFSyntaxNode *node;
    jsFSyntaxTokenRegExp *token;
    token = jsFSyntaxTree_NewTokenRegExp(jsFParser_SyntaxTree(self), $3);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_REGEXP_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|jsFParser_TOKEN_OP_SLASHEQ {if (!jsFParser_StartRegExp(self)){YYABORT;}} jsFParser_TOKEN_REGEXPLITERAL {
    jsFSyntaxNode *node;
    jsFSyntaxTokenRegExp *token;
    token = jsFSyntaxTree_NewTokenRegExp(jsFParser_SyntaxTree(self), $3);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_REGEXP_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
|ArrayLiteral {$$ = $1;}
|jsFParser_SYM_LPAREN Expression jsFParser_SYM_RPAREN {$$ = $2;}
/* 11.1.5 Object Initialiser */
|jsFParser_SYM_LBRACE jsFParser_SYM_RBRACE {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|jsFParser_SYM_LBRACE PropertyNameAndValueList Comma_opt jsFParser_SYM_RBRACE {$$ = $2;}
;

/* 11.1.5 Object Initialiser */
PropertyNameAndValueList:
jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_COLON AssignmentExpression {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $1);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node_list;
}
|jsFParser_TOKEN_STRINGLITERAL jsFParser_SYM_COLON AssignmentExpression {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenString *token;
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), $1);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node_list;
}
|jsFParser_TOKEN_NUMERICLITERAL jsFParser_SYM_COLON AssignmentExpression {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenNumber *token;
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), $1);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node_list;
}
|PropertyGetSetFunc {
    jsFSyntaxNode *node, *node_list;
    node = $1;
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node_list;
}
|PropertyNameAndValueList jsFParser_SYM_COMMA jsFParser_TOKEN_IDENTIFIER jsFParser_SYM_COLON AssignmentExpression {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $3);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, $5);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    node->fNodeValue = &token->b;
    $$ = node_list;
}
|PropertyNameAndValueList jsFParser_SYM_COMMA jsFParser_TOKEN_STRINGLITERAL jsFParser_SYM_COLON AssignmentExpression {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenString *token;
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), $3);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, $5);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    node->fNodeValue = &token->b;
    $$ = node_list;
}
|PropertyNameAndValueList jsFParser_SYM_COMMA jsFParser_TOKEN_NUMERICLITERAL jsFParser_SYM_COLON AssignmentExpression {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenNumber *token;
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), $3);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, $5);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    node->fNodeValue = &token->b;
    $$ = node_list;
}
|PropertyNameAndValueList jsFParser_SYM_COMMA PropertyGetSetFunc {
    jsFSyntaxNode *node, *node_list;
    node = $3;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    $$ = node_list;
}
;

NewExpression:
MemberExpression {$$ = $1;}
|jsFParser_TOKEN_NEW NewExpression {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_NEW_EXPRESSION, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
;

CallExpression:
MemberExpression Arguments {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_CALL_EXPRESSION, $1, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|CallExpression Arguments {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_CALL_EXPRESSION, $1, $2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|CallExpression jsFParser_SYM_LBRACKET Expression jsFParser_SYM_RBRACKET {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BRACKET_PROPERTY, $1, $3);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node;
}
|CallExpression jsFParser_SYM_DOT jsFParser_TOKEN_IDENTIFIER {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), $3);
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_DOT_PROPERTY, $1);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    $$ = node;
}
;

Arguments:
jsFParser_SYM_LPAREN jsFParser_SYM_RPAREN {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_ARGUMENT_LIST);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node_list;
}
|jsFParser_SYM_LPAREN ArgumentList jsFParser_SYM_RPAREN {$$ = $2;}
;

ArgumentList:
AssignmentExpression {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_ARGUMENT_LIST, $1);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    $$ = node_list;
}
|ArgumentList jsFParser_SYM_COMMA AssignmentExpression {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, $1);
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, $3);
    $$ = node_list;
}
;

LeftHandSideExpression:
NewExpression {$$ = $1;}
|CallExpression {$$ = $1;}
;

%%

void
yyerror(void *self, char const *error)
{
}