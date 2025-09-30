/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et fdm=marker :
 *
 * Copyright(c) 2007-2013 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_JS_PARSER_H
#define SII_JS_PARSER_H

/* js basic type declaration and function prototype sharing with jsparser */

SII_BEGIN_C_LINKAGE

jsFParser *jsFParser_New(jsFState *in_js, jsFProgram *in_program);
void jsFParser_Delete(jsFParser *self);
sii_bool jsFParser_AppendText(jsFParser *self, sii_wchar *in_s, sii_int in_len);

/* Abstract Syntax Tree */

sii_enum (jsFSyntaxToken_EType) {
    jsFSyntaxToken_TYPE_IDENT,
    jsFSyntaxToken_TYPE_LIT_NUMBER,
    jsFSyntaxToken_TYPE_LIT_STRING,
    jsFSyntaxToken_TYPE_LIT_REGEXP,
    /* {{{ */
    jsFSyntaxToken_TYPE_LIT_BOOLEAN,
    jsFSyntaxToken_TYPE_LIT_NULL,
    jsFSyntaxToken_TYPE_SYM_EQEQEQ, jsFSyntaxToken_TYPE_SYM_BANGEQEQ, jsFSyntaxToken_TYPE_SYM_GTGTGT,
    jsFSyntaxToken_TYPE_SYM_LTLTEQ, jsFSyntaxToken_TYPE_SYM_GTGTEQ, jsFSyntaxToken_TYPE_SYM_COLONCOLON,
    jsFSyntaxToken_TYPE_SYM_LTEQ, jsFSyntaxToken_TYPE_SYM_GTEQ, jsFSyntaxToken_TYPE_SYM_EQEQ,
    jsFSyntaxToken_TYPE_SYM_BANGEQ, jsFSyntaxToken_TYPE_SYM_PLUSPLUS, jsFSyntaxToken_TYPE_SYM_MINUSMINUS,
    jsFSyntaxToken_TYPE_SYM_LTLT, jsFSyntaxToken_TYPE_SYM_GTGT, jsFSyntaxToken_TYPE_SYM_AMPAMP,
    jsFSyntaxToken_TYPE_SYM_BARBAR, jsFSyntaxToken_TYPE_SYM_PLUSEQ, jsFSyntaxToken_TYPE_SYM_MINUSEQ,
    jsFSyntaxToken_TYPE_SYM_STAREQ, jsFSyntaxToken_TYPE_SYM_PERCENTEQ, jsFSyntaxToken_TYPE_SYM_AMPEQ,
    jsFSyntaxToken_TYPE_SYM_BAREQ, jsFSyntaxToken_TYPE_SYM_HATEQ, jsFSyntaxToken_TYPE_SYM_SLASHEQ,
    jsFSyntaxToken_TYPE_SYM_SEMI, jsFSyntaxToken_TYPE_SYM_LBRACE, jsFSyntaxToken_TYPE_SYM_RBRACE,
    jsFSyntaxToken_TYPE_SYM_COLON, jsFSyntaxToken_TYPE_SYM_COMMA, jsFSyntaxToken_TYPE_SYM_EQ,
    jsFSyntaxToken_TYPE_SYM_PLUS, jsFSyntaxToken_TYPE_SYM_MINUS, jsFSyntaxToken_TYPE_SYM_LPAREN,
    jsFSyntaxToken_TYPE_SYM_RPAREN, jsFSyntaxToken_TYPE_SYM_LT, jsFSyntaxToken_TYPE_SYM_GT,
    jsFSyntaxToken_TYPE_SYM_LBRACKET, jsFSyntaxToken_TYPE_SYM_RBRACKET, jsFSyntaxToken_TYPE_SYM_APOS,
    jsFSyntaxToken_TYPE_SYM_QUOT, jsFSyntaxToken_TYPE_SYM_BACKSLASH, jsFSyntaxToken_TYPE_SYM_BAR,
    jsFSyntaxToken_TYPE_SYM_HAT, jsFSyntaxToken_TYPE_SYM_AMP, jsFSyntaxToken_TYPE_SYM_STAR,
    jsFSyntaxToken_TYPE_SYM_SLASH, jsFSyntaxToken_TYPE_SYM_PERCENT, jsFSyntaxToken_TYPE_SYM_TILDE,
    jsFSyntaxToken_TYPE_SYM_BANG, jsFSyntaxToken_TYPE_SYM_DOT, jsFSyntaxToken_TYPE_SYM_QUESTION,
    jsFSyntaxToken_TYPE_KW_BREAK, jsFSyntaxToken_TYPE_KW_ELSE, jsFSyntaxToken_TYPE_KW_NEW,
    jsFSyntaxToken_TYPE_KW_VAR, jsFSyntaxToken_TYPE_KW_CASE, jsFSyntaxToken_TYPE_KW_FINALLY,
    jsFSyntaxToken_TYPE_KW_RETURN, jsFSyntaxToken_TYPE_KW_VOID, jsFSyntaxToken_TYPE_KW_CATCH,
    jsFSyntaxToken_TYPE_KW_FOR, jsFSyntaxToken_TYPE_KW_SWITCH, jsFSyntaxToken_TYPE_KW_WHILE,
    jsFSyntaxToken_TYPE_KW_CONTINUE, jsFSyntaxToken_TYPE_KW_FUNCTION, jsFSyntaxToken_TYPE_KW_THIS,
    jsFSyntaxToken_TYPE_KW_WITH, jsFSyntaxToken_TYPE_KW_DEFAULT, jsFSyntaxToken_TYPE_KW_IF,
    jsFSyntaxToken_TYPE_KW_THROW, jsFSyntaxToken_TYPE_KW_DELETE, jsFSyntaxToken_TYPE_KW_IN,
    jsFSyntaxToken_TYPE_KW_TRY, jsFSyntaxToken_TYPE_KW_DO, jsFSyntaxToken_TYPE_KW_INSTANCEOF,
    jsFSyntaxToken_TYPE_KW_TYPEOF, jsFSyntaxToken_TYPE_KW_ABSTRACT, jsFSyntaxToken_TYPE_KW_ENUM,
    jsFSyntaxToken_TYPE_KW_INT, jsFSyntaxToken_TYPE_KW_SHORT, jsFSyntaxToken_TYPE_KW_BOOLEAN,
    jsFSyntaxToken_TYPE_KW_EXPORT, jsFSyntaxToken_TYPE_KW_INTERFACE, jsFSyntaxToken_TYPE_KW_STATIC,
    jsFSyntaxToken_TYPE_KW_BYTE, jsFSyntaxToken_TYPE_KW_EXTENDS, jsFSyntaxToken_TYPE_KW_LONG,
    jsFSyntaxToken_TYPE_KW_SUPER, jsFSyntaxToken_TYPE_KW_CHAR, jsFSyntaxToken_TYPE_KW_FINAL,
    jsFSyntaxToken_TYPE_KW_NATIVE, jsFSyntaxToken_TYPE_KW_SYNCHRONIZED, jsFSyntaxToken_TYPE_KW_CLASS,
    jsFSyntaxToken_TYPE_KW_FLOAT, jsFSyntaxToken_TYPE_KW_PACKAGE, jsFSyntaxToken_TYPE_KW_THROWS,
    jsFSyntaxToken_TYPE_KW_CONST, jsFSyntaxToken_TYPE_KW_GOTO, jsFSyntaxToken_TYPE_KW_PRIVATE,
    jsFSyntaxToken_TYPE_KW_TRANSIENT, jsFSyntaxToken_TYPE_KW_DEBUGGER, jsFSyntaxToken_TYPE_KW_IMPLEMENTS,
    jsFSyntaxToken_TYPE_KW_PROTECTED, jsFSyntaxToken_TYPE_KW_VOLATILE, jsFSyntaxToken_TYPE_KW_DOUBLE,
    jsFSyntaxToken_TYPE_KW_IMPORT, jsFSyntaxToken_TYPE_KW_PUBLIC,
    jsFSyntaxToken_TYPE_SOURCECODE,
    /* }}} */
    jsFSyntaxToken_NTYPES
};

