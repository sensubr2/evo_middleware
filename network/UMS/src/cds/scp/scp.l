
%{
#include "scp.tab.h"
#include "scp_priv.h"
#include "scp_util.h"

/* Disable default YY_INPUT implementation.
* The reason is as the following:
* - the macro is used to read a buffer 
*     from standard input or a file. This feature will be not in use
* - the macro uses getc API, which is out of Fusion POSIX subset 
*/
#define YY_INPUT(buf,result,max_size)

/* This defenition is required for STBS,
* as its stdio.h version does not include this macro */    
#ifndef EOF    
#define	EOF	(-1)

/* Define the following functions from stdio.h for STBS 
 * which stdio.h version does not include them.
 * Just to force successfull compilation. */
int fileno(FILE * f)
{
    UMS_DECLARE_FN();

    UMS_LOG_FATAL(("This function should not be used"));

    return 0;
}

int isatty(int desc)
{
    UMS_DECLARE_FN();

    UMS_LOG_FATAL(("This function should not be used"));

    return 0;
}

#endif
    
/* Fixing lack of prototype warnings.
 * The bug was raised on flex to fix this issue.
 * For details see:
 * http://sourceforge.net/tracker/index.php?func=detail&aid=3029024&group_id=97492&atid=618177
 */
int SCP_get_column  (yyscan_t yyscanner);
void SCP_set_column (int  column_no , yyscan_t yyscanner);
    
%}

%option bison-bridge bison-locations
%option reentrant
%option noyywrap
%option noyyalloc
%option noyyrealloc
%option noyyfree
%option nounput
%option header-file="scp_lex.h"
%option prefix="SCP_"
%option outfile="scp_lex.c"

UMS_SCP_IDENT [A-z][A-z0-9]*

UMS_SCP_NS {UMS_SCP_IDENT}
UMS_SCP_QNAME {UMS_SCP_IDENT}|{UMS_SCP_NS}:{UMS_SCP_IDENT}
UMS_SCP_ELEMENT {UMS_SCP_QNAME}
UMS_SCP_ATTR    {UMS_SCP_ELEMENT}@{UMS_SCP_QNAME}
UMS_SCP_PROPERTY {UMS_SCP_ELEMENT}|{UMS_SCP_ATTR}

UMS_SCP_QUOTED_TEXT \"[^\"]*\"

%%

"*" { return UMS_SCP_ASTERIX; }

"(" { return UMS_SCP_LPAREN; }
")" { return UMS_SCP_RPAREN; }

"or" { yylval->op = UMS_SCP_OR; return UMS_SCP_OR; }
"and" { yylval->op = UMS_SCP_AND; return UMS_SCP_AND; }

"=" { yylval->op = UMS_SCP_EQ; return UMS_SCP_EQ; }
"!=" { yylval->op = UMS_SCP_NE; return UMS_SCP_NE; }
"<" { yylval->op = UMS_SCP_LT; return UMS_SCP_LT; }
"<=" { yylval->op = UMS_SCP_LTE; return UMS_SCP_LTE; }
">" { yylval->op = UMS_SCP_GT; return UMS_SCP_GT; }
">=" { yylval->op = UMS_SCP_GTE;return UMS_SCP_GTE; }

"contains" { yylval->op = UMS_SCP_CONTAINS; return UMS_SCP_CONTAINS; }
"doesNotContain" { yylval->op = UMS_SCP_DOESNOTCONTAIN; return UMS_SCP_DOESNOTCONTAIN; }
"derivedfrom" { yylval->op = UMS_SCP_DERIVEDFROM; return UMS_SCP_DERIVEDFROM; }
"exists" { yylval->op = UMS_SCP_EXISTS; return UMS_SCP_EXISTS; }

"true" { yylval->string = UMS_SCP_strdup("true"); return UMS_SCP_TRUE; }
"false" { yylval->string = UMS_SCP_strdup("false"); return UMS_SCP_FALSE; }

{UMS_SCP_PROPERTY} { yylval->string = UMS_SCP_strdup(yytext); return UMS_SCP_PROPERTY; }

{UMS_SCP_QUOTED_TEXT} { yylval->string = UMS_SCP_strdup(yytext); return UMS_SCP_QUOTED_TEXT; }

%%

void *SCP_alloc (yy_size_t size, yyscan_t yyscanner)
{
    return UMS_SCP_malloc(size);
}

void *SCP_realloc (void * ptr, yy_size_t size , yyscan_t yyscanner)
{
    return UMS_SCP_realloc(ptr, size);
}

void SCP_free (void * pMemBuffer,yyscan_t yyscanner )
{
    UMS_SCP_free(pMemBuffer);
}
