/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/jsparser.h>

static sii_bool
utFJSParserTestFixture_SetUp(utFTestFixture *base)
{
    return sii_package_all_initialize();
}

static void
utFJSParserTestFixture_TearDown(utFTestFixture *base)
{
    sii_package_all_finalize();
}

SII_UT_FIXTURE(sii_nil)
utFTestFixture *
utFJSParserTestFixture_NewChildFixture(utFTestFixture *in_parent)
{
    return utFTestFixture_NewChildFixture(in_parent, sii_sizeof(utFTestFixture), utFJSParserTestFixture_SetUp, utFJSParserTestFixture_TearDown, sii_nil);
}

typedef struct testFAstNode_ testFAstNode;

struct testFAstNode_ {
    jsFSyntaxNode_EType fNodeType;
    sii_int fDepth;
    sii_char *fString;
    sii_double fNumber;
};

/* AST answers                                            */
/* generated using jsparser/ploom/jsparser_testgen.py */

testFAstNode ast_01[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_STATEMENT, 2, sii_nil, 0}
};

testFAstNode ast_02[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_BINEXP_PLUS_EXPRESSION, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, sii_nil, 1e-011},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, sii_nil, 10},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("A"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("str AAA"), 0},
    {jsFSyntaxNode_TYPE_FUNC_DEF, 2, SII_T("f"), 0},
    {jsFSyntaxNode_TYPE_FPARAM_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FPARAM, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_FPARAM, 4, SII_T("b"), 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_STATEMENT, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCECODE, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_CALL_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("f"), 0},
    {jsFSyntaxNode_TYPE_ARGUMENT_LIST, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("b"), 0},
};

testFAstNode ast_03[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_DOT_PROPERTY, 3, SII_T("c"), 0},
    {jsFSyntaxNode_TYPE_DOT_PROPERTY, 4, SII_T("b"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("a"), 0},
};

testFAstNode ast_04[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_DOT_PROPERTY, 3, SII_T("c"), 0},
    {jsFSyntaxNode_TYPE_DOT_PROPERTY, 4, SII_T("b"), 0},
    {jsFSyntaxNode_TYPE_CALL_EXPRESSION, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_ARGUMENT_LIST, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, sii_nil, 1},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, sii_nil, 2},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, sii_nil, 3}
};

testFAstNode ast_05[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_CALL_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_CALL_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("f"), 0},
    {jsFSyntaxNode_TYPE_ARGUMENT_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, sii_nil, 1},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, sii_nil, 2},
    {jsFSyntaxNode_TYPE_ARGUMENT_LIST, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 3},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 4}
};

testFAstNode ast_06[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BRACKET_PROPERTY, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_CALL_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("f"), 0},
    {jsFSyntaxNode_TYPE_ARGUMENT_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, sii_nil, 1},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, sii_nil, 2},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, sii_nil, 3},
    {jsFSyntaxNode_TYPE_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 4}
};

testFAstNode ast_07[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BRACKET_PROPERTY, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, sii_nil, 1}
};

testFAstNode ast_08[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 1},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_PLUSEQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, sii_nil, 1},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_CALL_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("print"), 0},
    {jsFSyntaxNode_TYPE_ARGUMENT_LIST, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("a"), 0}
};

testFAstNode ast_09[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("b"), 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_UNEXP_PLUSPLUS_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("c"), 0},
    {jsFSyntaxNode_TYPE_BLOCK, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_STATEMENT_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 1},
    {jsFSyntaxNode_TYPE_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 2},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, sii_nil, 3},
    {jsFSyntaxNode_TYPE_RETURN_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_PLUS_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("b"), 0}
};

testFAstNode ast_10[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_DO_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_STATEMENT, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BLOCK, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_STATEMENT_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BREAK_STATEMENT, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_TRUE_LITERAL, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, sii_nil, 1},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_UNEXP_PLUSPLUS_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_BLOCK, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FOR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_STATEMENT, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_UNEXP_PLUSPLUS_EXPRESSION, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_RETURN_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_EXPRESSION, 3, sii_nil, 0}
};

testFAstNode ast_regexp11[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 3, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_SLASHEQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, sii_nil, 1},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_BANGEQEQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_EQEQEQ_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_BANGEQ_EXPRESSION, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_EQEQ_EXPRESSION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 7, SII_T("="), 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 7, SII_T("="), 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 6, SII_T("="), 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 5, SII_T("="), 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 4, SII_T("="), 0},
    {jsFSyntaxNode_TYPE_FUNC_DEF, 2, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_SOURCECODE, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 3, SII_T("="), 0}
};

testFAstNode ast_funcexp_01[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FUNC_DEF, 2, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_SOURCECODE, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FUNC_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCECODE, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_STAR_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, sii_nil, 2},
    {jsFSyntaxNode_TYPE_FUNC_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_SOURCECODE, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BLOCK, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_STATEMENT_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FUNC_DEF, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_SOURCECODE, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_STATEMENT, 4, sii_nil, 0}
};