struct jsFSyntaxToken_ {
    jsFSyntaxToken_EType fTokenType;
};

struct jsFSyntaxTokenIdentifier_ {
    jsFSyntaxToken b;
    jsFCellString *fIdentName;
};
typedef struct jsFSyntaxTokenIdentifier_ jsFSyntaxTokenIdentifier;

struct jsFSyntaxTokenNumber_ {
    jsFSyntaxToken b;
    sii_double fNumberValue;
};
typedef struct jsFSyntaxTokenNumber_ jsFSyntaxTokenNumber;

struct jsFSyntaxTokenString_ {
    jsFSyntaxToken b;
    jsFCellString *fStringValue;
};
typedef struct jsFSyntaxTokenString_ jsFSyntaxTokenString;

struct jsFSyntaxTokenRegExp_ {
    jsFSyntaxToken b;
    jsFCellObject *fRegExp;
};
typedef struct jsFSyntaxTokenRegExp_ jsFSyntaxTokenRegExp;

struct jsFSyntaxTokenSourceCode_ {
    jsFSyntaxToken b;
    sii_int fPos[2];            /* [0] : head, [1] : tail */
};
typedef struct jsFSyntaxTokenSourceCode_ jsFSyntaxTokenSourceCode;

sii_enum (jsFSyntaxNode_EType) {
    jsFSyntaxNode_TYPE_PROGRAM,
    jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST,
    jsFSyntaxNode_TYPE_SOURCE_ELEMENT,
    /* {{{ */
    jsFSyntaxNode_TYPE_EXPRESSION,
    jsFSyntaxNode_TYPE_EMPTY_EXPRESSION,
    jsFSyntaxNode_TYPE_MEMBER_EXPRESSION,
    jsFSyntaxNode_TYPE_NEW_EXPRESSION,
    jsFSyntaxNode_TYPE_BLOCK,
    jsFSyntaxNode_TYPE_STATEMENT,
    jsFSyntaxNode_TYPE_STATEMENT_LIST,
    jsFSyntaxNode_TYPE_EMPTY_STATEMENT,
    jsFSyntaxNode_TYPE_FPARAM_LIST,
    jsFSyntaxNode_TYPE_FPARAM,
    jsFSyntaxNode_TYPE_FUNC_DEF,
    jsFSyntaxNode_TYPE_FUNC_EXPRESSION,
    jsFSyntaxNode_TYPE_ARGUMENT_LIST,
    jsFSyntaxNode_TYPE_ELISION,
    jsFSyntaxNode_TYPE_ELISION_LIST,
    jsFSyntaxNode_TYPE_ARRAY_LITERAL,
    jsFSyntaxNode_TYPE_IF_STATEMENT,
    jsFSyntaxNode_TYPE_DO_STATEMENT,
    jsFSyntaxNode_TYPE_WHILE_STATEMENT,
    jsFSyntaxNode_TYPE_FOR_STATEMENT,
    jsFSyntaxNode_TYPE_FOR_IN_STATEMENT,
    jsFSyntaxNode_TYPE_FOR_VAR_IN_STATEMENT,
    jsFSyntaxNode_TYPE_SWITCH_STATEMENT,
    jsFSyntaxNode_TYPE_CASE_CLAUSE,
    jsFSyntaxNode_TYPE_CASE_CLAUSE_LIST,
    jsFSyntaxNode_TYPE_DEFAULT_CLAUSE,
    jsFSyntaxNode_TYPE_VAR_STATEMENT,
    jsFSyntaxNode_TYPE_VAR_DECL_LIST,
    jsFSyntaxNode_TYPE_VAR_DECL,
    jsFSyntaxNode_TYPE_DOT_PROPERTY,
    jsFSyntaxNode_TYPE_BRACKET_PROPERTY,
    jsFSyntaxNode_TYPE_THIS_KEYWORD,
    jsFSyntaxNode_TYPE_CONTINUE_STATEMENT,
    jsFSyntaxNode_TYPE_BREAK_STATEMENT,
    jsFSyntaxNode_TYPE_RETURN_STATEMENT,
    jsFSyntaxNode_TYPE_WITH_STATEMENT,
    jsFSyntaxNode_TYPE_LABELLED_STATEMENT,
    jsFSyntaxNode_TYPE_THROW_STATEMENT,
    jsFSyntaxNode_TYPE_TRY_CATCH_STATEMENT,
    jsFSyntaxNode_TYPE_TRY_FINALLY_STATEMENT,
    jsFSyntaxNode_TYPE_TRY_CATCH_FINALLY_STATEMENT,
    jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION,
    jsFSyntaxNode_TYPE_ASSIGN_STAREQ_EXPRESSION,
    jsFSyntaxNode_TYPE_ASSIGN_SLASHEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_ASSIGN_PERCENTEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_ASSIGN_PLUSEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_ASSIGN_MINUSEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_ASSIGN_LTLTEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_ASSIGN_GTGTEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_ASSIGN_GTGTGTEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_ASSIGN_AMPEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_ASSIGN_HATEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_ASSIGN_BAREQ_EXPRESSION,
    jsFSyntaxNode_TYPE_ASSIGN_COND_EXPRESSION,
    jsFSyntaxNode_TYPE_POSTEXP_PLUSPLUS_EXPRESSION,
    jsFSyntaxNode_TYPE_POSTEXP_MINUSMINUS_EXPRESSION,
    jsFSyntaxNode_TYPE_UNEXP_DELETE_EXPRESSION,
    jsFSyntaxNode_TYPE_UNEXP_VOID_EXPRESSION,
    jsFSyntaxNode_TYPE_UNEXP_TYPEOF_EXPRESSION,
    jsFSyntaxNode_TYPE_UNEXP_PLUSPLUS_EXPRESSION,
    jsFSyntaxNode_TYPE_UNEXP_MINUSMINUS_EXPRESSION,
    jsFSyntaxNode_TYPE_UNEXP_PLUS_EXPRESSION,
    jsFSyntaxNode_TYPE_UNEXP_MINUS_EXPRESSION,
    jsFSyntaxNode_TYPE_UNEXP_TILDE_EXPRESSION,
    jsFSyntaxNode_TYPE_UNEXP_BANG_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_STAR_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_SLASH_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_PERCENT_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_PLUS_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_MINUS_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_LTLT_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_GTGT_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_GTGTGT_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_LT_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_GT_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_LTEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_GTEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_INSTANCEOF_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_IN_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_EQEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_BANGEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_EQEQEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_BANGEQEQ_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_AMP_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_HAT_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_BAR_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_BARBAR_EXPRESSION,
    jsFSyntaxNode_TYPE_BINEXP_AMPAMP_EXPRESSION,
    jsFSyntaxNode_TYPE_CALL_EXPRESSION,
    jsFSyntaxNode_TYPE_NULL_LITERAL,
    jsFSyntaxNode_TYPE_TRUE_LITERAL,
    jsFSyntaxNode_TYPE_FALSE_LITERAL,
    jsFSyntaxNode_TYPE_REGEXP_LITERAL,
    jsFSyntaxNode_TYPE_OBJECT_LITERAL,
    jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP,
    jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC,
    jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC,
    jsFSyntaxNode_TYPE_SOURCECODE,
    /* }}} */
    jsFSyntaxNode_NTYPES
};

