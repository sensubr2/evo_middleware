
%{
#include <stdio.h>
#include <stdint.h>
#include "scp.tab.h"
#include "scp_lex.h"
#include "scp_priv.h"
#include "scp_util.h"

#define YYLEX_PARAM scaninfo
#define YYMALLOC UMS_SCP_malloc
#define YYREALLOC UMS_SCP_realloc
#define YYFREE UMS_SCP_free

/* This macro defines initial depth of the parser's stack
 * of tokens which can be shifted and not reduced.
 * In the search criteria grammar this occurs in the following cases:
 * -  Consecutive ORs appear in criteria;
 * -  Parenthesis are used in expression */
#define YYINITDEPTH 10
/* This macro defines maximal depth of the parser's stack
 * of tokens which can be shifted and not reduced */
#define YYMAXDEPTH 100

void SCP_error(YYLTYPE * yyloc,
			   struct UMS_SCP_Node ** pRootNode,
			   yyscan_t scaninfo, char const *msg);
%}

/* Report location of parse errors */
%locations

/* This parser needs to be re-entrant */
/*%define api.pure*/
%pure_parser
/* Defining proprietary namespace*/
%name-prefix="SCP_"
/* Don't generate #line directives */
%no-lines
/* This parameter is required to get pointer of the parse tree root node,
 * when parsing is finished */
%parse-param {struct UMS_SCP_Node ** pRootNode }
/* This parameter is required when pure parser is defined */
%parse-param {yyscan_t scaninfo }
%union {
    char *string;
    int op;
    struct UMS_SCP_Node * pNode;
}


%token UMS_SCP_ASTERIX

%token UMS_SCP_LPAREN
%token <op> UMS_SCP_RPAREN

%left <op> UMS_SCP_OR
%left <op> UMS_SCP_AND

%nonassoc <op> UMS_SCP_EQ UMS_SCP_NE UMS_SCP_LT UMS_SCP_LTE UMS_SCP_GT UMS_SCP_GTE
%nonassoc <op> UMS_SCP_CONTAINS UMS_SCP_DOESNOTCONTAIN UMS_SCP_DERIVEDFROM UMS_SCP_EXISTS

%token <string> UMS_SCP_TRUE
%token <string> UMS_SCP_FALSE


%token <string> UMS_SCP_PROPERTY
%token <string> UMS_SCP_QUOTED_TEXT

%type <pNode> expr rel_expr
%type <op> rel_op string_op binary_op exists_op
%type <string> bool_val

/* If parsing failed in the middle, the nodes and strings which were created
 * till the point of failure should be deleted to prevent memory leak. */

%destructor
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Destructor of sub-tree[0x%x]\n", $$));
    if ($$ != NULL)
    {
        UMS_SCP_FreeNodes($$);
    }
} expr

%destructor
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Destructor of node[0x%x]\n", $$));
    if ($$ != NULL)
    {
        UMS_SCP_nodeFree($$);
    }
} rel_expr

%destructor
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Destructor of string[0x%x]\n", $$));
    if ($$ != NULL)
    {
        UMS_SCP_free($$);
    }
} UMS_SCP_PROPERTY UMS_SCP_QUOTED_TEXT UMS_SCP_TRUE UMS_SCP_FALSE

%start crit

%%

crit
    :
    UMS_SCP_ASTERIX
    | expr { *pRootNode = $1; };

expr
    : rel_expr { $$ = $1; }
    | expr UMS_SCP_AND expr
        {
            $$ = UMS_SCP_addBinaryOp($1, $2, $3);
            if ($$ == NULL)
            {
                UMS_SCP_FreeNodes($1);
                UMS_SCP_FreeNodes($3);
                YYABORT;
            }
        }
    | expr UMS_SCP_OR expr
        {
            $$ = UMS_SCP_addBinaryOp($1, $2, $3);
            if ($$ == NULL)
            {
                UMS_SCP_FreeNodes($1);
                UMS_SCP_FreeNodes($3);
                YYABORT;
            }
        }
    | UMS_SCP_LPAREN expr UMS_SCP_RPAREN
        {
            $$ = UMS_SCP_addUnaryOp($2, $3);
            if ($$ == NULL)
            {
                UMS_SCP_FreeNodes($2);
                YYABORT;
            }
        };

rel_expr
    : UMS_SCP_PROPERTY binary_op UMS_SCP_QUOTED_TEXT
        {
            $$ = UMS_SCP_addBasicTerm($1, $2, $3);
            UMS_SCP_free($1);
            UMS_SCP_free($3);
            if ($$ == NULL)
            {
                YYABORT;
            }
        }
    | UMS_SCP_PROPERTY exists_op bool_val
        {
            $$ = UMS_SCP_addBasicTerm($1, $2, $3);
            UMS_SCP_free($1);
            UMS_SCP_free($3);
            if ($$ == NULL)
            {
                YYABORT;
            }
        };

binary_op
    : rel_op
    | string_op;

rel_op: UMS_SCP_EQ|UMS_SCP_NE|UMS_SCP_LT|UMS_SCP_LTE|UMS_SCP_GT|UMS_SCP_GTE;

string_op: UMS_SCP_CONTAINS|UMS_SCP_DOESNOTCONTAIN|UMS_SCP_DERIVEDFROM;

exists_op: UMS_SCP_EXISTS;

bool_val: UMS_SCP_TRUE|UMS_SCP_FALSE;

%%

void SCP_error(YYLTYPE * yyloc,
			   struct UMS_SCP_Node ** pRootNode,
			   yyscan_t scaninfo, char const *msg)
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("%s", msg));
}