testFAstNode ast_objectliteral00[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL, 5, sii_nil, 0}
};

testFAstNode ast_objectliteral01[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, 6, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, SII_T("\n\tfoo"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, 6, SII_T("b"), 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 7, SII_T(" aa\\/a"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, 6, SII_T("c"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, sii_nil, 2},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, 6, SII_T("d"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, SII_T("e"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, 6, SII_T("f"), 0},
    {jsFSyntaxNode_TYPE_FUNC_EXPRESSION, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCECODE, 8, sii_nil, 0}
};

testFAstNode ast_objectliteral02[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("o"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, 6, SII_T("get"), 0},
    {jsFSyntaxNode_TYPE_FUNC_EXPRESSION, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCECODE, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, 6, SII_T("set"), 0},
    {jsFSyntaxNode_TYPE_FUNC_EXPRESSION, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCECODE, 8, sii_nil, 0}
};

testFAstNode ast_objectliteral03[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("o"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, 6, SII_T("a"), 0},
};

testFAstNode ast_objectliteral04[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("o"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, 6, SII_T("a"), 0},
};

testFAstNode ast_objectliteral05[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("o"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, 6, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, sii_nil, 7},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, 6, SII_T("b"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, 6, SII_T("c"), 0},
};

testFAstNode ast_objectliteral06[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("o"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, 6, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, sii_nil, 7},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, 6, SII_T("b"), 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_RETURN_STATEMENT, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 9, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_PLUS_EXPRESSION, 10, sii_nil, 0},
    {jsFSyntaxNode_TYPE_DOT_PROPERTY, 11, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_THIS_KEYWORD, 12, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 11, sii_nil, 1},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, 6, SII_T("c"), 0},
    {jsFSyntaxNode_TYPE_FPARAM_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FPARAM, 8, SII_T("x"), 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 9, sii_nil, 0},
    {jsFSyntaxNode_TYPE_DOT_PROPERTY, 10, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_THIS_KEYWORD, 11, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_SLASH_EXPRESSION, 10, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 11, SII_T("x"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 11, sii_nil, 2},
};

testFAstNode ast_objectliteral07[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("o"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, 6, sii_nil, 1},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, sii_nil, 1},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, 6, sii_nil, 2},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, 6, sii_nil, 2},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, 6, sii_nil, 3},
    {jsFSyntaxNode_TYPE_FPARAM_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FPARAM, 8, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, 6, sii_nil, 3},
    {jsFSyntaxNode_TYPE_FPARAM_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FPARAM, 8, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, 6, sii_nil, 4},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_RETURN_STATEMENT, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_EXPRESSION, 9, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, 6, sii_nil, 4},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_RETURN_STATEMENT, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_EXPRESSION, 9, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, 6, sii_nil, 5},
    {jsFSyntaxNode_TYPE_FPARAM_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FPARAM, 8, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_RETURN_STATEMENT, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_EXPRESSION, 9, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, 6, sii_nil, 5},
    {jsFSyntaxNode_TYPE_FPARAM_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FPARAM, 8, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_RETURN_STATEMENT, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_EXPRESSION, 9, sii_nil, 0},
};

testFAstNode ast_objectliteral08[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("o"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, 6, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, sii_nil, 1},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, 6, SII_T("b"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, 6, SII_T("b"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, 6, SII_T("c"), 0},
    {jsFSyntaxNode_TYPE_FPARAM_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FPARAM, 8, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, 6, SII_T("c"), 0},
    {jsFSyntaxNode_TYPE_FPARAM_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FPARAM, 8, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, 6, SII_T("d"), 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_RETURN_STATEMENT, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_EXPRESSION, 9, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, 6, SII_T("d"), 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_RETURN_STATEMENT, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_EXPRESSION, 9, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, 6, SII_T("e"), 0},
    {jsFSyntaxNode_TYPE_FPARAM_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FPARAM, 8, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_RETURN_STATEMENT, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_EXPRESSION, 9, sii_nil, 0},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, 6, SII_T("e"), 0},
    {jsFSyntaxNode_TYPE_FPARAM_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FPARAM, 8, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_RETURN_STATEMENT, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_EXPRESSION, 9, sii_nil, 0},
};

testFAstNode ast_14[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_UNEXP_TYPEOF_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_UNEXP_TYPEOF_EXPRESSION, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_UNEXP_PLUS_EXPRESSION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_UNEXP_TYPEOF_EXPRESSION, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_UNEXP_MINUS_EXPRESSION, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_UNEXP_TYPEOF_EXPRESSION, 9, sii_nil, 0},
    {jsFSyntaxNode_TYPE_UNEXP_PLUS_EXPRESSION, 10, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 11, sii_nil, 1}
};