struct jsFSyntaxNode_ {
    jsFSyntaxNode_EType fNodeType;
    jsFSyntaxToken *fNodeValue;
#ifdef SII_CONFIG_JS_DEBUG
    sii_int fLineNumber;
	sii_int fLinePos;
	sii_pix fScriptPix;
#endif
};

#define jsFSyntaxNode_IdentifierValue_(self) (sii_down_cast(jsFSyntaxTokenIdentifier *, (self)->fNodeValue)->fIdentName)
#define jsFSyntaxNode_StringValue_(self) (sii_down_cast(jsFSyntaxTokenString *, (self)->fNodeValue)->fStringValue)
#ifdef STB_PATCHES_230
extern sii_double jsFSyntaxNode_NumberValue_unaligned(jsFSyntaxNode* self);
# define jsFSyntaxNode_NumberValue_(self) jsFSyntaxNode_NumberValue_unaligned(self)
#else
#define jsFSyntaxNode_NumberValue_(self) (sii_down_cast(jsFSyntaxTokenNumber *, (self)->fNodeValue)->fNumberValue)
#endif
#define jsFSyntaxNode_RegExpValue_(self) (sii_down_cast(jsFSyntaxTokenRegExp *, (self)->fNodeValue)->fRegExp)
#define jsFSyntaxNode_SourceCodeValue_(self) (sii_down_cast(jsFSyntaxTokenSourceCode *, (self)->fNodeValue)->fPos)

