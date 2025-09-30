/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et fdm=marker :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_JS_H
#define SII_JS_H

/* {{{ #include directives */
#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_CLIB_H
#include <sii/clib.h>
#endif
#ifndef SII_UNICODE_H
#include <sii/unicode.h>
#endif
#ifndef SII_STRING_H
#include <sii/string.h>
#endif
#ifndef SII_COLL_H
#include <sii/coll.h>
#endif
#ifndef SII_DATETIME_H
#include <sii/datetime.h>
#endif
#ifndef SII_REGEXP_H
#include <sii/regexp.h>
#endif
#ifndef SII_TICK_H
#include <sii/tick.h>
#endif
#ifndef SII_VOCAB_JSID_H
#include <sii/vocab_jsid.h>
#endif
#ifndef SII_JS_MATH_H
#include <sii/jsmath.h>
#endif
#ifndef SII_JS_UTIL_H
#include <sii/jsutil.h>
#endif
#ifdef SII_CONFIG_LOOM
#ifndef SII_LOOM_CONFIG_H
#include <sii/loom_config.h>
#endif
#endif

/* }}} */

SII_BEGIN_C_LINKAGE

#define SII_CONFIG_JS_USE_LOCALGC

#ifdef __GNUC__
#define SII_CONFIG_JS_USE_DIRECT_THREDING
#endif

#ifdef SII_CONFIG_DEBUG
#define SII_CONFIG_JS_TEMP_GC_DEBUG_
#endif

#ifdef SII_CONFIG_USE_INLINE
#ifdef SII_CONFIG_WIN32
#define SII_INLINE __forceinline
#else
#define SII_INLINE __inline__
#endif
#else
#define SII_INLINE
#endif

#ifdef SII_CONFIG_JS_MAXPROGRESS
#define SII_JS_MAXPROGRESS SII_CONFIG_JS_MAXPROGRESS
#else
#ifdef SII_CONFIG_DEBUG
#define SII_JS_MAXPROGRESS 100
#else
#define SII_JS_MAXPROGRESS SII_INT_MAX
#endif
#endif

/* forward decl */

/* {{{ forward type declarations */
typedef struct jsFProgram_ jsFProgram;
typedef struct jsFSyntaxToken_ jsFSyntaxToken;
typedef struct jsFCell_ jsFCell;
typedef struct jsFCellString_ jsFCellString;
typedef struct jsFCellString_vtbl_ jsFCellString_vtbl;
typedef struct jsFCellLambda_ jsFCellLambda;
typedef struct jsFCellObject_ jsFCellObject;
typedef struct jsFCellFunctionLambda_ jsFCellFunctionLambda;
typedef struct jsFCellBooleanObject_ jsFCellBooleanObject;
typedef struct jsFCellDateObject_ jsFCellDateObject;
typedef struct jsFCellNumberObject_ jsFCellNumberObject;
typedef struct jsFCellStringObject_ jsFCellStringObject;
typedef struct jsFCellRegExpObject_ jsFCellRegExpObject;
typedef struct jsFCellArrayObject_ jsFCellArrayObject;
typedef struct jsFCellArgument_ jsFCellArgument;
typedef struct jsFState_ jsFState;
typedef struct jsFObjectClass_ jsFObjectClass;
typedef struct jsFCodeGen_ jsFCodeGen;
typedef struct jsFCodeGenHandler_ jsFCodeGenHandler;
typedef struct jsFCodeGenFrame_ jsFCodeGenFrame;
typedef struct jsFGlobalState_ jsFGlobalState;
typedef struct jsFExecContext_ jsFExecContext;
typedef struct jsFOwnPropertyRef_ jsFOwnPropertyRef;
typedef struct jsFPropertyInlineCacheEntry_ jsFPropertyInlineCacheEntry;
typedef struct jsFCellFunction_ jsFCellFunction;
typedef struct jsFCellNumberDouble_ jsFCellNumberDouble;
typedef struct jsFCellObjectPropEnum_ jsFCellObjectPropEnum;
typedef struct jsFCellSubStringArray_ jsFCellSubStringArray;
typedef struct jsFCellGetterSetter_ jsFCellGetterSetter;
typedef struct jsFLayoutInfo_ jsFLayoutInfo;
typedef struct jsFLayoutInfoBag_ jsFLayoutInfoBag;
typedef struct jsFCodeBuffer_ jsFCodeBuffer;
/* }}} */

sii_enum (jsFState_EError) {
    jsFState_E_OK,
    jsFState_E_EXCEPTION,
    jsFState_E_POLL_CONTINUE,
    jsFState_E_SYNTAX,
    jsFState_E_FATAL
};

sii_enum (jsFExecContext_EType) {
    jsFExecContext_TYPE_PROGRAM,
    jsFExecContext_TYPE_FUNCTION,
    jsFExecContext_TYPE_NEW,
    jsFExecContext_TYPE_EVAL,
    jsFExecContext_NTYPES
};

sii_enum (jsFPropertyRef_EError) {
    jsFPropertyRef_E_FATAL      = 0,    /* this must be zero */
    jsFPropertyRef_E_FOUND,
    jsFPropertyRef_E_NOTFOUND
};


/* for parser */

typedef struct jsFParser_ jsFParser;
jsFParser *jsFParser_New(jsFState *in_js, jsFProgram *in_program);
void jsFParser_Delete(jsFParser *self);
sii_bool jsFParser_AppendText(jsFParser *self, FString *in_s);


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

struct jsFSyntaxToken_vtbl_ {
    void (*tidy)(jsFSyntaxToken *self);
};
typedef struct jsFSyntaxToken_vtbl_ jsFSyntaxToken_vtbl;

struct jsFSyntaxToken_ {
    SII_ROM jsFSyntaxToken_vtbl *v;
    jsFSyntaxToken_EType fTokenType;
};

#define jsFSyntaxToken_Tidy(self) (*(self)->v->tidy)((self))

struct jsFSyntaxTokenIdentifier_ {
    jsFSyntaxToken b;
    FString *fIdentName;
};
typedef struct jsFSyntaxTokenIdentifier_ jsFSyntaxTokenIdentifier;

struct jsFSyntaxTokenNumber_ {
    jsFSyntaxToken b;
    sii_double fNumberValue;
};
typedef struct jsFSyntaxTokenNumber_ jsFSyntaxTokenNumber;

struct jsFSyntaxTokenString_ {
    jsFSyntaxToken b;
    FString *fStringValue;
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
};
typedef struct jsFSyntaxNode_ jsFSyntaxNode;

#define jsFSyntaxNode_IdentifierValue_(self) (sii_down_cast(jsFSyntaxTokenIdentifier *, (self)->fNodeValue)->fIdentName)
#define jsFSyntaxNode_StringValue_(self) (sii_down_cast(jsFSyntaxTokenString *, (self)->fNodeValue)->fStringValue)
#define jsFSyntaxNode_NumberValue_(self) (sii_down_cast(jsFSyntaxTokenNumber *, (self)->fNodeValue)->fNumberValue)
#define jsFSyntaxNode_RegExpValue_(self) (sii_down_cast(jsFSyntaxTokenRegExp *, (self)->fNodeValue)->fRegExp)
#define jsFSyntaxNode_SourceCodeValue_(self) (sii_down_cast(jsFSyntaxTokenSourceCode *, (self)->fNodeValue)->fPos)

/* {{{ */
#ifdef SII_CONFIG_DEBUG
FString *jsFSyntaxNode_IdentifierValue(jsFSyntaxNode *self);
FString *jsFSyntaxNode_StringValue(jsFSyntaxNode *self);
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
typedef struct jsFSyntaxTree_ jsFSyntaxTree;

#define jsFSyntaxTree_Root_(self) sii_down_cast(jsFSyntaxNode *, FTree_Root(&(self)->fTree))
#define jsFSyntaxTree_FirstChild_(self, item) sii_down_cast(jsFSyntaxNode *, FTree_FirstChild(&(self)->fTree, (item)))
#define jsFSyntaxTree_LastChild_(self, item) sii_down_cast(jsFSyntaxNode *, FTree_LastChild(&(self)->fTree, (item)))
#define jsFSyntaxTree_Next_(self, item) sii_down_cast(jsFSyntaxNode *, FTree_Next(&(self)->fTree, (item)))
#define jsFSyntaxTree_Parent_(self, item) sii_down_cast(jsFSyntaxNode *, FTree_Parent(&(self)->fTree, (item)))
#define jsFSyntaxTree_CountChildren_(self, parent) FTree_CountChildren(&(self)->fTree, (parent))

/* {{{ */
sii_bool jsFSyntaxTree_Initialize(jsFSyntaxTree *self, FVarBag *in_varbag);
void jsFSyntaxTree_Finalize(jsFSyntaxTree *self);
jsFSyntaxTokenIdentifier *jsFSyntaxTree_NewTokenIdentifier(jsFSyntaxTree *self, FString *in_name);
jsFSyntaxTokenNumber *jsFSyntaxTree_NewTokenNumber(jsFSyntaxTree *self, sii_double in_number);
jsFSyntaxTokenString *jsFSyntaxTree_NewTokenString(jsFSyntaxTree *self, FString *in_s);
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
#ifdef SII_CONFIG_DEBUG
void jsFSyntaxTree_DebugDump(jsFSyntaxTree *self);
#endif
/* }}} */


/* value */

#ifdef SII_CONFIG_DEBUG
#define SII_DR(d, r) d
#else
#define SII_DR(d, r) r
#endif

#define SII_JS_INT_BITS 31
#define SII_JS_INT_MAX ((1 << (SII_JS_INT_BITS - 1)) - 1)
#define SII_JS_INT_MIN (~SII_JS_INT_MAX)

#define SII_CCCONFIG_IADDR int  /** @todo [TBD] should move to ccconfig */
typedef SII_CCCONFIG_IADDR sii_addr_int;   /** @todo [TBD] should move to base_headers */

sii_enum (jsFValue_EType) {
    jsFValue_TYPE_VOID,
    jsFValue_TYPE_UNDEFINED,
    jsFValue_TYPE_NULL,
    jsFValue_TYPE_ERROR,
    jsFValue_TYPE_BOOLEAN_FALSE,
    jsFValue_TYPE_BOOLEAN_TRUE,
    jsFValue_TYPE_NUMBER_NAN,
    jsFValue_TYPE_NUMBER_NEGATIVE_ZERO,
    jsFValue_TYPE_NUMBER_POSITIVE_INFINITY,
    jsFValue_TYPE_NUMBER_NEGATIVE_INFINITY,
    jsFValue_TYPE_NUMBER_INTEGER,
    jsFValue_TYPE_NUMBER_DOUBLE,
    jsFValue_TYPE_STRING,
    jsFValue_TYPE_OBJECT,
    jsFValue_TYPE_OBJECTPROPENUM,
    jsFValue_TYPE_LAMBDA,
    jsFValue_TYPE_VARREF,
    jsFValue_TYPE_SUBSTRINGARRAY,
    jsFValue_TYPE_GETTERSETTER,
#ifdef SII_CONFIG_DEBUG
    jsFValue_TYPE_OPAQUE,  /* only used as a value of jsFValue::d.fType in the debug version */
#endif
    jsFValue_NTYPES
};

#ifdef SII_CONFIG_DEBUG
struct jsFValue_ {
    sii_addr_int fValue;
    struct {
        jsFValue_EType fType;
        union {
            struct {
                sii_double v;
            } n;
            struct {
                SII_ROM jsFCellString_vtbl *tbl;
                sii_int len;
                sii_wchar *buf;
            } s;
        } u;
    } d;
};
typedef struct jsFValue_ jsFValue;
#else
typedef sii_addr_int jsFValue;
#endif

struct jsFValue_vtbl_ {
    jsFValue_EType type;
    sii_bool (*booleanValueOf)(jsFValue self);
    jsFValue (*primitiveToNumber)(jsFValue self, jsFState *in_js);
    jsFValue (*primitiveToString)(jsFValue self, jsFState *in_js);
    jsFValue (*toObject)(jsFValue self, jsFState *in_js);
};
typedef struct jsFValue_vtbl_ jsFValue_vtbl;

#ifdef SII_CONFIG_DEBUG
#define jsFValue_RawValue(self) ((self).fValue)
#else
#define jsFValue_RawValue(self) (self)
#endif
/* ...xxxx1 -- 31 bit integer */
#define jsFValue_RawIsInteger_(self) ((jsFValue_RawValue(self) & 1) == 1)
#define jsFValue_RawIsIntegerPositive_(self) ((jsFValue_RawValue(self) & (1 | (1 << SII_JS_INT_BITS))) == 1)
#define jsFValue_RawGetIntegerField_(self) (jsFValue_RawValue(self) & ~(sii_addr_int)1)
#define jsFValue_RawGetInteger_(self) (jsFValue_RawGetIntegerField(self) >> 1)
#define jsFValue_RawConstructInteger_(n) (((n) << 1) | 1)
#define jsFValue_RawNegInteger_(self) (-jsFValue_RawValue(self) + (1 << 1))
#define jsFValue_RawIncInteger_(self) (jsFValue_RawValue(self) + (1 << 1))
#define jsFValue_RawDecInteger_(self) (jsFValue_RawValue(self) - (1 << 1))
#define jsFValue_RawRShiftInteger_(self, un) ((jsFValue_RawValue(self) >> (un)) | 1)
#define jsFValue_RawBitNotInteger_(self) ((~jsFValue_RawValue(self)) | 1)
#define jsFValue_RawBitAndInteger_(left, right) (jsFValue_RawValue(left) & jsFValue_RawValue(right))
#define jsFValue_RawBitOrInteger_(left, right) (jsFValue_RawValue(left) | jsFValue_RawValue(right))
#define jsFValue_RawBitXorInteger_(left, right) ((jsFValue_RawValue(left) ^ jsFValue_RawValue(right)) | 1)
#define jsFValue_RawEqualInteger_(left, right) (jsFValue_RawValue(left) == jsFValue_RawValue(right))
#define jsFValue_RawLessInteger_(left, right) (jsFValue_RawValue(left) < jsFValue_RawValue(right))
#define jsFValue_RawLessEqInteger_(left, right) (jsFValue_RawValue(left) <= jsFValue_RawValue(right))
/* ...xxx00 -- cell address */
#define jsFValue_RawIsCell_(self) ((jsFValue_RawValue(self) & 3) == 0)
#define jsFValue_RawGetCell_(self) ((void *)jsFValue_RawValue(self))
#define jsFValue_RawConstructCell_(cell) sii_reint_cast(sii_addr_int, (cell))
/* ....xx10 -- others (xx holds subtype) */
/*     (if you want to add a new type, change the pattern to xx010) */
/* ..xx0010 -- varref value */
#define jsFValue_RawIsVarRef_(self) ((jsFValue_RawValue(self) & 017) == 2)
#define jsFValue_RawGetVarRefField_(self) (jsFValue_RawValue(self) & ~(sii_addr_int)017)
#define jsFValue_RawGetVarRef_(self) (jsFValue_RawGetVarRefField(self) >> 4)
#define jsFValue_RawConstructVarRef_(n) (((n) << 4) | 2)
/* ...x0110 -- boolean */
#define jsFValue_RawIsBoolean_(self) ((jsFValue_RawValue(self) & 017) == 6)
#define jsFValue_RawIsBooleanFalse_(self) (jsFValue_RawValue(self) == 6)
#define jsFValue_RawIsBooleanTrue_(self) (jsFValue_RawValue(self) == 026)
#define jsFValue_RawConstructBooleanFalse_() 6
#define jsFValue_RawConstructBooleanTrue_() 026
/* ..xx1010 -- special number */
#define jsFValue_RawIsNumberSpecial_(self) ((jsFValue_RawValue(self) & 017) == 012)
#define jsFValue_RawIsNumberNaN_(self) (jsFValue_RawValue(self) == 012)
#define jsFValue_RawIsNumberNegativeZero_(self) (jsFValue_RawValue(self) == 052)
#define jsFValue_RawIsNumberInfinity_(self) ((jsFValue_RawValue(self) & 037) == 032)
#define jsFValue_RawIsNumberPositiveInfinity_(self) (jsFValue_RawValue(self) == 032)
#define jsFValue_RawIsNumberNegativeInfinity_(self) (jsFValue_RawValue(self) == 072)
#define jsFValue_RawConstructNumberNaN_() 012
#define jsFValue_RawConstructNumberNegativeZero_() 052
#define jsFValue_RawConstructNumberPositiveInfinity_() 032
#define jsFValue_RawConstructNumberNegativeInfinity_() 072
/* ..xx1110 -- unary types */
/* ..001110 -- void */
#define jsFValue_RawIsVoid_(self) (jsFValue_RawValue(self) == 016)
#define jsFValue_RawConstructVoid_() 016
/* ..011110 -- error */
#define jsFValue_RawIsError_(self) (jsFValue_RawValue(self) == 036)
#define jsFValue_RawConstructError_() 036
/* ..101110 -- undefined */
#define jsFValue_RawIsUndefined_(self) (jsFValue_RawValue(self) == 056)
#define jsFValue_RawConstructUndefined_() 056
/* ..111110 -- null */
#define jsFValue_RawIsNull_(self) (jsFValue_RawValue(self) == 076)
#define jsFValue_RawConstructNull_() 076