testFAstNode ast_15[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_ARRAY_LITERAL, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, sii_nil, 2},
    {jsFSyntaxNode_TYPE_OBJECT_LITERAL, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_NEW_EXPRESSION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, SII_T("Object"), 0},
    {jsFSyntaxNode_TYPE_ARGUMENT_LIST, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FUNC_EXPRESSION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCECODE, 7, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, SII_T("foo"), 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 6, SII_T(" aa\\/a"), 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 6, SII_T("\\\\"), 0},
};

testFAstNode ast_arrayliteral1[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_ARRAY_LITERAL, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_ARRAY_LITERAL, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_ARRAY_LITERAL, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_ARRAY_LITERAL, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 1},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_ARRAY_LITERAL, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 1},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_ARRAY_LITERAL, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 1},
    {jsFSyntaxNode_TYPE_ELISION_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_ARRAY_LITERAL, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 1},
    {jsFSyntaxNode_TYPE_ELISION_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_ARRAY_LITERAL, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 1},
    {jsFSyntaxNode_TYPE_ELISION_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 2},
    {jsFSyntaxNode_TYPE_ELISION_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ELISION, 6, sii_nil, 0},
};

testFAstNode ast_numericliteral_i0[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, sii_nil, 0},
};

testFAstNode ast_numericliteral_i1[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, sii_nil, 1},
};

testFAstNode ast_numericliteral_i8[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, sii_nil, 8},
};

testFAstNode ast_numericliteral_i10[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, sii_nil, 10},
};

testFAstNode ast_numericliteral_i15[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, sii_nil, 15},
};

testFAstNode ast_numericliteral_i63[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, sii_nil, 63},
};

testFAstNode ast_numericliteral_i80[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, sii_nil, 80},
};

testFAstNode ast_stringliteral01[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, SII_T("0"), 0},
};

testFAstNode ast_stringliteral02[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, SII_T("ab\nc"), 0},
};

testFAstNode ast_stringliteral03[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, SII_T("abc"), 0},
};

testFAstNode ast_regexpliteral01[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("r0"), 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 4, SII_T("#"), 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("r1"), 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 4, SII_T("$"), 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("r2"), 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 4, SII_T("a#"), 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("r3"), 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 4, SII_T("#$"), 0},
};

testFAstNode ast_regexpliteral02[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("r0"), 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 4, SII_T("\\0"), 0},
};

testFAstNode ast_regexpliteral03[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 3, sii_nil, 0},
};

testFAstNode ast_semi_01[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("b"), 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_UNEXP_PLUSPLUS_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("c"), 0}
};

testFAstNode ast_semi_02[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_DO_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_STATEMENT, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BLOCK, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_STATEMENT_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_STATEMENT, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_TRUE_LITERAL, 3, sii_nil, 0}
};

testFAstNode ast_var_a[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("a"), 0}
};

testFAstNode ast_var_ab[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("ab"), 0}
};

testFAstNode ast_nullchar_01[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0}
};

testFAstNode ast_nullchar_02[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, SII_T("\0"), 0}
};

testFAstNode ast_nullchar_03[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("ident"), 0},
};

testFAstNode ast_nullchar_04[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, sii_nil, 123000}
};

testFAstNode ast_nullchar_05[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_REGEXP_LITERAL, 3, SII_T("\0"), 0}
};

testFAstNode ast_htmlcomment_empty[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_STATEMENT, 2, sii_nil, 0},
};

testFAstNode ast_htmlcomment_lt[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_LT_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, sii_nil, 1},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, sii_nil, 2},
};

testFAstNode ast_htmlcomment_ltbang[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_LT_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, sii_nil, 1},
    {jsFSyntaxNode_TYPE_UNEXP_BANG_EXPRESSION, 4, sii_nil, 2},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 2},
};

testFAstNode ast_htmlcomment_ltbangminus[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_LT_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, sii_nil, 1},
    {jsFSyntaxNode_TYPE_UNEXP_BANG_EXPRESSION, 4, sii_nil, 2},
    {jsFSyntaxNode_TYPE_UNEXP_MINUS_EXPRESSION, 5, sii_nil, 2},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, sii_nil, 2},
};

testFAstNode ast_call_bracket_prop_method_01[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_CALL_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BRACKET_PROPERTY, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_CALL_EXPRESSION, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, SII_T("Object"), 0},
    {jsFSyntaxNode_TYPE_ARGUMENT_LIST, 6, sii_nil, 2},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, sii_nil, 100},
    {jsFSyntaxNode_TYPE_EXPRESSION, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, SII_T("toString"), 1},
    {jsFSyntaxNode_TYPE_ARGUMENT_LIST, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 36},
};

testFAstNode ast_block_01[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BLOCK, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_LABELLED_STATEMENT, 3, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_STATEMENT, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, sii_nil, 1},
};