/* {{{ */
#ifdef SII_CONFIG_DEBUG
jsFCellString *jsFSyntaxNode_IdentifierValue(jsFSyntaxNode *self);
jsFCellString *jsFSyntaxNode_StringValue(jsFSyntaxNode *self);
sii_double jsFSyntaxNode_NumberValue(jsFSyntaxNode *self);
jsFCellObject *jsFSyntaxNode_RegExpValue(jsFSyntaxNode *self);
sii_int *jsFSyntaxNode_SourceCodeValue(jsFSyntaxNode *self);
#else
#define jsFSyntaxNode_IdentifierValue(self) jsFSyntaxNode_IdentifierValue_(self)
#define jsFSyntaxNode_StringValue(self) jsFSyntaxNode_StringValue_(self)
#define jsFSyntaxNode_NumberValue(self) jsFSyntaxNode_NumberValue_(self)
#define jsFSyntaxNode_RegExpValue(self) jsFSyntaxNode_RegExpValue_(self)
#define jsFSyntaxNode_SourceCodeValue(self) jsFSyntaxNode_SourceCodeValue_(self)
#endif
/* }}} */

struct jsFSyntaxTree_ {
    FTree fTree;
};

#define jsFSyntaxTree_Root_(self) sii_down_cast(jsFSyntaxNode *, FTree_Root(&(self)->fTree))
#define jsFSyntaxTree_FirstChild_(self, item) sii_down_cast(jsFSyntaxNode *, FTree_FirstChild(&(self)->fTree, (item)))
#define jsFSyntaxTree_LastChild_(self, item) sii_down_cast(jsFSyntaxNode *, FTree_LastChild(&(self)->fTree, (item)))
#define jsFSyntaxTree_Next_(self, item) sii_down_cast(jsFSyntaxNode *, FTree_Next(&(self)->fTree, (item)))
#define jsFSyntaxTree_Parent_(self, item) sii_down_cast(jsFSyntaxNode *, FTree_Parent(&(self)->fTree, (item)))
#define jsFSyntaxTree_CountChildren_(self, parent) FTree_CountChildren(&(self)->fTree, (parent))

