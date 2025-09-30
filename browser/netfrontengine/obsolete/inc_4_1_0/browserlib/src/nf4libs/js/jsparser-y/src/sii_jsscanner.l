/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

[reserved_words]
"this"          {return jsFParser_TOKEN_THIS;}
"var"           {return jsFParser_TOKEN_VAR;}
"new"           {return jsFParser_TOKEN_NEW;}
"delete"        {return jsFParser_TOKEN_DELETE;}
"void"          {return jsFParser_TOKEN_VOID;}
"typeof"        {return jsFParser_TOKEN_TYPEOF;}
"instanceof"    {return jsFParser_TOKEN_INSTANCEOF;}
"throw"         {return jsFParser_TOKEN_THROW;}
"try"           {return jsFParser_TOKEN_TRY;}
"catch"         {return jsFParser_TOKEN_CATCH;}
"finally"       {return jsFParser_TOKEN_FINALLY;}
"function"      {return jsFParser_TOKEN_FUNCTION;}
"if"            {return jsFParser_TOKEN_IF;}
"else"          {return jsFParser_TOKEN_ELSE;}
"do"            {return jsFParser_TOKEN_DO;}
"while"         {return jsFParser_TOKEN_WHILE;}
"for"           {return jsFParser_TOKEN_FOR;}
"continue"      {return jsFParser_TOKEN_CONTINUE;}
"break"         {return jsFParser_TOKEN_BREAK;}
"return"        {return jsFParser_TOKEN_RETURN;}
"with"          {return jsFParser_TOKEN_WITH;}
"switch"        {return jsFParser_TOKEN_SWITCH;}
"case"          {return jsFParser_TOKEN_CASE;}
"default"       {return jsFParser_TOKEN_DEFAULT;}
"null"          {return jsFParser_TOKEN_NULL;}
"true"          {return jsFParser_TOKEN_TRUE;}
"false"         {return jsFParser_TOKEN_FALSE;}

/* reserved words which are not defined in practice can be used in street script contents */
#"abstract"      {return jsFParser_TOKEN_ABSTRACT;}
#"enum"          {return jsFParser_TOKEN_ENUM;}
#"int"           {return jsFParser_TOKEN_INT;}
#"short"         {return jsFParser_TOKEN_SHORT;}
#"boolean"       {return jsFParser_TOKEN_BOOLEAN;}
#"export"        {return jsFParser_TOKEN_EXPORT;}
#"interface"     {return jsFParser_TOKEN_INTERFACE;}
#"static"        {return jsFParser_TOKEN_STATIC;}
#"byte"          {return jsFParser_TOKEN_BYTE;}
#"extends"       {return jsFParser_TOKEN_EXTENDS;}
#"long"          {return jsFParser_TOKEN_LONG;}
#"super"         {return jsFParser_TOKEN_SUPER;}
#"char"          {return jsFParser_TOKEN_CHAR;}
#"final"         {return jsFParser_TOKEN_FINAL;}
#"native"        {return jsFParser_TOKEN_NATIVE;}
#"synchronized"  {return jsFParser_TOKEN_SYNCHRONIZED;}
#"class"         {return jsFParser_TOKEN_CLASS;}
#"float"         {return jsFParser_TOKEN_FLOAT;}
#"package"       {return jsFParser_TOKEN_PACKAGE;}
#"throws"        {return jsFParser_TOKEN_THROWS;}
#"const"         {return jsFParser_TOKEN_CONST;}
#"goto"          {return jsFParser_TOKEN_GOTO;}
#"private"       {return jsFParser_TOKEN_PRIVATE;}
#"transient"     {return jsFParser_TOKEN_TRANSIENT;}
#"debugger"      {return jsFParser_TOKEN_DEBUGGER;}
#"implements"    {return jsFParser_TOKEN_IMPLEMENTS;}
#"protected"     {return jsFParser_TOKEN_PROTECTED;}
#"volatile"      {return jsFParser_TOKEN_VOLATILE;}
#"double"        {return jsFParser_TOKEN_DOUBLE;}
#"import"        {return jsFParser_TOKEN_IMPORT;}
#"public"        {return jsFParser_TOKEN_PUBLIC;}

"in"            {return jsFParser_TOKEN_OP_IN;}

[operators]
"++"            {if (self->fSeparatedByLineTerminator) {return jsFParser_TOKEN_OP_LINETERMINATOR_PLUSPLUS;} else {return jsFParser_TOKEN_OP_PLUSPLUS;}}
"--"            {if (self->fSeparatedByLineTerminator) {return jsFParser_TOKEN_OP_LINETERMINATOR_MINUSMINUS;} else {return jsFParser_TOKEN_OP_MINUSMINUS;}}
"+"             {return jsFParser_TOKEN_OP_PLUS;}
"-"             {return jsFParser_TOKEN_OP_MINUS;}
"~"             {return jsFParser_TOKEN_OP_TILDE;}
"!"             {return jsFParser_TOKEN_OP_BANG;}
"*"             {return jsFParser_TOKEN_OP_STAR;}
"%"             {return jsFParser_TOKEN_OP_PERCENT;}
">"             {return jsFParser_TOKEN_OP_GT;}
">="            {return jsFParser_TOKEN_OP_GTEQ;}
">>"            {return jsFParser_TOKEN_OP_GTGT;}
">>>"           {return jsFParser_TOKEN_OP_GTGTGT;}
"=="            {return jsFParser_TOKEN_OP_EQEQ;}
"!="            {return jsFParser_TOKEN_OP_BANGEQ;}
"==="           {return jsFParser_TOKEN_OP_EQEQEQ;}
"!=="           {return jsFParser_TOKEN_OP_BANGEQEQ;}
"&"             {return jsFParser_TOKEN_OP_AMP;}
"^"             {return jsFParser_TOKEN_OP_HAT;}
"|"             {return jsFParser_TOKEN_OP_BAR;}
"&&"            {return jsFParser_TOKEN_OP_AMPAMP;}
"||"            {return jsFParser_TOKEN_OP_BARBAR;}
"="             {return jsFParser_TOKEN_OP_EQ;}
"*="            {return jsFParser_TOKEN_OP_STAREQ;}
"%="            {return jsFParser_TOKEN_OP_PERCENTEQ;}
"+="            {return jsFParser_TOKEN_OP_PLUSEQ;}
"-="            {return jsFParser_TOKEN_OP_MINUSEQ;}
">>="           {return jsFParser_TOKEN_OP_GTGTEQ;}
">>>="          {return jsFParser_TOKEN_OP_GTGTGTEQ;}
"&="            {return jsFParser_TOKEN_OP_AMPEQ;}
"^="            {return jsFParser_TOKEN_OP_HATEQ;}
"|="            {return jsFParser_TOKEN_OP_BAREQ;}

"?"             {return jsFParser_SYM_QUESTION;}
";"             {return jsFParser_SYM_SEMI;}
":"             {return jsFParser_SYM_COLON;}
","             {return jsFParser_SYM_COMMA;}
"("             {return jsFParser_SYM_LPAREN;}
")"             {return jsFParser_SYM_RPAREN;}
"{"             {return jsFParser_SYM_LBRACE;}
"}"             {return jsFParser_SYM_RBRACE;}
"["             {return jsFParser_SYM_LBRACKET;}
"]"             {return jsFParser_SYM_RBRACKET;}