testFAstNode ast_block_02[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BLOCK, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_LABELLED_STATEMENT, 3, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_STATEMENT, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, sii_nil, 1},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, sii_nil, 3},
};

testFAstNode ast_block_03[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_WHILE_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_STATEMENT, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BLOCK, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_STATEMENT_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BLOCK, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_LABELLED_STATEMENT, 7, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_STATEMENT, 8, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 9, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 10, sii_nil, 1},
    {jsFSyntaxNode_TYPE_EXPRESSION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, sii_nil, 3},
};

testFAstNode ast_block_04[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BLOCK, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_STATEMENT_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_LABELLED_STATEMENT, 4, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_STATEMENT, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 6, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, sii_nil, 1},
    {jsFSyntaxNode_TYPE_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 2},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 3, sii_nil, 3}
};


testFAstNode ast_operator_01[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_BARBAR_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_AMPAMP_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("b"), 0},
    {jsFSyntaxNode_TYPE_BINEXP_AMPAMP_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("c"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("d"), 0},
};

testFAstNode ast_operator_02[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_BARBAR_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_BINEXP_BARBAR_EXPRESSION, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, SII_T("a"), 0},
    {jsFSyntaxNode_TYPE_BINEXP_AMPAMP_EXPRESSION, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, SII_T("b"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 6, SII_T("c"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 4, SII_T("d"), 0},
};

testFAstNode ast_const_keyword_01[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 4, SII_T("hoge"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 5, sii_nil, 1},
};

testFAstNode ast_const_keyword_02[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FUNC_DEF, 2, SII_T("f"), 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_STATEMENT, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL_LIST, 5, sii_nil, 0},
    {jsFSyntaxNode_TYPE_VAR_DECL, 6, SII_T("hoge"), 0},
    {jsFSyntaxNode_TYPE_MEMBER_EXPRESSION, 7, sii_nil, 1},
    {jsFSyntaxNode_TYPE_SOURCECODE, 3, sii_nil, 1},
};

testFAstNode ast_debugger_keyword_empty[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_STATEMENT, 2, sii_nil, 0},
};

testFAstNode ast_debugger_keyword_if[] = {
    {jsFSyntaxNode_TYPE_PROGRAM, 0, sii_nil, 0},
    {jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, 1, sii_nil, 0},
    {jsFSyntaxNode_TYPE_IF_STATEMENT, 2, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EXPRESSION, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_FALSE_LITERAL, 4, sii_nil, 0},
    {jsFSyntaxNode_TYPE_STATEMENT, 3, sii_nil, 0},
    {jsFSyntaxNode_TYPE_EMPTY_STATEMENT, 4, sii_nil, 0},
};

static sii_bool
test_AssertAST(jsFSyntaxTree *in_syntree, testFAstNode *in_ans)
{
    FTreeTraverse trav;
    sii_int depth, dir, index;
    jsFSyntaxNode *node;
    jsFSyntaxToken *token;
    FString *str;

    FTreeTraverse_Initialize(&trav, FTree_Root(&in_syntree->fTree), SII_DOWN);
    index = 0;
    depth = 0;
    while (sii_true) {
        if (FTreeTraverse_Visited(&trav, FTree_Root(&in_syntree->fTree), SII_UP))
            break;
        depth += FTreeTraverse_Next(&trav, &in_syntree->fTree, sii_reint_cast(void **, &node), &dir);
        if (dir == SII_DOWN) {
            testFAstNode *ans = &in_ans[index++];
            if (depth != ans->fDepth || node->fNodeType != ans->fNodeType) {
                return sii_false;
            }

            token = node->fNodeValue;
            if (token) {
                switch (token->fTokenType) {
                case jsFSyntaxToken_TYPE_IDENT:
                    str = FString_NewCSA(ans->fString);
                    if (!jsFCellString_EqualSS(sii_down_cast(jsFSyntaxTokenIdentifier *, token)->fIdentName, FString_GetBuffer(str), FString_Length(str))) {
                        FString_Delete(str);
                        return sii_false;
                    }
                    FString_Delete(str);
                    break;
                case jsFSyntaxToken_TYPE_LIT_NUMBER:
                    if (ans->fNumber != sii_down_cast(jsFSyntaxTokenNumber *, token)->fNumberValue) {
                        return sii_false;
                    }
                    break;
                case jsFSyntaxToken_TYPE_LIT_STRING:
                    str = FString_NewCSA(ans->fString);
                    if (!jsFCellString_EqualSS(sii_down_cast(jsFSyntaxTokenIdentifier *, token)->fIdentName, FString_GetBuffer(str), FString_Length(str))) {
                        FString_Delete(str);
                        return sii_false;
                    }
                    FString_Delete(str);
                    break;
                case jsFSyntaxToken_TYPE_LIT_REGEXP:
                    /* Can't access 'source' and 'flags' properties. */
                    break;
                }
            }
        }
    }

    return sii_true;
}