/* {{{ */
sii_bool jsFSyntaxTree_Initialize(jsFSyntaxTree *self, FVarBag *in_varbag);
void jsFSyntaxTree_Finalize(jsFSyntaxTree *self);
jsFSyntaxTokenIdentifier *jsFSyntaxTree_NewTokenIdentifier(jsFSyntaxTree *self, jsFCellString *in_name);
jsFSyntaxTokenNumber *jsFSyntaxTree_NewTokenNumber(jsFSyntaxTree *self, sii_double in_number);
jsFSyntaxTokenString *jsFSyntaxTree_NewTokenString(jsFSyntaxTree *self, jsFCellString *in_s);
jsFSyntaxTokenRegExp *jsFSyntaxTree_NewTokenRegExp(jsFSyntaxTree *self, jsFCellObject *in_obj);
jsFSyntaxTokenSourceCode *jsFSyntaxTree_NewTokenSourceCode(jsFSyntaxTree *self, sii_int in_head, sii_int in_tail);
void jsFSyntaxTree_DeleteToken(jsFSyntaxTree *self, jsFSyntaxToken *in_token);
jsFSyntaxNode *jsFSyntaxTree_NewNode(jsFSyntaxTree *self, jsFSyntaxNode_EType in_type);
jsFSyntaxNode *jsFSyntaxTree_NewChainedNode1(jsFSyntaxTree *self, jsFSyntaxNode_EType in_type, jsFSyntaxNode *in_child_1);
jsFSyntaxNode *jsFSyntaxTree_NewChainedNode2(jsFSyntaxTree *self, jsFSyntaxNode_EType in_type, jsFSyntaxNode *in_child_1, jsFSyntaxNode *in_child_2);
jsFSyntaxNode *jsFSyntaxTree_NewChainedNode3(jsFSyntaxTree *self, jsFSyntaxNode_EType in_type, jsFSyntaxNode *in_child_1, jsFSyntaxNode *in_child_2, jsFSyntaxNode *in_child_3);
jsFSyntaxNode *jsFSyntaxTree_NewChainedNode4(jsFSyntaxTree *self, jsFSyntaxNode_EType in_type, jsFSyntaxNode *in_child_1, jsFSyntaxNode *in_child_2, jsFSyntaxNode *in_child_3, jsFSyntaxNode *in_child_4);
void jsFSyntaxTree_TidyNode(jsFSyntaxTree *self, jsFSyntaxNode *in_node);
void jsFSyntaxTree_ChainChildren1(jsFSyntaxTree *self, jsFSyntaxNode *in_parent, jsFSyntaxNode *in_child_1);
void jsFSyntaxTree_ChainChildren2(jsFSyntaxTree *self, jsFSyntaxNode *in_parent, jsFSyntaxNode *in_child_1, jsFSyntaxNode *in_child_2);
void jsFSyntaxTree_SetRootNode(jsFSyntaxTree *self, jsFSyntaxNode *in_node);
#ifdef SII_CONFIG_DEBUG
jsFSyntaxNode *jsFSyntaxTree_Root(jsFSyntaxTree *self);
jsFSyntaxNode *jsFSyntaxTree_FirstChild(jsFSyntaxTree *self, jsFSyntaxNode *in_item);
jsFSyntaxNode *jsFSyntaxTree_LastChild(jsFSyntaxTree *self, jsFSyntaxNode *in_item);
jsFSyntaxNode *jsFSyntaxTree_Next(jsFSyntaxTree *self, jsFSyntaxNode *in_item);
jsFSyntaxNode *jsFSyntaxTree_Parent(jsFSyntaxTree *self, jsFSyntaxNode *in_item);
sii_int jsFSyntaxTree_CountChildren(jsFSyntaxTree *self, jsFSyntaxNode *in_parent);
#else
#define jsFSyntaxTree_Root(self) jsFSyntaxTree_Root_(self)
#define jsFSyntaxTree_FirstChild(self, item) jsFSyntaxTree_FirstChild_(self, item)
#define jsFSyntaxTree_LastChild(self, item) jsFSyntaxTree_LastChild_(self, item)
#define jsFSyntaxTree_Next(self, item) jsFSyntaxTree_Next_(self, item)
#define jsFSyntaxTree_Parent(self, item) jsFSyntaxTree_Parent_(self, item)
#define jsFSyntaxTree_CountChildren(self, parent) jsFSyntaxTree_CountChildren_(self, parent)
#endif
sii_int jsFSyntaxTree_Children(jsFSyntaxTree *self, jsFSyntaxNode *in_parent, jsFSyntaxNode **out_node_array, sii_int in_array_size);
#ifdef SII_CONFIG_JS_DEBUG
char* jsFSyntaxTree_DebugNodeType(sii_int type);
#endif
#ifdef SII_CONFIG_DEBUG
void jsFSyntaxTree_DebugDump(jsFSyntaxTree *self);
#endif
/* }}} */

/* label stack */

/* The name 'label' may be misleading.
 * It represents a block-like code area which accepts break and/or continue */

sii_enum (jsFLabelInfo_EType) {
    jsFLabelInfo_TYPE_LABELED,
    jsFLabelInfo_TYPE_LOOP,
    jsFLabelInfo_TYPE_SWITCH,
    jsFLabelInfo_TYPE_TRY_CATCH,
    jsFLabelInfo_TYPE_CATCH,
    jsFLabelInfo_TYPE_WITH,
    jsFLabelInfo_NTYPES
};

#define jsFLabelInfo_FLAG_ACCEPT_BREAK      0x00000001
#define jsFLabelInfo_FLAG_ACCEPT_CONTINUE   0x00000002
#define jsFLabelInfo_FLAG_HAS_FINALLY       0x00000004
#define jsFLabelInfo_FLAG_HAS_SCOPE         0x00000008

typedef struct jsFLabelInfo_ jsFLabelInfo;

struct jsFLabelInfoLabeled_ {
    jsFCellString *fLabelName;
    jsFLabelInfo *fLoop;
        /* if non-nil it points to the label for the loop statement to which this label is directly attached */
        /* 'directly attached' means for example "L1: L2: for (;;) {} */
};
typedef struct jsFLabelInfoLabeled_ jsFLabelInfoLabeled;

struct jsFLabelInfoLoop_ {
    sii_int fContinueList;
};
typedef struct jsFLabelInfoLoop_ jsFLabelInfoLoop;

struct jsFLabelInfoSwitch_ {
    sii_int fCaseListFirst;
    sii_int fCaseListLast;
    sii_int fDefault;
};
typedef struct jsFLabelInfoSwitch_ jsFLabelInfoSwitch;

struct jsFLabelInfoTryCatch_ {
    sii_int fCallFinallyList;
    sii_int fExceptionVarSlot;
    sii_int fFinallyReturnAddressVarSlot;
};
typedef struct jsFLabelInfoTryCatch_ jsFLabelInfoTryCatch;

struct jsFLabelInfo_ {
    jsFLabelInfo_EType fLabelInfoType;
    sii_int fLabelInfoFlag;
    sii_int fBreakList;
    union {
        jsFLabelInfoLabeled Labeled;
        jsFLabelInfoLoop Loop;
        jsFLabelInfoSwitch Switch;
        jsFLabelInfoTryCatch TryCatch;
    } u;
};

struct jsFLabelStack_ {
    jsFLabelInfo *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};
typedef struct jsFLabelStack_ jsFLabelStack;