/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFValue_RawIsInteger(jsFValue self);
sii_bool jsFValue_RawIsIntegerPositive(jsFValue self);
sii_addr_int jsFValue_RawGetIntegerField(jsFValue self);
sii_int jsFValue_RawGetInteger(jsFValue self);
sii_addr_int jsFValue_RawConstructInteger(sii_int in_n);
sii_addr_int jsFValue_RawNegInteger(jsFValue self);
sii_addr_int jsFValue_RawIncInteger(jsFValue self);
sii_addr_int jsFValue_RawDecInteger(jsFValue self);
sii_addr_int jsFValue_RawRShiftInteger(jsFValue self, sii_word in_un);
sii_addr_int jsFValue_RawBitNotInteger(jsFValue self);
sii_addr_int jsFValue_RawBitAndInteger(jsFValue in_left, jsFValue in_right);
sii_addr_int jsFValue_RawBitOrInteger(jsFValue in_left, jsFValue in_right);
sii_addr_int jsFValue_RawBitXorInteger(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_RawEqualInteger(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_RawLessInteger(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_RawLessEqInteger(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_RawIsCell(jsFValue self);
void *jsFValue_RawGetCell(jsFValue self);
sii_addr_int jsFValue_RawConstructCell(void *in_cell);
sii_bool jsFValue_RawIsVarRef(jsFValue self);
sii_addr_int jsFValue_RawGetVarRefField(jsFValue self);
sii_int jsFValue_RawGetVarRef(jsFValue self);
sii_addr_int jsFValue_RawConstructVarRef(sii_int in_n);
sii_bool jsFValue_RawIsBoolean(jsFValue self);
sii_bool jsFValue_RawIsBooleanFalse(jsFValue self);
sii_bool jsFValue_RawIsBooleanTrue(jsFValue self);
sii_addr_int jsFValue_RawConstructBooleanFalse(void);
sii_addr_int jsFValue_RawConstructBooleanTrue(void);
sii_bool jsFValue_RawIsNumberSpecial(jsFValue self);
sii_bool jsFValue_RawIsNumberNaN(jsFValue self);
sii_bool jsFValue_RawIsNumberNegativeZero(jsFValue self);
sii_bool jsFValue_RawIsNumberInfinity(jsFValue self);
sii_bool jsFValue_RawIsNumberPositiveInfinity(jsFValue self);
sii_bool jsFValue_RawIsNumberNegativeInfinity(jsFValue self);
sii_addr_int jsFValue_RawConstructNumberNaN(void);
sii_addr_int jsFValue_RawConstructNumberNegativeZero(void);
sii_addr_int jsFValue_RawConstructNumberPositiveInfinity(void);
sii_addr_int jsFValue_RawConstructNumberNegativeInfinity(void);
sii_bool jsFValue_RawIsVoid(jsFValue self);
sii_addr_int jsFValue_RawConstructVoid(void);
sii_bool jsFValue_RawIsError(jsFValue self);
sii_addr_int jsFValue_RawConstructError(void);
sii_bool jsFValue_RawIsUndefined(jsFValue self);
sii_addr_int jsFValue_RawConstructUndefined(void);
sii_bool jsFValue_RawIsNull(jsFValue self);
sii_addr_int jsFValue_RawConstructNull(void);
#else
#define jsFValue_RawIsInteger(self) jsFValue_RawIsInteger_(self)
#define jsFValue_RawIsIntegerPositive(self) jsFValue_RawIsIntegerPositive_(self)
#define jsFValue_RawGetIntegerField(self) jsFValue_RawGetIntegerField_(self)
#define jsFValue_RawGetInteger(self) jsFValue_RawGetInteger_(self)
#define jsFValue_RawConstructInteger(n) jsFValue_RawConstructInteger_(n)
#define jsFValue_RawNegInteger(self) jsFValue_RawNegInteger_(self)
#define jsFValue_RawIncInteger(self) jsFValue_RawIncInteger_(self)
#define jsFValue_RawDecInteger(self) jsFValue_RawDecInteger_(self)
#define jsFValue_RawRShiftInteger(self, un) jsFValue_RawRShiftInteger_(self, un)
#define jsFValue_RawBitNotInteger(self) jsFValue_RawBitNotInteger_(self)
#define jsFValue_RawBitAndInteger(left, right) jsFValue_RawBitAndInteger_(left, right)
#define jsFValue_RawBitOrInteger(left, right) jsFValue_RawBitOrInteger_(left, right)
#define jsFValue_RawBitXorInteger(left, right) jsFValue_RawBitXorInteger_(left, right)
#define jsFValue_RawEqualInteger(left, right) jsFValue_RawEqualInteger_(left, right)
#define jsFValue_RawLessInteger(left, right) jsFValue_RawLessInteger_(left, right)
#define jsFValue_RawLessEqInteger(left, right) jsFValue_RawLessEqInteger_(left, right)
#define jsFValue_RawIsCell(self) jsFValue_RawIsCell_(self)
#define jsFValue_RawGetCell(self) jsFValue_RawGetCell_(self)
#define jsFValue_RawConstructCell(cell) jsFValue_RawConstructCell_(cell)
#define jsFValue_RawIsVarRef(self) jsFValue_RawIsVarRef_(self)
#define jsFValue_RawGetVarRefField(self) jsFValue_RawGetVarRefField_(self)
#define jsFValue_RawGetVarRef(self) jsFValue_RawGetVarRef_(self)
#define jsFValue_RawConstructVarRef(n) jsFValue_RawConstructVarRef_(n)
#define jsFValue_RawIsBoolean(self) jsFValue_RawIsBoolean_(self)
#define jsFValue_RawIsBooleanFalse(self) jsFValue_RawIsBooleanFalse_(self)
#define jsFValue_RawIsBooleanTrue(self) jsFValue_RawIsBooleanTrue_(self)
#define jsFValue_RawConstructBooleanFalse() jsFValue_RawConstructBooleanFalse_()
#define jsFValue_RawConstructBooleanTrue() jsFValue_RawConstructBooleanTrue_()
#define jsFValue_RawIsNumberSpecial(self) jsFValue_RawIsNumberSpecial_(self)
#define jsFValue_RawIsNumberNaN(self) jsFValue_RawIsNumberNaN_(self)
#define jsFValue_RawIsNumberNegativeZero(self) jsFValue_RawIsNumberNegativeZero_(self)
#define jsFValue_RawIsNumberInfinity(self) jsFValue_RawIsNumberInfinity_(self)
#define jsFValue_RawIsNumberPositiveInfinity(self) jsFValue_RawIsNumberPositiveInfinity_(self)
#define jsFValue_RawIsNumberNegativeInfinity(self) jsFValue_RawIsNumberNegativeInfinity_(self)
#define jsFValue_RawConstructNumberNaN() jsFValue_RawConstructNumberNaN_()
#define jsFValue_RawConstructNumberNegativeZero() jsFValue_RawConstructNumberNegativeZero_()
#define jsFValue_RawConstructNumberPositiveInfinity() jsFValue_RawConstructNumberPositiveInfinity_()
#define jsFValue_RawConstructNumberNegativeInfinity() jsFValue_RawConstructNumberNegativeInfinity_()
#define jsFValue_RawIsVoid(self) jsFValue_RawIsVoid_(self)
#define jsFValue_RawConstructVoid() jsFValue_RawConstructVoid_()
#define jsFValue_RawIsError(self) jsFValue_RawIsError_(self)
#define jsFValue_RawConstructError() jsFValue_RawConstructError_()
#define jsFValue_RawIsUndefined(self) jsFValue_RawIsUndefined_(self)
#define jsFValue_RawConstructUndefined() jsFValue_RawConstructUndefined_()
#define jsFValue_RawIsNull(self) jsFValue_RawIsNull_(self)
#define jsFValue_RawConstructNull() jsFValue_RawConstructNull_()
#endif

/* }}} */

#define jsFValue_GetCell_(self) sii_down_cast(jsFCell *, jsFValue_RawGetCell(self))
#define jsFValue_GetVarRef_(self) jsFValue_RawGetVarRef(self)
#define jsFValue_GetOpaque_(self) sii_reint_cast(sii_opaque, jsFValue_RawGetCell(self))

/* {{{ */
#ifdef SII_CONFIG_DEBUG
jsFCell *jsFValue_GetCell(jsFValue self);
sii_int jsFValue_GetVarRef(jsFValue self);
sii_opaque jsFValue_GetOpaque(jsFValue self);
#else
#define jsFValue_GetCell(self) jsFValue_GetCell_(self)
#define jsFValue_GetVarRef(self) jsFValue_GetVarRef_(self)
#define jsFValue_GetOpaque(self) jsFValue_GetOpaque_(self)
#endif
/* }}} */

#define jsFValue_IsCell_(self) jsFValue_RawIsCell(self)
#define jsFValue_IsVarRef_(self) jsFValue_RawIsVarRef(self)
#define jsFValue_IsBoolean_(self) jsFValue_RawIsBoolean(self)
#define jsFValue_IsBooleanFalse_(self) jsFValue_RawIsBooleanFalse(self)
#define jsFValue_IsBooleanTrue_(self) jsFValue_RawIsBooleanTrue(self)
#define jsFValue_IsVoid_(self) jsFValue_RawIsVoid(self)
#define jsFValue_Failed_(self) jsFValue_RawIsError(self)
#define jsFValue_IsUndefined_(self) jsFValue_RawIsUndefined(self)
#define jsFValue_IsNull_(self) jsFValue_RawIsNull(self)

/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFValue_IsCell(jsFValue self);
sii_bool jsFValue_IsVarRef(jsFValue self);
sii_bool jsFValue_IsBoolean(jsFValue self);
sii_bool jsFValue_IsBooleanFalse(jsFValue self);
sii_bool jsFValue_IsBooleanTrue(jsFValue self);
sii_bool jsFValue_IsVoid(jsFValue self);
sii_bool jsFValue_IsUndefined(jsFValue self);
sii_bool jsFValue_IsNull(jsFValue self);
sii_bool jsFValue_Failed(jsFValue self);
#else
#define jsFValue_IsCell(self) jsFValue_IsCell_(self)
#define jsFValue_IsVarRef(self) jsFValue_IsVarRef_(self)
#define jsFValue_IsBoolean(self) jsFValue_IsBoolean_(self)
#define jsFValue_IsBooleanFalse(self) jsFValue_IsBooleanFalse_(self)
#define jsFValue_IsBooleanTrue(self) jsFValue_IsBooleanTrue_(self)
#define jsFValue_IsVoid(self) jsFValue_IsVoid_(self)
#define jsFValue_IsUndefined(self) jsFValue_IsUndefined_(self)
#define jsFValue_IsNull(self) jsFValue_IsNull_(self)
#define jsFValue_Failed(self) jsFValue_Failed_(self)
#endif
/* }}} */

extern SII_ROM jsFValue_vtbl * SII_ROM jsFValue_gTableOfVTable[0100];

#define jsFValue_v_(self) (jsFValue_IsCell(self) ? &jsFValue_GetCell(self)->v->b : jsFValue_gTableOfVTable[jsFValue_RawValue(self) & 077])

/* {{{ */
sii_bool jsFValue__BooleanValueOf(jsFValue self);
jsFValue jsFValue__PrimitiveToNumber(jsFValue self, jsFState *in_js);
jsFValue jsFValue__PrimitiveToString(jsFValue self, jsFState *in_js);
jsFValue jsFValue__ToObject(jsFValue self, jsFState *in_js);
jsFValue jsFValueNumber__PrimitiveToNumber(jsFValue self, jsFState *in_js);
#ifdef SII_CONFIG_DEBUG
SII_ROM jsFValue_vtbl *jsFValue_v(jsFValue self);
#else
#define jsFValue_v(self) jsFValue_v_(self)
#endif
/* }}} */

#define jsFValue_Type_(self) (jsFValue_v(self)->type)
#define jsFValue_BooleanValueOf_(self) (jsFValue_v(self)->booleanValueOf((self)))
#define jsFValue_PrimitiveToNumber_(self, js) (jsFValue_v((self))->primitiveToNumber((self), (js)))
#define jsFValue_PrimitiveToString_(self, in_js) (jsFValue_v((self))->primitiveToString((self), (in_js)))
#define jsFValue_ToObject_(self, in_js) (jsFValue_v((self))->toObject((self), (in_js)))

/* {{{ */
#ifdef SII_CONFIG_DEBUG
jsFValue_EType jsFValue_Type(jsFValue self);
sii_bool jsFValue_BooleanValueOf(jsFValue self);
jsFValue jsFValue_PrimitiveToNumber(jsFValue self, jsFState *in_js);
jsFValue jsFValue_PrimitiveToString(jsFValue self, jsFState *in_js);
jsFValue jsFValue_ToObject(jsFValue self, jsFState *in_js);
#else
#define jsFValue_Type(self) jsFValue_Type_(self)
#define jsFValue_BooleanValueOf(self) jsFValue_BooleanValueOf_(self)
#define jsFValue_PrimitiveToNumber(self, js) jsFValue_PrimitiveToNumber_(self, js)
#define jsFValue_PrimitiveToString(self, in_js) jsFValue_PrimitiveToString_(self, in_js)
#define jsFValue_ToObject(self, in_js) jsFValue_ToObject_(self, in_js)
#endif
/* }}} */

#define jsFValue_IsString_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_STRING)
#define jsFValue_IsObject_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_OBJECT)
#define jsFValue_IsLambda_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_LAMBDA)
#define jsFValue_IsNumberDouble_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_NUMBER_DOUBLE)
#define jsFValue_IsObjectPropEnum_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_OBJECTPROPENUM)
#define jsFValue_IsSubStringArray_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_SUBSTRINGARRAY)
#define jsFValue_IsGetterSetter_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_GETTERSETTER)
#define jsFValue_IsPrimitive_(self) (!jsFValue_IsObject((self)))

/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFValue_IsString(jsFValue self);
sii_bool jsFValue_IsObject(jsFValue self);
sii_bool jsFValue_IsLambda(jsFValue self);
sii_bool jsFValue_IsNumberDouble(jsFValue self);
sii_bool jsFValue_IsObjectPropEnum(jsFValue self);
sii_bool jsFValue_IsSubStringArray(jsFValue self);
sii_bool jsFValue_IsGetterSetter(jsFValue self);
sii_bool jsFValue_IsPrimitive(jsFValue self);
#else
#define jsFValue_IsString(self) jsFValue_IsString_(self)
#define jsFValue_IsObject(self) jsFValue_IsObject_(self)
#define jsFValue_IsLambda(self) jsFValue_IsLambda_(self)
#define jsFValue_IsNumberDouble(self) jsFValue_IsNumberDouble_(self)
#define jsFValue_IsObjectPropEnum(self) jsFValue_IsObjectPropEnum_(self)
#define jsFValue_IsSubStringArray(self) jsFValue_IsSubStringArray_(self)
#define jsFValue_IsGetterSetter(self) jsFValue_IsGetterSetter_(self)
#define jsFValue_IsPrimitive(self) jsFValue_IsPrimitive_(self)
#endif
/* }}} */

#define jsFValue_GetString_(self) sii_down_cast(jsFCellString *, jsFValue_RawGetCell(self))
#define jsFValue_GetCellNumberDouble_(self) sii_down_cast(jsFCellNumberDouble *, jsFValue_RawGetCell(self))
#define jsFValue_GetLambda_(self) sii_down_cast(jsFCellLambda *, jsFValue_RawGetCell(self))
#define jsFValue_GetObject_(self) sii_down_cast(jsFCellObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetFunctionLambda_(self) sii_down_cast(jsFCellFunctionLambda *, jsFValue_RawGetCell(self))
#define jsFValue_GetBooleanObject_(self) sii_down_cast(jsFCellBooleanObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetDateObject_(self) sii_down_cast(jsFCellDateObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetNumberObject_(self) sii_down_cast(jsFCellNumberObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetStringObject_(self) sii_down_cast(jsFCellStringObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetRegExpObject_(self) sii_down_cast(jsFCellRegExpObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetArrayObject_(self) sii_down_cast(jsFCellArrayObject *, jsFValue_RawGetCell(self))
#define jsFValue_GetArgument_(self) sii_down_cast(jsFCellArgument *, jsFValue_RawGetCell(self))
#define jsFValue_GetObjectPropEnum_(self) sii_down_cast(jsFCellObjectPropEnum *, jsFValue_RawGetCell(self))
#define jsFValue_GetSubStringArray_(self) sii_down_cast(jsFCellSubStringArray *, jsFValue_RawGetCell(self))
#define jsFValue_GetGetterSetter_(self) sii_down_cast(jsFCellGetterSetter *, jsFValue_RawGetCell(self))

/* {{{ */
#ifdef SII_CONFIG_DEBUG
jsFCellString *jsFValue_GetString(jsFValue self);
jsFCellNumberDouble *jsFValue_GetCellNumberDouble(jsFValue self);
jsFCellLambda *jsFValue_GetLambda(jsFValue self);
jsFCellObject *jsFValue_GetObject(jsFValue self);
jsFCellFunctionLambda *jsFValue_GetFunctionLambda(jsFValue self);
jsFCellBooleanObject *jsFValue_GetBooleanObject(jsFValue self);
jsFCellDateObject *jsFValue_GetDateObject(jsFValue self);
jsFCellNumberObject *jsFValue_GetNumberObject(jsFValue self);
jsFCellStringObject *jsFValue_GetStringObject(jsFValue self);
jsFCellRegExpObject *jsFValue_GetRegExpObject(jsFValue self);
jsFCellArrayObject *jsFValue_GetArrayObject(jsFValue self);
jsFCellArgument *jsFValue_GetArgument(jsFValue self);
jsFCellObjectPropEnum *jsFValue_GetObjectPropEnum(jsFValue self);
jsFCellSubStringArray *jsFValue_GetSubStringArray(jsFValue self);
jsFCellGetterSetter *jsFValue_GetGetterSetter(jsFValue self);
#else
#define jsFValue_GetString(self) jsFValue_GetString_(self)
#define jsFValue_GetCellNumberDouble(self) jsFValue_GetCellNumberDouble_(self)
#define jsFValue_GetLambda(self) jsFValue_GetLambda_(self)
#define jsFValue_GetObject(self) jsFValue_GetObject_(self)
#define jsFValue_GetFunctionLambda(self) jsFValue_GetFunctionLambda_(self)
#define jsFValue_GetBooleanObject(self) jsFValue_GetBooleanObject_(self)
#define jsFValue_GetDateObject(self) jsFValue_GetDateObject_(self)
#define jsFValue_GetNumberObject(self) jsFValue_GetNumberObject_(self)
#define jsFValue_GetStringObject(self) jsFValue_GetStringObject_(self)
#define jsFValue_GetRegExpObject(self) jsFValue_GetRegExpObject_(self)
#define jsFValue_GetArrayObject(self) jsFValue_GetArrayObject_(self)
#define jsFValue_GetArgument(self) jsFValue_GetArgument_(self)
#define jsFValue_GetObjectPropEnum(self) jsFValue_GetObjectPropEnum_(self)
#define jsFValue_GetSubStringArray(self) jsFValue_GetSubStringArray_(self)
#define jsFValue_GetGetterSetter(self) jsFValue_GetGetterSetter_(self)
#endif
/* }}} */

#define jsFValue_IsNumberInteger_(self) jsFValue_RawIsInteger(self)
#define jsFValue_IsNumberIntegerPositive_(self) jsFValue_RawIsIntegerPositive(self)
#define jsFValue_IsNumberSpecial_(self) jsFValue_RawIsNumberSpecial(self)
#define jsFValue_IsNumberNaN_(self) jsFValue_RawIsNumberNaN(self)
#define jsFValue_IsNumberNegativeZero_(self) jsFValue_RawIsNumberNegativeZero(self)
#define jsFValue_IsNumberInfinity_(self) jsFValue_RawIsNumberInfinity(self)
#define jsFValue_IsNumberPositiveInfinity_(self) jsFValue_RawIsNumberPositiveInfinity(self)
#define jsFValue_IsNumberNegativeInfinity_(self) jsFValue_RawIsNumberNegativeInfinity(self)
#define jsFValue_GetNumberInteger_(self) jsFValue_RawGetInteger(self)
#define jsFValue_GetNumberDouble_(self) (jsFValue_GetCellNumberDouble(self)->fDouble)

/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFValue_IsNumberInteger(jsFValue self);
sii_bool jsFValue_IsNumberIntegerPositive(jsFValue self);
sii_bool jsFValue_IsNumberSpecial(jsFValue self);
sii_bool jsFValue_IsNumberNaN(jsFValue self);
sii_bool jsFValue_IsNumberNegativeZero(jsFValue self);
sii_bool jsFValue_IsNumberInfinity(jsFValue self);
sii_bool jsFValue_IsNumberPositiveInfinity(jsFValue self);
sii_bool jsFValue_IsNumberNegativeInfinity(jsFValue self);
sii_double jsFValue_GetNumberDouble(jsFValue self);
sii_int jsFValue_GetNumberInteger(jsFValue self);
#else
#define jsFValue_IsNumberInteger(self) jsFValue_IsNumberInteger_(self)
#define jsFValue_IsNumberIntegerPositive(self) jsFValue_IsNumberIntegerPositive_(self)
#define jsFValue_IsNumberSpecial(self) jsFValue_IsNumberSpecial_(self)
#define jsFValue_IsNumberNaN(self) jsFValue_IsNumberNaN_(self)
#define jsFValue_IsNumberNegativeZero(self) jsFValue_IsNumberNegativeZero_(self)
#define jsFValue_IsNumberInfinity(self) jsFValue_IsNumberInfinity_(self)
#define jsFValue_IsNumberPositiveInfinity(self) jsFValue_IsNumberPositiveInfinity_(self)
#define jsFValue_IsNumberNegativeInfinity(self) jsFValue_IsNumberNegativeInfinity_(self)
#define jsFValue_GetNumberDouble(self) jsFValue_GetNumberDouble_(self)
#define jsFValue_GetNumberInteger(self) jsFValue_GetNumberInteger_(self)
#endif
/* }}} */

#define jsFValue_IsNumber_(self) (jsFValue_IsNumberInteger(self) || jsFValue_IsNumberDouble(self) || jsFValue_IsNumberSpecial(self))
#define jsFValue_EitherIsNumberZero_(n0, n1) (jsFValue_IsNumberZero(n0) || jsFValue_IsNumberZero(n1))
#define jsFValue_EitherIsNumberNaN_(n0, n1) (jsFValue_IsNumberNaN((n0)) || jsFValue_IsNumberNaN((n1)))
#define jsFValue_EitherIsNumberInfinity_(n0, n1) (jsFValue_IsNumberInfinity(n0) || jsFValue_IsNumberInfinity(n1))
#define jsFValue_BothIsNumberInfinity_(n0, n1) (jsFValue_IsNumberInfinity(n0) && jsFValue_IsNumberInfinity(n1))
#define jsFValue_IsNumberFinite_(self) (!jsFValue_IsNumberNaN(self) && !jsFValue_IsNumberInfinity(self))
#define jsFValue_IsNumberIdenticalSign_(left, right) (!jsFValue_IsNumberNegative((left)) == !jsFValue_IsNumberNegative((right)))
#define jsFValue_EqualNumberInteger_(left, right) jsFValue_RawEqualInteger(left, right)
#define jsFValue_LessNumberInteger_(left, right) jsFValue_RawLessInteger(left, right)
#define jsFValue_LessEqNumberInteger_(left, right) jsFValue_RawLessEqInteger(left, right)

/* {{{ */
sii_bool jsFValue_IsNumberZero(jsFValue self);
sii_bool jsFValue_IsNumberNegative(jsFValue self);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFValue_IsNumber(jsFValue self);
sii_bool jsFValue_EitherIsNumberZero(jsFValue in_n0, jsFValue in_n1);
sii_bool jsFValue_EitherIsNumberNaN(jsFValue in_n0, jsFValue in_n1);
sii_bool jsFValue_EitherIsNumberInfinity(jsFValue in_n0, jsFValue in_n1);
sii_bool jsFValue_BothIsNumberInfinity(jsFValue in_n0, jsFValue in_n1);
sii_bool jsFValue_IsNumberFinite(jsFValue self);
sii_bool jsFValue_IsNumberIdenticalSign(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_EqualNumberInteger(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_LessNumberInteger(jsFValue in_left, jsFValue in_right);
sii_bool jsFValue_LessEqNumberInteger(jsFValue in_left, jsFValue in_right);
#else
#define jsFValue_IsNumber(self) jsFValue_IsNumber_(self)
#define jsFValue_EitherIsNumberZero(n0, n1) jsFValue_EitherIsNumberZero_(n0, n1)
#define jsFValue_EitherIsNumberNaN(n0, n1) jsFValue_EitherIsNumberNaN_(n0, n1)
#define jsFValue_EitherIsNumberInfinity(n0, n1) jsFValue_EitherIsNumberInfinity_(n0, n1)
#define jsFValue_BothIsNumberInfinity(n0, n1) jsFValue_BothIsNumberInfinity_(n0, n1)
#define jsFValue_IsNumberFinite(self) jsFValue_IsNumberFinite_(self)
#define jsFValue_IsNumberIdenticalSign(left, right) jsFValue_IsNumberIdenticalSign_(left, right)
#define jsFValue_EqualNumberInteger(left, right) jsFValue_EqualNumberInteger_(left, right)
#define jsFValue_LessNumberInteger(left, right) jsFValue_LessNumberInteger_(left, right)
#define jsFValue_LessEqNumberInteger(left, right) jsFValue_LessEqNumberInteger_(left, right)
#endif
/* }}} */

#ifdef SII_CONFIG_DEBUG
jsFValue jsFValue_ValueOf(sii_addr_int in_raw_value);
#else
#define jsFValue_ValueOf(raw_value) ((jsFValue)(raw_value))
#endif

#define jsFValue_ValueOfNumberInteger_(n) jsFValue_ValueOf(jsFValue_RawConstructInteger(n))
#define jsFValue_ValueOfCell_(cell) jsFValue_ValueOf(jsFValue_RawConstructCell(cell))
#define jsFValue_ValueOfVarRef_(n) jsFValue_ValueOf(jsFValue_RawConstructVarRef(n))
#define jsFValue_ValueOfBooleanFalse_() jsFValue_ValueOf(jsFValue_RawConstructBooleanFalse())
#define jsFValue_ValueOfBooleanTrue_() jsFValue_ValueOf(jsFValue_RawConstructBooleanTrue())
#define jsFValue_ValueOfBoolean_(b) jsFValue_ValueOf((b) ? jsFValue_RawConstructBooleanTrue() : jsFValue_RawConstructBooleanFalse())
#define jsFValue_ValueOfNumberNaN_() jsFValue_ValueOf(jsFValue_RawConstructNumberNaN())
#define jsFValue_ValueOfNumberNegativeZero_() jsFValue_ValueOf(jsFValue_RawConstructNumberNegativeZero())
#define jsFValue_ValueOfNumberPositiveInfinity_() jsFValue_ValueOf(jsFValue_RawConstructNumberPositiveInfinity())
#define jsFValue_ValueOfNumberNegativeInfinity_() jsFValue_ValueOf(jsFValue_RawConstructNumberNegativeInfinity())
#define jsFValue_ValueOfVoid_() jsFValue_ValueOf(jsFValue_RawConstructVoid())
#define jsFValue_ValueOfError_() jsFValue_ValueOf(jsFValue_RawConstructError())
#define jsFValue_ValueOfUndefined_() jsFValue_ValueOf(jsFValue_RawConstructUndefined())
#define jsFValue_ValueOfNull_() jsFValue_ValueOf(jsFValue_RawConstructNull())
#ifdef SII_CONFIG_DEBUG
jsFValue jsFValue_ValueOfOpaque_(sii_opaque in_raw_value);
#else
#define jsFValue_ValueOfOpaque_(v) jsFValue_ValueOf(sii_reint_cast(sii_addr_int, v))
#endif

/* {{{ */
#ifdef SII_CONFIG_DEBUG
jsFValue jsFValue_ValueOfNumberInteger(sii_int in_n);
jsFValue jsFValue_ValueOfCell(void *in_cell);
jsFValue jsFValue_ValueOfVarRef(sii_int in_n);
jsFValue jsFValue_ValueOfBooleanFalse(void);
jsFValue jsFValue_ValueOfBooleanTrue(void);
jsFValue jsFValue_ValueOfBoolean(sii_bool in_b);
jsFValue jsFValue_ValueOfNumberNaN(void);
jsFValue jsFValue_ValueOfNumberNegativeZero(void);
jsFValue jsFValue_ValueOfNumberPositiveInfinity(void);
jsFValue jsFValue_ValueOfNumberNegativeInfinity(void);
jsFValue jsFValue_ValueOfVoid(void);
jsFValue jsFValue_ValueOfError(void);
jsFValue jsFValue_ValueOfUndefined(void);
jsFValue jsFValue_ValueOfNull(void);
jsFValue jsFValue_ValueOfOpaque(sii_opaque in_v);
#else
#define jsFValue_ValueOfNumberInteger(n) jsFValue_ValueOfNumberInteger_(n)
#define jsFValue_ValueOfCell(cell) jsFValue_ValueOfCell_(cell)
#define jsFValue_ValueOfVarRef(n) jsFValue_ValueOfVarRef_(n)
#define jsFValue_ValueOfBooleanFalse() jsFValue_ValueOfBooleanFalse_()
#define jsFValue_ValueOfBooleanTrue() jsFValue_ValueOfBooleanTrue_()
#define jsFValue_ValueOfBoolean(b) jsFValue_ValueOfBoolean_(b)
#define jsFValue_ValueOfNumberNaN() jsFValue_ValueOfNumberNaN_()
#define jsFValue_ValueOfNumberNegativeZero() jsFValue_ValueOfNumberNegativeZero_()
#define jsFValue_ValueOfNumberPositiveInfinity() jsFValue_ValueOfNumberPositiveInfinity_()
#define jsFValue_ValueOfNumberNegativeInfinity() jsFValue_ValueOfNumberNegativeInfinity_()
#define jsFValue_ValueOfVoid() jsFValue_ValueOfVoid_()
#define jsFValue_ValueOfError() jsFValue_ValueOfError_()
#define jsFValue_ValueOfUndefined() jsFValue_ValueOfUndefined_()
#define jsFValue_ValueOfNull() jsFValue_ValueOfNull_()
#define jsFValue_ValueOfOpaque(v) jsFValue_ValueOfOpaque_(v)
#endif
/* }}} */

#define jsFValue_ValueOfString_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfCellNumberDouble_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfLambda_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfObject_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfObjectPropEnum_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfSubStringArray_(cell) jsFValue_ValueOfCell(cell)
#define jsFValue_ValueOfGetterSetter_(cell) jsFValue_ValueOfCell(cell)

/* {{{ */
#ifdef SII_CONFIG_DEBUG
jsFValue jsFValue_ValueOfString(jsFCellString *in_cell);
jsFValue jsFValue_ValueOfCellNumberDouble(jsFCellNumberDouble *in_cell);
jsFValue jsFValue_ValueOfLambda(jsFCellLambda *in_cell);
jsFValue jsFValue_ValueOfObject(jsFCellObject *in_cell);
jsFValue jsFValue_ValueOfObjectPropEnum(jsFCellObjectPropEnum *in_cell);
jsFValue jsFValue_ValueOfSubStringArray(jsFCellSubStringArray *in_cell);
jsFValue jsFValue_ValueOfGetterSetter(jsFCellGetterSetter *in_cell);
#else
#define jsFValue_ValueOfString(cell) jsFValue_ValueOfString_(cell)
#define jsFValue_ValueOfCellNumberDouble(cell) jsFValue_ValueOfCellNumberDouble_(cell)
#define jsFValue_ValueOfLambda(cell) jsFValue_ValueOfLambda_(cell)
#define jsFValue_ValueOfObject(cell) jsFValue_ValueOfObject_(cell)
#define jsFValue_ValueOfObjectPropEnum(cell) jsFValue_ValueOfObjectPropEnum_(cell)
#define jsFValue_ValueOfSubStringArray(cell) jsFValue_ValueOfSubStringArray_(cell)
#define jsFValue_ValueOfGetterSetter(cell) jsFValue_ValueOfGetterSetter_(cell)
#endif
/* }}} */

#define jsFValue_PropRefErrorToValue_(error) jsFValue_ValueOf(jsFValue_gPropRefErrorToValueTable[(error)])

/* {{{ */
extern SII_ROM sii_addr_int jsFValue_gPropRefErrorToValueTable[3];
#ifdef SII_CONFIG_DEBUG
jsFValue jsFValue_PropRefErrorToValue(jsFPropertyRef_EError in_error);
#else
#define jsFValue_PropRefErrorToValue(error) jsFValue_PropRefErrorToValue_(error)
#endif
/* }}} */

#define jsFValue_NumberToInt32_(self) (jsFValue_IsNumberInteger(self) ? jsFValue_GetNumberInteger(self) : jsFValue_NumberDoubleToInt32(self))
#define jsFValue_NumberToUInt32_(self) (jsFValue_IsNumberInteger(self) ? sii_numeric_cast(sii_word, jsFValue_GetNumberInteger(self)) : jsFValue_NumberDoubleToUInt32(self))
#define jsFValue_NumberToUInt16_(self) (jsFValue_IsNumberInteger(self) ? sii_numeric_cast(sii_half, jsFValue_GetNumberInteger(self)) : jsFValue_NumberDoubleToUInt16(self))
#define jsFValue_NumberLongIntToValue_(n, js) jsFValue_NumberFiniteDoubleToValue(sii_numeric_cast(sii_double, n), js)
#define jsFValue_NumberIntegerToValue_(n, js) (SII_JS_INT_MIN <= (n) && (n) <= SII_JS_INT_MAX ? jsFValue_ValueOfNumberInteger(n) : jsFValue_NumberLongIntToValue(n, js))
#define jsFValue_NumberLongUInt32ToValue_(un, js) jsFValue_NumberFiniteDoubleToValue(sii_numeric_cast(sii_double, un), js)
#define jsFValue_NumberUInt32ToValue_(un, js) ((un) <= SII_JS_INT_MAX ? jsFValue_ValueOfNumberInteger(un) : jsFValue_NumberLongUInt32ToValue(un, js))
#define jsFValue_NegNumberInteger_(self) jsFValue_ValueOf(jsFValue_RawNegInteger(self))
#define jsFValue_IncNumberInteger_(self) jsFValue_ValueOf(jsFValue_RawIncInteger(self))
#define jsFValue_DecNumberInteger_(self) jsFValue_ValueOf(jsFValue_RawDecInteger(self))
#define jsFValue_RShiftNumberInteger_(self, un) jsFValue_ValueOf(jsFValue_RawRShiftInteger(self, un))
#define jsFValue_BitNotNumberInteger_(self) jsFValue_ValueOf(jsFValue_RawBitNotInteger(self))
#define jsFValue_BitAndNumberInteger_(left, right) jsFValue_ValueOf(jsFValue_RawBitAndInteger(left, right))
#define jsFValue_BitOrNumberInteger_(left, right) jsFValue_ValueOf(jsFValue_RawBitOrInteger(left, right))
#define jsFValue_BitXorNumberInteger_(left, right) jsFValue_ValueOf(jsFValue_RawBitXorInteger(left, right))
#ifdef SII_CONFIG_JS_USE_LOCALGC
#define jsFValue_LocalMark_(self) { if (jsFValue_IsCell(self)) jsFCell_LocalMark(jsFValue_GetCell(self)); }
#else
#define jsFValue_LocalMark_(self) {}
#endif
#define jsFValue_PGetCellField_(self) (jsFValue_IsCell(*self) ? sii_reint_cast(jsFCell **, self) : sii_nil)

/* {{{ */
void jsFValue_MarkPR(jsFValue self);
void jsFValue_Mark(jsFValue self, jsFGlobalState *in_gs);
jsFValue jsFValue_NumberFiniteDoubleToValue(sii_double in_n, jsFState *in_js);
jsFValue jsFValue_NumberDoubleToValue(sii_double in_n, jsFState *in_js);
sii_bool jsFValue_PrimitiveToInteger(jsFValue self, jsFState *in_js, sii_int *out_n);
sii_int jsFValue_NumberDoubleToInt32(jsFValue self);
sii_word jsFValue_NumberDoubleToUInt32(jsFValue self);
sii_half jsFValue_NumberDoubleToUInt16(jsFValue self);
sii_bool jsFValue_EqualNumber(jsFValue left, jsFValue right);
jsFValue jsFValue_ComparePrimitiveLess(jsFValue in_left, jsFState *in_js, jsFValue in_right);
jsFValue jsFValue_ComparePrimitiveLessEq(jsFValue in_left, jsFState *in_js, jsFValue in_right);
#ifdef SII_CONFIG_DEBUG
sii_int jsFValue_NumberToInt32(jsFValue self);
sii_word jsFValue_NumberToUInt32(jsFValue self);
sii_half jsFValue_NumberToUInt16(jsFValue self);
jsFValue jsFValue_NumberLongIntToValue(sii_int in_n, jsFState *in_js);
jsFValue jsFValue_NumberIntegerToValue(sii_int in_n, jsFState *in_js);
jsFValue jsFValue_NumberLongUInt32ToValue(sii_word in_un, jsFState *in_js);
jsFValue jsFValue_NumberUInt32ToValue(sii_word in_un, jsFState *in_js);
jsFValue jsFValue_NegNumberInteger(jsFValue self);
jsFValue jsFValue_IncNumberInteger(jsFValue self);
jsFValue jsFValue_DecNumberInteger(jsFValue self);
jsFValue jsFValue_RShiftNumberInteger(jsFValue self, sii_word in_un);
jsFValue jsFValue_BitNotNumberInteger(jsFValue self);
jsFValue jsFValue_BitAndNumberInteger(jsFValue in_left, jsFValue in_right);
jsFValue jsFValue_BitOrNumberInteger(jsFValue in_left, jsFValue in_right);
jsFValue jsFValue_BitXorNumberInteger(jsFValue in_left, jsFValue in_right);
void jsFValue_LocalMark(jsFValue self);
jsFCell **jsFValue_PGetCellField(jsFValue *self);
#else
#define jsFValue_NumberToInt32(self) jsFValue_NumberToInt32_(self)
#define jsFValue_NumberToUInt32(self) jsFValue_NumberToUInt32_(self)
#define jsFValue_NumberToUInt16(self) jsFValue_NumberToUInt16_(self)
#define jsFValue_NumberLongIntToValue(n, js) jsFValue_NumberLongIntToValue_(n, js)
#define jsFValue_NumberIntegerToValue(n, js) jsFValue_NumberIntegerToValue_(n, js)
#define jsFValue_NumberLongUInt32ToValue(un, js) jsFValue_NumberLongUInt32ToValue_(un, js)
#define jsFValue_NumberUInt32ToValue(un, js) jsFValue_NumberUInt32ToValue_(un, js)
#define jsFValue_NegNumberInteger(self) jsFValue_NegNumberInteger_(self)
#define jsFValue_IncNumberInteger(self) jsFValue_IncNumberInteger_(self)
#define jsFValue_DecNumberInteger(self) jsFValue_DecNumberInteger_(self)
#define jsFValue_RShiftNumberInteger(self, un) jsFValue_RShiftNumberInteger_(self, un)
#define jsFValue_BitNotNumberInteger(self) jsFValue_BitNotNumberInteger_(self)
#define jsFValue_BitAndNumberInteger(left, right) jsFValue_BitAndNumberInteger_(left, right)
#define jsFValue_BitOrNumberInteger(left, right) jsFValue_BitOrNumberInteger_(left, right)
#define jsFValue_BitXorNumberInteger(left, right) jsFValue_BitXorNumberInteger_(left, right)
#define jsFValue_LocalMark(self) jsFValue_LocalMark_(self)
#define jsFValue_PGetCellField(self) jsFValue_PGetCellField_(self)
#endif
#ifdef SII_CONFIG_DEBUG
void jsFValue_DebugDump(jsFValue self);
sii_bool jsFValue_IsValidInternalValue(jsFValue self);
sii_bool jsFValue_IsValidJSValue(jsFValue self);
#endif
/* }}} */


/* table
 *   The word worm stands for 'write once read many' */

struct jsFWormTable_ {
    jsFValue *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};
typedef struct jsFWormTable_ jsFWormTable;

struct jsFWormTableIter_ {
    sii_int fIndex;
};
typedef struct jsFWormTableIter_ jsFWormTableIter;

#define jsFWormTable_Inertize_(self) { (self)->fBuffer = sii_nil; }
#define jsFWormTable_GetAt_(self, n) ((self)->fBuffer[(n)])
#define jsFWormTable_Length_(self) ((self)->fCurrentLength)
#define jsFWormTable_CountChildCells_(self) jsFWormTable_Length(self)
#define jsFWormTable_GetNthField_(self, n) jsFValue_PGetCellField(&(self)->fBuffer[(n)])
#define jsFWormTable_IterHead_(self, iter) ((void)((iter)->fIndex = 0))
#define jsFWormTable_IterValid_(self, iter) ((iter)->fIndex < (self)->fCurrentLength)
#define jsFWormTable_IterGetAt_(self, iter) ((self)->fBuffer[(iter)->fIndex])
#define jsFWormTable_IterNext_(self, iter) ((void)(++(iter)->fIndex))

/* {{{ */
sii_bool jsFWormTable_Initialize(jsFWormTable *self, jsFState *in_js);
void jsFWormTable_Finalize(jsFWormTable *self, jsFGlobalState *in_gs);
sii_int jsFWormTable_Append(jsFWormTable *self, jsFState *in_js, jsFValue in_value);
#ifdef SII_CONFIG_DEBUG
void jsFWormTable_Inertize(jsFWormTable *self);
jsFValue jsFWormTable_GetAt(jsFWormTable *self, sii_int in_n);
sii_int jsFWormTable_Length(jsFWormTable *self);
sii_int jsFWormTable_CountChildCells(jsFWormTable *self);
jsFCell **jsFWormTable_GetNthField(jsFWormTable *self, sii_int in_n);
void jsFWormTable_IterHead(jsFWormTable *self, jsFWormTableIter *out_iter);
sii_bool jsFWormTable_IterValid(jsFWormTable *self, jsFWormTableIter *in_iter);
jsFValue jsFWormTable_IterGetAt(jsFWormTable *self, jsFWormTableIter *in_iter);
void jsFWormTable_IterNext(jsFWormTable *self, jsFWormTableIter *in_iter);
#else
#define jsFWormTable_Inertize(self) jsFWormTable_Inertize_(self)
#define jsFWormTable_GetAt(self, n) jsFWormTable_GetAt_(self, n)
#define jsFWormTable_Length(self) jsFWormTable_Length_(self)
#define jsFWormTable_CountChildCells(self) jsFWormTable_CountChildCells_(self)
#define jsFWormTable_GetNthField(self, n) jsFWormTable_GetNthField_(self, n)
#define jsFWormTable_IterHead(self, iter) jsFWormTable_IterHead_(self, iter)
#define jsFWormTable_IterValid(self, iter) jsFWormTable_IterValid_(self, iter)
#define jsFWormTable_IterGetAt(self, iter) jsFWormTable_IterGetAt_(self, iter)
#define jsFWormTable_IterNext(self, iter) jsFWormTable_IterNext_(self, iter)
#endif
void jsFWormTable_Mark(jsFWormTable *self, jsFGlobalState *in_gs);
/* }}} */


/* code buffer */

#include <sii/jsopcode.h>

struct jsFCodeWord_ {
    union {
        jsFInstruction_EOpCode OpCode;
        sii_opaque Opaque;
        sii_int Register;
        sii_int Constant;
        sii_int Integer;
        sii_bool Boolean;
        sii_int GlobalVar;
        sii_word ArrayIndex;
        sii_int SP;
        sii_int PC;
    } u;
};
typedef struct jsFCodeWord_ jsFCodeWord;

struct jsFGlobalVarRefCode_ {
    sii_int fOpCodeOffset;
    sii_int fOperandOffset;
};
typedef struct jsFGlobalVarRefCode_ jsFGlobalVarRefCode;

/* {{{ */
#ifdef SII_CONFIG_DEBUG
extern SII_ROM char * SII_ROM jsFInstruction_gDebugOpCodeName[jsFInstruction_NOPCODES];
#endif
extern sii_int SII_ROM jsFInstruction_gNArgs[jsFInstruction_NOPCODES];
/* }}} */

struct jsFCodeBuffer_ {
    jsFCodeWord *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
#ifdef SII_CONFIG_JS_USE_DIRECT_THREDING
    void **fVMLabelAddressTable;
#endif
    sii_int fLastPCBuffer[jsFCodeBuffer_LAST_PC_BUFFER_SIZE];
    sii_int fLastPCBufferIndex;
    /* global variable references for code patch */
    jsFGlobalVarRefCode *fGlobalRefBuffer;
    sii_int fGlobalRefBufferSize;
    sii_int fGlobalRefCurrentLength;
};

#define jsFCodeBuffer_Inertize_(self) { (self)->fGlobalRefBuffer = sii_nil; (self)->fBuffer = sii_nil; }
#define jsFCodeBuffer_GetLastPC_(self, in_hist) (self)->fLastPCBuffer[(jsFCodeBuffer_LAST_PC_BUFFER_SIZE + (self)->fLastPCBufferIndex - (in_hist) - 1) % jsFCodeBuffer_LAST_PC_BUFFER_SIZE]
#define jsFCodeBuffer_SetLastPC_(self, in_pc) ((void)((self)->fLastPCBuffer[(self)->fLastPCBufferIndex] = (in_pc),(self)->fLastPCBufferIndex = ((self)->fLastPCBufferIndex + 1) % jsFCodeBuffer_LAST_PC_BUFFER_SIZE))
#define jsFCodeBuffer_CurrentLength_(self) ((self)->fCurrentLength)
#ifdef SII_CONFIG_JS_USE_DIRECT_THREDING
#define jsFCodeBuffer_RuntimeOpCode_(self, opcode) ((self)->fVMLabelAddressTable[(opcode)])
#else
#define jsFCodeBuffer_RuntimeOpCode_(self, opcode) sii_reint_cast(sii_opaque, (opcode))
#endif

/* {{{ */
sii_bool jsFCodeBuffer_Initialize(jsFCodeBuffer *self, jsFState *in_js, sii_bool in_is_program);
void jsFCodeBuffer_Finalize(jsFCodeBuffer *self, jsFGlobalState *in_gs);
sii_bool jsFCodeBuffer_RegisterLocalVar(jsFCodeBuffer *self, jsFState *in_js, sii_int in_lid_offset);
sii_int jsFCodeBuffer_OperandAt(jsFCodeBuffer *self, sii_int in_pc, sii_int in_operand_number);
void jsFCodeBuffer_SetOperandAt(jsFCodeBuffer *self, sii_int in_pc, sii_int in_operand_number, sii_int in_operand);
void jsFCodeBuffer_OptimizeOpCode(jsFCodeBuffer *self);
sii_bool jsFCodeBuffer_EnsureMoreCapacity(jsFCodeBuffer *self, jsFState *in_js, sii_int in_more_items);
void jsFCodeBuffer_DropLastInstruction(jsFCodeBuffer *self, sii_int in_hist);
void jsFCodeBuffer_ResetLastPCBuffer(jsFCodeBuffer *self);
#ifdef SII_CONFIG_DEBUG
jsFInstruction_EOpCode jsFCodeBuffer_DebugDecodeOpCode(jsFCodeBuffer *self, jsFCodeWord *in_code);
const char *jsFInstruction_DebugOperandType(jsFInstruction_EOpCode in_opcode, sii_int in_operand);
#endif
#ifdef SII_CONFIG_DEBUG
void jsFCodeBuffer_Inertize(jsFCodeBuffer *self);
sii_int jsFCodeBuffer_GetLastPC(jsFCodeBuffer *self, sii_int in_hist);
void jsFCodeBuffer_SetLastPC(jsFCodeBuffer *self, sii_int in_pc);
sii_int jsFCodeBuffer_CurrentLength(jsFCodeBuffer *self);
sii_opaque jsFCodeBuffer_RuntimeOpCode(jsFCodeBuffer *self, sii_int in_opcode);
#else
#define jsFCodeBuffer_Inertize(self) jsFCodeBuffer_Inertize_(self)
#define jsFCodeBuffer_GetLastPC(self, in_hist) jsFCodeBuffer_GetLastPC_(self, in_hist)
#define jsFCodeBuffer_SetLastPC(self, in_pc) jsFCodeBuffer_SetLastPC_(self, in_pc)
#define jsFCodeBuffer_CurrentLength(self) jsFCodeBuffer_CurrentLength_(self)
#define jsFCodeBuffer_RuntimeOpCode(self, opcode) jsFCodeBuffer_RuntimeOpCode_(self, opcode)
#endif
/* }}} */


/* string set */

struct jsFStringSet_ {
    /* Note that fBufferSize is in FBag's fUserData. */
    jsFCellString **fBuffer;
    sii_int fCurrentLength;
    sii_bool fCheckRepetition;
};
typedef struct jsFStringSet_ jsFStringSet;

struct jsFStringSetIter_ {
    sii_int fIndex;
};
typedef struct jsFStringSetIter_ jsFStringSetIter;

#define jsFStringSet_Inertize_(self) { (self)->fBuffer = sii_nil; }
#define jsFStringSet_IsEmpty_(self) ((self)->fCurrentLength == 0)
#define jsFStringSet_SetCheckRepetition_(self, b) ((void)((self)->fCheckRepetition = (b)))
#define jsFStringSet_CountChildCells_(self) ((self)->fCurrentLength)
#define jsFStringSet_GetNthField_(self, n) sii_reint_cast(jsFCell **, &(self)->fBuffer[(n)])
#define jsFStringSet_IterHead_(self, iter) ((void)((iter)->fIndex = 0))
#define jsFStringSet_IterValid_(self, iter) ((iter)->fIndex < (self)->fCurrentLength)
#define jsFStringSet_IterNext_(self, iter) ((void)(++(iter)->fIndex))
#define jsFStringSet_IterPeek_(self, iter) ((self)->fBuffer[(iter)->fIndex])

/* {{{ */
sii_bool jsFStringSet_Initialize(jsFStringSet *self, jsFState *in_js);
void jsFStringSet_Finalize(jsFStringSet *self, jsFGlobalState *in_gs);
sii_bool jsFStringSet_Append(jsFStringSet *self, jsFState *in_js, jsFCellString *in_s);
sii_bool jsFStringSet_AppendIndex(jsFStringSet *self, jsFState *in_js, sii_word in_n);
#ifdef SII_CONFIG_DEBUG
void jsFStringSet_Inertize(jsFStringSet *self);
sii_bool jsFStringSet_IsEmpty(jsFStringSet *self);
void jsFStringSet_SetCheckRepetition(jsFStringSet *self, sii_bool in_check_repetition);
sii_int jsFStringSet_CountChildCells(jsFStringSet *self);
jsFCell **jsFStringSet_GetNthField(jsFStringSet *self, sii_int in_n);
void jsFStringSet_IterHead(jsFStringSet *self, jsFStringSetIter *out_iter);
sii_bool jsFStringSet_IterValid(jsFStringSet *self, jsFStringSetIter *in_iter);
void jsFStringSet_IterNext(jsFStringSet *self, jsFStringSetIter *inout_iter);
jsFCellString *jsFStringSet_IterPeek(jsFStringSet *self, jsFStringSetIter *in_iter);
#else
#define jsFStringSet_Inertize(self) jsFStringSet_Inertize_(self)
#define jsFStringSet_IsEmpty(self) jsFStringSet_IsEmpty_(self)
#define jsFStringSet_SetCheckRepetition(self, b) jsFStringSet_SetCheckRepetition_(self, b)
#define jsFStringSet_CountChildCells(self) jsFStringSet_CountChildCells_(self)
#define jsFStringSet_GetNthField(self, n) jsFStringSet_GetNthField_(self, n)
#define jsFStringSet_IterHead(self, iter) jsFStringSet_IterHead_(self, iter)
#define jsFStringSet_IterValid(self, iter) jsFStringSet_IterValid_(self, iter)
#define jsFStringSet_IterNext(self, iter) jsFStringSet_IterNext_(self, iter)
#define jsFStringSet_IterPeek(self, iter) jsFStringSet_IterPeek_(self, iter)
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
    FString *fLabelName;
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
    sii_int fExceptionRegister;
    sii_int fFinallyReturnAddressRegister;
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
sii_bool jsFLabelStack_PushLabeled(jsFLabelStack *self, jsFState *in_js, FString *in_label);
sii_bool jsFLabelStack_PushLoop(jsFLabelStack *self, jsFState *in_js);
sii_bool jsFLabelStack_PushSwitch(jsFLabelStack *self, jsFState *in_js);
sii_bool jsFLabelStack_PushTryCatch(jsFLabelStack *self, jsFState *in_js, sii_int in_exception_reg, sii_int in_ret_reg, sii_bool in_has_finally);
sii_bool jsFLabelStack_PushCatch(jsFLabelStack *self, jsFState *in_js);
sii_bool jsFLabelStack_PushWith(jsFLabelStack *self, jsFState *in_js);
void jsFLabelStack_Pop(jsFLabelStack *self);
jsFLabelInfo *jsFLabelStack_FindForContinue(jsFLabelStack *self, FString *in_label);
jsFLabelInfo *jsFLabelStack_FindForBreak(jsFLabelStack *self, FString *in_label);
jsFLabelInfo *jsFLabelStack_FindOutermostFinally(jsFLabelStack *self);
jsFLabelInfo *jsFLabelStack_Top(jsFLabelStack *self);
/* }}} */


/* substring array */

struct jsFSubStringItem_ {
    jsFCellString *fString;
    sii_int fHead;
    sii_int fTail;
};
typedef struct jsFSubStringItem_ jsFSubStringItem;

struct jsFSubStringSet_ {
    /* Note that fBufferSize is in FBag's fUserData. */
    jsFSubStringItem *fBuffer;
    sii_int fCurrentLength;
    sii_int fTotalChars;
};
typedef struct jsFSubStringSet_ jsFSubStringSet;

#define jsFSubStringSet_Inertize_(self) { (self)->fBuffer = sii_nil; }

/* {{{ */
sii_bool jsFSubStringSet_Initialize(jsFSubStringSet *self, jsFState *in_js);
void jsFSubStringSet_Finalize(jsFSubStringSet *self, jsFGlobalState *in_gs);
sii_bool jsFSubStringSet_Append(jsFSubStringSet *self, jsFState *in_js, jsFCellString *in_s, sii_int in_head, sii_int in_tail);
#ifdef SII_CONFIG_DEBUG
void jsFSubStringSet_Inertize(jsFSubStringSet *self);
#else
#define jsFSubStringSet_Inertize(self) jsFSubStringSet_Inertize_(self)
#endif
/* }}} */


/* exception handler */

struct jsFExceptionHandler_ {
    sii_int fTryFromPC;    /* inclusive */
    sii_int fTryToPC;      /* exclusive */
    sii_int fHandlerPC;
    sii_int fExceptionRegister;
};
typedef struct jsFExceptionHandler_ jsFExceptionHandler;

struct jsFExceptionHandlerTable_ {
    jsFExceptionHandler *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};
typedef struct jsFExceptionHandlerTable_ jsFExceptionHandlerTable;

#define jsFExceptionHandlerTable_Inertize_(self) { (self)->fBuffer = sii_nil; }

/* {{{ */
sii_bool jsFExceptionHandlerTable_Initialize(jsFExceptionHandlerTable *self, jsFState *in_js);
void jsFExceptionHandlerTable_Finalize(jsFExceptionHandlerTable *self, jsFGlobalState *in_gs);
sii_bool jsFExceptionHandlerTable_Append(jsFExceptionHandlerTable *self, jsFState *in_js, sii_int in_from_pc, sii_int in_to_pc, sii_int in_handler_pc, sii_int in_exception_register);
#ifdef SII_CONFIG_DEBUG
void jsFExceptionHandlerTable_Inertize(jsFExceptionHandlerTable *self);
#else
#define jsFExceptionHandlerTable_Inertize(self) jsFExceptionHandlerTable_Inertize_(self)
#endif
/* }}} */


/* gc cell */

#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY

struct jsFCellTraceInfo_ {
    sii_int fBacktraceLength;
    void *fBacktrace[8];
};
typedef struct jsFCellTraceInfo_ jsFCellTraceInfo;

#endif

struct jsFCell_vtbl_ {
    jsFValue_vtbl b;
    void (*tidy)(jsFCell *self, jsFGlobalState *in_gs);
    void (*mark)(jsFCell *self, jsFGlobalState *in_gs);
    sii_int (*count_child_cells)(jsFCell *self);
    jsFCell **(*get_nth_field)(jsFCell *self, sii_int in_n);
    void (*local_tidy)(jsFCell *self, jsFGlobalState *in_gs);
};
typedef struct jsFCell_vtbl_ jsFCell_vtbl;

struct jsFCell_ {
    SII_ROM jsFCell_vtbl *v;
    SII_DR(jsFValue_EType, sii_short) fValueType; /* just to access jsFCell_vtbl::jsFValue_vtbl::type quickly */
    sii_tiny fLocalMark;
    sii_tiny fGCMark;
    sii_int fGCCookie;
#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY
    jsFCellTraceInfo fCellTraceInfo;
#endif
};

#define jsFCell_GetMarkFlag_(self) ((self)->fGCMark)
#define jsFCell_SetMarkFlag_(self) ((self)->fGCMark = 1)
#define jsFCell_ClearMarkFlag_(self) ((self)->fGCMark = 0)
#define jsFCell_GetNextCell_(self, gs) sii_reint_cast(jsFCell *, FBag_GetItemUserData(jsFGlobalState_Bag(gs), self))
#define jsFCell_SetNextCell_(self, gs, next) FBag_SetItemUserData(jsFGlobalState_Bag(gs), self, sii_reint_cast(sii_opaque, next))
#define jsFCell_SetVTable_(self, vtbl) ((void)((self)->v = (vtbl), (self)->fValueType = sii_reint_cast(SII_DR(jsFValue_EType, sii_tiny), (vtbl)->b.type)))
#define jsFCell_Tidy_(self, gs) ((*(self)->v->tidy)((self), (gs)))
#define jsFCell_Mark_(self, gs) ((*(self)->v->mark)((self), (gs)))
#define jsFCell_CountChildCells_(self) ((*(self)->v->count_child_cells)(self))
#define jsFCell_GetNthField_(self, n) ((*(self)->v->get_nth_field)(self, n))
#define jsFCell_LocalTidy_(self, gs) ((*(self)->v->local_tidy)((self), (gs)))
#ifdef SII_CONFIG_JS_USE_LOCALGC
#define jsFCell_LocalMark_(self) ((void)((self)->fLocalMark = 1))
#else
#define jsFCell_LocalMark_(self) ((void)0)
#endif

/* {{{ */
sii_int jsFCell__CountChildCells(jsFCell *self);
jsFCell **jsFCell__GetNthField(jsFCell *self, sii_int in_n);
#ifdef SII_CONFIG_DEBUG
sii_int jsFCell_GetMarkFlag(jsFCell *self);
void jsFCell_SetMarkFlag(jsFCell *self);
void jsFCell_ClearMarkFlag(jsFCell *self);
jsFCell *jsFCell_GetNextCell(jsFCell *self, jsFGlobalState *in_gs);
void jsFCell_SetNextCell(jsFCell *self, jsFGlobalState *in_gs, jsFCell *in_next);
void jsFCell_SetVTable(jsFCell *self, SII_ROM jsFCell_vtbl *in_vtbl);
void jsFCell_Tidy(jsFCell *self, jsFGlobalState *in_gs);
void jsFCell_Mark(jsFCell *self, jsFGlobalState *in_gs);
sii_int jsFCell_CountChildCells(jsFCell *self);
jsFCell **jsFCell_GetNthField(jsFCell *self, sii_int in_n);
void jsFCell_LocalTidy(jsFCell *self, jsFGlobalState *in_gs);
void jsFCell_LocalMark(jsFCell *self);
#else
#define jsFCell_GetMarkFlag(self) jsFCell_GetMarkFlag_(self)
#define jsFCell_SetMarkFlag(self) jsFCell_SetMarkFlag_(self)
#define jsFCell_ClearMarkFlag(self) jsFCell_ClearMarkFlag_(self)
#define jsFCell_GetNextCell(self, gs) jsFCell_GetNextCell_(self, gs)
#define jsFCell_SetNextCell(self, gs, next) jsFCell_SetNextCell_(self, gs, next)
#define jsFCell_SetVTable(self, vtbl) jsFCell_SetVTable_(self, vtbl)
#define jsFCell_Tidy(self, gs) jsFCell_Tidy_(self, gs)
#define jsFCell_Mark(self, gs) jsFCell_Mark_(self, gs)
#define jsFCell_CountChildCells(self) jsFCell_CountChildCells_(self)
#define jsFCell_GetNthField(self, n) jsFCell_GetNthField_(self, n)
#define jsFCell_LocalTidy(self, gs) jsFCell_LocalTidy_(self, gs)
#define jsFCell_LocalMark(self) jsFCell_LocalMark_(self)
#endif
#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY
#ifdef SII_CONFIG_DEBUG
void jsFCell_DebugDumpTraceInfo(void *self);
#endif
#endif
/* }}} */


/* gc cell (string) */

struct jsFCellString_vtbl_ {
    SII_ROM jsFCell_vtbl b;
    sii_wchar *(*get_buffer)(jsFCellString *self);
};

struct jsFStringBuffer_ {
    /* Note that fBufferSize is in FBag's fUserData. */
    sii_wchar fBuffer[1]; /* It's variable length. */
};
typedef struct jsFStringBuffer_ jsFStringBuffer;

struct jsFSharedStringBuffer_ {
    /* Note that fLength is in FBag's fUserData. */
    jsFStringBuffer *fBuffer;
    sii_int fRefCount;
};
typedef struct jsFSharedStringBuffer_ jsFSharedStringBuffer;

typedef struct jsFCellFixedString_ jsFCellFixedString;
struct jsFCellFixedString_ {
    jsFCell b;      /* Must be a position same as jsFCellString. */
    sii_int fLength; /* ditto */
    jsFCellFixedString *fParent, *fLeft, *fRight;
    sii_int fFullHash;
    sii_wchar fBuffer[1]; /* It's varible length. */
};

struct jsFNormalString_ {
    jsFStringBuffer *fBuffer;
};
typedef struct jsFNormalString_ jsFNormalString;

struct jsFSharedString_ {
    jsFSharedStringBuffer *fBuffer;
    sii_int fOffset;
};
typedef struct jsFSharedString_ jsFSharedString;

struct jsFSmallStringDummyBufferToComputeSize_ {
    union {
        jsFNormalString NormalString;
        jsFSharedString SharedString;
    } u;
};
typedef struct jsFSmallStringDummyBufferToComputeSize_ jsFSmallStringDummyBufferToComputeSize;
#define jsFSmallString_BUFFER_SIZE (sii_sizeof(jsFSmallStringDummyBufferToComputeSize) / sii_sizeof(sii_wchar))

struct jsFSmallString_ {
    sii_wchar fBuffer[jsFSmallString_BUFFER_SIZE];
};
typedef struct jsFSmallString_ jsFSmallString;

struct jsFCellString_ {
    jsFCell b;
    sii_int fLength;
    union {
        jsFNormalString NormalString;
        jsFSmallString SmallString;
        jsFSharedString SharedString;
    } u;
};

extern SII_ROM jsFCellString_vtbl jsFCellFixedString_gVTable;
extern SII_ROM jsFCellString_vtbl jsFCellNormalString_gVTable;
extern SII_ROM jsFCellString_vtbl jsFCellSmallString_gVTable;
extern SII_ROM jsFCellString_vtbl jsFCellSharedString_gVTable;
#define jsFCellString_IsFixedString_(self)  ((self)->b.v == &jsFCellFixedString_gVTable.b)
#define jsFCellString_IsNormalString_(self) ((self)->b.v == &jsFCellNormalString_gVTable.b)
#define jsFCellString_IsSmallString_(self) ((self)->b.v == &jsFCellSmallString_gVTable.b)
#define jsFCellString_IsSharedString_(self) ((self)->b.v == &jsFCellSharedString_gVTable.b)
#define jsFCellString_Length_(self) ((self)->fLength)
#define jsFCellString_GetBuffer_(self) ((*sii_down_cast(jsFCellString_vtbl *, (self)->b.v)->get_buffer)(self))
#define jsFCellString_FixedStringHash_(self) (sii_reint_cast(jsFCellFixedString *, (self))->fFullHash)

#define jsFCellString_AppendCS_(self, state, s) jsFCellString_AppendSS((self), (state), (s), sii_uc_strlen(s))
#define jsFCellString_AppendCSA_(self, state, s) jsFCellString_AppendSSA((self), (state), (s), sii_ac_strlen(s))
#define jsFCellString_AppendFCS_(self, state, s) jsFCellString_AppendSS((self), (state), jsFCellString_GetBuffer(s), jsFCellString_Length(s))
#define jsFCellString_MakeLowerCase_(self, state) jsFCellString_MakeXXXCase((self), (state), sii_uc_tolower_simple)
#define jsFCellString_MakeUpperCase_(self, state) jsFCellString_MakeXXXCase((self), (state), sii_uc_toupper_simple)
#define jsFCellString_MakeTrimmed_(self, state) jsFCellString_MakeTrimmedXXX((self), (state), jsutil_trim_StrWhiteSpaceChar)
#define jsFCellString_MakeTrimmedLeft_(self, state) jsFCellString_MakeTrimmedXXX((self), (state), jsutil_trim_left_StrWhiteSpaceChar)
#define jsFCellString_MakeTrimmedRight_(self, state) jsFCellString_MakeTrimmedXXX((self), (state), jsutil_trim_right_StrWhiteSpaceChar)
#define jsFCellString_EqualSS_(self, s, len) sii_uc_ss_streq_ss(jsFCellString_GetBuffer(self), jsFCellString_Length(self), (s), (len))
#define jsFCellString_EqualCS_(self, s) jsFCellString_EqualSS(self, s, sii_uc_strlen(s))
#define jsFState_NewCellFixedStringCS_(self, s) jsFState_NewCellFixedStringSS(self, s, sii_uc_strlen(s))
#define jsFState_NewCellFixedStringCSA_(self, s) jsFState_NewCellFixedStringSSA(self, s, sii_ac_strlen(s))
#define jsFState_NewCellFixedStringFS_(self, s) jsFState_NewCellFixedStringSS(self, FString_GetBuffer(s), FString_Length(s))
#define jsFState_NewCellFixedStringFCS_(self, s) jsFState_NewCellFixedStringSS(self, jsFCellString_GetBuffer(s), jsFCellString_Length(s))
#define jsFState_NewCellStringCS_(self, s) jsFState_NewCellStringSS(self, s, sii_uc_strlen(s))
#define jsFState_NewCellStringCSA_(self, s) jsFState_NewCellStringSSA(self, s, sii_ac_strlen(s))

/* {{{ */
void jsFCellString__Mark(jsFCell *self, jsFGlobalState *in_gs);
jsFCellString *jsFState_NewCellString(jsFState *self, sii_int in_capacity);
void jsFCellString_TrimToLength(jsFCellString *self, jsFState *in_js);
sii_bool jsFCellString_AppendChar(jsFCellString *self, jsFState *in_js, sii_int in_c);
sii_bool jsFCellString_AppendSS(jsFCellString *self, jsFState *in_js, sii_wchar *in_s, sii_int in_len);
sii_bool jsFCellString_AppendSSA(jsFCellString *self, jsFState *in_js, sii_char *in_s, sii_int in_len);
sii_bool jsFCellString_AppendN(jsFCellString *self, jsFState *in_js, sii_int in_n);
sii_bool jsFCellString_AppendUN(jsFCellString *self, jsFState *in_js, sii_word in_un);
jsFCellString *jsFCellString_MakeSubstring(jsFCellString *self, jsFState *in_js, sii_int in_head, sii_int in_tail);
jsFCellString *jsFCellString_MakeConcatFCS(jsFCellString *self, jsFState *in_js, jsFCellString *in_right);
jsFCellString *jsFCellString_MakeXXXCase(jsFCellString *self, jsFState *in_js, sii_uc_toxxx_simple_proc in_proc);
jsFCellString *jsFCellString_MakeTrimmedXXX(jsFCellString *self, jsFState *in_js, jsutil_trim_xxx_proc in_proc);
typedef jsFCellString *(*jsFCellString_MakeURIProc)(jsFCellString *self, jsFState *in_js, sii_int in_set, sii_int *out_err);
jsFCellString *jsFCellString_MakeDecodeURI(jsFCellString *self, jsFState *in_js, sii_int in_set, sii_int *out_err);
jsFCellString *jsFCellString_MakeEncodeURI(jsFCellString *self, jsFState *in_js, sii_int in_set, sii_int *out_err);
typedef jsFCellString *(*jsFCellString_MakeEscapeProc)(jsFCellString *in_s, jsFState *in_js);
jsFCellString *jsFCellString_MakeEscape(jsFCellString *in_s, jsFState *in_js);
jsFCellString *jsFCellString_MakeUnescape(jsFCellString *in_s, jsFState *in_js);
sii_int jsFCellString_LocaleCompare(jsFCellString *self, jsFCellString *in_s);
sii_bool jsFCellString_EqualFCS(jsFCellString *self, jsFCellString *in_s);
jsFCellString *jsFState_NewCellFixedStringChar(jsFState *self, sii_int in_c);
jsFCellString *jsFState_NewCellFixedStringSS(jsFState *self, sii_wchar *in_s, sii_int in_len);
jsFCellString *jsFState_NewCellFixedStringSSA(jsFState *self, sii_char *in_s, sii_int in_len);
jsFCellString *jsFState_NewCellFixedStringN(jsFState *self, sii_int in_n);
jsFCellString *jsFState_NewCellFixedStringUN(jsFState *self, sii_word in_n);
jsFCellString *jsFState_NewCellStringChar(jsFState *self, sii_int in_c);
jsFCellString *jsFState_NewCellStringSS(jsFState *self, sii_wchar *in_s, sii_int in_len);
jsFCellString *jsFState_NewCellStringSSA(jsFState *self, sii_char *in_s, sii_int in_len);
jsFCellString *jsFState_NewCellStringN(jsFState *self, sii_int in_n);
jsFCellString *jsFState_NewCellStringUN(jsFState *self, sii_word in_n);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellString_IsFixedString(jsFCellString *self);
sii_bool jsFCellString_IsNormalString(jsFCellString *self);
sii_bool jsFCellString_IsSmallString(jsFCellString *self);
sii_bool jsFCellString_IsSharedString(jsFCellString *self);
sii_int jsFCellString_Length(jsFCellString *self);
sii_wchar *jsFCellString_GetBuffer(jsFCellString *self);
sii_int jsFCellString_FixedStringHash(jsFCellString *self);
sii_bool jsFCellString_AppendCS(jsFCellString *self, jsFState *in_js, sii_wchar *in_s);
sii_bool jsFCellString_AppendCSA(jsFCellString *self, jsFState *in_js, sii_char *in_s);
sii_bool jsFCellString_AppendFCS(jsFCellString *self, jsFState *in_js, jsFCellString *in_s);
jsFCellString *jsFCellString_MakeLowerCase(jsFCellString *self, jsFState *in_js);
jsFCellString *jsFCellString_MakeUpperCase(jsFCellString *self, jsFState *in_js);
jsFCellString *jsFCellString_MakeTrimmed(jsFCellString *self, jsFState *in_js);
jsFCellString *jsFCellString_MakeTrimmedLeft(jsFCellString *self, jsFState *in_js);
jsFCellString *jsFCellString_MakeTrimmedRight(jsFCellString *self, jsFState *in_js);
sii_bool jsFCellString_EqualSS(jsFCellString *self, sii_wchar *in_s, sii_int in_len);
sii_bool jsFCellString_EqualCS(jsFCellString *self, sii_wchar *in_s);
jsFCellString *jsFState_NewCellFixedStringCS(jsFState *self, sii_wchar *in_s);
jsFCellString *jsFState_NewCellFixedStringCSA(jsFState *self, sii_char *in_s);
jsFCellString *jsFState_NewCellFixedStringFS(jsFState *self, FString *in_s);
jsFCellString *jsFState_NewCellFixedStringFCS(jsFState *self, jsFCellString *in_s);
jsFCellString *jsFState_NewCellStringCS(jsFState *self, sii_wchar *in_s);
jsFCellString *jsFState_NewCellStringCSA(jsFState *self, sii_char *in_s);
#else
#define jsFCellString_IsFixedString(self) jsFCellString_IsFixedString_(self)
#define jsFCellString_IsNormalString(self) jsFCellString_IsNormalString_(self)
#define jsFCellString_IsSmallString(self) jsFCellString_IsSmallString_(self)
#define jsFCellString_IsSharedString(self) jsFCellString_IsSharedString_(self)
#define jsFCellString_Length(self) jsFCellString_Length_(self)
#define jsFCellString_GetBuffer(self) jsFCellString_GetBuffer_(self)
#define jsFCellString_FixedStringHash(self)  jsFCellString_FixedStringHash_(self)
#define jsFCellString_AppendCS(self, state, s) jsFCellString_AppendCS_(self, state, s)
#define jsFCellString_AppendCSA(self, state, s) jsFCellString_AppendCSA_(self, state, s)
#define jsFCellString_AppendFCS(self, state, s) jsFCellString_AppendFCS_(self, state, s)
#define jsFCellString_MakeLowerCase(self, state) jsFCellString_MakeLowerCase_(self, state)
#define jsFCellString_MakeUpperCase(self, state) jsFCellString_MakeUpperCase_(self, state)
#define jsFCellString_MakeTrimmed(self, state) jsFCellString_MakeTrimmed_(self, state)
#define jsFCellString_MakeTrimmedLeft(self, state) jsFCellString_MakeTrimmedLeft_(self, state)
#define jsFCellString_MakeTrimmedRight(self, state) jsFCellString_MakeTrimmedRight_(self, state)
#define jsFCellString_EqualSS(self, s, len) jsFCellString_EqualSS_(self, s, len)
#define jsFCellString_EqualCS(self, s) jsFCellString_EqualCS_(self, s)
#define jsFState_NewCellFixedStringCS(self, s) jsFState_NewCellFixedStringCS_(self, s)
#define jsFState_NewCellFixedStringCSA(self, s) jsFState_NewCellFixedStringCSA_(self, s)
#define jsFState_NewCellFixedStringFS(self, s) jsFState_NewCellFixedStringFS_(self, s)
#define jsFState_NewCellFixedStringFCS(self, s) jsFState_NewCellFixedStringFCS_(self, s)
#define jsFState_NewCellStringCS(self, s) jsFState_NewCellStringCS_(self, s)
#define jsFState_NewCellStringCSA(self, s) jsFState_NewCellStringCSA_(self, s)
#endif
/* }}} */


/* gc cell (double) */

struct jsFCellNumberDouble_ {
    jsFCell b;
    sii_double fDouble;
};

/* {{{ */
jsFCellNumberDouble *jsFState_NewCellNumberDouble(jsFState *self, sii_double in_n);
/* }}} */


/* gc cell (lambda) */

#define jsFLocalVarSpec_TYPE_ARGUMENTS_NOTREFERRED  -4
#define jsFLocalVarSpec_TYPE_ARGUMENTS_REFERRED     -3
#define jsFLocalVarSpec_TYPE_VAR                    -2
#define jsFLocalVarSpec_TYPE_FUNCTION               -1
/* non-negative type value specifies formal parameter # */

/* for 'arguments' object */
#define jsFLocalVarSpecTable_ACTIVATION_OBJECT_OFFSET 1

struct jsFLocalVarSpec_ {
    sii_int fLocalVarID;
    jsFCellString *fLocalVarName;
    sii_int fLocalVarType;
    sii_int fLocalVarFunctionValue;
};
typedef struct jsFLocalVarSpec_ jsFLocalVarSpec;

struct jsFLocalVarSpecTable_ {
    jsFLocalVarSpec *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};
typedef struct jsFLocalVarSpecTable_ jsFLocalVarSpecTable;

#define jsFLocalVarSpecTable_Inertize_(self) { (self)->fBuffer = sii_nil; }
#define jsFLocalVarSpecTable_Length_(self) ((self)->fCurrentLength)
#define jsFLocalVarSpecTable_FindByID_(self, id) (&(self)->fBuffer[(id)])
#define jsFLocalVarSpecTable_CountChildCells_(self) jsFLocalVarSpecTable_Length(self)
#define jsFLocalVarSpecTable_GetNthField_(self, n) sii_reint_cast(jsFCell **, &(self)->fBuffer[(n)].fLocalVarName)

/* {{{ */
sii_bool jsFLocalVarSpecTable_Initialize(jsFLocalVarSpecTable *self, jsFState *in_js);
void jsFLocalVarSpecTable_Finalize(jsFLocalVarSpecTable *self, jsFGlobalState *in_gs);
jsFLocalVarSpec *jsFLocalVarSpecTable_Append(jsFLocalVarSpecTable *self, jsFState *in_js);
jsFLocalVarSpec *jsFLocalVarSpecTable_FindSS(jsFLocalVarSpecTable *self, sii_wchar *in_s, sii_int in_len);
void jsFLocalVarSpecTable_SetArgumentsReferred(jsFLocalVarSpecTable *self);
void jsFLocalVarSpecTable_Mark(jsFLocalVarSpecTable *self, jsFGlobalState *in_gs);
#ifdef SII_CONFIG_DEBUG
void jsFLocalVarSpecTable_Inertize(jsFLocalVarSpecTable *self);
sii_int jsFLocalVarSpecTable_Length(jsFLocalVarSpecTable *self);
jsFLocalVarSpec *jsFLocalVarSpecTable_FindByID(jsFLocalVarSpecTable *self, sii_int in_id);
sii_int jsFLocalVarSpecTable_CountChildCells(jsFLocalVarSpecTable *self);
jsFCell **jsFLocalVarSpecTable_GetNthField(jsFLocalVarSpecTable *self, sii_int in_n);
#else
#define jsFLocalVarSpecTable_Inertize(self) jsFLocalVarSpecTable_Inertize_(self)
#define jsFLocalVarSpecTable_Length(self) jsFLocalVarSpecTable_Length_(self)
#define jsFLocalVarSpecTable_FindByID(self, id) jsFLocalVarSpecTable_FindByID_(self, id)
#define jsFLocalVarSpecTable_CountChildCells(self) jsFLocalVarSpecTable_CountChildCells_(self)
#define jsFLocalVarSpecTable_GetNthField(self, n) jsFLocalVarSpecTable_GetNthField_(self, n)
#endif
#ifdef SII_CONFIG_DEBUG
void jsFLocalVarSpecTable_DebugDump(jsFLocalVarSpecTable *self);
#endif
/* }}} */

struct jsFCellLambda_ {
    jsFCell b;
    jsFWormTable fConstantTable;
    jsFLocalVarSpecTable fLocalVarSpecTable;
    sii_int fNFormalParams;
    jsFExecContext_EType fContextType;
    jsFWormTable fLambdaTable;
    jsFCodeBuffer fCodeBuffer;
    jsFPropertyInlineCacheEntry *fPropertyInlineCacheTable;
    jsFExceptionHandlerTable fExceptionHandlerTable;
    sii_int fNRegisters;
    jsFCellString *fSourceCode;
#ifdef SII_CONFIG_JS_USE_TRACE
    FString *fTraceName;
#endif
#ifdef SII_CONFIG_DEBUG
    FString *fDebugName;
    jsFCellLambda *fDebugNextLambda;  /* for the list of all generated lambda */
#endif
};

#define jsFCellLambda_InertizePropertyInlineCache_(self) { (self)->fPropertyInlineCacheTable = sii_nil; }
#define jsFCellLambda_SourceCode_(self) ((self)->fSourceCode)
#define jsFCellLambda_SetSourceCode_(self, sourcecode) ((void)((self)->fSourceCode = (sourcecode), jsFCell_LocalMark(&(sourcecode)->b)))

/* {{{ */
sii_int jsFCellLambda_AppendConstNumber(jsFCellLambda *self, jsFState *in_js, sii_double in_n);
sii_int jsFCellLambda_AppendConstIdentifier(jsFCellLambda *self, jsFState *in_js, FString *in_s);
sii_int jsFCellLambda_AppendConstString(jsFCellLambda *self, jsFState *in_js, FString *in_s);
sii_int jsFCellLambda_AppendConstRegExp(jsFCellLambda *self, jsFState *in_js, jsFCellObject *in_regexp);
sii_int jsFCellLambda_AppendConstBoolean(jsFCellLambda *self, jsFState *in_js, sii_bool in_b);
sii_int jsFCellLambda_AppendConstNull(jsFCellLambda *self, jsFState *in_js);
sii_int jsFCellLambda_AppendConstLambda(jsFCellLambda *self, jsFState *in_js, jsFCellLambda *in_lambda);
sii_bool jsFCellLambda_AllocPropertyInlineCache(jsFCellLambda *self, jsFState *in_js, sii_int in_nitems);
void jsFCellLambda_FreePropertyInlineCache(jsFCellLambda *self, jsFGlobalState *in_gs);
#ifdef SII_CONFIG_DEBUG
jsFCellString *jsFCellLambda_SourceCode(jsFCellLambda *self);
void jsFCellLambda_SetSourceCode(jsFCellLambda *self, jsFCellString *in_sourcecode);
#else
#define jsFCellLambda_SourceCode(self) jsFCellLambda_SourceCode_(self)
#define jsFCellLambda_SetSourceCode(self, sourcecode) jsFCellLambda_SetSourceCode_(self, sourcecode)
#endif
#ifdef SII_CONFIG_DEBUG
void jsFCellLambda_DebugDumpCodeAll(jsFCellLambda *self);
void jsFCellLambda_DebugDumpCode(jsFCellLambda *self);
#endif
#ifdef SII_CONFIG_DEBUG
void jsFCellLambda_InertizePropertyInlineCache(jsFCellLambda *self);
#else
#define jsFCellLambda_InertizePropertyInlineCache(self) jsFCellLambda_InertizePropertyInlineCache_(self)
#endif
/* }}} */


/* gc cell (object) */

typedef sii_bool (*jsFNativeFunctionProc)(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);

#define jsFProperty_FLAG_NONE           0x0000
#define jsFProperty_FLAG_READONLY       0x0001
#define jsFProperty_FLAG_DONTENUM       0x0002
#define jsFProperty_FLAG_DONTDELETE     0x0004
#define jsFProperty_FLAG_GETTERSETTER   0x0008
#define jsFProperty_FLAG_ARRAYLENGTH    0x0010

#define jsFPropertyTable_HASH_SIZE 8
#define jsFPropertyTable_INVALID_INDEX (-1)

struct jsFCellGetterSetter_ {
    jsFCell b;
    jsFCellFunction *fGetter;
    jsFCellFunction *fSetter;
};

/* {{{ */
jsFCellGetterSetter *jsFState_NewCellGetterSetter(jsFState *self);
/* }}} */

typedef struct jsFProperty_ jsFProperty;
struct jsFProperty_ {
    sii_int fPropFlag;
    jsFCellString *fPropName;
    jsFValue fPropValue;
    sii_int fNext;
};

struct jsFPropertyTable_ {
    sii_int fBufferSize;
    sii_int fCurrentLength;
    sii_int fNDeletedSlots;
    sii_int fHashTable[jsFPropertyTable_HASH_SIZE];
    jsFProperty fBuffer[1]; /* Must be tail because it's variable length. */
};
typedef struct jsFPropertyTable_ jsFPropertyTable;

struct jsFPropertyTableIter_ {
    sii_int fIndex;
};
typedef struct jsFPropertyTableIter_ jsFPropertyTableIter;

#define jsFPropertyTable_CountChildCells_(self) ((self)->fCurrentLength * 2)
#define jsFPropertyTable_PeekByIndex_(self, index) (&(self)->fBuffer[(index)])
#define jsFPropertyTable_IterValid_(self, iter) ((iter)->fIndex < (self)->fCurrentLength)
#define jsFPropertyTable_IterPeek_(self, iter) (&(self)->fBuffer[(iter)->fIndex])

/* {{{ */
jsFPropertyTable *jsFPropertyTable_Alloc(jsFState *in_js);
void jsFPropertyTable_Free(jsFPropertyTable *self, jsFGlobalState *in_gs);
jsFPropertyTable *jsFPropertyTable_AddProperty(jsFPropertyTable *self, jsFState *in_js, sii_int in_flag, jsFCellString *in_name, jsFValue in_value);
sii_int jsFPropertyTable_FindPropertyIndex(jsFPropertyTable *self, jsFCellString *in_name);
jsFProperty *jsFPropertyTable_FindProperty(jsFPropertyTable *self, jsFCellString *in_name, sii_int *out_index);
void jsFPropertyTable_DeleteProperty(jsFPropertyTable *self, sii_int in_index);
jsFCell **jsFPropertyTable_GetNthField(jsFPropertyTable *self, sii_int in_n);
void jsFPropertyTable_Mark(jsFPropertyTable *self, jsFGlobalState *in_gs);
void jsFPropertyTable_IterHead(jsFPropertyTable *self, jsFPropertyTableIter *out_iter);
void jsFPropertyTable_IterNext(jsFPropertyTable *self, jsFPropertyTableIter *inout_iter);
#ifdef SII_CONFIG_DEBUG
sii_int jsFPropertyTable_CountChildCells(jsFPropertyTable *self);
jsFProperty *jsFPropertyTable_PeekByIndex(jsFPropertyTable *self, sii_int in_index);
sii_bool jsFPropertyTable_IterValid(jsFPropertyTable *self, jsFPropertyTableIter *in_iter);
jsFProperty *jsFPropertyTable_IterPeek(jsFPropertyTable *self, jsFPropertyTableIter *in_iter);
#else
#define jsFPropertyTable_CountChildCells(self) jsFPropertyTable_CountChildCells_(self)
#define jsFPropertyTable_PeekByIndex(self, index) jsFPropertyTable_PeekByIndex_(self, index)
#define jsFPropertyTable_IterValid(self, iter) jsFPropertyTable_IterValid_(self, iter)
#define jsFPropertyTable_IterPeek(self, iter) jsFPropertyTable_IterPeek_(self, iter)
#endif
/* }}} */

#define jsFLayoutInfo_TRANSITION_TABLE_SIZE 4
#define jsFLayoutInfo_MAX_LENGTH 16

struct jsFLayoutTransition_ {
    jsFCellString *fName;
    jsFLayoutInfo *fTo;
};
typedef struct jsFLayoutTransition_ jsFLayoutTransition;

struct jsFLayoutInfo_ {
    sii_int fTransitionTableLength;
    jsFLayoutTransition fTransitionTable[jsFLayoutInfo_TRANSITION_TABLE_SIZE];
    sii_int fLevel;
    sii_int fLength;
    jsFCellString *fBuffer[1]; /* Variable length */
};


/* {{{ */
jsFLayoutInfo *jsFLayoutInfo_NewRoot(jsFState *in_js);
jsFLayoutInfo *jsFLayoutInfo_NewRootFromPrototype(jsFState *in_js, jsFCellObject *in_proto);
sii_int jsFLayoutInfo_Find(jsFLayoutInfo *self, jsFCellString *in_name);
sii_bool jsFLayoutInfo_Transit(jsFLayoutInfo *self, jsFState *in_js, jsFCellString *in_name, jsFLayoutInfo **out_layout);
/* }}} */

struct jsFLayoutInfoBag_ {
    jsFLayoutInfo **fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};

/* {{{ */
sii_bool jsFLayoutInfoBag_Initialize(jsFLayoutInfoBag *self, jsFGlobalState *in_gs);
void jsFLayoutInfoBag_Finalize(jsFLayoutInfoBag *self, jsFGlobalState *in_gs);
#ifdef SII_CONFIG_DEBUG
void jsFLayoutInfoBag_DebugDumpTree(jsFLayoutInfoBag *self);
#endif
/* }}} */


struct jsFOwnPropertyRef_vtbl_ {
    jsFValue (*get)(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
    sii_bool (*put)(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
    sii_bool (*delete_)(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
};
typedef struct jsFOwnPropertyRef_vtbl_ jsFOwnPropertyRef_vtbl;

struct jsFOwnPropertyRef_ {
    SII_ROM jsFOwnPropertyRef_vtbl *v;
    jsFCellObject *fPropertyOwner;
    union {
        jsFCellString *String;
        sii_word Integer;
    } uKey;
    union {
        jsFProperty *Property;
        jsFValue Value;
    } uHolder;
    sii_int fPropertyFlag;
    sii_int fPropertyIndex;
};

struct jsFPropertyRef_ {
    jsFOwnPropertyRef_vtbl v;
    sii_int fPropertyIndexForGet;
    jsFOwnPropertyRef fOwnPropertyRef[2];
};
typedef struct jsFPropertyRef_ jsFPropertyRef;

#define jsFPropertyRef_IsReadOnly_(self) ((self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].fPropertyFlag & jsFProperty_FLAG_READONLY)
#define jsFPropertyRef_Get_(self, js) ((*(self)->v.get)(&(self)->fOwnPropertyRef[(self)->fPropertyIndexForGet], (js), jsFPropertyRef_QueryTargetObject(self)))
#define jsFPropertyRef_Put_(self, js, value) (jsFPropertyRef_IsReadOnly(self) ? sii_true : (*(self)->v.put)(&(self)->fOwnPropertyRef[0], (js), jsFPropertyRef_QueryTargetObject(self), (value), SII_FLAG_NONE))
#define jsFPropertyRef_PutF_(self, js, value, flag) (jsFPropertyRef_IsReadOnly(self) ? sii_true : (*(self)->v.put)(&(self)->fOwnPropertyRef[0], (js), jsFPropertyRef_QueryTargetObject(self), (value), (flag)))
#define jsFPropertyRef_Delete_(self, js) (((self)->fOwnPropertyRef[0].fPropertyFlag & jsFProperty_FLAG_DONTDELETE) ? sii_false : (*(self)->v.delete_)(&(self)->fOwnPropertyRef[0], (js), jsFPropertyRef_QueryTargetObject(self)))
#define jsFPropertyRef_IsGetterSetter_(self) ((self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].fPropertyFlag & jsFProperty_FLAG_GETTERSETTER)
#define jsFPropertyRef_GetGetterSetter_(self) jsFValue_GetGetterSetter((self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].uHolder.Property->fPropValue);
#define jsFPropertyRef_GetGetter_(self) (jsFValue_GetGetterSetter((self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].uHolder.Property->fPropValue)->fGetter);
#define jsFPropertyRef_GetSetter_(self) (jsFPropertyRef_IsReadOnly(self) ? sii_nil : jsFValue_GetGetterSetter((self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].uHolder.Property->fPropValue)->fSetter);
#define jsFPropertyRef_IsArrayLength_(self) (self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].fPropertyFlag & jsFProperty_FLAG_ARRAYLENGTH
#define jsFPropertyRef_QueryTargetObject_(self) ((self)->fOwnPropertyRef[0].fPropertyOwner)
#define jsFPropertyRef_DefiningObject_(self) ((self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].fPropertyOwner)

/* {{{ */
jsFValue jsFOwnPropertyRef__GetUndefined(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
sii_bool jsFOwnPropertyRef__DeleteNone(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
jsFValue jsFOwnPropertyRef__ObjectGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
sii_bool jsFOwnPropertyRef__ObjectPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
sii_bool jsFOwnPropertyRef__ObjectAdd(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
sii_bool jsFOwnPropertyRef__ObjectDelete(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
jsFValue jsFOwnPropertyRef__ObjectProtoGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
sii_bool jsFOwnPropertyRef__ObjectProtoPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
sii_bool jsFOwnPropertyRef__VariableAdd(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
sii_bool jsFOwnPropertyRef__ArgumentPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
jsFValue jsFOwnPropertyRef__LocalGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
sii_bool jsFOwnPropertyRef__LocalPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
#ifdef SII_CONFIG_DEBUG
jsFValue jsFPropertyRef_Get(jsFPropertyRef *self, jsFState *in_js);
sii_bool jsFPropertyRef_Put(jsFPropertyRef *self, jsFState *in_js, jsFValue in_value);
sii_bool jsFPropertyRef_PutF(jsFPropertyRef *self, jsFState *in_js, jsFValue in_value, sii_int in_flag);
sii_bool jsFPropertyRef_Delete(jsFPropertyRef *self, jsFState *in_js);
sii_bool jsFPropertyRef_IsReadOnly(jsFPropertyRef *self);
sii_bool jsFPropertyRef_IsGetterSetter(jsFPropertyRef *self);
jsFCellGetterSetter *jsFPropertyRef_GetGetterSetter(jsFPropertyRef *self);
jsFCellFunction *jsFPropertyRef_GetGetter(jsFPropertyRef *self);
jsFCellFunction *jsFPropertyRef_GetSetter(jsFPropertyRef *self);
sii_bool jsFPropertyRef_IsArrayLength(jsFPropertyRef *self);
jsFCellObject *jsFPropertyRef_QueryTargetObject(jsFPropertyRef *self);
jsFCellObject *jsFPropertyRef_DefiningObject(jsFPropertyRef *self);
#else
#define jsFPropertyRef_Get(self, js) jsFPropertyRef_Get_(self, js)
#define jsFPropertyRef_Put(self, js, value) jsFPropertyRef_Put_(self, js, value)
#define jsFPropertyRef_PutF(self, js, value, flag) jsFPropertyRef_PutF_(self, js, value, flag)
#define jsFPropertyRef_Delete(self, js) jsFPropertyRef_Delete_(self, js)
#define jsFPropertyRef_IsReadOnly(self) jsFPropertyRef_IsReadOnly_(self)
#define jsFPropertyRef_IsGetterSetter(self) jsFPropertyRef_IsGetterSetter_(self)
#define jsFPropertyRef_GetGetterSetter(self) jsFPropertyRef_GetGetterSetter_(self)
#define jsFPropertyRef_GetGetter(self) jsFPropertyRef_GetGetter_(self)
#define jsFPropertyRef_GetSetter(self) jsFPropertyRef_GetSetter_(self)
#define jsFPropertyRef_IsArrayLength(self) jsFPropertyRef_IsArrayLength_(self)
#define jsFPropertyRef_QueryTargetObject(self) jsFPropertyRef_QueryTargetObject_(self)
#define jsFPropertyRef_DefiningObject(self) jsFPropertyRef_DefiningObject_(self)
#endif
/* }}} */

struct jsFObjectClass_ {
    SII_ROM jsFObjectClass *fParentClass;
    SII_ROM sii_wchar *fClassName;
};

struct jsFCellObject_vtbl_ {
    jsFCell_vtbl b;
    jsFPropertyRef_EError (*getOwnRef)(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
    jsFPropertyRef_EError (*getOwnRefK)(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
    sii_bool (*defaultValue)(jsFCellObject *self, jsFState *in_js);
    sii_bool (*construct)(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
    sii_bool (*call)(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
    jsFState_EError (*execProgress)(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx);
    jsFCellObject *(*initialPrototype)(jsFCellObject *self, jsFState *in_js);
    sii_bool (*enumerateExtraPropertyName)(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset);
    SII_ROM jsFObjectClass *objectClass;
};
typedef struct jsFCellObject_vtbl_ jsFCellObject_vtbl;

struct jsFCellObject_ {
    jsFCell b;
    jsFCellObject *fPrototype;
    jsFLayoutInfo *fLayoutInfo;
    jsFPropertyTable *fPropertyTable;
};

struct jsFObjectPropertyIter_ {
    jsFCellObject *fObject;
    jsFPropertyTableIter fPropertyTableIter;
};
typedef struct jsFObjectPropertyIter_ jsFObjectPropertyIter;

#define jsFValueObject__PrimitiveToNumber jsFValue__PrimitiveToNumber
#define jsFValueObject__PrimitiveToString jsFValue__PrimitiveToString
#define jsFCellObject__ValueVTable { jsFValue_TYPE_OBJECT, jsFValueObject__BooleanValueOf, jsFValueObject__PrimitiveToNumber, jsFValueObject__PrimitiveToString, jsFValueObject__ToObject, }
#define jsFCellObject__Construct sii_nil
#define jsFCellObject__Call sii_nil
#define jsFCellObject__ExecProgress sii_nil

#define jsFCellObject_v_(self) sii_down_cast(SII_ROM jsFCellObject_vtbl *, (self)->b.v)
#define jsFCellObject_Tidy_(self, gs) ((*(self)->b.v->tidy)(&(self)->b, (gs)))
#define jsFCellObject_Mark_(self, gs) ((*(self)->b.v->mark)(&(self)->b, (gs)))
#define jsFCellObject_MarkPR_(self) jsFCell_MarkPR(&(self)->b)
#define jsFCellObject_GetOwnRef_(self, js, propname, ownpropref) ((*jsFCellObject_v(self)->getOwnRef)((self), (js), (propname), (ownpropref)))
#define jsFCellObject_GetOwnRefK_(self, js, propname, ownpropref) ((*jsFCellObject_v(self)->getOwnRefK)((self), (js), (propname), (ownpropref)))
#define jsFCellObject_ImplementsConstruct_(self) (jsFCellObject_v(self)->construct != sii_nil)
#define jsFCellObject_Construct_(self, js, nargs) ((*jsFCellObject_v(self)->construct)((self), (js), (nargs)))
#define jsFCellObject_ImplementsCall_(self) (jsFCellObject_v(self)->call != sii_nil)
#define jsFCellObject_Call_(self, js, nargs) ((*jsFCellObject_v(self)->call)((self), (js), (nargs)))
#define jsFCellObject_ExecProgress_(self, js, ctx) ((*jsFCellObject_v(self)->execProgress)((self), (js), (ctx)))
#define jsFCellObject_ObjectClass_(self) sii_const_cast(jsFObjectClass *, (jsFCellObject_v(self)->objectClass))
#define jsFCellObject_DefaultValue_(self, js) ((*jsFCellObject_v(self)->defaultValue)((self), (js)))
#define jsFCellObject_InitialPrototype_(self, js) ((*jsFCellObject_v(self)->initialPrototype)((self), (js)))
#define jsFCellObject_EnumerateExtraPropertyName_(self, js, property_nameset) ((*jsFCellObject_v(self)->enumerateExtraPropertyName)((self), (js), (property_nameset)))
#define jsFCellObject_DeleteProperty_(self, index) jsFPropertyTable_DeleteProperty((self)->fPropertyTable, (index))
#define jsFCellObject_AddPropertyObject_(self, js, name, flag, o) jsFCellObject_AddProperty(self, js, name, flag, jsFValue_ValueOfObject(o))
#define jsFCellObject_AddPropertyNumberInt_(self, js, name, flag, n) jsFCellObject_AddProperty(self, js, name, flag, jsFValue_ValueOfNumberInteger(n))
#define jsFCellObject_AddPropertyBoolean_(self, js, name, flag, b) jsFCellObject_AddProperty(self, js, name, flag, jsFValue_ValueOfBoolean(b))
#define jsFCellObject_AddPropertyString_(self, js, name, flag, s) jsFCellObject_AddProperty(self, js, name, flag, jsFValue_ValueOfString(s))
#define jsFCellObject_FindPropertyIndex_(self, name) ((self)->fPropertyTable ? jsFPropertyTable_FindPropertyIndex((self)->fPropertyTable, name) : jsFPropertyTable_INVALID_INDEX)
#define jsFCellObject_FindProperty_(self, name, index) ((self)->fPropertyTable ? jsFPropertyTable_FindProperty((self)->fPropertyTable, name, index) : sii_nil)
#define jsFCellObject_PeekPropertyByIndex_(self, index) jsFPropertyTable_PeekByIndex((self)->fPropertyTable, index)
#define jsFCellObject_GetByPropertyIndex_(self, index) (jsFPropertyTable_PeekByIndex((self)->fPropertyTable, (index))->fPropValue)
#define jsFCellObject_PutByPropertyIndex_(self, index, value) ((void)(jsFPropertyTable_PeekByIndex((self)->fPropertyTable, (index))->fPropValue = (value)))
#define jsFCellObject_InvalidateLayoutInfo_(self) ((void)((self)->fLayoutInfo = sii_nil))

/* {{{ */
sii_bool jsFCellObject_Initialize(jsFCellObject *self, jsFState *in_js);
jsFPropertyRef_EError jsFCellObject_GetRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef *out_propref);
jsFPropertyRef_EError jsFCellObject_GetRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef *out_propref);
jsFValue jsFCellObject_Get(jsFCellObject *self, jsFState *in_js, jsFValue in_propname);
jsFValue jsFCellObject_GetK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname);
jsFPropertyRef_EError jsFCellObject_HasProperty(jsFCellObject *self, jsFState *in_js, jsFValue in_propname);
sii_bool jsFCellObject_Put(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value);
sii_bool jsFCellObject_PutK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value);
sii_bool jsFCellObject_PutF(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value, sii_int in_flag);
sii_bool jsFCellObject_Delete(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, sii_bool *out_result);
sii_bool jsFCellObject_AddProperty(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, jsFValue in_value);
sii_bool jsFCellObject_AddPropertyProgressive(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, SII_ROM jsFNativeFunctionProc *in_getter_proc_array, SII_ROM jsFNativeFunctionProc *in_setter_proc_array, sii_int in_flag);
sii_bool jsFCellObject_AddNativeMethod(jsFCellObject *self, jsFState *in_js, sii_int in_ident_id, jsFNativeFunctionProc in_proc, sii_int in_len_prop);
sii_bool jsFCellObject_AddProgressiveMethod(jsFCellObject *self, jsFState *in_js, sii_int in_ident_id, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_len_prop);
sii_bool jsFCellObject_BelongsToClass(jsFCellObject *self, SII_ROM jsFObjectClass *in_class);
sii_bool jsFValueObject__BooleanValueOf(jsFValue self);
jsFValue jsFValueObject__ToObject(jsFValue self, jsFState *in_js);
void jsFCellObject__Tidy(jsFCell *self, jsFGlobalState *in_gs);
void jsFCellObject__Mark(jsFCell *self, jsFGlobalState *in_gs);
sii_int jsFCellObject__CountChildCells(jsFCell *self);
jsFCell **jsFCellObject__GetNthField(jsFCell *self, sii_int in_n);
jsFPropertyRef_EError jsFCellObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
jsFPropertyRef_EError jsFCellObject__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
sii_bool jsFCellObject__DefaultValue(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFCellObject__InitialPrototype(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellObject__EnumerateExtraPropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset);
#ifdef SII_CONFIG_DEBUG
SII_ROM jsFCellObject_vtbl *jsFCellObject_v(jsFCellObject *self);
void jsFCellObject_Tidy(jsFCellObject *self, jsFGlobalState *in_gs);
void jsFCellObject_Mark(jsFCellObject *self, jsFGlobalState *in_gs);
void jsFCellObject_MarkPR(jsFCellObject *self);
jsFPropertyRef_EError jsFCellObject_GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
jsFPropertyRef_EError jsFCellObject_GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
sii_bool jsFCellObject_ImplementsConstruct(jsFCellObject *self);
sii_bool jsFCellObject_Construct(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
sii_bool jsFCellObject_ImplementsCall(jsFCellObject *self);
sii_bool jsFCellObject_Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
jsFState_EError jsFCellObject_ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx);
jsFObjectClass *jsFCellObject_ObjectClass(jsFCellObject *self);
sii_bool jsFCellObject_DefaultValue(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFCellObject_InitialPrototype(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellObject_EnumerateExtraPropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset);
void jsFCellObject_DeleteProperty(jsFCellObject *self, sii_int in_index);
sii_bool jsFCellObject_AddPropertyObject(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, jsFCellObject *in_object);
sii_bool jsFCellObject_AddPropertyNumberInt(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, sii_int in_n);
sii_bool jsFCellObject_AddPropertyBoolean(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, sii_bool in_b);
sii_bool jsFCellObject_AddPropertyString(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, jsFCellString *in_s);
sii_int jsFCellObject_FindPropertyIndex(jsFCellObject *self, jsFCellString *in_name);
jsFProperty *jsFCellObject_FindProperty(jsFCellObject *self, jsFCellString *in_name, sii_int *out_index);
jsFProperty * jsFCellObject_PeekPropertyByIndex(jsFCellObject *self, sii_int in_index);
jsFValue jsFCellObject_GetByPropertyIndex(jsFCellObject *self, sii_int in_index);
void jsFCellObject_PutByPropertyIndex(jsFCellObject *self, sii_int in_index, jsFValue in_value);
void jsFCellObject_InvalidateLayoutInfo(jsFCellObject *self);
#else
#define jsFCellObject_v(self) jsFCellObject_v_(self)
#define jsFCellObject_Tidy(self, gs) jsFCellObject_Tidy_(self, gs)
#define jsFCellObject_Mark(self, gs) jsFCellObject_Mark_(self, gs)
#define jsFCellObject_MarkPR(self) jsFCellObject_MarkPR_(self)
#define jsFCellObject_GetOwnRef(self, js, propname, ownpropref) jsFCellObject_GetOwnRef_(self, js, propname, ownpropref)
#define jsFCellObject_GetOwnRefK(self, js, propname, ownpropref) jsFCellObject_GetOwnRefK_(self, js, propname, ownpropref)
#define jsFCellObject_ImplementsConstruct(self) jsFCellObject_ImplementsConstruct_(self)
#define jsFCellObject_Construct(self, js, nargs) jsFCellObject_Construct_(self, js, nargs)
#define jsFCellObject_ImplementsCall(self) jsFCellObject_ImplementsCall_(self)
#define jsFCellObject_Call(self, js, nargs) jsFCellObject_Call_(self, js, nargs)
#define jsFCellObject_ExecProgress(self, js, ctx) jsFCellObject_ExecProgress_(self, js, ctx)
#define jsFCellObject_ObjectClass(self) jsFCellObject_ObjectClass_(self)
#define jsFCellObject_DefaultValue(self, js) jsFCellObject_DefaultValue_(self, js)
#define jsFCellObject_InitialPrototype(self, js) jsFCellObject_InitialPrototype_(self, js)
#define jsFCellObject_EnumerateExtraPropertyName(self, js, property_nameset) jsFCellObject_EnumerateExtraPropertyName_(self, js, property_nameset)
#define jsFCellObject_DeleteProperty(self, prop) jsFCellObject_DeleteProperty_(self, prop)
#define jsFCellObject_AddPropertyObject(self, js, name, flag, o) jsFCellObject_AddPropertyObject_(self, js, name, flag, o)
#define jsFCellObject_AddPropertyNumberInt(self, js, name, flag, n) jsFCellObject_AddPropertyNumberInt_(self, js, name, flag, n)
#define jsFCellObject_AddPropertyBoolean(self, js, name, flag, b) jsFCellObject_AddPropertyBoolean_(self, js, name, flag, b)
#define jsFCellObject_AddPropertyString(self, js, name, flag, s) jsFCellObject_AddPropertyString_(self, js, name, flag, s)
#define jsFCellObject_FindPropertyIndex(self, name) jsFCellObject_FindPropertyIndex_(self, name)
#define jsFCellObject_FindProperty(self, name, index) jsFCellObject_FindProperty_(self, name, index)
#define jsFCellObject_PeekPropertyByIndex(self, index) jsFCellObject_PeekPropertyByIndex_(self, index)
#define jsFCellObject_GetByPropertyIndex(self, index) jsFCellObject_GetByPropertyIndex_(self, index)
#define jsFCellObject_PutByPropertyIndex(self, index, value) jsFCellObject_PutByPropertyIndex_(self, index, value)
#define jsFCellObject_InvalidateLayoutInfo(self) jsFCellObject_InvalidateLayoutInfo_(self)
#endif
/* }}} */

extern SII_ROM jsFObjectClass jsFCellObject_gClass;
extern SII_ROM jsFObjectClass jsFCellVariable_gClass;
extern SII_ROM jsFObjectClass jsFCellGlobal_gClass;
extern SII_ROM jsFObjectClass jsFCellLocal_gClass;
extern SII_ROM jsFObjectClass jsFCellArgument_gClass;
extern SII_ROM jsFObjectClass jsFCellObjectObject_gClass;
extern SII_ROM jsFObjectClass jsFCellDateObject_gClass;
extern SII_ROM jsFObjectClass jsFCellRegExpObject_gClass;
extern SII_ROM jsFObjectClass jsFCellStringObject_gClass;
extern SII_ROM jsFObjectClass jsFCellBooleanObject_gClass;
extern SII_ROM jsFObjectClass jsFCellNumberObject_gClass;
extern SII_ROM jsFObjectClass jsFCellErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellEvalErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellRangeErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellRefErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellSyntaxErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellTypeErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellURIErrorObject_gClass;
extern SII_ROM jsFObjectClass jsFCellArrayObject_gClass;
extern SII_ROM jsFObjectClass jsFCellFunction_gClass;
extern SII_ROM jsFObjectClass jsFCellFunctionLambda_gClass;
extern SII_ROM jsFObjectClass jsFCellFunctionNative_gClass;
extern SII_ROM jsFObjectClass jsFCellFunctionProgressive_gClass;
extern SII_ROM jsFObjectClass jsFCellFunctionProgressiveF_gClass;

#define jsFCellObject_MatchesClass_(self, in_class) (jsFCellObject_ObjectClass(self) == (in_class))
#define jsFValue_MatchesClass_(self, in_class) (jsFValue_IsObject(self) && jsFCellObject_MatchesClass(jsFValue_GetObject(self), in_class))
#define jsFValue_BelongsToClass_(self, in_class) (jsFValue_IsObject(self) && jsFCellObject_BelongsToClass(jsFValue_GetObject(self), (in_class)))

#define jsFCellObject_BelongsToVariableClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellVariable_gClass)
#define jsFValue_BelongsToVariableClass_(self) jsFValue_BelongsToClass(self, &jsFCellVariable_gClass)
#define jsFCellObject_BelongsToGlobalClass_(self) jsFCellObject_MatchesClass(self, &jsFCellGlobal_gClass)
#define jsFValue_BelongsToGlobalClass_(self) jsFValue_MatchesClass(self, &jsFCellGlobal_gClass)
#define jsFCellObject_BelongsToLocalClass_(self) jsFCellObject_MatchesClass(self, &jsFCellLocal_gClass)
#define jsFValue_BelongsToLocalClass_(self) jsFValue_MatchesClass(self, &jsFCellLocal_gClass)

#define jsFCellObject_BelongsToFunctionClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellFunction_gClass)
#define jsFValue_BelongsToFunctionClass_(self) jsFValue_BelongsToClass(self, &jsFCellFunction_gClass)
#define jsFCellObject_BelongsToFunctionLambdaClass_(self) jsFCellObject_MatchesClass(self, &jsFCellFunctionLambda_gClass)
#define jsFValue_BelongsToFunctionLambdaClass_(self) jsFValue_MatchesClass(self, &jsFCellFunctionLambda_gClass)
#define jsFCellObject_BelongsToFunctionNativeClass_(self) jsFCellObject_MatchesClass(self, &jsFCellFunctionNative_gClass)
#define jsFValue_BelongsToFunctionNativeClass_(self) jsFValue_MatchesClass(self, &jsFCellFunctionNative_gClass)
#define jsFCellObject_BelongsToFunctionProgressiveClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellFunctionProgressive_gClass)
#define jsFValue_BelongsToFunctionProgressiveClass_(self) jsFValue_BelongsToClass(self, &jsFCellFunctionProgressive_gClass)
#define jsFCellObject_BelongsToFunctionProgressiveFClass_(self) jsFCellObject_MatchesClass(self, &jsFCellFunctionProgressiveF_gClass)
#define jsFValue_BelongsToFunctionProgressiveFClass_(self) jsFValue_MatchesClass(self, &jsFCellFunctionProgressiveF_gClass)

#define jsFCellObject_BelongsToArgumentClass_(self) jsFCellObject_MatchesClass(self, &jsFCellArgument_gClass)
#define jsFValue_BelongsToArgumentClass_(self) jsFValue_MatchesClass(self, &jsFCellArgument_gClass)
#define jsFCellObject_BelongsToObjectClass_(self) jsFCellObject_MatchesClass(self, &jsFCellObjectObject_gClass)
#define jsFValue_BelongsToObjectClass_(self) jsFValue_MatchesClass(self, &jsFCellObjectObject_gClass)
#define jsFCellObject_BelongsToDateClass_(self) jsFCellObject_MatchesClass(self, &jsFCellDateObject_gClass)
#define jsFValue_BelongsToDateClass_(self) jsFValue_MatchesClass(self, &jsFCellDateObject_gClass)
#define jsFCellObject_BelongsToRegExpClass_(self) jsFCellObject_MatchesClass(self, &jsFCellRegExpObject_gClass)
#define jsFValue_BelongsToRegExpClass_(self) jsFValue_MatchesClass(self, &jsFCellRegExpObject_gClass)
#define jsFCellObject_BelongsToStringClass_(self) jsFCellObject_MatchesClass(self, &jsFCellStringObject_gClass)
#define jsFValue_BelongsToStringClass_(self) jsFValue_MatchesClass(self, &jsFCellStringObject_gClass)
#define jsFCellObject_BelongsToBooleanClass_(self) jsFCellObject_MatchesClass(self, &jsFCellBooleanObject_gClass)
#define jsFValue_BelongsToBooleanClass_(self) jsFValue_MatchesClass(self, &jsFCellBooleanObject_gClass)
#define jsFCellObject_BelongsToNumberClass_(self) jsFCellObject_MatchesClass(self, &jsFCellNumberObject_gClass)
#define jsFValue_BelongsToNumberClass_(self) jsFValue_MatchesClass(self, &jsFCellNumberObject_gClass)
#define jsFCellObject_BelongsToErrorClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellErrorObject_gClass)
#define jsFValue_BelongsToErrorClass_(self) jsFValue_BelongsToClass(self, &jsFCellErrorObject_gClass)
#define jsFCellObject_BelongsToEvalErrorClass_(self) jsFCellObject_MatchesClass(self, &jsFCellEvalErrorObject_gClass)
#define jsFValue_BelongsToEvalErrorClass_(self) jsFValue_MatchesClass(self, &jsFCellEvalErrorObject_gClass)
#define jsFCellObject_BelongsToRangeErrorClass_(self) jsFCellObject_MatchesClass(self, &jsFCellRangeErrorObject_gClass)
#define jsFValue_BelongsToRangeErrorClass_(self) jsFValue_MatchesClass(self, &jsFCellRangeErrorObject_gClass)
#define jsFCellObject_BelongsToRefErrorClass_(self) jsFCellObject_MatchesClass(self, &jsFCellRefErrorObject_gClass)
#define jsFValue_BelongsToRefErrorClass_(self) jsFValue_MatchesClass(self, &jsFCellRefErrorObject_gClass)
#define jsFCellObject_BelongsToSyntaxErrorClass_(self) jsFCellObject_MatchesClass(self, &jsFCellSyntaxErrorObject_gClass)
#define jsFValue_BelongsToSyntaxErrorClass_(self) jsFValue_MatchesClass(self, &jsFCellSyntaxErrorObject_gClass)
#define jsFCellObject_BelongsToTypeErrorClass_(self) jsFCellObject_MatchesClass(self, &jsFCellTypeErrorObject_gClass)
#define jsFValue_BelongsToTypeErrorClass_(self) jsFValue_MatchesClass(self, &jsFCellTypeErrorObject_gClass)
#define jsFCellObject_BelongsToURIErrorClass_(self) jsFCellObject_MatchesClass(self, &jsFCellURIErrorObject_gClass)
#define jsFValue_BelongsToURIErrorClass_(self) jsFValue_MatchesClass(self, &jsFCellURIErrorObject_gClass)
#define jsFCellObject_BelongsToArrayClass_(self) jsFCellObject_MatchesClass(self, &jsFCellArrayObject_gClass)
#define jsFValue_BelongsToArrayClass_(self) jsFValue_MatchesClass(self, &jsFCellArrayObject_gClass)
/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellObject_MatchesClass(jsFCellObject *self, SII_ROM jsFObjectClass *in_class);
sii_bool jsFValue_MatchesClass(jsFValue self, SII_ROM jsFObjectClass *in_class);
sii_bool jsFValue_BelongsToClass(jsFValue self, SII_ROM jsFObjectClass *in_class);

sii_bool jsFCellObject_BelongsToVariableClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToVariableClass(jsFValue self);
sii_bool jsFCellObject_BelongsToGlobalClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToGlobalClass(jsFValue self);
sii_bool jsFCellObject_BelongsToLocalClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToLocalClass(jsFValue self);

sii_bool jsFCellObject_BelongsToFunctionClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToFunctionClass(jsFValue self);
sii_bool jsFCellObject_BelongsToFunctionLambdaClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToFunctionLambdaClass(jsFValue self);
sii_bool jsFCellObject_BelongsToFunctionNativeClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToFunctionNativeClass(jsFValue self);
sii_bool jsFCellObject_BelongsToFunctionProgressiveClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToFunctionProgressiveClass(jsFValue self);
sii_bool jsFCellObject_BelongsToFunctionProgressiveFClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToFunctionProgressiveFClass(jsFValue self);

sii_bool jsFCellObject_BelongsToArgumentClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToArgumentClass(jsFValue self);
sii_bool jsFCellObject_BelongsToObjectClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToObjectClass(jsFValue self);
sii_bool jsFCellObject_BelongsToDateClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToDateClass(jsFValue self);
sii_bool jsFCellObject_BelongsToRegExpClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToRegExpClass(jsFValue self);
sii_bool jsFCellObject_BelongsToStringClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToStringClass(jsFValue self);
sii_bool jsFCellObject_BelongsToBooleanClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToBooleanClass(jsFValue self);
sii_bool jsFCellObject_BelongsToNumberClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToNumberClass(jsFValue self);
sii_bool jsFCellObject_BelongsToErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToEvalErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToEvalErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToRangeErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToRangeErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToRefErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToRefErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToSyntaxErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToSyntaxErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToTypeErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToTypeErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToURIErrorClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToURIErrorClass(jsFValue self);
sii_bool jsFCellObject_BelongsToArrayClass(jsFCellObject *self);
sii_bool jsFValue_BelongsToArrayClass(jsFValue self);
#else
#define jsFCellObject_MatchesClass(self, in_class) jsFCellObject_MatchesClass_(self, in_class)
#define jsFValue_MatchesClass(self, in_class) jsFValue_MatchesClass_(self, in_class)
#define jsFValue_BelongsToClass(self, in_class) jsFValue_BelongsToClass_(self, in_class)

#define jsFCellObject_BelongsToVariableClass(self) jsFCellObject_BelongsToVariableClass_(self)
#define jsFValue_BelongsToVariableClass(self) jsFValue_BelongsToVariableClass_(self)
#define jsFCellObject_BelongsToGlobalClass(self) jsFCellObject_BelongsToGlobalClass_(self)
#define jsFValue_BelongsToGlobalClass(self) jsFValue_BelongsToGlobalClass_(self)
#define jsFCellObject_BelongsToLocalClass(self) jsFCellObject_BelongsToLocalClass_(self)
#define jsFValue_BelongsToLocalClass(self) jsFValue_BelongsToLocalClass_(self)

#define jsFCellObject_BelongsToFunctionClass(self) jsFCellObject_BelongsToFunctionClass_(self)
#define jsFValue_BelongsToFunctionClass(self) jsFValue_BelongsToFunctionClass_(self)
#define jsFCellObject_BelongsToFunctionLambdaClass(self) jsFCellObject_BelongsToFunctionLambdaClass_(self)
#define jsFValue_BelongsToFunctionLambdaClass(self) jsFValue_BelongsToFunctionLambdaClass_(self)
#define jsFCellObject_BelongsToFunctionNativeClass(self) jsFCellObject_BelongsToFunctionNativeClass_(self)
#define jsFValue_BelongsToFunctionNativeClass(self) jsFValue_BelongsToFunctionNativeClass_(self)
#define jsFCellObject_BelongsToFunctionProgressiveClass(self) jsFCellObject_BelongsToFunctionProgressiveClass_(self)
#define jsFValue_BelongsToFunctionProgressiveClass(self) jsFValue_BelongsToFunctionProgressiveClass_(self)
#define jsFCellObject_BelongsToFunctionProgressiveFClass(self) jsFCellObject_BelongsToFunctionProgressiveFClass_(self)
#define jsFValue_BelongsToFunctionProgressiveFClass(self) jsFValue_BelongsToFunctionProgressiveFClass_(self)

#define jsFCellObject_BelongsToArgumentClass(self) jsFCellObject_BelongsToArgumentClass_(self)
#define jsFValue_BelongsToArgumentClass(self) jsFValue_BelongsToArgumentClass_(self)
#define jsFCellObject_BelongsToObjectClass(self) jsFCellObject_BelongsToObjectClass_(self)
#define jsFValue_BelongsToObjectClass(self) jsFValue_BelongsToObjectClass_(self)
#define jsFCellObject_BelongsToDateClass(self) jsFCellObject_BelongsToDateClass_(self)
#define jsFValue_BelongsToDateClass(self) jsFValue_BelongsToDateClass_(self)
#define jsFCellObject_BelongsToRegExpClass(self) jsFCellObject_BelongsToRegExpClass_(self)
#define jsFValue_BelongsToRegExpClass(self) jsFValue_BelongsToRegExpClass_(self)
#define jsFCellObject_BelongsToStringClass(self) jsFCellObject_BelongsToStringClass_(self)
#define jsFValue_BelongsToStringClass(self) jsFValue_BelongsToStringClass_(self)
#define jsFCellObject_BelongsToBooleanClass(self) jsFCellObject_BelongsToBooleanClass_(self)
#define jsFValue_BelongsToBooleanClass(self) jsFValue_BelongsToBooleanClass_(self)
#define jsFCellObject_BelongsToNumberClass(self) jsFCellObject_BelongsToNumberClass_(self)
#define jsFValue_BelongsToNumberClass(self) jsFValue_BelongsToNumberClass_(self)
#define jsFCellObject_BelongsToErrorClass(self) jsFCellObject_BelongsToErrorClass_(self)
#define jsFValue_BelongsToErrorClass(self) jsFValue_BelongsToErrorClass_(self)
#define jsFCellObject_BelongsToEvalErrorClass(self) jsFCellObject_BelongsToEvalErrorClass_(self)
#define jsFValue_BelongsToEvalErrorClass(self) jsFValue_BelongsToEvalErrorClass_(self)
#define jsFCellObject_BelongsToRangeErrorClass(self) jsFCellObject_BelongsToRangeErrorClass_(self)
#define jsFValue_BelongsToRangeErrorClass(self) jsFValue_BelongsToRangeErrorClass_(self)
#define jsFCellObject_BelongsToRefErrorClass(self) jsFCellObject_BelongsToRefErrorClass_(self)
#define jsFValue_BelongsToRefErrorClass(self) jsFValue_BelongsToRefErrorClass_(self)
#define jsFCellObject_BelongsToSyntaxErrorClass(self) jsFCellObject_BelongsToSyntaxErrorClass_(self)
#define jsFValue_BelongsToSyntaxErrorClass(self) jsFValue_BelongsToSyntaxErrorClass_(self)
#define jsFCellObject_BelongsToTypeErrorClass(self) jsFCellObject_BelongsToTypeErrorClass_(self)
#define jsFValue_BelongsToTypeErrorClass(self) jsFValue_BelongsToTypeErrorClass_(self)
#define jsFCellObject_BelongsToURIErrorClass(self) jsFCellObject_BelongsToURIErrorClass_(self)
#define jsFValue_BelongsToURIErrorClass(self) jsFValue_BelongsToURIErrorClass_(self)
#define jsFCellObject_BelongsToArrayClass(self) jsFCellObject_BelongsToArrayClass_(self)
#define jsFValue_BelongsToArrayClass(self) jsFValue_BelongsToArrayClass_(self)
#endif
/* }}} */

/* gc cell (function object) */

#define jsFCellFunction_EXTRA_STACK_ITEMS 16

struct jsFCellFunction_vtbl_ {
    jsFCellObject_vtbl b;
    jsFCellObject *(*initialPrototypeProperty)(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag);
};
typedef struct jsFCellFunction_vtbl_ jsFCellFunction_vtbl;

struct jsFCellFunction_ {
    jsFCellObject b;
    jsFValue fPrototypeProperty;
    sii_int fPrototypePropertyFlag;
    jsFValue fLengthProperty;
    jsFLayoutInfo *fRootLayoutInfo;
};

#define jsFCellFunction__ValueVTable jsFCellObject__ValueVTable
#define jsFCellFunction__Tidy jsFCellObject__Tidy
#define jsFCellFunction__DefaultValue jsFCellObject__DefaultValue
#define jsFCellFunction__Construct jsFCellObject__Construct
#define jsFCellFunction__Call jsFCellObject__Call
#define jsFCellFunction__ExecProgress jsFCellObject__ExecProgress
#define jsFCellFunction__InitialPrototype jsFCellObject__InitialPrototype

#define jsFCellFunction_v_(self) sii_down_cast(SII_ROM jsFCellFunction_vtbl *, (self)->b.b.v)
#define jsFCellFunction_InitialPrototypeProperty_(self, js, flagp) ((*jsFCellFunction_v(self)->initialPrototypeProperty)((self), (js), (flagp)))

/* {{{ */
jsFCellObject *jsFCellFunction__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag);
void jsFCellFunction__Mark(jsFCell *self, jsFGlobalState *in_gs);
sii_int jsFCellFunction__CountChildCells(jsFCell *self);
jsFCell **jsFCellFunction__GetNthField(jsFCell *self, sii_int in_n);
jsFPropertyRef_EError jsFCellFunction__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
jsFPropertyRef_EError jsFCellFunction__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
sii_bool jsFCellFunction__EnumerateExtraPropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset);
sii_bool jsFCellFunction_AddDelayedPrototypeProperty(jsFCellFunction *self, jsFState *in_js);
sii_bool jsFCellFunction_IsApplicableToString(jsFCellObject *self);
sii_bool jsFCellFunction_IsApplicableToNumber(jsFCellObject *self);
#ifdef SII_CONFIG_DEBUG
SII_ROM jsFCellFunction_vtbl *jsFCellFunction_v(jsFCellFunction *self);
jsFCellObject *jsFCellFunction_InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag);
#else
#define jsFCellFunction_v(self) jsFCellFunction_v_(self)
#define jsFCellFunction_InitialPrototypeProperty(self, js, flagp) jsFCellFunction_InitialPrototypeProperty_(self, js, flagp)
#endif
/* }}} */

struct jsFFunctionScopeChain_ {
    sii_int fCurrentLength;
#ifdef SII_CONFIG_DEBUG
    sii_int fBufferSize;
#endif
    jsFCellObject *fBuffer[1]; /* It's variable length */
};
typedef struct jsFFunctionScopeChain_ jsFFunctionScopeChain;

struct jsFFunctionScopeChainIter_ {
    sii_int fIndex;
};
typedef struct jsFFunctionScopeChainIter_ jsFFunctionScopeChainIter;

struct jsFCellFunctionLambda_ {
    jsFCellFunction b;
    jsFCellLambda *fLambda;
    jsFFunctionScopeChain *fFunctionScopeChain;
    jsFFunctionScopeChain *fExtraFunctionScopeChain;
    jsFCellObject *fGlobalObjectOfDeclaredState;
};

#define jsFCellFunctionLambda_InertizeFunctionScopeChain_(self) { (self)->fFunctionScopeChain = sii_nil; }
#define jsFCellFunctionLambda_Constant_(self, k) jsFWormTable_GetAt(&sii_down_cast(jsFCellFunctionLambda *, (self))->fLambda->fConstantTable, (k))
#define jsFCellFunctionLambda_AppendToFunctionScopeChain_(self, o) ((self)->fFunctionScopeChain->fBuffer[(self)->fFunctionScopeChain->fCurrentLength++] = (o), sii_true)
#define jsFCellFunctionLambda_IterHeadFunctionScopeChain_(self, iter) ((void)((iter)->fIndex = 0))
#define jsFCellFunctionLambda_IterValidFunctionScopeChain_(self, iter) ((self)->fFunctionScopeChain && (iter)->fIndex < (self)->fFunctionScopeChain->fCurrentLength)
#define jsFCellFunctionLambda_IterPeekFunctionScopeChain_(self, iter) ((self)->fFunctionScopeChain->fBuffer[(iter)->fIndex])
#define jsFCellFunctionLambda_IterNextFunctionScopeChain_(self, iter) ((void)(++(iter)->fIndex))
#define jsFCellFunctionLambda_InertizeExtraFunctionScopeChain_(self) { (self)->fExtraFunctionScopeChain = sii_nil; }
#define jsFCellFunctionLambda_Constant_(self, k) jsFWormTable_GetAt(&sii_down_cast(jsFCellFunctionLambda *, (self))->fLambda->fConstantTable, (k))
#define jsFCellFunctionLambda_AppendToExtraFunctionScopeChain_(self, o) ((self)->fExtraFunctionScopeChain->fBuffer[(self)->fExtraFunctionScopeChain->fCurrentLength++] = (o), sii_true)
#define jsFCellFunctionLambda_IterHeadExtraFunctionScopeChain_(self, iter) ((void)((iter)->fIndex = 0))
#define jsFCellFunctionLambda_IterValidExtraFunctionScopeChain_(self, iter) ((self)->fExtraFunctionScopeChain && (iter)->fIndex < (self)->fExtraFunctionScopeChain->fCurrentLength)
#define jsFCellFunctionLambda_IterPeekExtraFunctionScopeChain_(self, iter) ((self)->fExtraFunctionScopeChain->fBuffer[(iter)->fIndex])
#define jsFCellFunctionLambda_IterNextExtraFunctionScopeChain_(self, iter) ((void)(++(iter)->fIndex))

/* {{{ */
jsFState_EError jsFCellFunctionLambda__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx);
jsFCellObject *jsFState_NewCellFunctionLambda(jsFState *self, jsFCellLambda *in_lambda);
sii_bool jsFCellFunctionLambda_EnsureFunctionScopeChainCapacity(jsFCellFunctionLambda *self, jsFState *in_js, sii_int in_n);
sii_bool jsFCellFunctionLambda_EnsureExtraFunctionScopeChainCapacity(jsFCellFunctionLambda *self, jsFState *in_js, sii_int in_n);
#ifdef SII_CONFIG_DEBUG
void jsFCellFunctionLambda_InertizeFunctionScopeChain(jsFCellFunctionLambda *self);
jsFValue jsFCellFunctionLambda_Constant(jsFCellObject *self, sii_int in_k);
sii_bool jsFCellFunctionLambda_AppendToFunctionScopeChain(jsFCellFunctionLambda *self, jsFCellObject *in_object);
void jsFCellFunctionLambda_IterHeadFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *out_iter);
sii_bool jsFCellFunctionLambda_IterValidFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *in_iter);
jsFCellObject *jsFCellFunctionLambda_IterPeekFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *in_iter);
void jsFCellFunctionLambda_IterNextFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *inout_iter);
void jsFCellFunctionLambda_InertizeExtraFunctionScopeChain(jsFCellFunctionLambda *self);
sii_bool jsFCellFunctionLambda_AppendToExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFCellObject *in_object);
void jsFCellFunctionLambda_IterHeadExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *out_iter);
sii_bool jsFCellFunctionLambda_IterValidExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *in_iter);
jsFCellObject *jsFCellFunctionLambda_IterPeekExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *in_iter);
void jsFCellFunctionLambda_IterNextExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *inout_iter);
#else
#define jsFCellFunctionLambda_InertizeFunctionScopeChain(self) jsFCellFunctionLambda_InertizeFunctionScopeChain_(self)
#define jsFCellFunctionLambda_Constant(self, k) jsFCellFunctionLambda_Constant_(self, k)
#define jsFCellFunctionLambda_AppendToFunctionScopeChain(self, o) jsFCellFunctionLambda_AppendToFunctionScopeChain_(self, o)
#define jsFCellFunctionLambda_IterHeadFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterHeadFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_IterValidFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterValidFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_IterPeekFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterPeekFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_IterNextFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterNextFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_InertizeExtraFunctionScopeChain(self) jsFCellFunctionLambda_InertizeExtraFunctionScopeChain_(self)
#define jsFCellFunctionLambda_Constant(self, k) jsFCellFunctionLambda_Constant_(self, k)
#define jsFCellFunctionLambda_AppendToExtraFunctionScopeChain(self, o) jsFCellFunctionLambda_AppendToExtraFunctionScopeChain_(self, o)
#define jsFCellFunctionLambda_IterHeadExtraFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterHeadExtraFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_IterValidExtraFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterValidExtraFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_IterPeekExtraFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterPeekExtraFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_IterNextExtraFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterNextExtraFunctionScopeChain_(self, iter)
#endif
/* }}} */

struct jsFCellFunctionNative_ {
    jsFCellFunction b;
    jsFNativeFunctionProc fCallProc;
    jsFNativeFunctionProc fConstructProc;
    sii_int fNameId;
};
typedef struct jsFCellFunctionNative_ jsFCellFunctionNative;

#define jsFCellFunctionNative__ValueVTable jsFCellFunction__ValueVTable
#define jsFCellFunctionNative__Tidy jsFCellFunction__Tidy
#define jsFCellFunctionNative__Mark jsFCellFunction__Mark
#define jsFCellFunctionNative__CountChildCells jsFCellFunction__CountChildCells
#define jsFCellFunctionNative__GetNthField jsFCellFunction__GetNthField
#define jsFCellFunctionNative__GetOwnRef jsFCellFunction__GetOwnRef
#define jsFCellFunctionNative__GetOwnRefK jsFCellFunction__GetOwnRefK
#define jsFCellFunctionNative__DefaultValue jsFCellFunction__DefaultValue
#define jsFCellFunctionNative__ExecProgress jsFCellFunction__ExecProgress
#define jsFCellFunctionNative__InitialPrototypeProperty jsFCellFunction__InitialPrototypeProperty
#define jsFCellFunctionNative__EnumerateExtraPropertyName jsFCellFunction__EnumerateExtraPropertyName

/* {{{ */
sii_bool jsFCellFunctionNative__Construct(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
sii_bool jsFCellFunctionNative__Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
sii_bool jsFCellFunctionNative_Initialize(jsFCellFunctionNative *self, jsFState *in_js, jsFNativeFunctionProc in_call_proc, jsFNativeFunctionProc in_construct_proc, sii_int in_name_id, sii_int in_len_prop);
jsFCellObject *jsFState_NewCellFunctionNative(jsFState *self, jsFNativeFunctionProc in_call_proc, jsFNativeFunctionProc in_construct_proc, sii_int in_name_id, sii_int in_len_prop);
/* }}} */

struct jsFCellFunctionProgressive_ {
    jsFCellFunction b;
    SII_ROM jsFNativeFunctionProc *fCallProcArray;
    SII_ROM jsFNativeFunctionProc *fConstructProcArray;
    sii_int fNameId;
};
typedef struct jsFCellFunctionProgressive_ jsFCellFunctionProgressive;

#define jsFCellFunctionProgressive__ValueVTable jsFCellFunction__ValueVTable
#define jsFCellFunctionProgressive__Tidy jsFCellFunction__Tidy
#define jsFCellFunctionProgressive__Mark jsFCellFunction__Mark
#define jsFCellFunctionProgressive__CountChildCells jsFCellFunction__CountChildCells
#define jsFCellFunctionProgressive__GetNthField jsFCellFunction__GetNthField
#define jsFCellFunctionProgressive__GetOwnRef jsFCellFunction__GetOwnRef
#define jsFCellFunctionProgressive__GetOwnRefK jsFCellFunction__GetOwnRefK
#define jsFCellFunctionProgressive__DefaultValue jsFCellFunction__DefaultValue
#define jsFCellFunctionProgressive__InitialPrototypeProperty jsFCellFunction__InitialPrototypeProperty
#define jsFCellFunctionProgressive__EnumerateExtraPropertyName jsFCellFunction__EnumerateExtraPropertyName

/* {{{ */
sii_bool jsFCellFunctionProgressive__Construct(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
sii_bool jsFCellFunctionProgressive__Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
jsFState_EError jsFCellFunctionProgressive__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx);
jsFCellObject *jsFCellFunctionProgressive__InitialPrototype(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellFunctionProgressive_Initialize(jsFCellFunctionProgressive *self, jsFState *in_js, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop);
jsFCellObject *jsFState_NewCellFunctionProgressive(jsFState *self, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop);
jsFCellObject *jsFState_NewCellFunctionProgressiveInternal(jsFState *self, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop);
/* }}} */

struct jsFCellFunctionProgressiveF_ {
    jsFCellFunctionProgressive b;
    jsFNativeFunctionProc fFinalizerOnException;
};
typedef struct jsFCellFunctionProgressiveF_ jsFCellFunctionProgressiveF;

/* {{{ */
#ifdef SII_CONFIG_LOOM
sii_bool jsFCellFunctionProgressiveF_Initialize(jsFCellFunctionProgressiveF *self, jsFState *in_js, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop, jsFNativeFunctionProc in_finalizer_on_exception);
#endif
jsFCellObject *jsFState_NewCellFunctionProgressiveF(jsFState *self, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop, jsFNativeFunctionProc in_finalizer_on_exception);
/* }}} */

jsFCellObject *jsFState_NewCellEvalFunc(jsFState *self);

struct jsFCellVariable_ {
    jsFCellObject b;
};
typedef struct jsFCellVariable_ jsFCellVariable;

/* {{{ */
jsFPropertyRef_EError jsFCellVariable__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
jsFPropertyRef_EError jsFCellVariable__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
/* }}} */

/* gc cell (global object) */

struct jsFCellGlobal_ {
    jsFCellVariable b;
    sii_opaque fNativeObject;
    sii_opaque fUserData;
};
typedef struct jsFCellGlobal_ jsFCellGlobal;

/* {{{ */
jsFCellObject *jsFState_NewCellGlobal(jsFState *self);
sii_bool jsFCellGlobal_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
void jsFCellGlobal_SetUserData(jsFCellGlobal *self, sii_opaque in_data);
sii_opaque jsFCellGlobal_PeekUserData(jsFCellGlobal *self);
void jsFCellGlobal_SetNativeObject(jsFCellGlobal *self, sii_opaque in_native_obj);
sii_opaque jsFCellGlobal_PeekNativeObject(jsFCellGlobal *self);
/* }}} */


/* gc cell ('arguments' object) */

struct jsFCellArgument_ {
    jsFCellObject b;
    sii_int fNArgs;
    sii_int fTargetContextIndex; /* Used to access to the stack. */
    jsFCellObject *fVariableObject;  /* Formal parameters are on the stack if this is null. */
};

#define jsFCellArgument_GetTargetContext_(self, js) (jsFState_GetContextByContextIndex(js, (self)->fTargetContextIndex))
#define jsFCellArgument_GetAt_(self, js, i) (((self)->fVariableObject)? jsFCellObject_GetByPropertyIndex((self)->fVariableObject, (i)): jsFState_GetContextRegister(js, jsFCellArgument_GetTargetContext(self, js), (i) + jsFLocalVarSpecTable_ACTIVATION_OBJECT_OFFSET)) /* Ugh!: DIRTY DIRTY DIRTY */
#define jsFCellArgument_SetAt_(self, js, i, v) (((self)->fVariableObject)? jsFCellObject_PutByPropertyIndex((self)->fVariableObject, (i), (v)): jsFState_SetContextRegister(js, jsFCellArgument_GetTargetContext(self, js), (i) + jsFLocalVarSpecTable_ACTIVATION_OBJECT_OFFSET, (v))) /* Ugh!: DIRTY DIRTY DIRTY */

/* {{{ */
jsFCellObject *jsFState_NewCellArgument(jsFState *self);
#ifdef SII_CONFIG_DEBUG
jsFExecContext *jsFCellArgument_GetTargetContext(jsFCellArgument *self, jsFState *in_js);
jsFValue jsFCellArgument_GetAt(jsFCellArgument *self, jsFState *in_js, sii_int in_i);
void jsFCellArgument_SetAt(jsFCellArgument *self, jsFState *in_js, sii_int in_i, jsFValue in_value);
#else
#define jsFCellArgument_GetTargetContext(self, js) jsFCellArgument_GetTargetContext_(self, js)
#define jsFCellArgument_GetAt(self, js, i) jsFCellArgument_GetAt_(self, js, i)
#define jsFCellArgument_SetAt(self, js, i, v) jsFCellArgument_SetAt_(self, js, i, v)
#endif
/* }}} */


/* gc cell (local variable objects) */

struct jsFCellLocal_ {
    jsFCellVariable b;
    jsFState *fOwnerState;
    sii_int fTargetContextIndex;
};
typedef struct jsFCellLocal_ jsFCellLocal;

#define jsFCellLocal_GetTargetContext_(self) (jsFState_GetContextByContextIndex(self->fOwnerState, (self)->fTargetContextIndex))

/* {{{ */
jsFCellObject *jsFState_NewCellLocal(jsFState *self, jsFExecContext *in_ctx);
jsFValue jsFCellLocal_GetByPropertyIndex(jsFCellLocal *self, sii_int in_index);
void jsFCellLocal_PutByPropertyIndex(jsFCellLocal *self, sii_int in_index, jsFValue in_v);
#ifdef SII_CONFIG_DEBUG
jsFExecContext *jsFCellLocal_GetTargetContext(jsFCellLocal *self);
#else
#define jsFCellLocal_GetTargetContext(self) jsFCellLocal_GetTargetContext_(self)
#endif
/* }}} */

/* gc cell (object property enumerator) */

struct jsFCellObjectPropEnum_ {
    jsFCell b;
    jsFCellObject *fObject;
    jsFStringSet fPropertyNameSet;
    jsFStringSetIter fIter;
};

#define jsFCellObjectPropEnum_IterValid_(self) jsFStringSet_IterValid(&(self)->fPropertyNameSet, &(self)->fIter)
#define jsFCellObjectPropEnum_IterPeek_(self) jsFStringSet_IterPeek(&(self)->fPropertyNameSet, &(self)->fIter)

/* {{{ */
jsFCellObjectPropEnum *jsFState_NewCellObjectPropEnum(jsFState *self, jsFCellObject *in_object);
sii_bool jsFCellObjectPropEnum_IterHead(jsFCellObjectPropEnum *self, jsFState *in_js);
void jsFCellObjectPropEnum_IterNext(jsFCellObjectPropEnum *self, jsFState *in_js);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellObjectPropEnum_IterValid(jsFCellObjectPropEnum *self);
jsFCellString *jsFCellObjectPropEnum_IterPeek(jsFCellObjectPropEnum *self);
#else
#define jsFCellObjectPropEnum_IterValid(self) jsFCellObjectPropEnum_IterValid_(self)
#define jsFCellObjectPropEnum_IterPeek(self) jsFCellObjectPropEnum_IterPeek_(self)
#endif
/* }}} */


/* gc cell (substring array) */

struct jsFCellSubStringArray_ {
    jsFCell b;
    jsFSubStringSet fSubStringSet;
};

/* {{{ */
jsFCellSubStringArray *jsFState_NewCellSubStringArray(jsFState *self);
/* }}} */


/* gc cell ('Math' object) */

struct jsFCellMath_ {
    jsFCellObject b;
};
typedef struct jsFCellMath_ jsFCellMath;

/* {{{ */
jsFCellObject *jsFState_NewCellMath(jsFState *self);
sii_bool jsFCellMath_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */


/* gc cell ('Object') */

struct jsFCellObjectObject_ {
    jsFCellObject b;
};
typedef struct jsFCellObjectObject_ jsFCellObjectObject;

struct jsFCellObjectFunc_ {
    jsFCellFunctionNative b;
};
typedef struct jsFCellObjectFunc_ jsFCellObjectFunc;

struct jsFCellObjectProto_ {
    jsFCellObject b;
};
typedef struct jsFCellObjectProto_ jsFCellObjectProto;

/* {{{ */
jsFCellObject *jsFState_NewCellObjectObject(jsFState *self);
jsFCellObject *jsFState_NewCellObjectFunc(jsFState *self);
jsFCellObject *jsFState_NewCellObjectProto(jsFState *self);
jsFCellObject *jsFCellObjectObject__InitialPrototype(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellObjectFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellObjectProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */


/* gc cell ('Function') */

struct jsFCellFunctionFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellFunctionFunc_ jsFCellFunctionFunc;

struct jsFCellFunctionProto_ {
    jsFCellFunctionNative b;
};
typedef struct jsFCellFunctionProto_ jsFCellFunctionProto;

/* {{{ */
jsFCellObject *jsFState_NewCellFunctionFunc(jsFState *self);
jsFCellObject *jsFState_NewCellFunctionProto(jsFState *self);
jsFCellString *jsFState_NewFunctionExpressionSourceString(jsFState *self, jsFCellString *in_args, jsFCellString *in_body);
sii_bool jsFCellFunctionFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellFunctionProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */


/* gc cell (Array) */
#define jsFCellArrayObject_DENSE_TO_SPARSE_THRESHOLD 1000000

#define jsFDenseArray_CHUNK_HOLDER_SIZE_MIN 2
#define jsFDenseArray_ITEM_PER_CHUNK        8
#define jsFDenseArray_CHUNK_SIZE            (jsFDenseArray_ITEM_PER_CHUNK * sii_sizeof(jsFValue))

#define jsFSparseArray_ITEM_PER_CHUNK 8

#define jsFCellArrayObject_FLAG_DOING_TOSTRING  0x0001
#define jsFCellArrayObject_FLAG_SPARSE          0x0002

#define SII_JS_ARRAYINDEX_MAX (SII_DBL_POW_2_32 - 2)
#define SII_JS_ARRAYLENGTH_MAX (SII_DBL_POW_2_32 - 1)

/* NOTE: ArrayArgument is normalized integer value that is reasonable for array arguments */

struct jsFDenseArrayChunk_ {
    jsFValue fItem[jsFDenseArray_ITEM_PER_CHUNK];
};
typedef struct jsFDenseArrayChunk_ jsFDenseArrayChunk;

struct jsFDenseArray_ {
    jsFDenseArrayChunk **fChunkHolder;
    sii_word fChunkHolderLength;
    sii_word fAllocated;
};
typedef struct jsFDenseArray_ jsFDenseArray;

typedef struct jsFSparseArrayChunk_ jsFSparseArrayChunk;
struct jsFSparseArrayChunk_ {
    sii_word fKey;
    jsFSparseArrayChunk *fLeft;
    jsFSparseArrayChunk *fRight;
    jsFSparseArrayChunk *fNext;
    jsFValue fItems[jsFSparseArray_ITEM_PER_CHUNK];
};

struct jsFSparseArray_ {
    jsFSparseArrayChunk *fTop;
};
typedef struct jsFSparseArray_ jsFSparseArray;

struct jsFCellArrayObject_ {
    jsFCellObject b;
    sii_int fFlag;
    sii_word fLength;
    union {
        jsFDenseArray DenseArray;
        jsFSparseArray SparseArray;
    } u;
};

struct jsFCellArrayFunc_ {
    jsFCellFunctionNative b;
};
typedef struct jsFCellArrayFunc_ jsFCellArrayFunc;

struct jsFCellArrayProto_ {
    jsFCellArrayObject b;
};
typedef struct jsFCellArrayProto_ jsFCellArrayProto;

#define jsFCellArrayObject_IsSparse_(self) ((self)->fFlag & jsFCellArrayObject_FLAG_SPARSE)

/* {{{ */
jsFCellObject *jsFState_NewCellArrayObject(jsFState *self, sii_word in_size);
jsFCellObject *jsFState_NewCellArrayFunc(jsFState *self);
sii_bool jsFCellArrayFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellArrayProto(jsFState *self);
sii_bool jsFCellArrayProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFValue jsFCellArrayObject_GetByIndex(jsFCellObject *self, jsFState *in_js, sii_word in_index);
sii_bool jsFCellArrayObject_PutByIndex(jsFCellObject *self, jsFState *in_js, sii_word in_index, jsFValue in_value);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellArrayObject_IsSparse(jsFCellArrayObject *self);
#else
#define jsFCellArrayObject_IsSparse(self) jsFCellArrayObject_IsSparse_(self)
#endif
/* }}} */

struct jsFCellArrayObjectIter_ {
    sii_word fIndex;
    sii_word fSparseOffset;
    jsFSparseArrayChunk *fSparseChunk;
};
typedef struct jsFCellArrayObjectIter_ jsFCellArrayObjectIter;

sii_bool jsFDenseArray_IterHead(jsFDenseArray *self, sii_word in_length, jsFCellArrayObjectIter *out_iter);
sii_bool jsFSparseArray_IterHead(jsFSparseArray *self, sii_word in_length, jsFCellArrayObjectIter *out_iter);
sii_bool jsFDenseArray_IterNext(jsFDenseArray *self, sii_word in_length, jsFCellArrayObjectIter *inout_iter);
sii_bool jsFSparseArray_IterNext(jsFSparseArray *self, sii_word in_length, jsFCellArrayObjectIter *inout_iter);
#define jsFCellArrayObject_IterHead_(self, out_iter) (jsFCellArrayObject_IsSparse(self) ? jsFSparseArray_IterHead(&(self)->u.SparseArray, (self)->fLength, (out_iter)) : jsFDenseArray_IterHead(&(self)->u.DenseArray, (self)->fLength, (out_iter)))
#define jsFCellArrayObject_IterNext_(self, inout_iter) (jsFCellArrayObject_IsSparse(self) ? jsFSparseArray_IterNext(&(self)->u.SparseArray, (self)->fLength, (inout_iter)) : jsFDenseArray_IterNext(&(self)->u.DenseArray, (self)->fLength, (inout_iter)))

/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCellArrayObject_IterHead(jsFCellArrayObject *self, jsFCellArrayObjectIter *out_iter);
sii_bool jsFCellArrayObject_IterNext(jsFCellArrayObject *self, jsFCellArrayObjectIter *inout_iter);
#else
#define jsFCellArrayObject_IterHead(self, out_iter) jsFCellArrayObject_IterHead_(self, out_iter)
#define jsFCellArrayObject_IterNext(self, out_iter) jsFCellArrayObject_IterNext_(self, out_iter)
#endif
sii_word jsFCellArrayObject_IterPeek(jsFCellArrayObject *self, jsFCellArrayObjectIter *in_iter, jsFValue *out_value);
/* }}} */


/* gc cell (Date) */

struct jsFCellDateObject_ {
    jsFCellObject b;
    FDateTime fDateTime;
    sii_bool fValid;
};

struct jsFCellDateFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellDateFunc_ jsFCellDateFunc;

struct jsFCellDateProto_ {
    jsFCellDateObject b;
};
typedef struct jsFCellDateProto_ jsFCellDateProto;

/* {{{ */
jsFCellObject *jsFState_NewCellDateObject(jsFState *self);
jsFCellObject *jsFState_NewCellDateFunc(jsFState *self);
sii_bool jsFCellDateFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellDateProto(jsFState *self);
sii_bool jsFCellDateProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */


/* gc cell (Boolean) */

struct jsFCellBooleanObject_ {
    jsFCellObject b;
    jsFValue fBoolean;
};

struct jsFCellBooleanFunc_ {
    jsFCellFunctionNative b;
};
typedef struct jsFCellBooleanFunc_ jsFCellBooleanFunc;

struct jsFCellBooleanProto_ {
    jsFCellBooleanObject b;
};
typedef struct jsFCellBooleanProto_ jsFCellBooleanProto;

/* {{{ */
jsFCellObject *jsFState_NewCellBooleanObject(jsFState *self, jsFValue in_v);
jsFCellObject *jsFState_NewCellBooleanFunc(jsFState *self);
sii_bool jsFCellBooleanFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellBooleanProto(jsFState *self);
sii_bool jsFCellBooleanProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */


/* gc cell (Number) */

#define jsFCellNumberObject_MIN_DIGITS (0)
#define jsFCellNumberObject_MAX_DIGITS (20)
#define jsFCellNumberObject_toPrecision_MIN_DIGITS (1)
#define jsFCellNumberObject_toPrecision_MAX_DIGITS (21)
#define jsFCellNumberObject_RADIX_MIN (2)
#define jsFCellNumberObject_RADIX_MAX (36)
#define jsFCellNumberObject_TOFIXED_MAX (1e21)

struct jsFCellNumberObject_ {
    jsFCellObject b;
    jsFValue fNumber;
};

struct jsFCellNumberFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellNumberFunc_ jsFCellNumberFunc;

struct jsFCellNumberProto_ {
    jsFCellNumberObject b;
};
typedef struct jsFCellNumberProto_ jsFCellNumberProto;

/* {{{ */
jsFCellObject *jsFState_NewCellNumberObject(jsFState *self, jsFValue in_num);
jsFCellObject *jsFState_NewCellNumberFunc(jsFState *self);
sii_bool jsFCellNumberFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellNumberProto(jsFState *self);
sii_bool jsFCellNumberProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */


/* gc cell (String) */

struct jsFCellStringObject_ {
    jsFCellObject b;
    jsFCellString *fString;
};

struct jsFCellStringFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellStringFunc_ jsFCellStringFunc;

struct jsFCellStringProto_ {
    jsFCellStringObject b;
};
typedef struct jsFCellStringProto_ jsFCellStringProto;

/* {{{ */
jsFCellObject *jsFState_NewCellStringObject(jsFState *self, jsFCellString *in_s);
jsFCellObject *jsFState_NewCellStringFunc(jsFState *self);
sii_bool jsFCellStringFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellStringProto(jsFState *self);
sii_bool jsFCellStringProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */


/* gc cell (RegExp) */

#define jsFCellRegExpFunc_DOLLARS 10 /* RegExp.$&,$1,$2,...,$9 */

struct jsFCellRegExpObject_ {
    jsFCellObject b;
    FRegExp *fRegExp;
    jsFValue fLastIndexProperty;
    jsFValue fSourceProperty;
    jsFValue fGlobalProperty;
    jsFValue fIgnoreCaseProperty;
    jsFValue fMultilineProperty;
    sii_int fErrorCode;
    sii_int fErrorOffset;
    SII_ROM jsFNativeFunctionProc *fCallProcArray;
};

struct jsFCellRegExpFunc_ {
    jsFCellFunctionProgressive b;
    /* for static properties */
    jsFValue fInput;
    jsFCellString *fSubject;
    sii_int fLastParen[2]; /* [0] : head , [1] : tail */
    sii_int fDollarN[jsFCellRegExpFunc_DOLLARS * 2]; /* [n * 2 + 0] : n's head , [n * 2 + 1] : n's tail */
};
typedef struct jsFCellRegExpFunc_ jsFCellRegExpFunc;

struct jsFCellRegExpProto_ {
    jsFCellRegExpObject b;
};
typedef struct jsFCellRegExpProto_ jsFCellRegExpProto;

#define jsFCellRegExpObject_InertizeRegExp_(self) { (self)->fRegExp = sii_nil; }

/* {{{ */
jsFCellObject *jsFState_NewCellRegExpObject(jsFState *self, jsFCellString *in_pattern, jsFCellString *in_flags);
jsFCellObject *jsFState_NewCellRegExpFunc(jsFState *self);
sii_bool jsFCellRegExpFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellRegExpProto(jsFState *self);
jsFState_EError jsFCellRegExpObject__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx);
sii_bool jsFCellRegExpObject__Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
sii_bool jsFCellRegExpProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellRegExpFunc_UpdateStaticVariables(jsFState *in_js, jsFCellRegExpObject *in_regexp, jsFCellString *in_subject);
sii_bool jsFCellRegExpObject_HandleExecError(jsFCellRegExpObject *self, jsFState *in_js, sii_int in_rc);
#ifdef SII_CONFIG_DEBUG
void jsFCellRegExpObject_InertizeRegExp(jsFCellRegExpObject *self);
#else
#define jsFCellRegExpObject_InertizeRegExp(self) jsFCellRegExpObject_InertizeRegExp_(self)
#endif
/* }}} */


/* gc cell (Error) */

struct jsFCellErrorObject_ {
    jsFCellObject b;
    jsFCellString *fMessage;
};
typedef struct jsFCellErrorObject_ jsFCellErrorObject;

struct jsFCellErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellErrorFunc_ jsFCellErrorFunc;

struct jsFCellErrorProto_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellErrorProto_ jsFCellErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellErrorObject(jsFState *self);
jsFCellObject *jsFState_NewCellErrorFunc(jsFState *self);
sii_bool jsFCellErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellErrorProto(jsFState *self);
sii_bool jsFCellErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

struct jsFCellEvalErrorObject_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellEvalErrorObject_ jsFCellEvalErrorObject;

struct jsFCellEvalErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellEvalErrorFunc_ jsFCellEvalErrorFunc;

struct jsFCellEvalErrorProto_ {
    jsFCellEvalErrorObject b;
};
typedef struct jsFCellEvalErrorProto_ jsFCellEvalErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellEvalErrorObject(jsFState *self);
jsFCellObject *jsFState_NewCellEvalErrorFunc(jsFState *self);
sii_bool jsFCellEvalErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellEvalErrorProto(jsFState *self);
sii_bool jsFCellEvalErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

struct jsFCellRangeErrorObject_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellRangeErrorObject_ jsFCellRangeErrorObject;

struct jsFCellRangeErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellRangeErrorFunc_ jsFCellRangeErrorFunc;

struct jsFCellRangeErrorProto_ {
    jsFCellRangeErrorObject b;
};
typedef struct jsFCellRangeErrorProto_ jsFCellRangeErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellRangeErrorObject(jsFState *self);
jsFCellObject *jsFState_NewCellRangeErrorFunc(jsFState *self);
sii_bool jsFCellRangeErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellRangeErrorProto(jsFState *self);
sii_bool jsFCellRangeErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

struct jsFCellRefErrorObject_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellRefErrorObject_ jsFCellRefErrorObject;

struct jsFCellRefErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellRefErrorFunc_ jsFCellRefErrorFunc;

struct jsFCellRefErrorProto_ {
    jsFCellRefErrorObject b;
};
typedef struct jsFCellRefErrorProto_ jsFCellRefErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellRefErrorObject(jsFState *self);
jsFCellObject *jsFState_NewCellRefErrorFunc(jsFState *self);
sii_bool jsFCellRefErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellRefErrorProto(jsFState *self);
sii_bool jsFCellRefErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

struct jsFCellSyntaxErrorObject_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellSyntaxErrorObject_ jsFCellSyntaxErrorObject;

struct jsFCellSyntaxErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellSyntaxErrorFunc_ jsFCellSyntaxErrorFunc;

struct jsFCellSyntaxErrorProto_ {
    jsFCellSyntaxErrorObject b;
};
typedef struct jsFCellSyntaxErrorProto_ jsFCellSyntaxErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellSyntaxErrorObject(jsFState *self);
jsFCellObject *jsFState_NewCellSyntaxErrorFunc(jsFState *self);
sii_bool jsFCellSyntaxErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellSyntaxErrorProto(jsFState *self);
sii_bool jsFCellSyntaxErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

struct jsFCellTypeErrorObject_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellTypeErrorObject_ jsFCellTypeErrorObject;

struct jsFCellTypeErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellTypeErrorFunc_ jsFCellTypeErrorFunc;

struct jsFCellTypeErrorProto_ {
    jsFCellTypeErrorObject b;
};
typedef struct jsFCellTypeErrorProto_ jsFCellTypeErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellTypeErrorObject(jsFState *self);
jsFCellObject *jsFState_NewCellTypeErrorFunc(jsFState *self);
sii_bool jsFCellTypeErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellTypeErrorProto(jsFState *self);
sii_bool jsFCellTypeErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

struct jsFCellURIErrorObject_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellURIErrorObject_ jsFCellURIErrorObject;

struct jsFCellURIErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellURIErrorFunc_ jsFCellURIErrorFunc;

struct jsFCellURIErrorProto_ {
    jsFCellURIErrorObject b;
};
typedef struct jsFCellURIErrorProto_ jsFCellURIErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellURIErrorObject(jsFState *self);
jsFCellObject *jsFState_NewCellURIErrorFunc(jsFState *self);
sii_bool jsFCellURIErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellURIErrorProto(jsFState *self);
sii_bool jsFCellURIErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */


/* stack */

#define jsFStack_INIT_BUFSIZE 2048

struct jsFStack_ {
    jsFValue *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};
typedef struct jsFStack_ jsFStack;

/*
 *  Ugh!: "(self)->fBuffer[(self)->fCurrentLength++]" becomes worse efficiency than "(self)->fBuffer[(self)->fCurrentLength], (self)->fCurrentLength++"
 *        on gcc -O2 (version 4.3.3). It's very mysterious...
 */
#define jsFStack_PushNumberNaN_(self, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfNumberNaN(), (self)->fCurrentLength++))
#define jsFStack_PushNumberNegativeZero_(self, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfNumberNegativeZero(), (self)->fCurrentLength++))
#define jsFStack_PushNumberInteger_(self, n, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfNumberInteger(n), (self)->fCurrentLength++))
#define jsFStack_PushValue_(self, val, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = (val), (self)->fCurrentLength++))
#define jsFStack_PushUndefined_(self, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfUndefined(), (self)->fCurrentLength++))
#define jsFStack_PushNull_(self, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfNull(), (self)->fCurrentLength++))
#define jsFStack_PushVoid_(self, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfVoid(), (self)->fCurrentLength++))
#define jsFStack_PushBoolean_(self, b, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfBoolean(b), (self)->fCurrentLength++))
#define jsFStack_PushOpaque_(self, o, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfOpaque(o), (self)->fCurrentLength++))
#define jsFStack_PushObject_(self, o, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfObject(o), (self)->fCurrentLength++))
#define jsFStack_PushString_(self, s, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfString(s), (self)->fCurrentLength++))

#define jsFStack_GetAt_(self, idx) ((self)->fBuffer[(idx)])
#define jsFStack_GetAtNeg_(self, idx) ((self)->fBuffer[(self)->fCurrentLength + (idx)])
#define jsFStack_SetAt_(self, idx, v) ((void)((self)->fBuffer[(idx)] = (v)))
#define jsFStack_SetAtNeg_(self, idx, v) ((void)((self)->fBuffer[(self)->fCurrentLength + (idx)] = (v)))
#define jsFStack_Pop_(self) ((self)->fBuffer[--(self)->fCurrentLength])
#define jsFStack_Drop_(self) ((void)(--(self)->fCurrentLength))
#define jsFStack_SP_(self) ((self)->fCurrentLength)
#define jsFStack_GetStackAddress_(self) ((self)->fBuffer)
#define jsFStack_SetSP_(self, sp) ((void)((self)->fCurrentLength = (sp)))

/* {{{ */
sii_bool jsFStack_Initialize(jsFStack *self, jsFState *in_js);
void jsFStack_Finalize(jsFStack *self, jsFState *in_js);
sii_bool jsFStack_EnsureMoreCapacity(jsFStack *self, sii_int in_more_items, jsFState *in_js);
#ifdef SII_CONFIG_DEBUG
void jsFStack_Extend(jsFStack *self, jsFState *in_js);
void jsFStack_PushNumberNaN(jsFStack *self, jsFState *in_js);
void jsFStack_PushNumberNegativeZero(jsFStack *self, jsFState *in_js);
void jsFStack_PushNumberInteger(jsFStack *self, sii_int in_n, jsFState *in_js);
void jsFStack_PushValue(jsFStack *self, jsFValue in_val, jsFState *in_js);
void jsFStack_PushUndefined(jsFStack *self, jsFState *in_js);
void jsFStack_PushNull(jsFStack *self, jsFState *in_js);
void jsFStack_PushVoid(jsFStack *self, jsFState *in_js);
void jsFStack_PushBoolean(jsFStack *self, sii_bool in_b, jsFState *in_js);
void jsFStack_PushOpaque(jsFStack *self, sii_opaque in_o, jsFState *in_js);
void jsFStack_PushObject(jsFStack *self, jsFCellObject *in_o, jsFState *in_js);
void jsFStack_PushString(jsFStack *self, jsFCellString *in_s, jsFState *in_js);
jsFValue jsFStack_GetAt(jsFStack *self, sii_int in_idx);
jsFValue jsFStack_GetAtNeg(jsFStack *self, sii_int in_idx);
void jsFStack_SetAt(jsFStack *self, sii_int in_idx, jsFValue in_v);
void jsFStack_SetAtNeg(jsFStack *self, sii_int in_idx, jsFValue in_v);
jsFValue jsFStack_Pop(jsFStack *self);
void jsFStack_Drop(jsFStack *self);
sii_int jsFStack_SP(jsFStack *self);
jsFValue *jsFStack_GetStackAddress(jsFStack *self);
void jsFStack_SetSP(jsFStack *self, sii_int in_sp);
#else
#define jsFStack_PushNumberNaN(self, js) jsFStack_PushNumberNaN_(self, js)
#define jsFStack_PushNumberNegativeZero(self, js) jsFStack_PushNumberNegativeZero_(self, js)
#define jsFStack_PushNumberInteger(self, n, js) jsFStack_PushNumberInteger_(self, n, js)
#define jsFStack_PushValue(self, val, js) jsFStack_PushValue_(self, val, js)
#define jsFStack_PushUndefined(self, js) jsFStack_PushUndefined_(self, js)
#define jsFStack_PushNull(self, js) jsFStack_PushNull_(self, js)
#define jsFStack_PushVoid(self, js) jsFStack_PushVoid_(self, js)
#define jsFStack_PushBoolean(self, b, js) jsFStack_PushBoolean_(self, b, js)
#define jsFStack_PushOpaque(self, o, js) jsFStack_PushOpaque_(self, o, js)
#define jsFStack_PushObject(self, o, js) jsFStack_PushObject_(self, o, js)
#define jsFStack_PushString(self, s, js) jsFStack_PushString_(self, s, js)
#define jsFStack_GetAt(self, idx) jsFStack_GetAt_(self, idx)
#define jsFStack_GetAtNeg(self, idx) jsFStack_GetAtNeg_(self, idx)
#define jsFStack_SetAt(self, idx, v) jsFStack_SetAt_(self, idx, v)
#define jsFStack_SetAtNeg(self, idx, v) jsFStack_SetAtNeg_(self, idx, v)
#define jsFStack_Pop(self) jsFStack_Pop_(self)
#define jsFStack_Drop(self) jsFStack_Drop_(self)
#define jsFStack_SP(self) jsFStack_SP_(self)
#define jsFStack_GetStackAddress(self) jsFStack_GetStackAddress_(self)
#define jsFStack_SetSP(self, sp) jsFStack_SetSP_(self, sp)
#endif
#ifdef SII_CONFIG_DEBUG
void jsFStack_DebugDump(jsFStack *self);
#else
#define jsFStack_DebugDump(self) ((void)0)
#endif
/* }}} */


/* scope chain */

struct jsFScopeStack_ {
    jsFCellObject *fBuffer0[1];
    jsFCellObject **fBuffer1;
    sii_int fCurrentLength;
    sii_int fBufferSize;
};
typedef struct jsFScopeStack_ jsFScopeStack;

struct jsFScopeStackIter_ {
    sii_int fIndex;
    sii_bool fIsReverse;
};
typedef struct jsFScopeStackIter_ jsFScopeStackIter;

#define jsFScopeStack_Extend_(self, js) (((self)->fCurrentLength == (self)->fBufferSize) ? jsFScopeStack_ExtendX(self, js) : sii_true)
#define jsFScopeStack_Push_(self, js, item) (jsFScopeStack_Extend(self, js) ? ((self)->fCurrentLength < SII_ARRAYSIZE((self)->fBuffer0) ? ((self)->fBuffer0[(self)->fCurrentLength++] = (item), sii_true) : ((self)->fBuffer1[(self)->fCurrentLength++ - SII_ARRAYSIZE((self)->fBuffer0)] = (item), sii_true)) : sii_false)
#define jsFScopeStack_Pop_(self) ((void)(--(self)->fCurrentLength))
#define jsFScopeStack_Length_(self) ((self)->fCurrentLength)
#define jsFScopeStack_Shrink_(self, len) ((void)((self)->fCurrentLength = (len)))
#define jsFScopeStack_IterHead_(self, iter) ((void)((iter)->fIsReverse = sii_false, (iter)->fIndex = 0))
#define jsFScopeStack_IterTail_(self, iter) ((void)((iter)->fIsReverse = sii_false, (iter)->fIndex = (self)->fCurrentLength))
#define jsFScopeStack_IterRevHead_(self, iter) ((void)((iter)->fIsReverse = sii_true, (iter)->fIndex = (self)->fCurrentLength - 1))
#define jsFScopeStack_IterRevTail_(self, iter) ((void)((iter)->fIsReverse = sii_true, (iter)->fIndex = -1))
#define jsFScopeStack_IterValid_(self, iter) (((iter)->fIsReverse) ? (iter)->fIndex != -1 : (iter)->fIndex != (self)->fCurrentLength)
#define jsFScopeStack_IterPeek_(self, iter) ((iter)->fIndex < SII_ARRAYSIZE((self)->fBuffer0) ? (self)->fBuffer0[(iter)->fIndex] : (self)->fBuffer1[(iter)->fIndex - SII_ARRAYSIZE((self)->fBuffer0)])
#define jsFScopeStack_IterNext_(self, iter) ((void)(((iter)->fIsReverse) ? --(iter)->fIndex : ++(iter)->fIndex))

/* {{{ */
sii_bool jsFScopeStack_Initialize(jsFScopeStack *self, jsFState *in_js);
void jsFScopeStack_Finalize(jsFScopeStack *self, jsFState *in_js);
sii_bool jsFScopeStack_ExtendX(jsFScopeStack *self, jsFState *in_js);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFScopeStack_Extend(jsFScopeStack *self, jsFState *in_js);
sii_bool jsFScopeStack_Push(jsFScopeStack *self, jsFState *in_js, jsFCellObject *in_item);
void jsFScopeStack_Pop(jsFScopeStack *self);
sii_int jsFScopeStack_Length(jsFScopeStack *self);
void jsFScopeStack_Shrink(jsFScopeStack *self, sii_int in_len);
void jsFScopeStack_IterHead(jsFScopeStack *self, jsFScopeStackIter *out_iter);
void jsFScopeStack_IterTail(jsFScopeStack *self, jsFScopeStackIter *out_iter);
void jsFScopeStack_IterRevHead(jsFScopeStack *self, jsFScopeStackIter *out_iter);
void jsFScopeStack_IterRevTail(jsFScopeStack *self, jsFScopeStackIter *out_iter);
sii_bool jsFScopeStack_IterValid(jsFScopeStack *self, jsFScopeStackIter *in_iter);
jsFCellObject *jsFScopeStack_IterPeek(jsFScopeStack *self, jsFScopeStackIter *in_iter);
void jsFScopeStack_IterNext(jsFScopeStack *self, jsFScopeStackIter *inout_iter);
#else
#define jsFScopeStack_Extend(self, js) jsFScopeStack_Extend_(self, js)
#define jsFScopeStack_Push(self, js, item) jsFScopeStack_Push_(self, js, item)
#define jsFScopeStack_Pop(self) jsFScopeStack_Pop_(self)
#define jsFScopeStack_Length(self) jsFScopeStack_Length_(self)
#define jsFScopeStack_Shrink(self, len) jsFScopeStack_Shrink_(self, len)
#define jsFScopeStack_IterHead(self, iter) jsFScopeStack_IterHead_(self, iter)
#define jsFScopeStack_IterTail(self, iter) jsFScopeStack_IterTail_(self, iter)
#define jsFScopeStack_IterRevHead(self, iter) jsFScopeStack_IterRevHead_(self, iter)
#define jsFScopeStack_IterRevTail(self, iter) jsFScopeStack_IterRevTail_(self, iter)
#define jsFScopeStack_IterValid(self, iter) jsFScopeStack_IterValid_(self, iter)
#define jsFScopeStack_IterPeek(self, iter) jsFScopeStack_IterPeek_(self, iter)
#define jsFScopeStack_IterNext(self, iter) jsFScopeStack_IterNext_(self, iter)
#endif
/* }}} */


struct jsFScopeChain_ {
    jsFScopeStack fScopeStack;
};
typedef struct jsFScopeChain_ jsFScopeChain;

struct jsFScopeChainIter_ {
    jsFScopeStackIter fScopeStackIter;
};
typedef struct jsFScopeChainIter_ jsFScopeChainIter;

#define jsFScopeChain_Pop_(self) jsFScopeStack_Pop(&(self)->fScopeStack)
#define jsFScopeChain_IterHead_(self, iter) jsFScopeStack_IterHead(&(self)->fScopeStack, &(iter)->fScopeStackIter)
#define jsFScopeChain_IterValid_(self, iter) jsFScopeStack_IterValid(&(self)->fScopeStack, &(iter)->fScopeStackIter)
#define jsFScopeChain_IterNext_(self, iter) jsFScopeStack_IterNext(&(self)->fScopeStack, &(iter)->fScopeStackIter)
#define jsFScopeChain_IterPeek_(self, iter) jsFScopeStack_IterPeek(&(self)->fScopeStack, &(iter)->fScopeStackIter)
#define jsFScopeChain_Length_(self) jsFScopeStack_Length(&(self)->fScopeStack)
#define jsFScopeChain_Shrink_(self, len) jsFScopeStack_Shrink(&(self)->fScopeStack, len)

/* {{{ */
sii_bool jsFScopeChain_Initialize(jsFScopeChain *self, jsFState *in_js);
void jsFScopeChain_Finalize(jsFScopeChain *self, jsFState *in_js);
jsFPropertyRef_EError jsFScopeChain_ResolveIdentifier(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef *out_propref);
jsFValue jsFScopeChain_Get(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname, jsFValue *out_base_obj);
sii_bool jsFScopeChain_Put(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value);
sii_bool jsFScopeChain_GetRef(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef *out_propref);
sii_bool jsFScopeChain_PushObject(jsFScopeChain *self, jsFState *in_js, jsFCellObject *in_o);
sii_bool jsFScopeChain_DeleteVariable(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname);
#ifdef SII_CONFIG_DEBUG
void jsFScopeChain_Pop(jsFScopeChain *self);
void jsFScopeChain_IterHead(jsFScopeChain *self, jsFScopeChainIter *out_iter);
sii_bool jsFScopeChain_IterValid(jsFScopeChain *self, jsFScopeChainIter *in_iter);
void jsFScopeChain_IterNext(jsFScopeChain *self, jsFScopeChainIter *inout_iter);
jsFCellObject *jsFScopeChain_IterPeek(jsFScopeChain *self, jsFScopeChainIter *in_iter);
sii_int jsFScopeChain_Length(jsFScopeChain *self);
void jsFScopeChain_Shrink(jsFScopeChain *self, sii_int in_len);
#else
#define jsFScopeChain_Pop(self) jsFScopeChain_Pop_(self)
#define jsFScopeChain_IterHead(self, iter) jsFScopeChain_IterHead_(self, iter)
#define jsFScopeChain_IterValid(self, iter) jsFScopeChain_IterValid_(self, iter)
#define jsFScopeChain_IterNext(self, iter) jsFScopeChain_IterNext_(self, iter)
#define jsFScopeChain_IterPeek(self, iter) jsFScopeChain_IterPeek_(self, iter)
#define jsFScopeChain_Length(self) jsFScopeChain_Length_(self)
#define jsFScopeChain_Shrink(self, len) jsFScopeChain_Shrink_(self, len)
#endif
/* }}} */


/* execution context (term used in JS spec; normally called frame) */

#define jsFExecContext_RETVAL_STACK (-1)
#define jsFExecContext_RETVAL_IGNORE (-2)
    /* special values for fReturnValueRegister */
#define jsFExecContext_PSEUDO_REGISTER_FOR_VOID_FUNCTION (0x7FFFFFFF & ~jsFState_LOCAL_VARIABLE_REGISTER_FLAG)
    /* Use as the argument of Return, to indicate that there is no return statement and we need to return undefined. */
    /* jsFState_IsLocalVariableRegister() must be return sii_false when it called with this value. */

struct jsFExecContext_ {
    jsFExecContext_EType fContextType;
    jsFCellObject *fFunction;
    jsFValue fThis;
    jsFScopeChain fScopeChain;
    sii_int fArgBase;
    sii_int fStackBase;
    sii_int fStackBottom;
    jsFValue *fStackBaseAddress; /* Just to access registers quickly */
    sii_int fSavedPC;
    sii_int fSavedSP;
    sii_int fNArgs;
    jsFValue *fArgumentBaseAddress; /* Just to access arguments quickly */
    sii_int fReturnValueRegister;
    jsFCellObject *fVariableObject;
    jsFCell *fLocalHeap;
    jsFCell *fLocalHeapTail;
    sii_int fContextIndex; /* Indicate where this context is placed in jsFContextStack */
    sii_int fLastFunctionLambdaContextIndex;
#ifdef SII_CONFIG_DEBUG
    sii_bool fDebugIsInRegisterMode;
#endif
};

#define jsFExecContext_PropertyInlineCacheEntry_(self, n) (&sii_down_cast(jsFCellFunctionLambda *, (self)->fFunction)->fLambda->fPropertyInlineCacheTable[(n)])
#define jsFExecContext_UpdateStackBaseAddress_(self, sp_addr) ((void)((self)->fStackBaseAddress = (sp_addr) + (self)->fStackBase))
#define jsFExecContext_UpdateArgumentBaseAddress_(self, sp_addr) ((void)((self)->fArgumentBaseAddress = (sp_addr) + (self)->fArgBase))
#define jsFExecContext_ContextIndex_(self) ((self)->fContextIndex)

/* {{{ */
sii_bool jsFExecContext_Initialize(jsFExecContext *self, jsFState *in_js, jsFExecContext_EType in_type, jsFCellObject *in_func, sii_int in_nargs);
void jsFExecContext_Finalize(jsFExecContext *self, jsFState *in_js);
sii_bool jsFExecContext_ActivateLambda(jsFExecContext *self, jsFState *in_js, jsFCellFunctionLambda *in_function, sii_int in_nargs);
sii_bool jsFExecContext_ActivateNativeConstruct(jsFExecContext *self, jsFState *in_js, jsFCellFunctionNative *in_function, sii_int in_nargs);
sii_bool jsFExecContext_ActivateNativeCall(jsFExecContext *self, jsFState *in_js, jsFCellFunctionNative *in_function, sii_int in_nargs);
sii_bool jsFExecContext_ActivateProgressiveCall(jsFExecContext *self, jsFState *in_js, jsFCellFunctionProgressive *in_function, sii_int in_nargs);
sii_bool jsFExecContext_ActivateProgressiveConstruct(jsFExecContext *self, jsFState *in_js, jsFCellFunctionProgressive *in_function, sii_int in_nargs);
sii_bool jsFExecContext_ActivateRegExpCall(jsFExecContext *self, jsFState *in_js, jsFCellRegExpObject *in_function, sii_int in_nargs);
sii_bool jsFExecContext_MakeActivationObjectReferable(jsFExecContext *self, jsFState *in_js);
void jsFExecContext_MarkPR(jsFExecContext *self);
void jsFExecContext_Mark(jsFExecContext *self, jsFGlobalState *in_gs);
void jsFExecContext_CollectLocalGarbage(jsFExecContext *self, jsFState *in_js);
#ifdef SII_CONFIG_DEBUG
jsFPropertyInlineCacheEntry *jsFExecContext_PropertyInlineCacheEntry(jsFExecContext *self, sii_int in_n);
void jsFExecContext_UpdateStackBaseAddress(jsFExecContext *self, jsFValue *sp_addr);
void jsFExecContext_UpdateArgumentBaseAddress(jsFExecContext *self, jsFValue *sp_addr);
sii_int jsFExecContext_ContextIndex(jsFExecContext *self);
#else
#define jsFExecContext_PropertyInlineCacheEntry(self, n) jsFExecContext_PropertyInlineCacheEntry_(self, n)
#define jsFExecContext_UpdateStackBaseAddress(self, sp_addr) jsFExecContext_UpdateStackBaseAddress_(self, sp_addr)
#define jsFExecContext_UpdateArgumentBaseAddress(self, sp_addr) jsFExecContext_UpdateArgumentBaseAddress_(self, sp_addr)
#define jsFExecContext_ContextIndex(self) jsFExecContext_ContextIndex_(self)
#endif
/* }}} */

struct jsFContextStack_ {
    jsFExecContext *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
    jsFExecContext *fCurrentContext; /* Just to access current context quickly */
};
typedef struct jsFContextStack_ jsFContextStack;

#define jsFContextStack_CurrentContext_(self) ((self)->fCurrentContext)
#define jsFContextStack_CurrentContextIndex_(self) ((self)->fCurrentLength - 1)
#define jsFContextStack_GetByContextIndex_(self, index) (&((self)->fBuffer[(index)]))
#define jsFContextStack_CallingContext_(self) ((self)->fCurrentContext - 1)
#define jsFContextStack_EvalCallingContext_(self) ((self)->fCurrentContext - 2)
    /* Ugh!: -2 means the context of the 'eval' native function is skipped. dirty... */
#define jsFContextStack_IsInSysLevel_(self) ((self)->fCurrentLength == 1)

/* {{{ */
sii_bool jsFContextStack_Initialize(jsFContextStack *self, jsFState *in_js);
void jsFContextStack_Finalize(jsFContextStack *self, jsFState *in_js);
jsFExecContext *jsFContextStack_EnterContext(jsFContextStack *self, jsFState *in_js);
void jsFContextStack_ExitContext(jsFContextStack *self);
#ifdef SII_CONFIG_DEBUG
jsFExecContext *jsFContextStack_CurrentContext(jsFContextStack *self);
sii_int jsFContextStack_CurrentContextIndex(jsFContextStack *self);
jsFExecContext *jsFContextStack_GetByContextIndex(jsFContextStack *self, sii_int in_index);
jsFExecContext *jsFContextStack_CallingContext(jsFContextStack *self);
jsFExecContext *jsFContextStack_EvalCallingContext(jsFContextStack *self);
sii_bool jsFContextStack_IsInSysLevel(jsFContextStack *self);
#else
#define jsFContextStack_CurrentContext(self) jsFContextStack_CurrentContext_(self)
#define jsFContextStack_CurrentContextIndex(self) jsFContextStack_CurrentContextIndex_(self)
#define jsFContextStack_GetByContextIndex(self, index) jsFContextStack_GetByContextIndex_(self, index)
#define jsFContextStack_CallingContext(self) jsFContextStack_CallingContext_(self)
#define jsFContextStack_EvalCallingContext(self) jsFContextStack_EvalCallingContext_(self)
#define jsFContextStack_IsInSysLevel(self) jsFContextStack_IsInSysLevel_(self)
#endif
/* }}} */

struct jsFContextChain_ {
    jsFContextStack fContextStack;
    jsFStack fStack;
};
typedef struct jsFContextChain_ jsFContextChain;

#define jsFContextChain_CurrentContext_(self) jsFContextStack_CurrentContext(&(self)->fContextStack)
#define jsFContextChain_GetByContextIndex_(self, index) jsFContextStack_GetByContextIndex(&(self)->fContextStack, (index))
#define jsFContextChain_CallingContext_(self) jsFContextStack_CallingContext(&(self)->fContextStack)
#define jsFContextChain_EvalCallingContext_(self) jsFContextStack_EvalCallingContext(&(self)->fContextStack)
#define jsFContextChain_IsInSysLevel_(self) jsFContextStack_IsInSysLevel(&(self)->fContextStack)
#define jsFContextChain_PushValue_(self, v, js) jsFStack_PushValue(&(self)->fStack, (v), (js))
#define jsFContextChain_PushUndefined_(self, js) jsFStack_PushUndefined(&(self)->fStack, (js))
#define jsFContextChain_PushNull_(self, js) jsFStack_PushNull(&(self)->fStack, (js))
#define jsFContextChain_PushVoid_(self, js) jsFStack_PushVoid(&(self)->fStack, (js))
#define jsFContextChain_PushNumberNaN_(self, js) jsFStack_PushNumberNaN(&(self)->fStack, (js))
#define jsFContextChain_PushNumberNegativeZero_(self, js) jsFStack_PushNumberNegativeZero(&(self)->fStack, (js))
#define jsFContextChain_PushNumberInteger_(self, n, js) jsFStack_PushNumberInteger(&(self)->fStack, (n), (js))
#define jsFContextChain_PushObject_(self, o, js) jsFStack_PushObject(&(self)->fStack, (o), (js))
#define jsFContextChain_PushString_(self, s, js) jsFStack_PushString(&(self)->fStack, (s), (js))
#define jsFContextChain_PushBoolean_(self, b, js) jsFStack_PushBoolean(&(self)->fStack, (b), (js))
#define jsFContextChain_PushOpaque_(self, o, js) jsFStack_PushOpaque(&(self)->fStack, (o), (js))
#define jsFContextChain_GetArgument_(self, n) (jsFContextChain_CurrentContext(self)->fArgumentBaseAddress[(n)])
#define jsFContextChain_SetArgument_(self, n, v) ((void)(jsFContextChain_CurrentContext(self)->fArgumentBaseAddress[(n)] = (v)))
#define jsFContextChain_GetContextArgument_(self, ctx, n) (((ctx)->fArgumentBaseAddress)[(n)])
#define jsFContextChain_GetContextRegister_(self, ctx, n) (((ctx)->fStackBaseAddress)[(n)])
#define jsFContextChain_SetContextRegister_(self, ctx, n, v) ((void)(((ctx)->fStackBaseAddress)[(n)] = (v)))
#define jsFContextChain_GetRegister_(self, n) (((jsFContextChain_CurrentContext(self))->fStackBaseAddress)[(n)])
#define jsFContextChain_SetRegister_(self, n, v) ((void)(((jsFContextChain_CurrentContext(self))->fStackBaseAddress)[(n)] = (v)))
#define jsFContextChain_StackGetAt_(self, n) jsFStack_GetAtNeg(&(self)->fStack, (n))
#define jsFContextChain_StackSetAt_(self, n, v) jsFStack_SetAtNeg(&(self)->fStack, (n), (v))
#define jsFContextChain_StackPop_(self) jsFStack_Pop(&(self)->fStack)
#define jsFContextChain_StackDrop_(self) jsFStack_Drop(&(self)->fStack)
#define jsFContextChain_IsStackEmpty_(self) (jsFContextChain_CurrentContext(self)->fStackBottom == (self)->fStack.fCurrentLength)


/* {{{ */
sii_bool jsFContextChain_Initialize(jsFContextChain *self, jsFState *in_js);
void jsFContextChain_Finalize(jsFContextChain *self, jsFState *in_js);
jsFExecContext * jsFContextChain_EnterContext(jsFContextChain *self, jsFState *in_js, jsFExecContext_EType in_type, jsFCellObject *in_func, sii_int in_arg_base, sii_int in_nargs);
void jsFContextChain_ExitContext(jsFContextChain *self, jsFState *in_js);
void jsFContextChain_MarkPR(jsFContextChain *self, jsFState *in_js);
void jsFContextChain_Mark(jsFContextChain *self, jsFState *in_js, jsFGlobalState *in_gs);
void jsFContextChain_UpdateStackBaseAddress(jsFContextChain *self);
#ifdef SII_CONFIG_DEBUG
jsFExecContext *jsFContextChain_CurrentContext(jsFContextChain *self);
jsFExecContext *jsFContextChain_GetByContextIndex(jsFContextChain *self, sii_int in_index);
jsFExecContext *jsFContextChain_CallingContext(jsFContextChain *self);
jsFExecContext *jsFContextChain_EvalCallingContext(jsFContextChain *self);
sii_bool jsFContextChain_IsInSysLevel(jsFContextChain *self);
void jsFContextChain_PushValue(jsFContextChain *self, jsFValue in_v, jsFState *in_js);
void jsFContextChain_PushUndefined(jsFContextChain *self, jsFState *in_js);
void jsFContextChain_PushNull(jsFContextChain *self, jsFState *in_js);
void jsFContextChain_PushVoid(jsFContextChain *self, jsFState *in_js);
void jsFContextChain_PushNumberNaN(jsFContextChain *self, jsFState *in_js);
void jsFContextChain_PushNumberNegativeZero(jsFContextChain *self, jsFState *in_js);
void jsFContextChain_PushNumberInteger(jsFContextChain *self, sii_int in_n, jsFState *in_js);
void jsFContextChain_PushObject(jsFContextChain *self, jsFCellObject *in_o, jsFState *in_js);
void jsFContextChain_PushString(jsFContextChain *self, jsFCellString *in_s, jsFState *in_js);
void jsFContextChain_PushBoolean(jsFContextChain *self, sii_bool in_b, jsFState *in_js);
void jsFContextChain_PushOpaque(jsFContextChain *self, sii_opaque in_o, jsFState *in_js);
jsFValue jsFContextChain_GetArgument(jsFContextChain *self, sii_int in_n);
void jsFContextChain_SetArgument(jsFContextChain *self, sii_int in_n, jsFValue in_v);
jsFValue jsFContextChain_GetContextArgument(jsFContextChain *self, jsFExecContext *in_ctx, sii_int in_n);
jsFValue jsFContextChain_GetContextRegister(jsFContextChain *self, jsFExecContext *in_ctx, sii_int in_n);
void jsFContextChain_SetContextRegister(jsFContextChain *self, jsFExecContext *in_ctx, sii_int in_n, jsFValue in_v);
jsFValue jsFContextChain_GetRegister(jsFContextChain *self, sii_int in_n);
void jsFContextChain_SetRegister(jsFContextChain *self, sii_int in_n, jsFValue in_v);
jsFValue jsFContextChain_StackGetAt(jsFContextChain *self, sii_int in_n);
void jsFContextChain_StackSetAt(jsFContextChain *self, sii_int in_n, jsFValue in_v);
jsFValue jsFContextChain_StackPop(jsFContextChain *self);
void jsFContextChain_StackDrop(jsFContextChain *self);
sii_bool jsFContextChain_IsStackEmpty(jsFContextChain *self);
#else
#define jsFContextChain_CurrentContext(self) jsFContextChain_CurrentContext_(self)
#define jsFContextChain_GetByContextIndex(self, index) jsFContextChain_GetByContextIndex_(self, index)
#define jsFContextChain_CallingContext(self) jsFContextChain_CallingContext_(self)
#define jsFContextChain_EvalCallingContext(self) jsFContextChain_EvalCallingContext_(self)
#define jsFContextChain_IsInSysLevel(self) jsFContextChain_IsInSysLevel_(self)
#define jsFContextChain_PushValue(self, v, js) jsFContextChain_PushValue_(self, v, js)
#define jsFContextChain_PushUndefined(self, js) jsFContextChain_PushUndefined_(self, js)
#define jsFContextChain_PushNull(self, js) jsFContextChain_PushNull_(self, js)
#define jsFContextChain_PushVoid(self, js) jsFContextChain_PushVoid_(self, js)
#define jsFContextChain_PushNumberNaN(self, js) jsFContextChain_PushNumberNaN_(self, js)
#define jsFContextChain_PushNumberNegativeZero(self, js) jsFContextChain_PushNumberNegativeZero_(self, js)
#define jsFContextChain_PushNumberInteger(self, n, js) jsFContextChain_PushNumberInteger_(self, n, js)
#define jsFContextChain_PushObject(self, o, js) jsFContextChain_PushObject_(self, o, js)
#define jsFContextChain_PushString(self, s, js) jsFContextChain_PushString_(self, s, js)
#define jsFContextChain_PushBoolean(self, b, js) jsFContextChain_PushBoolean_(self, b, js)
#define jsFContextChain_PushOpaque(self, o, js) jsFContextChain_PushOpaque_(self, o, js)
#define jsFContextChain_GetArgument(self, n) jsFContextChain_GetArgument_(self, n)
#define jsFContextChain_SetArgument(self, n, v) jsFContextChain_SetArgument_(self, n, v)
#define jsFContextChain_GetContextArgument(self, ctx, n) jsFContextChain_GetContextArgument_(self, ctx, n)
#define jsFContextChain_GetContextRegister(self, ctx, n) jsFContextChain_GetContextRegister_(self, ctx, n)
#define jsFContextChain_SetContextRegister(self, ctx, n, v) jsFContextChain_SetContextRegister_(self, ctx, n, v)
#define jsFContextChain_GetRegister(self, n) jsFContextChain_GetRegister_(self, n)
#define jsFContextChain_SetRegister(self, n, v) jsFContextChain_SetRegister_(self, n, v)
#define jsFContextChain_StackGetAt(self, n) jsFContextChain_StackGetAt_(self, n)
#define jsFContextChain_StackSetAt(self, n, v) jsFContextChain_StackSetAt_(self, n, v)
#define jsFContextChain_StackPop(self) jsFContextChain_StackPop_(self)
#define jsFContextChain_StackDrop(self) jsFContextChain_StackDrop_(self)
#define jsFContextChain_IsStackEmpty(self) jsFContextChain_IsStackEmpty_(self)
#endif
/* }}} */


/* property cache */

struct jsFPropertyCache_ {
    sii_int fScopePropertyGeneration;
};
typedef struct jsFPropertyCache_ jsFPropertyCache;

#define jsFPropertyCache_INVALID_ENTRY  0

struct jsFScopeCacheEntry_ {
    sii_int fGeneration;
    jsFCellObject *fFunction;
    jsFCellObject *fObject;
    sii_int fPropIndex;
#ifdef SII_CONFIG_DEBUG
    jsFCellString *fPropName;
#endif
};
typedef struct jsFScopeCacheEntry_ jsFScopeCacheEntry;

struct jsFLayoutInfoCacheEntry_ {
    jsFLayoutInfo *fLayoutInfo;
    sii_int fPropIndex;
#ifdef SII_CONFIG_DEBUG
    jsFCellString *fPropName;
#endif
};
typedef struct jsFLayoutInfoCacheEntry_ jsFLayoutInfoCacheEntry;

#define jsFPropertyInlineCacheEntry_NITEMS  4

struct jsFPropertyInlineCacheEntry_ {
    sii_int fNItems;
    union {
        jsFScopeCacheEntry Scope;
        jsFLayoutInfoCacheEntry Items[jsFPropertyInlineCacheEntry_NITEMS];
    } u;
};

/* {{{ */
/* }}} */

/* eval cache */

#define jsFEvalCache_SOURCE_MAX_LENGTH 128
#define jsFEvalCache_MAX_ENTRY 16

struct jsFEvalCacheEntry_ {
    jsFCellLambda *fLambda;
    jsFCellString *fSource;
};
typedef struct jsFEvalCacheEntry_ jsFEvalCacheEntry;

struct jsFEvalCache_ {
    jsFEvalCacheEntry fEntry[jsFEvalCache_MAX_ENTRY];
    sii_int fNEntries;
    sii_int fOldestEntry;
};
typedef struct jsFEvalCache_ jsFEvalCache;

#define jsFEvalCache_IsCacheable_(source) ((jsFCellString_Length(source) <= jsFEvalCache_SOURCE_MAX_LENGTH))

/* {{{ */
sii_bool jsFEvalCache_Initialize(jsFEvalCache *self);
sii_bool jsFEvalCache_Finalize(jsFEvalCache *self);
void jsFEvalCache_MarkPR(jsFEvalCache *self);
void jsFEvalCache_Mark(jsFEvalCache *self, jsFGlobalState *in_gs);
jsFCellLambda *jsFEvalCache_Find(jsFEvalCache *self, jsFCellString *in_source);
void jsFEvalCache_Register(jsFEvalCache *self, jsFCellString *in_source, jsFCellLambda *in_lambda);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFEvalCache_IsCacheable(jsFCellString *in_source);
#else
#define jsFEvalCache_IsCacheable(source) jsFEvalCache_IsCacheable_(source)
#endif
/* }}} */

#ifdef SII_CONFIG_JS_USE_STATISTICS

/* statistics */

struct jsFStatisticsInstructionFusion_ {
    sii_int fLessAndJumpFalse;
    sii_int fGlobalGetLeftAndLoadIntRightAndLessAndJumpFalse;
};
typedef struct jsFStatisticsInstructionFusion_ jsFStatisticsInstructionFusion;

struct jsFStatisticsPropertyAccessFrom_ {
    sii_int fPut;
    sii_int fGet, fGetAsThis;
    sii_int fPutProp, fPutPropN;
    sii_int fGetProp, fGetPropN;
    sii_int fGetPropAsThis;
    sii_int fPutPropK;
    sii_int fPutPropKNoPop;
    sii_int fGetPropK;
    sii_int fGetPropKAsThis;
    sii_int fPreIncProp;
    sii_int fPreIncPropK;
    sii_int fPreDecProp;
    sii_int fPreDecPropK;
    sii_int fPostIncProp;
    sii_int fPostIncPropK;
    sii_int fPostDecProp;
    sii_int fPostDecPropK;
};
typedef struct jsFStatisticsPropertyAccessFrom_ jsFStatisticsPropertyAccessFrom;

struct jsFStatistics_ {
    sii_int fPropertyCacheNNotExistingMisses;
    sii_int fScopeCacheNHits;
    sii_int fScopeCacheNMisses;
    sii_int fScopeInlineCacheNUpdate;
    sii_int fLayoutInfoNHits;
    sii_int fLayoutInfoNMisses;
    sii_int fLayoutInfoInlineCacheNUpdate;
    sii_int fNLambdaExecSteps;
    sii_int fNProgressiveExecSteps;
    sii_int fNLambdaCall;
    sii_int fNNativeCall;
    sii_int fNProgressiveCall;
    jsFStatisticsPropertyAccessFrom fPropertyAccessFrom;
    jsFStatisticsInstructionFusion fInstructionFusion;
};
typedef struct jsFStatistics_ jsFStatistics;

struct jsFStatisticsGlobal_ {
    sii_int fNCell;
    sii_int fNCellNumberDouble;
    sii_int fNCellString;
    sii_int fNCellStringObject;
    sii_int fNCellFixedString;
    sii_int fNCellArrayObject;
    sii_int fNCellObjectObject;
    sii_int fNCellLambda;
    sii_int fNCellFunctionLambda;
    sii_int fNCellArgument;
    sii_int fNCellLocal;
    sii_int fNLayoutInfo;
    sii_int fLayoutInfoMaxLevel;
    sii_int fLayoutInfoMaxTransit;
};
typedef struct jsFStatisticsGlobal_ jsFStatisticsGlobal;

#endif


/* codegen */

typedef sii_bool (*jsFCodeGenHandlerProc)
    (jsFCodeGen *self, jsFCodeGenHandler *in_handler, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);

struct jsFCodeGenHandler_ {
    jsFCodeGenHandlerProc fProc;
    jsFSyntaxNode *fNode;
    jsFSyntaxNode *fIterator;
    sii_int fEnumerator;
    sii_int fIntParam;
    sii_opaque fLocalVar[16]; /* Ugh!: avoid immediate value */
};

struct jsFCodeGenHandlerStack_ {
    jsFCodeGenHandler *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};
typedef struct jsFCodeGenHandlerStack_ jsFCodeGenHandlerStack;

#define jsFCodeGenHandlerStack_CurrentHandler_(self) (&(self)->fBuffer[(self)->fCurrentLength - 1])

/* {{{ */
sii_bool jsFCodeGenHandlerStack_Initialize(jsFCodeGenHandlerStack *self, jsFState *in_js);
void jsFCodeGenHandlerStack_Finalize(jsFCodeGenHandlerStack *self, jsFState *in_js);
jsFCodeGenHandler *jsFCodeGenHandlerStack_EnterHandler(jsFCodeGenHandlerStack *self, jsFState *in_js);
jsFCodeGenHandler *jsFCodeGenHandlerStack_ExitHandler(jsFCodeGenHandlerStack *self);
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
    sii_int fAdditionalScopeCount;
        /* incr/decr by syntax which adds an additional object in front of the current scope chain
         * namely, WITH and CATCH. This field is used to check whether an identifier reference can be
         * translated into direct access to local variable. */
    sii_int fPropertyInlineCacheCount;
    sii_int fNextFreeRegister;
    sii_int fNRegisters;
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
#define jsFCodeGen_SetLastError_(self, err) ((void)((self)->fLastError = (err)))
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
sii_bool jsFCodeGen_AddFunctionDeclName(jsFCodeGen *self, FString *in_name, sii_int in_n);
sii_bool jsFCodeGen_LoadToTemporaryRegister(jsFCodeGen *self, sii_int *inout_r);
#ifdef SII_CONFIG_DEBUG
jsFProgram *jsFCodeGen_Program(jsFCodeGen *self);
jsFCodeGenHandler *jsFCodeGen_CurrentHandler(jsFCodeGen *self);
jsFCodeGenFrame *jsFCodeGen_CurrentFrame(jsFCodeGen *self);
void jsFCodeGen_SetLastError(jsFCodeGen *self, jsFCodeGen_EError in_err);
jsFCodeGen_EError jsFCodeGen_LastError(jsFCodeGen *self);
#else
#define jsFCodeGen_Program(self) jsFCodeGen_Program_(self)
#define jsFCodeGen_CurrentHandler(self) jsFCodeGen_CurrentHandler_(self)
#define jsFCodeGen_CurrentFrame(self) jsFCodeGen_CurrentFrame_(self)
#define jsFCodeGen_SetLastError(self, err) jsFCodeGen_SetLastError_(self, err)
#define jsFCodeGen_LastError(self) jsFCodeGen_LastError_(self)
#endif
/* }}} */


#ifdef SII_CONFIG_JS_USE_TRACE

/* trace */

sii_enum (jsFTrace_EEventType) {
    jsFTrace_EVENT_ENTER_FUNCTION,
    jsFTrace_EVENT_EXIT_FUNCTION,
    jsFTrace_NEVENTS
};

typedef void (*jsFTraceProc)(jsFState *in_js, jsFTrace_EEventType in_type, jsFValue in_v);


/* profiler */

struct jsFProfiler_ {
    jsFState *fState;
    FList fFunctionList;
    FList fFrameStack;
};
typedef struct jsFProfiler_ jsFProfiler;

struct jsFProfilerFunction_ {
    sii_opaque fID;
    jsFCellLambda *fFunctionLambda;
    sii_int fCount;
    sii_int fTotalTime;
    sii_int fChildTime;
    sii_int fRecursionDepth;
    /* derived values */
    sii_int fSelfTimePercent;
    sii_int fSelfTime;
    sii_int fSelfTimePerCall;
    sii_int fTotalTimePerCall;
};
typedef struct jsFProfilerFunction_ jsFProfilerFunction;

struct jsFProfilerFrame_ {
    jsFProfilerFunction *fFunction;
    sii_int fStartTime;
};
typedef struct jsFProfilerFrame_ jsFProfilerFrame;

/* {{{ */
sii_bool jsFProfiler_Initialize(jsFProfiler *self, jsFState *in_js);
void jsFProfiler_Finalize(jsFProfiler *self);
void jsFProfiler_Trace(jsFState *in_js, jsFTrace_EEventType in_type, jsFValue in_v);

/* }}} */

#endif


/* stock */

#define jsFGlobalStock_MAX_ONE_CHAR_STRING 128 /* ASCII 0x00 ~ 0x7f */
#define jsFGlobalStock_MAX_NUMBER_STRING 100 /* "0" ~ "99" */

struct jsFGlobalStock_ {
    sii_bool fInitialized;
    jsFCellObject *fToPrimitiveHintNone;
    jsFCellObject *fToPrimitiveHintNumber;
    jsFCellObject *fToPrimitiveHintString;
    jsFCellObject *fDefaultValuePrefNumber;
    jsFCellObject *fDefaultValuePrefString;
    jsFCellObject *fToString;
    jsFCellObject *fToNumber;
    jsFCellString *fIdent[SII_VCID_JSID_ENUMS];
    jsFCellString *fOneCharString[jsFGlobalStock_MAX_ONE_CHAR_STRING];
    jsFCellString *fNumberString[jsFGlobalStock_MAX_NUMBER_STRING];
    /* operators */
    jsFCellObject *fDoPutPropProgressive;
    jsFCellObject *fDoGetPropProgressive;
    jsFCellObject *fDoDelPropProgressive;
    jsFCellObject *fDoInProgressive;
    jsFCellObject *fDoEqualProgressive;
    jsFCellObject *fDoNotEqualProgressive;
    jsFCellObject *fDoAddProgressive;
    jsFCellObject *fDoSubProgressive;
    jsFCellObject *fDoMulProgressive;
    jsFCellObject *fDoDivProgressive;
    jsFCellObject *fDoModProgressive;
    jsFCellObject *fDoLShiftProgressive;
    jsFCellObject *fDoRShiftProgressive;
    jsFCellObject *fDoURShiftProgressive;
    jsFCellObject *fDoLessProgressive;
    jsFCellObject *fDoGreaterProgressive;
    jsFCellObject *fDoLessEqProgressive;
    jsFCellObject *fDoGreaterEqProgressive;
    jsFCellObject *fDoBitAndProgressive;
    jsFCellObject *fDoBitXorProgressive;
    jsFCellObject *fDoBitOrProgressive;
    jsFCellObject *fDoBitNotProgressive;
	jsFCellObject *fDoTypeofIdentProgressive;
    jsFCellObject *fDoTypeofPropProgressive;
    jsFCellObject *fDoToNumberProgressive;
    jsFCellObject *fDoChangeSignProgressive;
    jsFCellObject *fDoIncDecProgressive;
    jsFCellObject *fDoIncDecRegisterProgressive;
    jsFCellObject *fDoIncDecGlobalProgressive;
    jsFCellObject *fDoIncDecPropProgressive;
    jsFCellObject *fDoPutPropLengthProgressive;
    jsFCellObject *fDoJumpAfterProgressiveCallProgressive;
    jsFCellObject *fDoJumpFalseAfterProgressiveCallProgressive;
};
typedef struct jsFGlobalStock_ jsFGlobalStock;

struct jsFHostStock_ {
    sii_bool fInitialized;
    jsFCellObject *fObjectFunc;
    jsFCellObject *fObjectProto;
    jsFCellObject *fFunctionFunc;
    jsFCellObject *fFunctionProto;
    jsFCellObject *fArrayFunc;
    jsFCellObject *fArrayProto;
    jsFCellObject *fDateFunc;
    jsFCellObject *fDateProto;
    jsFCellObject *fBooleanFunc;
    jsFCellObject *fBooleanProto;
    jsFCellObject *fNumberFunc;
    jsFCellObject *fNumberProto;
    jsFCellObject *fStringFunc;
    jsFCellObject *fStringProto;
    jsFCellObject *fRegExpFunc;
    jsFCellObject *fRegExpProto;
    jsFCellObject *fErrorFunc;
    jsFCellObject *fErrorProto;
    jsFCellObject *fEvalErrorFunc;
    jsFCellObject *fEvalErrorProto;
    jsFCellObject *fRangeErrorFunc;
    jsFCellObject *fRangeErrorProto;
    jsFCellObject *fRefErrorFunc;
    jsFCellObject *fRefErrorProto;
    jsFCellObject *fSyntaxErrorFunc;
    jsFCellObject *fSyntaxErrorProto;
    jsFCellObject *fTypeErrorFunc;
    jsFCellObject *fTypeErrorProto;
    jsFCellObject *fURIErrorFunc;
    jsFCellObject *fURIErrorProto;
    jsFCellObject *fEvalFunc;
};
typedef struct jsFHostStock_ jsFHostStock;


/* fixed string tree */

#define jsFCellFixedStringTree_ROOT_SIZE 509

struct jsFCellFixedStringTree_ {
    jsFCellFixedString *fRoot[jsFCellFixedStringTree_ROOT_SIZE];
};
typedef struct jsFCellFixedStringTree_ jsFCellFixedStringTree;

/* {{{ */
/* }}} */


/* free list */

struct jsFCellFreeList_ {
    jsFCell *fCellNumberDoubleList;
    jsFCell *fCellNormalStringList;
    jsFCell *fCellSmallStringList;
    jsFCell *fCellSharedStringList;
    jsFCell *fCellObjectPropEnumList;
    jsFCell *fCellSubStringArrayList;
};
typedef struct jsFCellFreeList_ jsFCellFreeList;

/* {{{ */
sii_bool jsFCellFreeList_Initialize(jsFCellFreeList *self);
void jsFCellFreeList_MakeEmpty(jsFCellFreeList *self, jsFGlobalState *in_gs);
void jsFCellFreeList_Finalize(jsFCellFreeList *self, jsFGlobalState *in_gs);
/* }}} */


/* gc root base class */

typedef struct jsFGCRoot_ jsFGCRoot;

struct jsFGCRoot_vtbl_ {
    void (*mark)(jsFGCRoot *self, jsFGlobalState *in_gs);
        /* for non pointer reversal implementation; obsolete in the future */
    void (*mark_child_cells)(jsFGCRoot *self);
};
typedef struct jsFGCRoot_vtbl_ jsFGCRoot_vtbl;

struct jsFGCRoot_ {
    SII_ROM jsFGCRoot_vtbl *v;
    jsFGCRoot *fNext;  /* root set link */
};

#define jsFGCRoot_Mark_(self, gs) ((*(self)->v->mark)(self, gs))
#define jsFGCRoot_MarkChildCells_(self) ((*(self)->v->mark_child_cells)(self))
#define jsFGCRoot_Initialize_(self) ((self)->fNext = sii_nil, sii_true)
#define jsFGCRoot_Finalize_(self) ((void)0)

/* {{{ */
#ifdef SII_CONFIG_DEBUG
void jsFGCRoot_Mark(jsFGCRoot *self, jsFGlobalState *in_gs);
void jsFGCRoot_MarkChildCells(jsFGCRoot *self);
sii_bool jsFGCRoot_Initialize(jsFGCRoot *self);
void jsFGCRoot_Finalize(jsFGCRoot *self);
#else
#define jsFGCRoot_Mark(self, gs) jsFGCRoot_Mark_(self, gs)
#define jsFGCRoot_MarkChildCells(self) jsFGCRoot_MarkChildCells_(self)
#define jsFGCRoot_Initialize(self) jsFGCRoot_Initialize_(self)
#define jsFGCRoot_Finalize(self) jsFGCRoot_Finalize_(self)
#endif
/* }}} */


/* universal state */

struct jsFUniversalState_ {
    FVarBag fVarBag;
    FBag fBag;
    jsutil_random_state fRandomState;
#ifdef SII_CONFIG_JS_USE_DIRECT_THREDING
    void **fVMLabelAddressTable;
#endif
};
typedef struct jsFUniversalState_ jsFUniversalState;

#define jsFUniversalState_AllocItem_(self, nbytes) FBag_NewItem(&(self)->fBag, (nbytes))
#define jsFUniversalState_FreeItem_(self, item) FBag_DeleteItem(&(self)->fBag, (item))

/* {{{ */
sii_bool jsFUniversalState_Initialize(jsFUniversalState *self);
void jsFUniversalState_Finalize(jsFUniversalState *self);
#ifdef SII_CONFIG_DEBUG
void *jsFUniversalState_AllocItem(jsFUniversalState *self, sii_int in_nbytes);
void jsFUniversalState_FreeItem(jsFUniversalState *self, void *in_item);
#else
#define jsFUniversalState_AllocItem(self, nbytes) jsFUniversalState_AllocItem_(self, nbytes)
#define jsFUniversalState_FreeItem(self, item) jsFUniversalState_FreeItem_(self, item)
#endif
/* }}} */


/* global state (corresponds to a unit of related browsing contexts [HTML5 4.1.5 Threads].) */

struct jsFGlobalState_ {
    sii_int fNRefs;
    jsFUniversalState *fUniversalState;
    FVarBag fVarBag;
    FBag fBag;
    sii_int fGCSuspendedCount;
    sii_int fNAllocatedItems;
    sii_int fNAllocatedBytes;
    jsFGlobalStock fGlobalStock;
    jsFGCRoot *fGCRootSet;
    jsFCell *fGlobalHeap;
    jsFPropertyCache fPropertyCache;
    jsFCellFixedStringTree fCellFixedStringTree;
    jsFCellFreeList fFreeList;         /* Free list for LocalGC */
    jsFLayoutInfoBag fLayoutInfoTable; /* Type information */
    jsFEvalCache fEvalCache;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFStatisticsGlobal fStatistics;
#endif
};

#define jsFGlobalState_DeleteCell_(self, cell) jsFGlobalState_FreeItem((self), (cell))
#define jsFGlobalState_AddRef_(self) ((void)(++((self)->fNRefs)))
#define jsFGlobalState_Release_(self) (--((self)->fNRefs) == 0 ? jsFGlobalState_Delete(self, sii_nil) : (void)0)
#define jsFGlobalState_VarBag_(self) (&(self)->fVarBag)
#define jsFGlobalState_Bag_(self) (&(self)->fBag)
#define jsFGlobalState_GCSuspended_(self) ((self)->fGCSuspendedCount != 0)
#define jsFGlobalState_SuspendGC_(self) ((void)((self)->fGCSuspendedCount += 1))
#define jsFGlobalState_ResumeGC_(self) ((void)((self)->fGCSuspendedCount -= 1))

/* {{{ */
jsFGlobalState *jsFGlobalState_New(jsFUniversalState *in_us);
void jsFGlobalState_Delete(jsFGlobalState *self, jsFState *in_js);
void *jsFGlobalState_AllocItem(jsFGlobalState *self, sii_int in_nbytes);
void jsFGlobalState_FreeItem(jsFGlobalState *self, void *in_item);
void *jsFGlobalState_ReallocItem(jsFGlobalState *self, void *in_cur_item, sii_int in_cur_size, sii_int in_new_size);
void *jsFGlobalState_NewCell(jsFGlobalState *self, sii_int in_nbytes);
void jsFGlobalState_MarkLivingPR(jsFGlobalState *self);
void jsFGlobalState_SweepGarbagePR(jsFGlobalState *self);
void jsFGlobalState_CollectGarbagePR(jsFGlobalState *self);
void jsFGlobalState_MarkLiving(jsFGlobalState *self);
void jsFGlobalState_SweepGarbage(jsFGlobalState *self);
void jsFGlobalState_CollectGarbage(jsFGlobalState *self);
void jsFGlobalState_AddToGCRootSet(jsFGlobalState *self, jsFGCRoot *in_gc_root);
void jsFGlobalState_RemoveFromGCRootSet(jsFGlobalState *self, jsFGCRoot *in_gc_root);
#ifdef SII_CONFIG_DEBUG
void jsFGlobalState_AddRef(jsFGlobalState *self);
void jsFGlobalState_Release(jsFGlobalState *self);
void jsFGlobalState_DeleteCell(jsFGlobalState *self, void *in_cell);
FVarBag *jsFGlobalState_VarBag(jsFGlobalState *self);
FBag *jsFGlobalState_Bag(jsFGlobalState *self);
sii_bool jsFGlobalState_GCSuspended(jsFGlobalState *self);
void jsFGlobalState_SuspendGC(jsFGlobalState *self);
void jsFGlobalState_ResumeGC(jsFGlobalState *self);
#else
#define jsFGlobalState_AddRef(self) jsFGlobalState_AddRef_(self)
#define jsFGlobalState_Release(self) jsFGlobalState_Release_(self)
#define jsFGlobalState_DeleteCell(self, cell) jsFGlobalState_DeleteCell_(self, cell)
#define jsFGlobalState_VarBag(self) jsFGlobalState_VarBag_(self)
#define jsFGlobalState_Bag(self) jsFGlobalState_Bag_(self)
#define jsFGlobalState_GCSuspended(self) jsFGlobalState_GCSuspended_(self)
#define jsFGlobalState_SuspendGC(self) jsFGlobalState_SuspendGC_(self)
#define jsFGlobalState_ResumeGC(self) jsFGlobalState_ResumeGC_(self)
#endif
/* }}} */


/* host state */

struct jsFHostState_ {
    jsFGCRoot b;
    sii_int fNRefs;
    jsFGlobalState *fGlobalState;
    jsFCellObject *fGlobalObject;
    jsFHostStock fHostStock;
};
typedef struct jsFHostState_ jsFHostState;

#define jsFHostState_GlobalState_(self) ((self)->fGlobalState)
#define jsFHostState_AddRef_(self) ((void)(++((self)->fNRefs)))
#define jsFHostState_Release_(self) (--((self)->fNRefs) == 0 ? jsFHostState_Delete(self) : (void)0)

/* {{{ */
jsFHostState *jsFHostState_New(jsFGlobalState *in_gs);
void jsFHostState_Delete(jsFHostState *self);
#ifdef SII_CONFIG_DEBUG
void jsFHostState_AddRef(jsFHostState *self);
void jsFHostState_Release(jsFHostState *self);
jsFGlobalState *jsFHostState_GlobalState(jsFHostState *self);
#else
#define jsFHostState_AddRef(self) jsFHostState_AddRef_(self)
#define jsFHostState_Release(self) jsFHostState_Release_(self)
#define jsFHostState_GlobalState(self) jsFHostState_GlobalState_(self)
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
};

#define jsFProgram_SyntaxTree_(self) (&(self)->fSyntaxTree)
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
#define jsFProgram_FunctionSourceCode_(self) ((self)->fFunctionSourceCode)
#define jsFProgram_SetFunctionSourceCode_(self, function_sourcecode) ((void)((self)->fFunctionSourceCode = (function_sourcecode)))
#define jsFProgram_DeleteFunctionSourceCode_(self) ((void)((self)->fFunctionSourceCode ? FString_Delete((self)->fFunctionSourceCode), (self)->fFunctionSourceCode = sii_nil : 0))
#endif

/* {{{ */
jsFProgram *jsFProgram_New(jsFState *in_js, jsFExecContext_EType in_type);
jsFProgram *jsFProgram_NewFS(jsFState *in_js, jsFExecContext_EType in_type, FString *in_src);
void jsFProgram_Delete(jsFProgram *self);
sii_bool jsFProgram_AppendText(jsFProgram *self, FString *in_s);
jsFProgram_EPoll jsFProgram_Compile(jsFProgram *self);
sii_bool jsFProgram_NewRegExp(jsFProgram *self, jsFState *in_js);
jsFCellLambda *jsFProgram_GeneratedLambda(jsFProgram *self);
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
/* }}} */


/* state */

#define jsFState_FLAG_POLL_CONTINUE  0x00000001
#define jsFState_FLAG_THROW_ERROR    0x00000002

sii_enum (jsFState_EStage) {
    jsFState_STAGE_DORMANT,
    jsFState_STAGE_COMPILING,
    jsFState_STAGE_EXECUTING,
    /* do not change the order; stages below are terminal conditions */
    jsFState_STAGE_EXECUTED,
    jsFState_STAGE_ABORTED,
    jsFState_STAGE_ERROR_FATAL,
    jsFState_STAGE_ERROR_EXCEPTION,
    jsFState_STAGE_ERROR_SYNTAX,
    jsFState_NSTAGES
};

struct jsFState_ {
    jsFGCRoot b;
    jsFGlobalState *fGlobalState;
    jsFHostState *fHostState;
    jsFState_EStage fStage;
    jsFContextChain fContextChain;
    sii_int fPC;
    sii_int fBlockingCount;
    jsFProgram *fProgram;
    jsFCellObject *fGlobalObject;
    jsFValue fLastStatementValue;
    jsFState_EError fLastError;
    jsFLayoutInfo *fObjectLiteralLayoutInfoRoot;
    void (*fPrintProc)(sii_wchar *in_s, sii_int in_len, sii_bool in_newline);
    sii_int fFlag;
    sii_opaque fUserData;
#ifdef SII_CONFIG_JS_USE_TRACE
    jsFTraceProc fTraceProc;
    jsFProfiler fProfiler;
#endif
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFStatistics fStatistics;
#endif
};

#define jsFState_LOCAL_VARIABLE_REGISTER_FLAG (sii_numeric_cast(sii_word, 1) << 30)

#define jsFState_HostState_(self) ((self)->fHostState)
#define jsFState_GlobalState_(self) ((self)->fGlobalState)
#define jsFState_HostStock_(self) (&jsFState_HostState((self))->fHostStock)
#define jsFState_GlobalStock_(self) (&jsFState_GlobalState((self))->fGlobalStock)
#define jsFState_UniversalState_(self) (jsFState_GlobalState((self))->fUniversalState)
#define jsFState_AllocUniversalItem_(self, nbytes) jsFUniversalState_AllocItem(jsFState_UniversalState((self)), (nbytes))
#define jsFState_FreeUniversalItem_(self, item) jsFUniversalState_FreeItem(jsFState_UniversalState((self)), (item))
#define jsFState_AllocGlobalItem_(self, nbytes) jsFGlobalState_AllocItem(jsFState_GlobalState((self)), (nbytes))
#define jsFState_FreeGlobalItem_(self, item) jsFGlobalState_FreeItem(jsFState_GlobalState((self)), (item))
#define jsFState_ReallocGlobalItem_(self, cur_item, cur_size, new_size) jsFGlobalState_ReallocItem(jsFState_GlobalState((self)), (cur_item), (cur_size), (new_size))
#define jsFState_DeleteCell_(self, cell) jsFGlobalState_DeleteCell(jsFState_GlobalState((self)), (cell))
#define jsFState_PushValue_(self, v) jsFContextChain_PushValue(&(self)->fContextChain, (v), (self))
#define jsFState_PushUndefined_(self) jsFContextChain_PushUndefined(&(self)->fContextChain, (self))
#define jsFState_PushNull_(self) jsFContextChain_PushNull(&(self)->fContextChain, (self))
#define jsFState_PushVoid_(self) jsFContextChain_PushVoid(&(self)->fContextChain, (self))
#define jsFState_PushNumberNaN_(self) jsFContextChain_PushNumberNaN(&(self)->fContextChain, (self))
#define jsFState_PushNumberNegativeZero_(self) jsFContextChain_PushNumberNegativeZero(&(self)->fContextChain, (self))
#define jsFState_PushNumberInteger_(self, n) jsFContextChain_PushNumberInteger(&(self)->fContextChain, (n), (self))
#define jsFState_PushObject_(self, o) jsFContextChain_PushObject(&(self)->fContextChain, (o), (self))
#define jsFState_PushString_(self, s) jsFContextChain_PushString(&(self)->fContextChain, (s), (self))
#define jsFState_PushBoolean_(self, b) jsFContextChain_PushBoolean(&(self)->fContextChain, (b), (self))
#define jsFState_PushOpaque_(self, o) jsFContextChain_PushOpaque(&(self)->fContextChain, (o), (self))
#define jsFState_StackGetAt_(self, index) jsFContextChain_StackGetAt(&(self)->fContextChain, (index))
#define jsFState_StackSetAt_(self, index, v) jsFContextChain_StackSetAt(&(self)->fContextChain, (index), (v))
#define jsFState_GetArgument_(self, index) jsFContextChain_GetArgument(&(self)->fContextChain, (index))
#define jsFState_SetArgument_(self, index, v) jsFContextChain_SetArgument(&(self)->fContextChain, (index), (v))
#define jsFState_GetContextArgument_(self, ctx, index) jsFContextChain_GetContextArgument(&(self)->fContextChain, (ctx), (index))
#define jsFState_GetContextRegister_(self, ctx, n) jsFContextChain_GetContextRegister(&(self)->fContextChain, (ctx), (n))
#define jsFState_SetContextRegister_(self, ctx, n, v) jsFContextChain_SetContextRegister(&(self)->fContextChain, (ctx), (n), (v))
#define jsFState_PThis_(self) (&jsFState_CurrentContext(self)->fThis)
#define jsFState_GetThis_(self) (jsFState_CurrentContext(self)->fThis)
#define jsFState_StackPop_(self) jsFContextChain_StackPop(&(self)->fContextChain)
#define jsFState_StackDrop_(self) jsFContextChain_StackDrop(&(self)->fContextChain)
#define jsFState_IsStackEmpty_(self) jsFContextChain_IsStackEmpty(&(self)->fContextChain)
#define jsFState_CurrentContext_(self) jsFContextChain_CurrentContext(&(self)->fContextChain)
#define jsFState_CallingContext_(self) jsFContextChain_CallingContext(&(self)->fContextChain)
#define jsFState_EvalCallingContext_(self) jsFContextChain_EvalCallingContext(&(self)->fContextChain)
#define jsFState_GetContextByContextIndex_(self, index) jsFContextChain_GetByContextIndex(&(self)->fContextChain, index)
#define jsFState_EnterContext_(self, type, func, arg_base, nargs) jsFContextChain_EnterContext(&(self)->fContextChain, (self), (type), (func), (arg_base), (nargs))
#define jsFState_ExitContext_(self) jsFContextChain_ExitContext(&(self)->fContextChain, (self))
#define jsFState_IsInSysLevel_(self) jsFContextChain_IsInSysLevel(&(self)->fContextChain)
#define jsFState_SetLastStatementValue_(self, v) ((void)((self)->fLastStatementValue = (v)))
#define jsFState_SetLastError_(self, err) ((void)((self)->fLastError = (err)))
#define jsFState_LastError_(self) ((self)->fLastError)
#define jsFState_Program_(self) ((self)->fProgram)
#define jsFState_StockIdent_(self, n) (jsFState_GlobalStock(self)->fIdent[(n)])
#define jsFState_StockIdentValue_(self, n) (jsFValue_ValueOfString(jsFState_GlobalStock(self)->fIdent[(n)]))
#define jsFState_StockOneCharString_(self, n) (jsFState_GlobalStock(self)->fOneCharString[(n)])
#define jsFState_StockNumberString_(self, n) (jsFState_GlobalStock(self)->fNumberString[(n)])
#define jsFState_NewOrUseStockFixedCellStringUN_(self, i) ((sii_numeric_cast(sii_int, (i)) < jsFGlobalStock_MAX_NUMBER_STRING)? jsFState_StockNumberString((self), sii_numeric_cast(sii_int, (i))): jsFState_NewCellFixedStringUN((self), sii_numeric_cast(sii_word, (i))))
#define jsFState_New_(us) jsFState_NewDefaultState(us, sii_nil)
#define jsFState_StoreExecStateAfterCall_(self, in_nitems_for_call) { jsFExecContext *ctx; ctx = jsFState_CurrentContext((self)); ctx->fSavedPC = (self)->fPC; ctx->fSavedSP = jsFStack_SP(&(self)->fContextChain.fStack) - (in_nitems_for_call); }
#define jsFState_RestoreExecState_(self) { jsFExecContext *ctx; ctx = jsFState_CurrentContext(self); (self)->fPC = ctx->fSavedPC; jsFStack_SetSP(&(self)->fContextChain.fStack, ctx->fSavedSP); }
#define jsFState_UpdateStackBaseAddress_(self) jsFContextChain_UpdateStackBaseAddress(&(self)->fContextChain)
#define jsFState_IsLocalVariableRegister_(r) ((sii_numeric_cast(sii_word, (r)) & jsFState_LOCAL_VARIABLE_REGISTER_FLAG) != 0)
#define jsFState_SetLocalVariableRegisterFlag_(lid) (sii_numeric_cast(sii_int, (sii_numeric_cast(sii_word, (lid)) | jsFState_LOCAL_VARIABLE_REGISTER_FLAG)))
#define jsFState_ClearLocalVariableRegisterFlag_(r) (sii_numeric_cast(sii_int, (sii_numeric_cast(sii_word, (r)) & ~jsFState_LOCAL_VARIABLE_REGISTER_FLAG)))
#define jsFState_ResetEscapeCondition_(self) ((void)((self)->fBlockingCount = 0))
#define jsFState_CheckEscapeCondition_(self) ((self)->fBlockingCount++ >= SII_JS_MAXPROGRESS)
#define jsFState_LayoutInfoTable_(self) (&jsFState_GlobalState(self)->fLayoutInfoTable)
#define jsFState_GlobalVarBag_(self) jsFGlobalState_VarBag(jsFState_GlobalState(self))
#define jsFState_GlobalBag_(self) jsFGlobalState_Bag(jsFState_GlobalState(self))
#define jsFState_GCSuspended_(self) jsFGlobalState_GCSuspended(jsFState_GlobalState(self))
#define jsFState_SuspendGC_(self) jsFGlobalState_SuspendGC(jsFState_GlobalState(self))
#define jsFState_ResumeGC_(self) jsFGlobalState_ResumeGC(jsFState_GlobalState(self))
#ifdef SII_CONFIG_JS_USE_TRACE
#define jsFState_SetTraceProc_(self, proc) ((void)((self)->fTraceProc = (proc)))
#else
#define jsFState_SetTraceProc_(self, proc) ((void)0)
#endif

/* {{{ */
jsFState *jsFState_NewDefaultState(jsFUniversalState *in_us, jsFState *in_opener);
jsFState *jsFState_NewMoreState(jsFState *self);
void jsFState_Delete(jsFState *self);
sii_bool jsFState_PrepareStandardObjects(jsFState *self);
void *jsFState_NewCell(jsFState *self, sii_int in_nbytes);
#ifdef SII_CONFIG_JS_USE_LOCALGC
void jsFState_ChainCellToGlobalHeap(jsFState *self, jsFCell *in_cell);
void *jsFState_NewLocalCell_(jsFState *self, sii_int in_nbytes);
#define jsFState_NewLocalCell(self, in_nbytes) jsFState_NewLocalCell_(self, in_nbytes)
void jsFState_CleanupLocalHeaps(jsFState *self);
#else
#define jsFState_NewLocalCell(self, in_nbytes) jsFState_NewCell(self, in_nbytes)
#endif
sii_int jsFState_VMExec(jsFState *self);
sii_bool jsFState_VMExecNewRegExp(jsFState *self);
jsFCellLambda *jsFState_NewCellLambda(jsFState *self, jsFExecContext_EType in_ctx_type);
void jsFState_MarkLivingPR(jsFState *self);
void jsFState_SweepGarbagePR(jsFState *self);
void jsFState_CollectGarbagePR(jsFState *self);
void jsFState_MarkLiving(jsFState *self);
void jsFState_SweepGarbage(jsFState *self);
void jsFState_CollectGarbage(jsFState *self);
void jsFCell_MarkPR(jsFCell *in_cell);
sii_bool jsFState_PrepareInternalFunctions(jsFState *self, jsFGlobalStock *in_stock);
sii_bool jsFState_PrepareOperatorFunctions(jsFState *self, jsFGlobalStock *in_stock);
sii_bool jsFState_PreparePrintGlobalFunction(jsFState *self, void (*in_print_proc)(sii_wchar *, sii_int, sii_bool));
sii_bool jsFState_PrepareGCGlobalFunction(jsFState *self);
jsFCellLambda *jsFState_GenerateCode(jsFState *self, jsFCellString *in_source, sii_bool in_as_function);
void jsFState_ProfilerStart(jsFState *self);
void jsFState_ProfilerPrintResult(jsFState *self);
void jsFState_SwitchToStackModeForException(jsFState *self);
jsFState_EError jsFState_Execute(jsFState *self);
void jsFState_Abort(jsFState *self);
void jsFState_AttachProgram(jsFState *self, jsFProgram *in_program);
void jsFState_AttachProgramAfterCustomCall(jsFState *self, jsFProgram *in_program);
jsFProgram *jsFState_DetachProgram(jsFState *self);
jsFValue jsFState_ResultOfExecution(jsFState *self);
#ifdef SII_CONFIG_DEBUG
jsFHostState *jsFState_HostState(jsFState *self);
jsFGlobalState *jsFState_GlobalState(jsFState *self);
jsFHostStock *jsFState_HostStock(jsFState *self);
jsFGlobalStock *jsFState_GlobalStock(jsFState *self);
jsFUniversalState *jsFState_UniversalState(jsFState *self);
void *jsFState_AllocUniversalItem(jsFState *self, sii_int in_nbytes);
void jsFState_FreeUniversalItem(jsFState *self, void *in_item);
void *jsFState_AllocGlobalItem(jsFState *self, sii_int in_nbytes);
void jsFState_FreeGlobalItem(jsFState *self, void *in_item);
void *jsFState_ReallocGlobalItem(jsFState *self, void *in_cur_item, sii_int in_cur_size, sii_int in_new_size);
void jsFState_DeleteCell(jsFState *self, void *in_cell);
void jsFState_PushValue(jsFState *self, jsFValue in_v);
void jsFState_PushUndefined(jsFState *self);
void jsFState_PushNull(jsFState *self);
void jsFState_PushVoid(jsFState *self);
void jsFState_PushNumberNaN(jsFState *self);
void jsFState_PushNumberNegativeZero(jsFState *self);
void jsFState_PushNumberInteger(jsFState *self, sii_int in_n);
void jsFState_PushObject(jsFState *self, jsFCellObject *in_o);
void jsFState_PushString(jsFState *self, jsFCellString *in_s);
void jsFState_PushBoolean(jsFState *self, sii_bool in_b);
void jsFState_PushOpaque(jsFState *self, sii_opaque in_o);
jsFValue jsFState_StackGetAt(jsFState *self, sii_int in_index);
void jsFState_StackSetAt(jsFState *self, sii_int in_index, jsFValue in_v);
jsFValue jsFState_GetArgument(jsFState *self, sii_int in_index);
void jsFState_SetArgument(jsFState *self, sii_int in_index, jsFValue v);
jsFValue jsFState_GetContextArgument(jsFState *self, jsFExecContext *in_ctx, sii_int in_index);
jsFValue jsFState_GetContextRegister(jsFState *self, jsFExecContext *ctx, sii_int n);
void jsFState_SetContextRegister(jsFState *self, jsFExecContext *ctx, sii_int n, jsFValue v);
jsFValue *jsFState_PThis(jsFState *self);
jsFValue jsFState_GetThis(jsFState *self);
jsFValue jsFState_StackPop(jsFState *self);
void jsFState_StackDrop(jsFState *self);
sii_bool jsFState_IsStackEmpty(jsFState *self);
jsFExecContext *jsFState_CurrentContext(jsFState *self);
jsFExecContext *jsFState_CallingContext(jsFState *self);
jsFExecContext *jsFState_EvalCallingContext(jsFState *self);
jsFExecContext *jsFState_GetContextByContextIndex(jsFState *self, sii_int in_index);
jsFExecContext *jsFState_EnterContext(jsFState *self, jsFExecContext_EType in_type, jsFCellObject *in_func, sii_int in_arg_base, sii_int in_nargs);
void jsFState_ExitContext(jsFState *self);
sii_bool jsFState_IsInSysLevel(jsFState *self);
void jsFState_SetLastStatementValue(jsFState *self, jsFValue in_v);
void jsFState_SetLastError(jsFState *self, jsFState_EError in_err);
jsFState_EError jsFState_LastError(jsFState *self);
jsFProgram *jsFState_Program(jsFState *self);
jsFCellString *jsFState_StockIdent(jsFState *self, sii_int in_n);
jsFValue jsFState_StockIdentValue(jsFState *self, sii_int in_n);
jsFCellString *jsFState_StockOneCharString(jsFState *self, sii_int in_n);
jsFCellString *jsFState_StockNumberString(jsFState *self, sii_int in_n);
jsFCellString *jsFState_NewOrUseStockFixedCellStringUN(jsFState *self, sii_word i);
jsFState *jsFState_New(jsFUniversalState *in_us);
void jsFState_StoreExecStateAfterCall(jsFState *self, sii_int in_nitems_for_call);
void jsFState_RestoreExecState(jsFState *self);
void jsFState_UpdateStackBaseAddress(jsFState *self);
sii_int jsFState_SetLocalVariableRegisterFlag(sii_int lid);
sii_bool jsFState_IsLocalVariableRegister(sii_int r);
sii_int jsFState_ClearLocalVariableRegisterFlag(sii_int r);
void jsFState_ResetEscapeCondition(jsFState *self);
sii_bool jsFState_CheckEscapeCondition(jsFState *self);
jsFLayoutInfoBag *jsFState_LayoutInfoTable(jsFState *self);
FVarBag *jsFState_GlobalVarBag(jsFState *self);
FBag *jsFState_GlobalBag(jsFState *self);
sii_bool jsFState_GCSuspended(jsFState *self);
void jsFState_SuspendGC(jsFState *self);
void jsFState_ResumeGC(jsFState *self);
#ifdef SII_CONFIG_JS_USE_TRACE
void jsFState_SetTraceProc(jsFState *self, jsFTraceProc in_proc);
#endif
#else
#define jsFState_HostState(self) jsFState_HostState_(self)
#define jsFState_GlobalState(self) jsFState_GlobalState_(self)
#define jsFState_HostStock(self) jsFState_HostStock_(self)
#define jsFState_GlobalStock(self) jsFState_GlobalStock_(self)
#define jsFState_UniversalState(self) jsFState_UniversalState_(self)
#define jsFState_AllocUniversalItem(self, nbytes) jsFState_AllocUniversalItem_(self, nbytes)
#define jsFState_FreeUniversalItem(self, item) jsFState_FreeUniversalItem_(self, item)
#define jsFState_AllocGlobalItem(self, nbytes) jsFState_AllocGlobalItem_(self, nbytes)
#define jsFState_FreeGlobalItem(self, item) jsFState_FreeGlobalItem_(self, item)
#define jsFState_ReallocGlobalItem(self, cur_item, cur_size, new_size) jsFState_ReallocGlobalItem_(self, cur_item, cur_size, new_size)
#define jsFState_DeleteCell(self, cell) jsFState_DeleteCell_(self, cell)
#define jsFState_PushValue(self, v) jsFState_PushValue_(self, v)
#define jsFState_PushUndefined(self) jsFState_PushUndefined_(self)
#define jsFState_PushNull(self) jsFState_PushNull_(self)
#define jsFState_PushVoid(self) jsFState_PushVoid_(self)
#define jsFState_PushNumberNaN(self) jsFState_PushNumberNaN_(self)
#define jsFState_PushNumberNegativeZero(self) jsFState_PushNumberNegativeZero_(self)
#define jsFState_PushNumberInteger(self, n) jsFState_PushNumberInteger_(self, n)
#define jsFState_PushObject(self, o) jsFState_PushObject_(self, o)
#define jsFState_PushString(self, s) jsFState_PushString_(self, s)
#define jsFState_PushBoolean(self, b) jsFState_PushBoolean_(self, b)
#define jsFState_PushOpaque(self, o) jsFState_PushOpaque_(self, o)
#define jsFState_StackGetAt(self, index) jsFState_StackGetAt_(self, index)
#define jsFState_StackSetAt(self, index, v) jsFState_StackSetAt_(self, index, v)
#define jsFState_GetArgument(self, index) jsFState_GetArgument_(self, index)
#define jsFState_SetArgument(self, index, v) jsFState_SetArgument_(self, index, v)
#define jsFState_GetContextArgument(self, ctx, index) jsFState_GetContextArgument_(self, ctx, index)
#define jsFState_GetContextRegister(self, ctx, n) jsFState_GetContextRegister_(self, ctx, n)
#define jsFState_SetContextRegister(self, ctx, n, v) jsFState_SetContextRegister_(self, ctx, n, v)
#define jsFState_PThis(self) jsFState_PThis_(self)
#define jsFState_GetThis(self) jsFState_GetThis_(self)
#define jsFState_StackPop(self) jsFState_StackPop_(self)
#define jsFState_StackDrop(self) jsFState_StackDrop_(self)
#define jsFState_IsStackEmpty(self) jsFState_IsStackEmpty_(self)
#define jsFState_CurrentContext(self) jsFState_CurrentContext_(self)
#define jsFState_CallingContext(self) jsFState_CallingContext_(self)
#define jsFState_EvalCallingContext(self) jsFState_EvalCallingContext_(self)
#define jsFState_GetContextByContextIndex(self, index) jsFState_GetContextByContextIndex_(self, index)
#define jsFState_EnterContext(self, type, func, arg_base, nargs) jsFState_EnterContext_(self, type, func, arg_base, nargs)
#define jsFState_ExitContext(self) jsFState_ExitContext_(self)
#define jsFState_IsInSysLevel(self) jsFState_IsInSysLevel_(self)
#define jsFState_SetLastStatementValue(self, v) jsFState_SetLastStatementValue_(self, v)
#define jsFState_SetLastError(self, err) jsFState_SetLastError_(self, err)
#define jsFState_LastError(self) jsFState_LastError_(self)
#define jsFState_Program(self) jsFState_Program_(self)
#define jsFState_StockIdent(self, n) jsFState_StockIdent_(self, n)
#define jsFState_StockIdentValue(self, n) jsFState_StockIdentValue_(self, n)
#define jsFState_StockOneCharString(self, n) jsFState_StockOneCharString_(self, n)
#define jsFState_StockNumberString(self, n) jsFState_StockNumberString_(self, n)
#define jsFState_NewOrUseStockFixedCellStringUN(self, i) jsFState_NewOrUseStockFixedCellStringUN_(self, i)
#define jsFState_New(us) jsFState_New_(us)
#define jsFState_StoreExecStateAfterCall(self, in_nitems_for_call) jsFState_StoreExecStateAfterCall_(self, in_nitems_for_call)
#define jsFState_RestoreExecState(self) jsFState_RestoreExecState_(self)
#define jsFState_UpdateStackBaseAddress(self) jsFState_UpdateStackBaseAddress_(self)
#define jsFState_SetLocalVariableRegisterFlag(lid) jsFState_SetLocalVariableRegisterFlag_(lid)
#define jsFState_IsLocalVariableRegister(r) jsFState_IsLocalVariableRegister_(r)
#define jsFState_ClearLocalVariableRegisterFlag(r) jsFState_ClearLocalVariableRegisterFlag_(r)
#define jsFState_ResetEscapeCondition(self) jsFState_ResetEscapeCondition_(self)
#define jsFState_CheckEscapeCondition(self) jsFState_CheckEscapeCondition_(self)
#define jsFState_LayoutInfoTable(self) jsFState_LayoutInfoTable_(self)
#define jsFState_GlobalVarBag(self) jsFState_GlobalVarBag_(self)
#define jsFState_GlobalBag(self) jsFState_GlobalBag_(self)
#define jsFState_GCSuspended(self) jsFState_GCSuspended_(self)
#define jsFState_SuspendGC(self) jsFState_SuspendGC_(self)
#define jsFState_ResumeGC(self) jsFState_ResumeGC_(self)
#ifdef SII_CONFIG_JS_USE_TRACE
#define jsFState_SetTraceProc(self, proc) jsFState_SetTraceProc_(self, proc)
#endif
#endif
#ifdef SII_CONFIG_DEBUG
#define jsFState_DebugDumpStack(self) jsFStack_DebugDump(&(self)->fContextChain.fStack)
void jsFState_DebugDumpGCInfo(jsFState *self);
#else
#define jsFState_DebugDumpStack(self) ((void)0)
#define jsFState_DebugDumpGCInfo(self) ((void)0)
#endif

#ifdef SII_CONFIG_ENABLE_UNITTEST
void jsFState_Test0001(void);
void jsFState_Test0002(jsFUniversalState *in_us);
void jsFState_Test0003(void);
void jsFState_Test0004(void);
void jsFState_Test0005(jsFUniversalState *in_us);
#endif
/* }}} */

#define jsFState_SHIFT_MASK 0x1F

#define jsFState_DoJumpRel_(self, rel) ((self)->fPC += (rel) - 1, sii_true)
#define jsFState_DoCall_(self, nargs) jsFState_DoCallX(self, 0, nargs)

/* {{{ */
typedef sii_bool (*jsFOperationProc)(jsFState *self, sii_int in_operand);
sii_bool jsFState_DoCallX(jsFState *self, sii_int in_arg_base, sii_int in_nargs);
sii_bool jsFState_DoReturn(jsFState *self, jsFValue in_retval);
sii_bool jsFState_DoThrow(jsFState *self);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFState_DoJumpRel(jsFState *self, sii_int in_rel);
sii_bool jsFState_DoCall(jsFState *self, sii_int in_nargs);
#else
#define jsFState_DoJumpRel(self, rel) jsFState_DoJumpRel_(self, rel)
#define jsFState_DoCall(self, nargs) jsFState_DoCall_(self, nargs)
#endif
/* }}} */

sii_bool jsFState_StrictEqualValue(jsFState *self, jsFValue in_left, jsFValue in_right);


/* these macros should be used only in _PrepareStdProps() */
#define SII_JS_TRY_BOOL(exp) { if (!(exp)) return sii_false; }
#define SII_JS_TRY_ASSIGN(var, exp) { (var) = (exp); if (!(var)) return sii_false; }
#define SII_JS_TRY_VALUE(exp) { if (jsFValue_Failed(exp)) return sii_false; }
#define jsFCellObject_AddPropertyValue(self, js, name, flag, v) jsFCellObject_AddProperty(self, js, name, flag, v)
#define SII_JS_TRY_ADD_PROP(obj, js, name, flag, value, type)           \
    SII_JS_TRY_BOOL(                                                    \
        SII_CONCAT(jsFCellObject_AddProperty, type)(obj, js,            \
            jsFState_StockIdent(js, SII_CONCAT(SII_VCID_JSID_, name)),  \
            SII_CONCAT(jsFProperty_FLAG_, flag),                        \
            value))
#define SII_JS_TRY_ADD_PROP2(obj, js, name, flag1, flag2, value, type)                    \
    SII_JS_TRY_BOOL(                                                                      \
        SII_CONCAT(jsFCellObject_AddProperty, type)(obj, js,                              \
            jsFState_StockIdent(js, SII_CONCAT(SII_VCID_JSID_, name)),                    \
            SII_CONCAT(jsFProperty_FLAG_, flag1) | SII_CONCAT(jsFProperty_FLAG_, flag2),  \
            value))
#define SII_JS_TRY_ADD_PROP3(obj, js, name, flag1, flag2, flag3, value, type)              \
    SII_JS_TRY_BOOL(                                                                       \
        SII_CONCAT(jsFCellObject_AddProperty, type)(obj, js,                               \
            jsFState_StockIdent(js, SII_CONCAT(SII_VCID_JSID_, name)),                     \
            SII_CONCAT(jsFProperty_FLAG_, flag1) | SII_CONCAT(jsFProperty_FLAG_, flag2) |  \
                SII_CONCAT(jsFProperty_FLAG_, flag3),                                      \
            value))
#define SII_JS_TRY_ADD_METHOD(obj, js, name, call, construct, len)  \
    SII_JS_TRY_BOOL(                                                \
        jsFCellObject_AddProgressiveMethod(obj, js,                 \
            SII_CONCAT(SII_VCID_JSID_, name),                       \
            call, construct, len))
#define SII_JS_TRY_ADD_METHOD_NATIVE(obj, js, name, call, len)  \
    SII_JS_TRY_BOOL(                                            \
        jsFCellObject_AddNativeMethod(obj, js,                  \
            SII_CONCAT(SII_VCID_JSID_, name),                   \
            call, len))


#ifdef SII_CONFIG_JS_TEMP_GC_DEBUG
extern sii_int js_g_n_marked_cells;
extern sii_int js_g_gc_count;
#endif

SII_END_C_LINKAGE

#endif