#define runTestCaseSS(us, src, len, ans) (SII_UT_ASSERT(test_RunTestCaseSS((us), (src), (len), (ans))))
#define runTestCaseSSA(us, src, len, ans) (SII_UT_ASSERT(test_RunTestCaseSSA((us), (src), (len), (ans))))
#define runTestCaseCSA(us, src, ans) (SII_UT_ASSERT(test_RunTestCaseCSA((us), (src), (ans))))

static sii_bool
test_RunTestCase(jsFUniversalState *in_us, FString *in_fsrc, testFAstNode *in_ans)
{
    jsFState *s;
    sii_bool ok;
    jsFParser_POLL ret;
    sii_int len;
    sii_wchar *src;

    s = jsFState_New(in_us);
    jsFState_PrepareStandardObjects(s);

    s->fProgram = jsFProgram_New(s, jsFExecContext_TYPE_PROGRAM);
    jsFProgram_AppendText(s->fProgram, FString_GetBuffer(in_fsrc), FString_Length(in_fsrc));
    do {
        ret = jsFParser_Progress(s->fProgram->fParser);
    } while (ret == jsFParser_POLL_CONTINUE);
    SII_ASSERT(ret == jsFParser_POLL_DONE || ret == jsFParser_POLL_SCANNER_ERROR || ret == jsFParser_POLL_PARSER_ERROR);

    len = FString_Length(in_fsrc);
    src = FString_GetBuffer(in_fsrc);
    switch (ret) {
    case jsFParser_POLL_DONE:
        if (in_ans != sii_nil) {
            ok = test_AssertAST(jsFProgram_SyntaxTree(s->fProgram), in_ans);
            if (!ok) {
                SII_UT_ASSERT(ok);
                SII_DP(("-- Wrong AST --"));
                SII_DP(("%.*w", len, src));
#ifdef SII_CONFIG_DEBUG
                jsFSyntaxTree_DebugDump(jsFProgram_SyntaxTree(s->fProgram));
#endif
            }
        } else {
            SII_DP(("--------------------"));
            SII_DP(("%.*w", len, src));
#ifdef SII_CONFIG_DEBUG
            jsFSyntaxTree_DebugDump(jsFProgram_SyntaxTree(s->fProgram));
#endif
        }
        break;
    case jsFParser_POLL_PARSER_ERROR:
        SII_DP(("-- Parser rejected --"));
        SII_DP(("%.*w", len, src));
        break;
    case jsFParser_POLL_SCANNER_ERROR:
        SII_DP(("-- Scanner rejected --"));
        SII_DP(("%.*w", len, src));
        break;
    }

    jsFProgram_Delete(s->fProgram);

    jsFState_Delete(s);

    if (ret == jsFParser_POLL_DONE)
        return sii_true;
    else
        return sii_false;
}

static sii_bool
test_RunTestCaseSS(jsFUniversalState *in_us, sii_wchar *in_src, sii_int in_len, testFAstNode *in_ans)
{
    FString *fsrc;
    sii_bool ok;

    fsrc = FString_NewSS(in_src, in_len);
    if (!fsrc)
        return sii_false;
    ok = test_RunTestCase(in_us, fsrc, in_ans);
    FString_Delete(fsrc);
    return ok;
}

static sii_bool
test_RunTestCaseSSA(jsFUniversalState *in_us, sii_char *in_src, sii_int in_len, testFAstNode *in_ans)
{
    FString *fsrc;
    sii_bool ok;

    fsrc = FString_NewSSA(in_src, in_len);
    if (!fsrc)
        return sii_false;
    ok = test_RunTestCase(in_us, fsrc, in_ans);
    FString_Delete(fsrc);
    return ok;
}

static sii_bool
test_RunTestCaseCSA(jsFUniversalState *in_us, sii_char *in_src, testFAstNode *in_ans)
{
    FString *fsrc;
    sii_bool ok;

    fsrc = FString_NewCSA(in_src);
    if (!fsrc)
        return sii_false;
    ok = test_RunTestCase(in_us, fsrc, in_ans);
    FString_Delete(fsrc);
    return ok;
}


