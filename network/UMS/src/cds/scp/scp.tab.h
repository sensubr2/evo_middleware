/* A Bison parser, made by GNU Bison 2.4.2.  */

/* Skeleton interface for Bison's Yacc-like parsers in C

      Copyright (C) 1984, 1989-1990, 2000-2006, 2009-2010 Free Software
   Foundation, Inc.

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
     UMS_SCP_ASTERIX = 258,
     UMS_SCP_LPAREN = 259,
     UMS_SCP_RPAREN = 260,
     UMS_SCP_OR = 261,
     UMS_SCP_AND = 262,
     UMS_SCP_GTE = 263,
     UMS_SCP_GT = 264,
     UMS_SCP_LTE = 265,
     UMS_SCP_LT = 266,
     UMS_SCP_NE = 267,
     UMS_SCP_EQ = 268,
     UMS_SCP_EXISTS = 269,
     UMS_SCP_DERIVEDFROM = 270,
     UMS_SCP_DOESNOTCONTAIN = 271,
     UMS_SCP_CONTAINS = 272,
     UMS_SCP_TRUE = 273,
     UMS_SCP_FALSE = 274,
     UMS_SCP_PROPERTY = 275,
     UMS_SCP_QUOTED_TEXT = 276
   };
#endif

#define UMS_SCP_ASTERIX 258
#define UMS_SCP_LPAREN 259
#define UMS_SCP_RPAREN 260
#define UMS_SCP_OR 261
#define UMS_SCP_AND 262
#define UMS_SCP_GTE 263
#define UMS_SCP_GT 264
#define UMS_SCP_LTE 265
#define UMS_SCP_LT 266
#define UMS_SCP_NE 267
#define UMS_SCP_EQ 268
#define UMS_SCP_EXISTS 269
#define UMS_SCP_DERIVEDFROM 270
#define UMS_SCP_DOESNOTCONTAIN 271
#define UMS_SCP_CONTAINS 272
#define UMS_SCP_TRUE 273
#define UMS_SCP_FALSE 274
#define UMS_SCP_PROPERTY 275
#define UMS_SCP_QUOTED_TEXT 276


#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union YYSTYPE
{


    char *string;
    int op;
    struct UMS_SCP_Node * pNode;



} YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
#endif



#if ! defined YYLTYPE && ! defined YYLTYPE_IS_DECLARED
typedef struct YYLTYPE
{
  int first_line;
  int first_column;
  int last_line;
  int last_column;
} YYLTYPE;
# define yyltype YYLTYPE /* obsolescent; will be withdrawn */
# define YYLTYPE_IS_DECLARED 1
# define YYLTYPE_IS_TRIVIAL 1
#endif



