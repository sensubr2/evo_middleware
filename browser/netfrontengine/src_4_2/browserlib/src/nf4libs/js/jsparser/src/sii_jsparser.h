
/* A Bison parser, made by GNU Bison 2.4.1.  */

/* Skeleton interface for Bison's Yacc-like parsers in C
   
      Copyright (C) 1984, 1989, 1990, 2000, 2001, 2002, 2003, 2004, 2005, 2006
   Free Software Foundation, Inc.
   
   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
   
   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.
   
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.
   
   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */


/* Tokens.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
   /* Put the tokens into the symbol table, so that GDB and other debuggers
      know about them.  */
   enum yytokentype {
     jsFParser_TOKEN_THIS = 258,
     jsFParser_TOKEN_VAR = 259,
     jsFParser_TOKEN_NEW = 260,
     jsFParser_TOKEN_DELETE = 261,
     jsFParser_TOKEN_VOID = 262,
     jsFParser_TOKEN_TYPEOF = 263,
     jsFParser_TOKEN_INSTANCEOF = 264,
     jsFParser_TOKEN_THROW = 265,
     jsFParser_TOKEN_TRY = 266,
     jsFParser_TOKEN_CATCH = 267,
     jsFParser_TOKEN_FINALLY = 268,
     jsFParser_TOKEN_FUNCTION = 269,
     jsFParser_TOKEN_IF = 270,
     jsFParser_TOKEN_ELSE = 271,
     jsFParser_TOKEN_DO = 272,
     jsFParser_TOKEN_WHILE = 273,
     jsFParser_TOKEN_FOR = 274,
     jsFParser_TOKEN_CONTINUE = 275,
     jsFParser_TOKEN_BREAK = 276,
     jsFParser_TOKEN_RETURN = 277,
     jsFParser_TOKEN_WITH = 278,
     jsFParser_TOKEN_SWITCH = 279,
     jsFParser_TOKEN_CASE = 280,
     jsFParser_TOKEN_DEFAULT = 281,
     jsFParser_TOKEN_OP_LINETERMINATOR_PLUSPLUS = 282,
     jsFParser_TOKEN_OP_PLUSPLUS = 283,
     jsFParser_TOKEN_OP_LINETERMINATOR_MINUSMINUS = 284,
     jsFParser_TOKEN_OP_MINUSMINUS = 285,
     jsFParser_TOKEN_OP_PLUS = 286,
     jsFParser_TOKEN_OP_MINUS = 287,
     jsFParser_TOKEN_OP_TILDE = 288,
     jsFParser_TOKEN_OP_BANG = 289,
     jsFParser_TOKEN_OP_SLASH = 290,
     jsFParser_TOKEN_OP_PERCENT = 291,
     jsFParser_TOKEN_OP_IN = 292,
     jsFParser_TOKEN_OP_GT = 293,
     jsFParser_TOKEN_OP_LT = 294,
     jsFParser_TOKEN_OP_LTLT = 295,
     jsFParser_TOKEN_OP_GTGT = 296,
     jsFParser_TOKEN_OP_GTGTGT = 297,
     jsFParser_TOKEN_OP_EQEQ = 298,
     jsFParser_TOKEN_OP_BANGEQ = 299,
     jsFParser_TOKEN_OP_EQEQEQ = 300,
     jsFParser_TOKEN_OP_BANGEQEQ = 301,
     jsFParser_TOKEN_OP_AMP = 302,
     jsFParser_TOKEN_OP_HAT = 303,
     jsFParser_TOKEN_OP_BAR = 304,
     jsFParser_TOKEN_OP_AMPAMP = 305,
     jsFParser_TOKEN_OP_BARBAR = 306,
     jsFParser_TOKEN_OP_EQ = 307,
     jsFParser_TOKEN_OP_STAREQ = 308,
     jsFParser_TOKEN_OP_SLASHEQ = 309,
     jsFParser_TOKEN_OP_PERCENTEQ = 310,
     jsFParser_TOKEN_OP_PLUSEQ = 311,
     jsFParser_TOKEN_OP_MINUSEQ = 312,
     jsFParser_TOKEN_OP_LTLTEQ = 313,
     jsFParser_TOKEN_OP_GTGTEQ = 314,
     jsFParser_TOKEN_OP_GTGTGTEQ = 315,
     jsFParser_TOKEN_OP_AMPEQ = 316,
     jsFParser_TOKEN_OP_HATEQ = 317,
     jsFParser_TOKEN_OP_BAREQ = 318,
     jsFParser_TOKEN_IDENTIFIER = 319,
     jsFParser_TOKEN_STRINGLITERAL = 320,
     jsFParser_TOKEN_NUMERICLITERAL = 321,
     jsFParser_TOKEN_REGEXPLITERAL = 322,
     jsFParser_TOKEN_NULL = 323,
     jsFParser_TOKEN_TRUE = 324,
     jsFParser_TOKEN_FALSE = 325,
     jsFParser_TOKEN_DEBUGGER = 326,
     jsFParser_SYM_QUESTION = 327,
     jsFParser_SYM_SEMI = 328,
     jsFParser_SYM_COLON = 329,
     jsFParser_SYM_COMMA = 330,
     jsFParser_SYM_LPAREN = 331,
     jsFParser_SYM_RPAREN = 332,
     jsFParser_SYM_LBRACE = 333,
     jsFParser_SYM_RBRACE = 334,
     jsFParser_SYM_LBRACKET = 335,
     jsFParser_SYM_RBRACKET = 336,
     jsFParser_SYM_DOT = 337,
     jsFParser_TOKEN_OP_GTEQ = 338,
     jsFParser_TOKEN_OP_LTEQ = 339,
     jsFParser_TOKEN_OP_STAR = 340,
     U_PREDEC = 341,
     U_PREINC = 342,
     U_POSTDEC = 343,
     U_POSTINC = 344,
     U_NEGATIVE = 345,
     U_POSITIVE = 346,
     U_LOWER_THAN_ELSE = 347
   };
#endif

typedef struct _sDebugParams
{
	   sii_double baseYYSTYPE;
	   sii_int fLineNumber;
	   sii_int fLineCol;
}sDebugParams;


#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union YYSTYPE
{


    jsFSyntaxNode *fSynNode;
    sii_double fNumber;
    jsFCellString *fString;
    jsFCellObject *fRegExp;
    sii_int fPos;
	sDebugParams fDebugParams;



} YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
#endif