SII_UT_TESTCASE(utFJSParserTestFixture_NewChildFixture) void
test_0001(utFTestFixture *in_fixture)
{
    jsFUniversalState us;

    jsFUniversalState_Initialize(&us);

    runTestCaseCSA(&us, SII_T(";"), ast_01);
    runTestCaseCSA(&us, SII_T(";\n//\n//"), ast_01);
    runTestCaseCSA(&us, SII_T(";\n/*\n*/"), ast_01);
    runTestCaseCSA(&us, SII_T("var a = 0.1e-10 + 0x0A;\nvar \\u0041 = \"str \\x41\\u0041\\101\"\nfunction f(a, b){;/**;*/}\nf(a, b);\n"), ast_02);
    runTestCaseCSA(&us, SII_T("a.b.c;"), ast_03);
    runTestCaseCSA(&us, SII_T("a(1, 2, 3).b.c;"), ast_04);
    runTestCaseCSA(&us, SII_T("f(1, 2)(3, 4);"), ast_05);
    runTestCaseCSA(&us, SII_T("f(1, 2, 3)[4];"), ast_06);
    runTestCaseCSA(&us, SII_T("a[0] = 1;"), ast_07);
    runTestCaseCSA(&us, SII_T("/*RegExp*//a/;a/=1;/=/==/=/!=/=/===/=/!==/=/;function a(){}/=/;"), ast_regexp11);
    runTestCaseCSA(&us, SII_T("/*FunctionExpression*/function a(){};function(){};2*function a(){};{function a(){};}"), ast_funcexp_01);
    runTestCaseCSA(&us, SII_T("/*UnaryExpression*/typeof(typeof+typeof-typeof+1);"), ast_14);
    runTestCaseCSA(&us, SII_T("/*ArrayLiteral,RegExp*/var a = [2, {}, new Object(), function(){}, \"foo\", / aa\\/a/igm, /\\\\/];"), ast_15);
    runTestCaseCSA(&us, SII_T("var a;\na = [,];\na = [,,];\na = [,,,];\na = [1];\na = [1,];\na = [1,,];\na = [,1,,];\na = [,,1,,,2,,,];"), ast_arrayliteral1);

    /* semicolon */
    runTestCaseCSA(&us, SII_T("/*semicolon*/var a = 1\na+=1\nprint(a)"), ast_08);
    runTestCaseCSA(&us, SII_T("/*semicolon*/a = b\n++c\n"), ast_semi_01);
    runTestCaseCSA(&us, SII_T("/*semicolon*/a = b\n++c\n{ 1\n2 } 3\nreturn\na + b"), ast_09);
    runTestCaseCSA(&us, SII_T("/*semicolon*/do{break}while(true)\na = 1\n++\na\n{}\nfor(;;)\n++\na\nreturn"), ast_10);
    runTestCaseCSA(&us, SII_T("/*semicolon*/do {\n    ;\n} while(0)true;"), ast_semi_02);

    /* object literal */
    runTestCaseCSA(&us, SII_T("/*ObjectLiteral*/var a = {};"), ast_objectliteral00);
    runTestCaseCSA(&us, SII_T("/*ObjectLiteral*/var a = {a:\"\\n\\tfoo\", b:/ aa\\/a/igm, c:2, d:e, f:function(){}};"), ast_objectliteral01);
    runTestCaseCSA(&us, SII_T("/*ObjectLiteral*/var o = {get:function(){}, set:function(){}};"), ast_objectliteral02);
    runTestCaseCSA(&us, SII_T("/*ObjectLiteral*/var o = {get a() {}};"), ast_objectliteral03);
    runTestCaseCSA(&us, SII_T("/*ObjectLiteral*/var o = {set a() {}};"), ast_objectliteral04);
    runTestCaseCSA(&us, SII_T("/*ObjectLiteral*/var o = {a:7, get b() {}, set c() {}};"), ast_objectliteral05);
    runTestCaseCSA(&us, SII_T("/*ObjectLiteral*/var o = {a:7, get b() {return this.a+1; }, set c(x) {this.a = x/2}};"), ast_objectliteral06);
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("/*ObjectLiteral*/var o = {fet a() {}};"), sii_nil));
    runTestCaseCSA(&us, SII_T("/*ObjectLiteral with extra comma*/var a = {a:\"\\n\\tfoo\", b:/ aa\\/a/igm, c:2, d:e, f:function(){},};"), ast_objectliteral01);
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("/*ObjectLiteral with extra comma*/var a = {,};"), sii_nil));
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("/*ObjectLiteral with more comma*/var a = {a:\"\\n\\tfoo\", b:/ aa\\/a/igm, c:2, d:e, f:function(){},,};"), sii_nil));

    /* numeric literal */
    runTestCaseCSA(&us, SII_T("0"), ast_numericliteral_i0);
    runTestCaseCSA(&us, SII_T("1"), ast_numericliteral_i1);
    runTestCaseCSA(&us, SII_T("10"), ast_numericliteral_i10);
    runTestCaseCSA(&us, SII_T("0x0"), ast_numericliteral_i0);
    runTestCaseCSA(&us, SII_T("0x00"), ast_numericliteral_i0);
    runTestCaseCSA(&us, SII_T("0xa"), ast_numericliteral_i10);
    runTestCaseCSA(&us, SII_T("0xf"), ast_numericliteral_i15);
    runTestCaseCSA(&us, SII_T("0xA"), ast_numericliteral_i10);
    runTestCaseCSA(&us, SII_T("0xF"), ast_numericliteral_i15);
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("0x"), sii_nil));
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("0xZ"), sii_nil));
    runTestCaseCSA(&us, SII_T("00"), ast_numericliteral_i0);
    runTestCaseCSA(&us, SII_T("01"), ast_numericliteral_i1);
    runTestCaseCSA(&us, SII_T("08"), ast_numericliteral_i8);
    runTestCaseCSA(&us, SII_T("077"), ast_numericliteral_i63);
    runTestCaseCSA(&us, SII_T("080"), ast_numericliteral_i80);

    /* string literal */
    runTestCaseCSA(&us, SII_T("\"\\060\""), ast_stringliteral01);
    runTestCaseCSA(&us, SII_T("\"a\\\nb\\nc\""), ast_stringliteral02);
    runTestCaseCSA(&us, SII_T("\"a\\\rbc\""), ast_stringliteral03);
    runTestCaseCSA(&us, SII_T("\"a\\\nbc\""), ast_stringliteral03);
    runTestCaseCSA(&us, SII_T("\"a\\\r\nbc\""), ast_stringliteral03);
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("\"a\\\n\nbc\""), sii_nil));
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("\"a\\\n\rbc\""), sii_nil));
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("\"a\\\r\rbc\""), sii_nil));
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("1/#"), sii_nil));

    /* regexp literal */
    runTestCaseCSA(&us, SII_T("r0 = /#/; r1 = /$/; r2 = /a#/; r3 = /#$/;"), ast_regexpliteral01);
    runTestCaseCSA(&us, SII_T("r0 = /\\0/;"), ast_regexpliteral02);
    runTestCaseCSA(&us, SII_T("/\\c[a/]/; /[/]/; /[//]/;"), ast_regexpliteral03);
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("/* issue id:135156 */ re = /[z-a]/;"), sii_nil));
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("/[/"), sii_nil));
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("/\\"), sii_nil));

    /* unicode escape */
    runTestCaseCSA(&us, SII_T("var ab;"), ast_var_ab);
    runTestCaseCSA(&us, SII_T("var a\\u0062;"), ast_var_ab);
    runTestCaseCSA(&us, SII_T("var \\u0061\\u0062;"), ast_var_ab);
    runTestCaseCSA(&us, SII_T("var \\u0061b;"), ast_var_ab);
    /* PIERIS: 0230322 : Unicode escape which appears next to identifier must be valid as a part of identifier. */
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("var a\\u002b=1"), sii_nil));
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("var a\\u0020=1"), sii_nil));
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("var \\u0030=1"), sii_nil));

    /* null character */
    runTestCaseSSA(&us, SII_T("\0//\0\n/*\0*/"), 1, ast_nullchar_01);
    runTestCaseSSA(&us, SII_T("\"\0\""), 3, ast_nullchar_02);
    runTestCaseSSA(&us, SII_T("va\0r iden\0t"), 11, ast_nullchar_03);
    runTestCaseSSA(&us, SII_T("1\0""2.\0""3\0""e+\0""4"), 11, ast_nullchar_04);
    runTestCaseSSA(&us, SII_T("/\0/"), 3, ast_nullchar_05);

    /* html comment */
    runTestCaseCSA(&us, SII_T("<!-- html comment \n;;"), ast_htmlcomment_empty);
    runTestCaseCSA(&us, SII_T(";<!---->\n;"), ast_htmlcomment_empty);
    runTestCaseCSA(&us, SII_T(";<!--<!---->\n;"), ast_htmlcomment_empty);
    runTestCaseCSA(&us, SII_T("1<2;"), ast_htmlcomment_lt);
    runTestCaseCSA(&us, SII_T("1<!2;"), ast_htmlcomment_ltbang);
    runTestCaseCSA(&us, SII_T("1<!-2;"), ast_htmlcomment_ltbangminus);

    /* Call bracket property method */
    runTestCaseCSA(&us, SII_T("Object(100)['toString'](36);"), ast_call_bracket_prop_method_01);

    /* PIERIS: 0136528 : BLOCK with LABELLED_STATEMENT and LineTerminator */
    runTestCaseCSA(&us, SII_T("{a:1}"), ast_block_01);
    runTestCaseCSA(&us, SII_T("{a:1} 3"), ast_block_02);
    runTestCaseCSA(&us, SII_T("{a:1\n} 3"), ast_block_02);
    runTestCaseCSA(&us, SII_T("while(0){\n{a:1} 3\n}"), ast_block_03);
    runTestCaseCSA(&us, SII_T("while(0){\n{a:1\n} 3\n}"), ast_block_03);
    runTestCaseCSA(&us, SII_T("{a:1\n 2} 3"), ast_block_04);
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("{a:1, b:1}"), sii_nil));
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("while(0){\n  {a:1, b:1}\n}"), sii_nil));

    /* PIERIS: 0115698 : Unclosed multi comment */
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("/*"), ast_01));
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("/* *"), ast_01));

    /* Operators */
    runTestCaseCSA(&us, SII_T("/*PIERIS:0171965*/a&&b||c&&d"), ast_operator_01);
    runTestCaseCSA(&us, SII_T("/*PIERIS:0171965*/a||b&&c||d"), ast_operator_02);

    /* const keyword (non-standard) */
    runTestCaseCSA(&us, SII_T("const hoge = 1;"), ast_const_keyword_01);
    runTestCaseCSA(&us, SII_T("function f(){ const hoge = 1; }"), ast_const_keyword_02);

    /* PIERIS: 0222865 debugger keyword (non-standard) */
    runTestCaseCSA(&us, SII_T("debugger;"), ast_debugger_keyword_empty);
    runTestCaseCSA(&us, SII_T("debugger"), ast_debugger_keyword_empty);
    runTestCaseCSA(&us, SII_T("if (false) debugger;"), ast_debugger_keyword_if);
    runTestCaseCSA(&us, SII_T("if (false) debugger"), ast_debugger_keyword_if);
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("var debugger;"), sii_nil));
    SII_UT_ASSERT(!test_RunTestCaseCSA(&us, SII_T("function debugger() {}"), sii_nil));

    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSParserTestFixture_NewChildFixture) void