/* {{{ */
sii_bool jsFLabelStack_Initialize(jsFLabelStack *self, jsFState *in_js);
void jsFLabelStack_Finalize(jsFLabelStack *self, jsFState *in_js);
sii_bool jsFLabelStack_PushLabeled(jsFLabelStack *self, jsFState *in_js, jsFCellString *in_label, sii_bool *out_exception);
sii_bool jsFLabelStack_PushLoop(jsFLabelStack *self, jsFState *in_js);
sii_bool jsFLabelStack_PushSwitch(jsFLabelStack *self, jsFState *in_js);
sii_bool jsFLabelStack_PushTryCatch(jsFLabelStack *self, jsFState *in_js, sii_int in_exception_varslot, sii_int in_ret_varslot, sii_bool in_has_finally);
sii_bool jsFLabelStack_PushCatch(jsFLabelStack *self, jsFState *in_js);
sii_bool jsFLabelStack_PushWith(jsFLabelStack *self, jsFState *in_js);
void jsFLabelStack_Pop(jsFLabelStack *self);
jsFLabelInfo *jsFLabelStack_FindForContinue(jsFLabelStack *self, jsFCellString *in_label);
jsFLabelInfo *jsFLabelStack_FindForBreak(jsFLabelStack *self, jsFCellString *in_label);
jsFLabelInfo *jsFLabelStack_FindOutermostFinally(jsFLabelStack *self);
jsFLabelInfo *jsFLabelStack_Top(jsFLabelStack *self);
/* }}} */

/* codegen */

typedef sii_bool (*jsFCodeGenHandlerProc)
    (jsFCodeGen *self, jsFCodeGenHandler *in_handler, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);

struct jsFCodeGenHandler_ {
    jsFCodeGenHandlerProc fProc;
    jsFSyntaxNode *fNode;
    jsFSyntaxNode *fIterator;
    sii_int fEnumerator;
    sii_int fIntParam;
    sii_opaque fHandlerVariables[16]; /* Ugh!: avoid immediate value */
};

struct jsFCodeGenHandlerStack_ {
    jsFCodeGenHandler *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};
typedef struct jsFCodeGenHandlerStack_ jsFCodeGenHandlerStack;

#define jsFCodeGenHandlerStack_CurrentHandler_(self) (&(self)->fBuffer[(self)->fCurrentLength - 1])

extern SII_ROM jsFCodeGenHandlerProc jsFCodeGen_gDefaultOpenFuncArray[jsFSyntaxNode_NTYPES];