test_0002(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    /* var ACCESS; */
    sii_wchar src_var_access[] = {0x0076, 0x0061, 0x0072, 0x0020, 0xFF21, 0xFF23, 0xFF23, 0xFF25, 0xFF33, 0xFF33, 0x003B};
    /* var a; */
    sii_wchar src_var_a_vt[] = {0x0076, 0x0061, 0x0072, 0x0020, 0x000B, 0x0061, 0x003B};
    sii_wchar src_var_a_ff[] = {0x0076, 0x0061, 0x0072, 0x0020, 0x000C, 0x0061, 0x003B};
    sii_wchar src_var_a_nbsp[] = {0x0076, 0x0061, 0x0072, 0x0020, 0x00A0, 0x0061, 0x003B};
    /* a + b */
    /* ++c   */
    sii_wchar src_semi_ls[] = {0x0061, 0x0020, 0x003D, 0x0020, 0x0062, 0x2028, 0x002B, 0x002B, 0x0063};
    sii_wchar src_semi_ps[] = {0x0061, 0x0020, 0x003D, 0x0020, 0x0062, 0x2029, 0x002B, 0x002B, 0x0063};

    jsFUniversalState_Initialize(&us);

    /* unicode */
    runTestCaseSS(&us, src_var_access, 11, sii_nil);
    runTestCaseSS(&us, src_var_a_vt, 7, ast_var_a);
    runTestCaseSS(&us, src_var_a_ff, 7, ast_var_a);
    runTestCaseSS(&us, src_var_a_nbsp, 7, ast_var_a);
    runTestCaseSS(&us, src_semi_ls, 9, ast_semi_01);
    runTestCaseSS(&us, src_semi_ps, 9, ast_semi_01);

    jsFUniversalState_Finalize(&us);
}


#ifdef SII_CONFIG_DEBUG
SII_UT_TESTCASE(utFJSParserTestFixture_NewChildFixture) void
test_usercancel_01(utFTestFixture *in_fixture)
{
    jsFState *s;
    sii_bool ok;
    jsFParser_POLL ret;
    sii_int i;
    FStringBuilder sb;
    FString *fs;
    jsFUniversalState us;

    /* This test checks if memory leank occurs in certain situation.    */
    /* To check result, see memory leak summary.                        */
    jsFUniversalState_Initialize(&us);

    s = jsFState_New(&us);
    jsFState_PrepareStandardObjects(s);

    s->fProgram = jsFProgram_New(s, jsFExecContext_TYPE_PROGRAM);

    FStringBuilder_Initialize(&sb);
    SII_VERIFY(FStringBuilder_AppendCSA(&sb, SII_T("var ")));
    for (i = 0; i < jsFParser_MAX_PROGRESS_CHARS; i++) {
        SII_VERIFY(FStringBuilder_AppendCSA(&sb, SII_T("v")));
        SII_VERIFY(FStringBuilder_AppendInt(&sb, i));
        SII_VERIFY(FStringBuilder_AppendCSA(&sb, SII_T(", ")));
    }
    SII_VERIFY(FStringBuilder_AppendCSA(&sb, SII_T(", last;")));
    fs = FStringBuilder_ToString(&sb);
    jsFProgram_AppendText(s->fProgram, FString_GetBuffer(fs), FString_Length(fs));
    FString_Delete(fs);
    FStringBuilder_Finalize(&sb);

    for (i = 0; i < 1; i++) {
        ret = jsFParser_Progress(s->fProgram->fParser);
    }
    SII_UT_ASSERT(ret == jsFParser_POLL_CONTINUE);

    jsFProgram_Delete(s->fProgram);

    jsFState_Delete(s);

    jsFUniversalState_Finalize(&us);
}
#endif