/* {{{ */
sii_bool jsFCodeGenHandlerStack_Initialize(jsFCodeGenHandlerStack *self, jsFState *in_js);
void jsFCodeGenHandlerStack_Finalize(jsFCodeGenHandlerStack *self, jsFState *in_js);
jsFCodeGenHandler *jsFCodeGenHandlerStack_EnterHandler(jsFCodeGenHandlerStack *self, jsFState *in_js);
jsFCodeGenHandler *jsFCodeGenHandlerStack_ExitHandler(jsFCodeGenHandlerStack *self);
sii_bool jsFCodeGen_MakeLocalVarTable(jsFCodeGen *self, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
#define jsFCodeGen_CallDefault(self, node, next) jsFCodeGen_Call((self), jsFCodeGen_gDefaultOpenFuncArray[(node)->fNodeType], (node), (next))
void jsFCodeGen_FreeVarSlot(jsFCodeGen *self, sii_int in_c);
sii_int jsFCodeGen_AllocVarSlot(jsFCodeGen *self);
sii_int jsFCodeGen_FindLocalVariable(jsFCodeGen *self, jsFCellString *in_name);
sii_bool jsFCodeGen_AddFormalParam(jsFCodeGen *self, jsFCellString *in_name);
sii_bool jsFCodeGen_GenFunctionSourceCode(jsFCodeGen *self, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
void jsFCodeGen_AllocVarSlotsForLocalVars(jsFCodeGen *self);
sii_bool jsFCodeGen_AppendLambdaToTable(jsFCodeGen *self, jsFCellString *in_name, jsFCellLambda *in_lambda);
void jsFCodeGen_FreeVarSlotsForLocalVars(jsFCodeGen *self);
sii_bool jsFCodeGen_PushLabelForLoop(jsFCodeGen *self, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
void jsFCodeGen_ContinuesJoinHere(jsFCodeGen *self);
void jsFCodeGen_PopLabelStack(jsFCodeGen *self);
void jsFCodeGen_FinallyCallsJoinHere(jsFCodeGen *self);
#ifdef SII_CONFIG_DEBUG
jsFCodeGenHandler *jsFCodeGenHandlerStack_CurrentHandler(jsFCodeGenHandlerStack *self);
#else
#define jsFCodeGenHandlerStack_CurrentHandler(self) jsFCodeGenHandlerStack_CurrentHandler_(self)
#endif
/* }}} */

struct jsFCodeGenFrame_ {
    jsFCellLambda *fLambda;
    sii_int fPC;
    sii_bool fIsProgram;
    jsFExecContext_EType fContextType;
    sii_bool fUseInlineCache;
    jsFLabelStack fLabelStack;
    sii_bool fIsTopEvalFrame;
    sii_int fAdditionalScopeCount;
        /* incr/decr by syntax which adds an additional object in front of the current scope chain
         * namely, WITH and CATCH. This field is used to check whether an identifier reference can be
         * translated into direct access to local variable. */
    sii_int fPropertyInlineCacheCount;
    sii_int fNextFreeVarSlot;
    sii_int fNVarSlots;
};

struct jsFCodeGenFrameStack_ {
    jsFCodeGenFrame *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};
typedef struct jsFCodeGenFrameStack_ jsFCodeGenFrameStack;

#define jsFCodeGenFrameStack_CurrentFrame_(self) ((self)->fCurrentLength == 0 ? sii_nil : &(self)->fBuffer[(self)->fCurrentLength - 1])

/* {{{ */
sii_bool jsFCodeGenFrameStack_Initialize(jsFCodeGenFrameStack *self, jsFState *in_js);
void jsFCodeGenFrameStack_Finalize(jsFCodeGenFrameStack *self, jsFState *in_js);
jsFCodeGenFrame *jsFCodeGenFrameStack_EnterFrame(jsFCodeGenFrameStack *self, jsFState *in_js);
jsFCodeGenFrame *jsFCodeGenFrameStack_ExitFrame(jsFCodeGenFrameStack *self);
#ifdef SII_CONFIG_DEBUG
jsFCodeGenFrame *jsFCodeGenFrameStack_CurrentFrame(jsFCodeGenFrameStack *self);
#else
#define jsFCodeGenFrameStack_CurrentFrame(self) jsFCodeGenFrameStack_CurrentFrame_(self)
#endif
#ifdef SII_CONFIG_DEBUG
jsFCodeGenFrame *jsFCodeGenFrameStack_DebugEnclosingCurrentFrame(jsFCodeGenFrameStack *self);
#endif
/* }}} */

sii_enum (jsFCodeGen_ENextToDo) {
    jsFCodeGen_NEXTTODO_NONE,
    jsFCodeGen_NEXTTODO_CALL,
    jsFCodeGen_NEXTTODO_JUMP,
    jsFCodeGen_NEXTTODO_RET,
    jsFCodeGen_NEXTTODO_EXIT,
    jsFCodeGen_NEXTTODO_NTYPES
};

#define jsFCodeGen_JUMPADDR_INVALID -1
#define jsFCodeGen_JUMPADDR_SWITCH_WITH_DEFAULT -2

sii_enum (jsFCodeGen_EError) {
    jsFCodeGen_E_OK,
    jsFCodeGen_E_FATAL,
    jsFCodeGen_E_SYNTAX
};

struct jsFCodeGen_ {
    jsFProgram *fProgram;
    jsFState *fState;
    jsFCodeGenHandlerStack fCodeGenHandlerStack;
    jsFCodeGenFrameStack fCodeGenFrameStack;
    jsFCodeGenFrame *fCurrentCodeGenFrame;
    jsFCellLambda *fCurrentLambda;
    jsFCodeBuffer *fCurrentCodeBuffer;
    jsFCellLambda *fGeneratedLambda;
    jsFCodeGen_ENextToDo fNextToDo;
    jsFCodeGenHandlerProc fNextToDoParamProc1;
    jsFCodeGenHandlerProc fNextToDoParamProc2;
    jsFSyntaxNode *fNextToDoParamNode;
    sii_int fNextToDoParamInt;
    sii_opaque fLastCallResult[4]; /* Ugh!: avoid immediate value */
    jsFCodeGen_EError fLastError;
};

#define jsFCodeGen_Program_(self) ((self)->fProgram)
#define jsFCodeGen_CurrentHandler_(self) jsFCodeGenHandlerStack_CurrentHandler(&(self)->fCodeGenHandlerStack)
#define jsFCodeGen_CurrentFrame_(self) jsFCodeGenFrameStack_CurrentFrame(&(self)->fCodeGenFrameStack)
#define jsFCodeGen_LastError_(self) ((self)->fLastError)

/* {{{ */
sii_bool jsFCodeGen_Initialize(jsFCodeGen *self, jsFState *in_js, jsFProgram *in_program);
void jsFCodeGen_Finalize(jsFCodeGen *self);
sii_bool jsFCodeGen_GenerateCode(jsFCodeGen *self);
sii_bool jsFCodeGen_EnterFrame(jsFCodeGen *self, jsFExecContext_EType in_ctx_type, sii_bool in_use_inlinecache);
jsFCodeGenFrame *jsFCodeGen_ExitFrame(jsFCodeGen *self);
void jsFCodeGen_Call(jsFCodeGen *self, jsFCodeGenHandlerProc in_subroutine, jsFSyntaxNode *in_node, jsFCodeGenHandlerProc in_coroutine);
void jsFCodeGen_Jump(jsFCodeGen *self, jsFCodeGenHandlerProc in_coroutine);
void jsFCodeGen_Return(jsFCodeGen *self, sii_opaque in_result);
void jsFCodeGen_Return2(jsFCodeGen *self, sii_opaque in_result, sii_opaque in_result2);
void jsFCodeGen_Return3(jsFCodeGen *self, sii_opaque in_result, sii_opaque in_result2, sii_opaque in_result3);
void jsFCodeGen_Return4(jsFCodeGen *self, sii_opaque in_result, sii_opaque in_result2, sii_opaque in_result3, sii_opaque in_result4);
void jsFCodeGen_Exit(jsFCodeGen *self);
sii_bool jsFCodeGen_AddFunctionDeclName(jsFCodeGen *self, jsFCellString *in_name, sii_int in_n);
sii_bool jsFCodeGen_LoadToTemporaryVarSlot(jsFCodeGen *self, sii_int *inout_r);
void jsFCodeGen_SetLastError(jsFCodeGen *self, jsFCodeGen_EError in_err, sii_int in_msgid, jsFCellString *in_label);
#ifdef SII_CONFIG_DEBUG
jsFProgram *jsFCodeGen_Program(jsFCodeGen *self);
jsFCodeGenHandler *jsFCodeGen_CurrentHandler(jsFCodeGen *self);
jsFCodeGenFrame *jsFCodeGen_CurrentFrame(jsFCodeGen *self);
jsFCodeGen_EError jsFCodeGen_LastError(jsFCodeGen *self);
#else
#define jsFCodeGen_Program(self) jsFCodeGen_Program_(self)
#define jsFCodeGen_CurrentHandler(self) jsFCodeGen_CurrentHandler_(self)
#define jsFCodeGen_CurrentFrame(self) jsFCodeGen_CurrentFrame_(self)
#define jsFCodeGen_LastError(self) jsFCodeGen_LastError_(self)
#endif
/* }}} */

/* program */

sii_enum (jsFProgram_EStage) {
    jsFProgram_STAGE_DORMANT,
    jsFProgram_STAGE_APPENDING_SOURCE,
    jsFProgram_STAGE_PARSING,
    jsFProgram_STAGE_COMPILING,
    /* do not change the order; stages below are terminal conditions */
    jsFProgram_STAGE_COMPILED,
    jsFProgram_STAGE_ERROR_SYNTAX,
    jsFProgram_STAGE_ERROR_FATAL,
    jsFProgram_NSTATES
};

sii_enum (jsFProgram_EPoll) {
    jsFProgram_POLL_CONTINUE,
    jsFProgram_POLL_DONE,
    jsFProgram_POLL_ERROR_SYNTAX,
    jsFProgram_POLL_ERROR_FATAL,
    jsFProgram_NPOLLS
};

struct jsFProgram_ {
    jsFGCRoot b;
    jsFProgram_EStage fStage;
    jsFState *fState;
    jsFParser *fParser;
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    FString *fFunctionSourceCode;
#endif
    jsFSyntaxTree fSyntaxTree;
    jsFCodeGen fCodeGen;
    jsFExecContext_EType fEvalAs;
    sii_bool fFunctionConstructor;
    sii_int fErrorMessageID;
    jsFErrorParamInfo fErrorInfo[jsFState_ERROR_PARAMINFO_MAX];
#ifdef SII_CONFIG_DEBUG
    jsFCellString *fDebugSourceName;
#endif
#ifdef SII_CONFIG_JS_DEBUG
	sii_pix fThreadScriptPix;
#endif
};

#define jsFProgram_SyntaxTree_(self) (&(self)->fSyntaxTree)
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
#define jsFProgram_FunctionSourceCode_(self) ((self)->fFunctionSourceCode)
#define jsFProgram_SetFunctionSourceCode_(self, function_sourcecode) ((void)((self)->fFunctionSourceCode = (function_sourcecode)))
#define jsFProgram_DeleteFunctionSourceCode_(self) ((void)((self)->fFunctionSourceCode ? FString_Delete((self)->fFunctionSourceCode), (self)->fFunctionSourceCode = sii_nil : 0))
#endif

/* {{{ */
jsFProgram *jsFProgram_New(jsFState *in_js, jsFExecContext_EType in_type);
jsFProgram *jsFProgram_NewSS(jsFState *in_js, jsFExecContext_EType in_type, sii_wchar *in_s, sii_int in_len);
void jsFProgram_Delete(jsFProgram *self);
sii_bool jsFProgram_AppendText(jsFProgram *self, sii_wchar *in_s, sii_int in_len);
jsFProgram_EPoll jsFProgram_Compile(jsFProgram *self);
jsFCellLambda *jsFProgram_GeneratedLambda(jsFProgram *self);
jsFCellString *jsFProgram_MakeLastErrorMessage(jsFProgram *self);
#ifdef SII_CONFIG_DEBUG
jsFSyntaxTree *jsFProgram_SyntaxTree(jsFProgram *self);
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
FString *jsFProgram_FunctionSourceCode(jsFProgram *self);
void jsFProgram_SetFunctionSourceCode(jsFProgram *self, FString *in_function_sourcecode);
void jsFProgram_DeleteFunctionSourceCode(jsFProgram *self);
#endif
#else
#define jsFProgram_SyntaxTree(self) jsFProgram_SyntaxTree_(self)
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
#define jsFProgram_FunctionSourceCode(self) jsFProgram_FunctionSourceCode_(self)
#define jsFProgram_SetFunctionSourceCode(self, function_sourcecode) jsFProgram_SetFunctionSourceCode_(self, function_sourcecode)
#define jsFProgram_DeleteFunctionSourceCode(self) jsFProgram_DeleteFunctionSourceCode_(self)
#endif
#endif

#ifdef SII_CONFIG_DEBUG
jsFCellString *jsFProgram_DebugSourceName(jsFProgram *self);
sii_bool jsFProgram_SetDebugSourceNameSS(jsFProgram *self, sii_wchar *in_s, sii_int in_len);
sii_bool jsFProgram_SetDebugSourceNameCSA(jsFProgram *self, sii_char *in_s);
sii_bool jsFProgram_SetDebugSourceNameFCS(jsFProgram *self, jsFCellString *in_s);
#endif
/* }}} */

SII_END_C_LINKAGE

#endif
