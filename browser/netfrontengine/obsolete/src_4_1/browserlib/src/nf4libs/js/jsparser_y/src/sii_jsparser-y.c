/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2008-2010 ACCESS CO., LTD. All rights reserved.
 *
 */



/* Identify Bison output.  */
#define YYBISON 1

/* Bison version.  */
#define YYBISON_VERSION "2.4.1"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 1

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1

/* Using locations.  */
#define YYLSP_NEEDED 0



/* Copy the first part of user declarations.  */


/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/memory.h>
#include <sii/string.h>
#include <sii/jsparser.h>
#include "sii_jsparser-y.h"

#define YYDEBUG 0

#define YYPARSE_PARAM self
#define YYLEX_PARAM self
#define YYMALLOC sii_memory_alloc
#define YYFREE sii_memory_free

void yyerror(void *self, char const *);




/* Enabling traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif

/* Enabling verbose error messages.  */
#ifdef YYERROR_VERBOSE
# undef YYERROR_VERBOSE
# define YYERROR_VERBOSE 1
#else
# define YYERROR_VERBOSE 0
#endif

/* Enabling the token table.  */
#ifndef YYTOKEN_TABLE
# define YYTOKEN_TABLE 0
#endif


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
     jsFParser_SYM_QUESTION = 326,
     jsFParser_SYM_SEMI = 327,
     jsFParser_SYM_COLON = 328,
     jsFParser_SYM_COMMA = 329,
     jsFParser_SYM_LPAREN = 330,
     jsFParser_SYM_RPAREN = 331,
     jsFParser_SYM_LBRACE = 332,
     jsFParser_SYM_RBRACE = 333,
     jsFParser_SYM_LBRACKET = 334,
     jsFParser_SYM_RBRACKET = 335,
     jsFParser_SYM_DOT = 336,
     jsFParser_TOKEN_OP_GTEQ = 337,
     jsFParser_TOKEN_OP_LTEQ = 338,
     jsFParser_TOKEN_OP_STAR = 339,
     U_PREDEC = 340,
     U_PREINC = 341,
     U_POSTDEC = 342,
     U_POSTINC = 343,
     U_NEGATIVE = 344,
     U_POSITIVE = 345,
     U_LOWER_THAN_ELSE = 346
   };
#endif



#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union YYSTYPE
{


    jsFSyntaxNode *fSynNode;
    sii_double fNumber;
    FString *fString;
    jsFCellObject *fRegExp;
    sii_int fPos;



} YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
#endif


/* Copy the second part of user declarations.  */



#ifdef short
# undef short
#endif

#ifdef YYTYPE_UINT8
typedef YYTYPE_UINT8 yytype_uint8;
#else
typedef unsigned char yytype_uint8;
#endif

#ifdef YYTYPE_INT8
typedef YYTYPE_INT8 yytype_int8;
#elif (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
typedef signed char yytype_int8;
#else
typedef short int yytype_int8;
#endif

#ifdef YYTYPE_UINT16
typedef YYTYPE_UINT16 yytype_uint16;
#else
typedef unsigned short int yytype_uint16;
#endif

#ifdef YYTYPE_INT16
typedef YYTYPE_INT16 yytype_int16;
#else
typedef short int yytype_int16;
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif ! defined YYSIZE_T && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned int
# endif
#endif

#define YYSIZE_MAXIMUM ((YYSIZE_T) -1)

#ifndef YY_
# if YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(msgid) dgettext ("bison-runtime", msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(msgid) msgid
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YYUSE(e) ((void) (e))
#else
# define YYUSE(e) /* empty */
#endif

/* Identity function, used to suppress warnings about constant conditions.  */
#ifndef lint
# define YYID(n) (n)
#else
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static int
YYID (int yyi)
#else
static int
YYID (yyi)
    int yyi;
#endif
{
  return yyi;
}
#endif

#if ! defined yyoverflow || YYERROR_VERBOSE

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined _STDLIB_H && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#     ifndef _STDLIB_H
#      define _STDLIB_H 1
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's `empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (YYID (0))
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined _STDLIB_H \
       && ! ((defined YYMALLOC || defined malloc) \
	     && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef _STDLIB_H
#    define _STDLIB_H 1
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined _STDLIB_H && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined _STDLIB_H && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* ! defined yyoverflow || YYERROR_VERBOSE */


#if (! defined yyoverflow \
     && (! defined __cplusplus \
	 || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yytype_int16 yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (sizeof (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (sizeof (yytype_int16) + sizeof (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

/* Copy COUNT objects from FROM to TO.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(To, From, Count) \
      __builtin_memcpy (To, From, (Count) * sizeof (*(From)))
#  else
#   define YYCOPY(To, From, Count)		\
      do					\
	{					\
	  YYSIZE_T yyi;				\
	  for (yyi = 0; yyi < (Count); yyi++)	\
	    (To)[yyi] = (From)[yyi];		\
	}					\
      while (YYID (0))
#  endif
# endif

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)				\
    do									\
      {									\
	YYSIZE_T yynewbytes;						\
	YYCOPY (&yyptr->Stack_alloc, Stack, yysize);			\
	Stack = &yyptr->Stack_alloc;					\
	yynewbytes = yystacksize * sizeof (*Stack) + YYSTACK_GAP_MAXIMUM; \
	yyptr += yynewbytes / sizeof (*yyptr);				\
      }									\
    while (YYID (0))

#endif

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  115
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   2375

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  92
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  52
/* YYNRULES -- Number of rules.  */
#define YYNRULES  247
/* YYNRULES -- Number of states.  */
#define YYNSTATES  514

/* YYTRANSLATE(YYLEX) -- Bison symbol number corresponding to YYLEX.  */
#define YYUNDEFTOK  2
#define YYMAXUTOK   346

#define YYTRANSLATE(YYX)						\
  ((unsigned int) (YYX) <= YYMAXUTOK ? yytranslate[YYX] : YYUNDEFTOK)

/* YYTRANSLATE[YYLEX] -- Bison symbol number corresponding to YYLEX.  */
static const yytype_uint8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,    88,    89,    90,    91
};

#if YYDEBUG
/* YYPRHS[YYN] -- Index of the first RHS symbol of rule number YYN in
   YYRHS.  */
static const yytype_uint16 yyprhs[] =
{
       0,     0,     3,     4,     6,     8,    10,    13,    16,    19,
      23,    25,    27,    30,    33,    35,    37,    44,    52,    60,
      69,    71,    75,    78,    82,    86,    91,    97,    99,   102,
     106,   111,   113,   116,   123,   131,   139,   148,   149,   151,
     153,   156,   159,   161,   164,   167,   170,   173,   176,   179,
     182,   185,   188,   191,   194,   196,   200,   204,   208,   212,
     216,   220,   224,   228,   232,   236,   240,   244,   248,   252,
     256,   260,   264,   268,   272,   276,   280,   284,   288,   290,
     294,   298,   302,   306,   310,   314,   318,   322,   326,   330,
     334,   338,   342,   346,   350,   354,   358,   362,   366,   370,
     374,   378,   379,   381,   383,   387,   389,   393,   395,   399,
     401,   405,   407,   411,   413,   417,   425,   431,   432,   442,
     450,   456,   465,   475,   486,   494,   503,   510,   518,   526,
     535,   544,   554,   558,   563,   568,   574,   577,   581,   589,
     594,   604,   606,   607,   613,   617,   619,   622,   623,   628,
     630,   632,   635,   636,   641,   645,   646,   652,   655,   656,
     661,   665,   666,   672,   676,   677,   683,   689,   693,   695,
     699,   700,   706,   708,   714,   718,   722,   726,   730,   734,
     738,   742,   746,   750,   754,   758,   762,   764,   770,   774,
     778,   782,   786,   790,   794,   798,   802,   806,   810,   814,
     818,   820,   826,   832,   839,   846,   854,   861,   869,   877,
     886,   891,   895,   899,   901,   903,   905,   907,   909,   911,
     913,   914,   918,   919,   923,   925,   929,   932,   937,   941,
     945,   949,   951,   957,   963,   969,   973,   975,   978,   981,
     984,   989,   993,   996,  1000,  1002,  1006,  1008
};

/* YYRHS -- A `-1'-separated list of the rules' RHS.  */
static const yytype_int16 yyrhs[] =
{
      93,     0,    -1,    -1,    94,    -1,    99,    -1,   124,    -1,
      94,    99,    -1,    94,   124,    -1,    77,    78,    -1,    77,
      96,    78,    -1,    99,    -1,   124,    -1,    96,    99,    -1,
      96,   124,    -1,    77,    -1,    78,    -1,    14,    64,    75,
      76,    97,    98,    -1,    14,    64,    75,    76,    97,    94,
      98,    -1,    14,    64,    75,   100,    76,    97,    98,    -1,
      14,    64,    75,   100,    76,    97,    94,    98,    -1,    64,
      -1,   100,    74,    64,    -1,    79,    80,    -1,    79,   103,
      80,    -1,    79,   102,    80,    -1,    79,   102,    74,    80,
      -1,    79,   102,    74,   103,    80,    -1,   133,    -1,   103,
     133,    -1,   102,    74,   133,    -1,   102,    74,   103,   133,
      -1,    74,    -1,   103,    74,    -1,    64,    64,    75,    76,
      77,    78,    -1,    64,    64,    75,    76,    77,    94,    78,
      -1,    64,    64,    75,   100,    76,    77,    78,    -1,    64,
      64,    75,   100,    76,    77,    94,    78,    -1,    -1,    74,
      -1,   143,    -1,   143,    28,    -1,   143,    30,    -1,   106,
      -1,     6,   107,    -1,     7,   107,    -1,     8,   107,    -1,
      27,   107,    -1,    28,   107,    -1,    29,   107,    -1,    30,
     107,    -1,    31,   107,    -1,    32,   107,    -1,    33,   107,
      -1,    34,   107,    -1,   107,    -1,   108,    84,   108,    -1,
     108,    35,   108,    -1,   108,    36,   108,    -1,   108,    31,
     108,    -1,   108,    32,   108,    -1,   108,    40,   108,    -1,
     108,    41,   108,    -1,   108,    42,   108,    -1,   108,    39,
     108,    -1,   108,    38,   108,    -1,   108,    83,   108,    -1,
     108,    82,   108,    -1,   108,     9,   108,    -1,   108,    37,
     108,    -1,   108,    43,   108,    -1,   108,    44,   108,    -1,
     108,    45,   108,    -1,   108,    46,   108,    -1,   108,    47,
     108,    -1,   108,    48,   108,    -1,   108,    49,   108,    -1,
     108,    51,   108,    -1,   108,    50,   108,    -1,   107,    -1,
     109,    84,   109,    -1,   109,    35,   109,    -1,   109,    36,
     109,    -1,   109,    31,   109,    -1,   109,    32,   109,    -1,
     109,    40,   109,    -1,   109,    41,   109,    -1,   109,    42,
     109,    -1,   109,    39,   109,    -1,   109,    38,   109,    -1,
     109,    83,   109,    -1,   109,    82,   109,    -1,   109,     9,
     109,    -1,   109,    43,   109,    -1,   109,    44,   109,    -1,
     109,    45,   109,    -1,   109,    46,   109,    -1,   109,    47,
     109,    -1,   109,    48,   109,    -1,   109,    49,   109,    -1,
     109,    51,   109,    -1,   109,    50,   109,    -1,    -1,   111,
      -1,   133,    -1,   111,    74,   133,    -1,   134,    -1,   112,
      74,   134,    -1,   115,    -1,   113,    74,   115,    -1,   116,
      -1,   114,    74,   116,    -1,    64,    -1,    64,    52,   133,
      -1,    64,    -1,    64,    52,   134,    -1,    15,    75,   111,
      76,   124,    16,   124,    -1,    15,    75,   111,    76,   124,
      -1,    -1,    17,   124,    18,    75,   111,    76,     1,   119,
      72,    -1,    17,   124,    18,    75,   111,    76,    72,    -1,
      18,    75,   111,    76,   124,    -1,    19,    75,    72,   110,
      72,   110,    76,   124,    -1,    19,    75,   112,    72,   110,
      72,   110,    76,   124,    -1,    19,    75,     4,   114,    72,
     110,    72,   110,    76,   124,    -1,    19,    75,   143,    37,
     111,    76,   124,    -1,    19,    75,     4,   116,    37,   111,
      76,   124,    -1,    24,    75,   111,    76,    77,    78,    -1,
      24,    75,   111,    76,    77,   121,    78,    -1,    24,    75,
     111,    76,    77,   122,    78,    -1,    24,    75,   111,    76,
      77,   121,   122,    78,    -1,    24,    75,   111,    76,    77,
     122,   121,    78,    -1,    24,    75,   111,    76,    77,   121,
     122,   121,    78,    -1,    25,   111,    73,    -1,    25,   111,
      73,    96,    -1,   121,    25,   111,    73,    -1,   121,    25,
     111,    73,    96,    -1,    26,    73,    -1,    26,    73,    96,
      -1,    11,    95,    12,    75,    64,    76,    95,    -1,    11,
      95,    13,    95,    -1,    11,    95,    12,    75,    64,    76,
      95,    13,    95,    -1,    95,    -1,    -1,     4,   113,     1,
     125,    72,    -1,     4,   113,    72,    -1,    72,    -1,   111,
      72,    -1,    -1,   111,     1,   126,    72,    -1,   117,    -1,
     118,    -1,    20,    72,    -1,    -1,    20,     1,   127,    72,
      -1,    20,    64,    72,    -1,    -1,    20,    64,     1,   128,
      72,    -1,    21,    72,    -1,    -1,    21,     1,   129,    72,
      -1,    21,    64,    72,    -1,    -1,    21,    64,     1,   130,
      72,    -1,    22,   110,    72,    -1,    -1,    22,   110,     1,
     131,    72,    -1,    23,    75,   111,    76,   124,    -1,    64,
      73,   124,    -1,   120,    -1,    10,   111,    72,    -1,    -1,
      10,   111,     1,   132,    72,    -1,   123,    -1,    77,    64,
      73,   111,    78,    -1,   143,    52,   133,    -1,   143,    53,
     133,    -1,   143,    54,   133,    -1,   143,    55,   133,    -1,
     143,    56,   133,    -1,   143,    57,   133,    -1,   143,    58,
     133,    -1,   143,    59,   133,    -1,   143,    60,   133,    -1,
     143,    61,   133,    -1,   143,    62,   133,    -1,   143,    63,
     133,    -1,   108,    -1,   108,    71,   133,    73,   133,    -1,
     143,    52,   134,    -1,   143,    53,   134,    -1,   143,    54,
     134,    -1,   143,    55,   134,    -1,   143,    56,   134,    -1,
     143,    57,   134,    -1,   143,    58,   134,    -1,   143,    59,
     134,    -1,   143,    60,   134,    -1,   143,    61,   134,    -1,
     143,    62,   134,    -1,   143,    63,   134,    -1,   109,    -1,
     109,    71,   134,    73,   134,    -1,    14,    75,    76,    97,
      98,    -1,    14,    75,    76,    97,    94,    98,    -1,    14,
      75,   100,    76,    97,    98,    -1,    14,    75,   100,    76,
      97,    94,    98,    -1,    14,    64,    75,    76,    97,    98,
      -1,    14,    64,    75,    76,    97,    94,    98,    -1,    14,
      64,    75,   100,    76,    97,    98,    -1,    14,    64,    75,
     100,    76,    97,    94,    98,    -1,   135,    79,   111,    80,
      -1,   135,    81,    64,    -1,     5,   135,   141,    -1,     3,
      -1,    64,    -1,    68,    -1,    69,    -1,    70,    -1,    66,
      -1,    65,    -1,    -1,    35,   136,    67,    -1,    -1,    54,
     137,    67,    -1,   101,    -1,    75,   111,    76,    -1,    77,
      78,    -1,    77,   138,   105,    78,    -1,    64,    73,   133,
      -1,    65,    73,   133,    -1,    66,    73,   133,    -1,   104,
      -1,   138,    74,    64,    73,   133,    -1,   138,    74,    65,
      73,   133,    -1,   138,    74,    66,    73,   133,    -1,   138,
      74,   104,    -1,   135,    -1,     5,   139,    -1,   135,   141,
      -1,   140,   141,    -1,   140,    79,   111,    80,    -1,   140,
      81,    64,    -1,    75,    76,    -1,    75,   142,    76,    -1,
     133,    -1,   142,    74,   133,    -1,   139,    -1,   140,    -1
};

/* YYRLINE[YYN] -- source line where rule number YYN was defined.  */
static const yytype_uint16 yyrline[] =
{
       0,    98,    98,   106,   117,   125,   133,   139,   150,   159,
     171,   179,   187,   193,   201,   219,   230,   254,   278,   302,
     328,   346,   369,   377,   385,   386,   387,   397,   405,   413,
     419,   428,   440,   453,   485,   507,   529,   555,   557,   563,
     564,   572,   584,   585,   593,   601,   609,   617,   625,   633,
     641,   649,   657,   665,   676,   678,   686,   694,   703,   711,
     720,   728,   736,   745,   753,   761,   769,   777,   785,   793,
     801,   809,   817,   825,   833,   841,   849,   857,   868,   870,
     878,   886,   895,   903,   912,   920,   928,   937,   945,   953,
     961,   969,   977,   985,   993,  1001,  1009,  1017,  1025,  1033,
    1041,  1054,  1062,  1066,  1074,  1083,  1091,  1102,  1110,  1119,
    1127,  1136,  1151,  1168,  1183,  1200,  1216,  1231,  1231,  1243,
    1255,  1267,  1279,  1291,  1303,  1315,  1330,  1338,  1346,  1354,
    1362,  1370,  1381,  1393,  1405,  1415,  1428,  1436,  1447,  1461,
    1469,  1488,  1491,  1490,  1500,  1510,  1519,  1520,  1520,  1521,
    1522,  1523,  1531,  1531,  1539,  1553,  1553,  1567,  1575,  1575,
    1583,  1597,  1597,  1611,  1619,  1619,  1627,  1639,  1657,  1658,
    1666,  1666,  1674,  1676,  1704,  1712,  1720,  1728,  1736,  1744,
    1752,  1760,  1768,  1776,  1784,  1792,  1801,  1802,  1813,  1821,
    1829,  1837,  1845,  1853,  1861,  1869,  1877,  1885,  1893,  1901,
    1910,  1911,  1925,  1943,  1961,  1979,  1997,  2021,  2045,  2069,
    2093,  2101,  2115,  2124,  2132,  2147,  2155,  2163,  2171,  2185,
    2199,  2199,  2213,  2213,  2227,  2228,  2230,  2238,  2243,  2261,
    2279,  2297,  2306,  2322,  2338,  2354,  2364,  2365,  2376,  2384,
    2392,  2400,  2417,  2425,  2429,  2437,  2446,  2447
};
#endif

#if YYDEBUG || YYERROR_VERBOSE || YYTOKEN_TABLE
/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "$end", "error", "$undefined", "jsFParser_TOKEN_THIS",
  "jsFParser_TOKEN_VAR", "jsFParser_TOKEN_NEW", "jsFParser_TOKEN_DELETE",
  "jsFParser_TOKEN_VOID", "jsFParser_TOKEN_TYPEOF",
  "jsFParser_TOKEN_INSTANCEOF", "jsFParser_TOKEN_THROW",
  "jsFParser_TOKEN_TRY", "jsFParser_TOKEN_CATCH",
  "jsFParser_TOKEN_FINALLY", "jsFParser_TOKEN_FUNCTION",
  "jsFParser_TOKEN_IF", "jsFParser_TOKEN_ELSE", "jsFParser_TOKEN_DO",
  "jsFParser_TOKEN_WHILE", "jsFParser_TOKEN_FOR",
  "jsFParser_TOKEN_CONTINUE", "jsFParser_TOKEN_BREAK",
  "jsFParser_TOKEN_RETURN", "jsFParser_TOKEN_WITH",
  "jsFParser_TOKEN_SWITCH", "jsFParser_TOKEN_CASE",
  "jsFParser_TOKEN_DEFAULT", "jsFParser_TOKEN_OP_LINETERMINATOR_PLUSPLUS",
  "jsFParser_TOKEN_OP_PLUSPLUS",
  "jsFParser_TOKEN_OP_LINETERMINATOR_MINUSMINUS",
  "jsFParser_TOKEN_OP_MINUSMINUS", "jsFParser_TOKEN_OP_PLUS",
  "jsFParser_TOKEN_OP_MINUS", "jsFParser_TOKEN_OP_TILDE",
  "jsFParser_TOKEN_OP_BANG", "jsFParser_TOKEN_OP_SLASH",
  "jsFParser_TOKEN_OP_PERCENT", "jsFParser_TOKEN_OP_IN",
  "jsFParser_TOKEN_OP_GT", "jsFParser_TOKEN_OP_LT",
  "jsFParser_TOKEN_OP_LTLT", "jsFParser_TOKEN_OP_GTGT",
  "jsFParser_TOKEN_OP_GTGTGT", "jsFParser_TOKEN_OP_EQEQ",
  "jsFParser_TOKEN_OP_BANGEQ", "jsFParser_TOKEN_OP_EQEQEQ",
  "jsFParser_TOKEN_OP_BANGEQEQ", "jsFParser_TOKEN_OP_AMP",
  "jsFParser_TOKEN_OP_HAT", "jsFParser_TOKEN_OP_BAR",
  "jsFParser_TOKEN_OP_AMPAMP", "jsFParser_TOKEN_OP_BARBAR",
  "jsFParser_TOKEN_OP_EQ", "jsFParser_TOKEN_OP_STAREQ",
  "jsFParser_TOKEN_OP_SLASHEQ", "jsFParser_TOKEN_OP_PERCENTEQ",
  "jsFParser_TOKEN_OP_PLUSEQ", "jsFParser_TOKEN_OP_MINUSEQ",
  "jsFParser_TOKEN_OP_LTLTEQ", "jsFParser_TOKEN_OP_GTGTEQ",
  "jsFParser_TOKEN_OP_GTGTGTEQ", "jsFParser_TOKEN_OP_AMPEQ",
  "jsFParser_TOKEN_OP_HATEQ", "jsFParser_TOKEN_OP_BAREQ",
  "jsFParser_TOKEN_IDENTIFIER", "jsFParser_TOKEN_STRINGLITERAL",
  "jsFParser_TOKEN_NUMERICLITERAL", "jsFParser_TOKEN_REGEXPLITERAL",
  "jsFParser_TOKEN_NULL", "jsFParser_TOKEN_TRUE", "jsFParser_TOKEN_FALSE",
  "jsFParser_SYM_QUESTION", "jsFParser_SYM_SEMI", "jsFParser_SYM_COLON",
  "jsFParser_SYM_COMMA", "jsFParser_SYM_LPAREN", "jsFParser_SYM_RPAREN",
  "jsFParser_SYM_LBRACE", "jsFParser_SYM_RBRACE", "jsFParser_SYM_LBRACKET",
  "jsFParser_SYM_RBRACKET", "jsFParser_SYM_DOT", "jsFParser_TOKEN_OP_GTEQ",
  "jsFParser_TOKEN_OP_LTEQ", "jsFParser_TOKEN_OP_STAR", "U_PREDEC",
  "U_PREINC", "U_POSTDEC", "U_POSTINC", "U_NEGATIVE", "U_POSITIVE",
  "U_LOWER_THAN_ELSE", "$accept", "Program", "SourceElements", "Block",
  "StatementList", "FunctionBodyStart", "FunctionBodyEnd",
  "FunctionDeclaration", "FormalParameterList", "ArrayLiteral",
  "ElementList", "Elision", "PropertyGetSetFunc", "Comma_opt",
  "PostfixExpression", "UnaryExpression", "BinaryExpression",
  "BinaryExpressionNoIn", "Expression_opt", "Expression", "ExpressionNoIn",
  "VariableDeclarationList", "VariableDeclarationListNoIn",
  "VariableDeclaration", "VariableDeclarationNoIn", "IfStatement",
  "IterationStatement", "$@1", "SwitchStatement", "CaseClauses",
  "DefaultClause", "TryStatement", "Statement", "$@2", "$@3", "$@4", "$@5",
  "$@6", "$@7", "$@8", "$@9", "AssignmentExpression",
  "AssignmentExpressionNoIn", "MemberExpression", "$@10", "$@11",
  "PropertyNameAndValueList", "NewExpression", "CallExpression",
  "Arguments", "ArgumentList", "LeftHandSideExpression", 0
};
#endif

# ifdef YYPRINT
/* YYTOKNUM[YYLEX-NUM] -- Internal token number corresponding to
   token YYLEX-NUM.  */
static const yytype_uint16 yytoknum[] =
{
       0,   256,   257,   258,   259,   260,   261,   262,   263,   264,
     265,   266,   267,   268,   269,   270,   271,   272,   273,   274,
     275,   276,   277,   278,   279,   280,   281,   282,   283,   284,
     285,   286,   287,   288,   289,   290,   291,   292,   293,   294,
     295,   296,   297,   298,   299,   300,   301,   302,   303,   304,
     305,   306,   307,   308,   309,   310,   311,   312,   313,   314,
     315,   316,   317,   318,   319,   320,   321,   322,   323,   324,
     325,   326,   327,   328,   329,   330,   331,   332,   333,   334,
     335,   336,   337,   338,   339,   340,   341,   342,   343,   344,
     345,   346
};
# endif

/* YYR1[YYN] -- Symbol number of symbol that rule YYN derives.  */
static const yytype_uint8 yyr1[] =
{
       0,    92,    93,    93,    94,    94,    94,    94,    95,    95,
      96,    96,    96,    96,    97,    98,    99,    99,    99,    99,
     100,   100,   101,   101,   101,   101,   101,   102,   102,   102,
     102,   103,   103,   104,   104,   104,   104,   105,   105,   106,
     106,   106,   107,   107,   107,   107,   107,   107,   107,   107,
     107,   107,   107,   107,   108,   108,   108,   108,   108,   108,
     108,   108,   108,   108,   108,   108,   108,   108,   108,   108,
     108,   108,   108,   108,   108,   108,   108,   108,   109,   109,
     109,   109,   109,   109,   109,   109,   109,   109,   109,   109,
     109,   109,   109,   109,   109,   109,   109,   109,   109,   109,
     109,   110,   110,   111,   111,   112,   112,   113,   113,   114,
     114,   115,   115,   116,   116,   117,   117,   119,   118,   118,
     118,   118,   118,   118,   118,   118,   120,   120,   120,   120,
     120,   120,   121,   121,   121,   121,   122,   122,   123,   123,
     123,   124,   125,   124,   124,   124,   124,   126,   124,   124,
     124,   124,   127,   124,   124,   128,   124,   124,   129,   124,
     124,   130,   124,   124,   131,   124,   124,   124,   124,   124,
     132,   124,   124,   124,   133,   133,   133,   133,   133,   133,
     133,   133,   133,   133,   133,   133,   133,   133,   134,   134,
     134,   134,   134,   134,   134,   134,   134,   134,   134,   134,
     134,   134,   135,   135,   135,   135,   135,   135,   135,   135,
     135,   135,   135,   135,   135,   135,   135,   135,   135,   135,
     136,   135,   137,   135,   135,   135,   135,   135,   138,   138,
     138,   138,   138,   138,   138,   138,   139,   139,   140,   140,
     140,   140,   141,   141,   142,   142,   143,   143
};

/* YYR2[YYN] -- Number of symbols composing right hand side of rule YYN.  */
static const yytype_uint8 yyr2[] =
{
       0,     2,     0,     1,     1,     1,     2,     2,     2,     3,
       1,     1,     2,     2,     1,     1,     6,     7,     7,     8,
       1,     3,     2,     3,     3,     4,     5,     1,     2,     3,
       4,     1,     2,     6,     7,     7,     8,     0,     1,     1,
       2,     2,     1,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     1,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     1,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     0,     1,     1,     3,     1,     3,     1,     3,     1,
       3,     1,     3,     1,     3,     7,     5,     0,     9,     7,
       5,     8,     9,    10,     7,     8,     6,     7,     7,     8,
       8,     9,     3,     4,     4,     5,     2,     3,     7,     4,
       9,     1,     0,     5,     3,     1,     2,     0,     4,     1,
       1,     2,     0,     4,     3,     0,     5,     2,     0,     4,
       3,     0,     5,     3,     0,     5,     5,     3,     1,     3,
       0,     5,     1,     5,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     1,     5,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       1,     5,     5,     6,     6,     7,     6,     7,     7,     8,
       4,     3,     3,     1,     1,     1,     1,     1,     1,     1,
       0,     3,     0,     3,     1,     3,     2,     4,     3,     3,
       3,     1,     5,     5,     5,     3,     1,     2,     2,     2,
       4,     3,     2,     3,     1,     3,     1,     1
};

/* YYDEFACT[STATE-NAME] -- Default rule to reduce with in state
   STATE-NUM when YYTABLE doesn't specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint8 yydefact[] =
{
       2,   213,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   101,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   220,   222,   214,
     219,   218,   215,   216,   217,   145,     0,     0,     0,     0,
       3,   141,     4,   224,    42,    54,   186,     0,   149,   150,
     168,   172,     5,   103,   236,   246,   247,    39,   111,     0,
     107,     0,   214,     0,   236,   237,    43,    39,    44,    45,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   152,
       0,   151,   158,     0,   157,     0,   102,     0,     0,    46,
      47,    48,    49,    50,    51,    52,    53,     0,     0,     0,
       0,   214,   219,   218,     8,     0,    10,   231,    11,    37,
      31,    22,     0,     0,    27,     1,     6,     7,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   147,   146,     0,     0,     0,     0,   238,     0,
       0,   239,    40,    41,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   142,   144,     0,
       0,     0,     0,     0,   226,   212,   170,   169,     8,     0,
       0,     0,    20,     0,     0,     0,     0,     0,     0,   101,
      78,   200,     0,   105,    39,     0,   155,   154,     0,   161,
     160,   164,   163,     0,     0,   221,   223,   167,   225,     0,
       0,     0,     0,     9,    12,    13,    38,     0,     0,    24,
      32,    23,    28,    67,    58,    59,    56,    57,    68,    64,
      63,    60,    61,    62,    69,    70,    71,    72,    73,    74,
      75,    77,    76,     0,    66,    65,    55,     0,   104,   242,
     244,     0,     0,   211,     0,   241,   174,   175,   176,   177,
     178,   179,   180,   181,   182,   183,   184,   185,   112,     0,
     108,     0,     0,     0,     0,   139,     0,     0,    14,     0,
       0,     0,     0,     0,     0,   113,     0,   109,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   101,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   153,     0,   159,
       0,     0,     0,     0,     0,     0,   103,   229,   230,     0,
       0,     0,   235,   227,    25,     0,    29,     0,   148,     0,
     243,   210,   240,   143,     0,     0,   228,   171,     0,     0,
       0,    15,     0,   202,    21,     0,   116,     0,   120,     0,
     101,     0,     0,   101,    91,    82,    83,    80,    81,    88,
      87,    84,    85,    86,    92,    93,    94,    95,    96,    97,
      98,   100,    99,     0,    39,    90,    89,    79,     0,   106,
       0,   188,   189,   190,   191,   192,   193,   194,   195,   196,
     197,   198,   199,   156,   162,   165,   166,     0,     0,     0,
     173,     0,     0,     0,    26,    30,   187,   245,     0,     0,
       0,     0,    16,     0,   203,     0,   204,     0,     0,   114,
       0,   110,     0,     0,     0,   101,     0,     0,     0,   126,
       0,     0,     0,     0,   232,   233,   234,     0,   206,     0,
     138,    17,     0,    18,   205,   115,   117,   119,   101,     0,
       0,   201,     0,   124,     0,   136,     0,   127,     0,   128,
       0,    33,     0,     0,   207,     0,   208,     0,    19,     0,
       0,   125,   121,     0,   132,   137,     0,   129,     0,   130,
      34,    35,     0,   209,   140,   118,     0,   122,   133,   134,
     131,    36,   123,   135
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
      -1,    39,    40,    41,   105,   279,   363,    42,   184,    43,
     112,   113,   107,   217,    44,    45,    46,   191,    85,    47,
     192,    59,   286,    60,   287,    48,    49,   489,    50,   450,
     451,    51,    52,   269,   247,   195,   328,   198,   330,   331,
     273,    53,   193,    54,    97,    98,   109,    55,    56,   148,
     251,    57
};

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
#define YYPACT_NINF -425
static const yytype_int16 yypact[] =
{
    1820,  -425,   -33,   269,  2056,  2056,  2056,  2056,    23,   138,
      43,  1897,    77,    97,    18,    27,  2056,   107,   110,  2056,
    2056,  2056,  2056,  2056,  2056,  2056,  2056,  -425,  -425,   115,
    -425,  -425,  -425,  -425,  -425,  -425,  2056,  1204,   189,   239,
    1820,  -425,  -425,  -425,  -425,  -425,  2105,    40,  -425,  -425,
    -425,  -425,  -425,  -425,   163,  -425,   166,  1111,   188,    61,
    -425,   140,  -425,   -41,   163,  -425,  -425,   -16,  -425,  -425,
      68,  1281,    44,   176,   -44,  2056,   234,  2056,  1950,  -425,
       9,  -425,  -425,    14,  -425,    75,   182,  2056,  2056,  -425,
    -425,  -425,  -425,  -425,  -425,  -425,  -425,   200,   203,  1897,
     -40,   136,   216,   240,   722,  1358,  -425,  -425,  -425,   187,
    -425,  -425,   -19,   595,  -425,  -425,  -425,  -425,  2056,  2056,
    2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,
    2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,
    2056,  2056,  -425,  -425,  2056,  2003,  2056,   222,  -425,  2056,
     238,  -425,  -425,  -425,  2056,  2056,  2056,  2056,  2056,  2056,
    2056,  2056,  2056,  2056,  2056,  2056,  2056,  -425,  -425,   -33,
     242,   137,   216,   240,  -425,  -425,  -425,  -425,  -425,   243,
      23,    98,  -425,   230,   186,   205,   247,   208,   264,  2056,
    -425,  2159,   213,  -425,   688,   260,  -425,  -425,   273,  -425,
    -425,  -425,  -425,   224,   225,  -425,  -425,  -425,  -425,   261,
    1897,  2056,  2056,  -425,  -425,  -425,   184,   277,  1048,  -425,
    -425,  -425,  -425,   194,    31,    31,  -425,  -425,   194,   194,
     194,   -14,   -14,   -14,   322,   322,   322,   322,  1054,  1054,
    1054,  2213,   781,   274,   194,   194,  -425,   293,  -425,  -425,
    -425,   229,    64,  -425,   104,  -425,  -425,  -425,  -425,  -425,
    -425,  -425,  -425,  -425,  -425,  -425,  -425,  -425,  -425,   294,
    -425,   103,  2056,   303,   292,  -425,   230,   232,  -425,  1435,
     312,   230,  1897,  2056,  1897,   325,   255,   341,   307,  2056,
    2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,
    2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,
    2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,  2056,
    2056,  2056,  2056,  2056,  2056,  2056,  2056,  -425,   308,  -425,
     309,   310,  1897,   306,   105,     5,  -425,  -425,  -425,   141,
     311,   316,  -425,  -425,  -425,  1126,  -425,  2056,  -425,  2056,
    -425,  -425,  -425,  -425,   230,   266,  -425,  -425,   314,  1435,
     230,  -425,  1435,  -425,  -425,  1435,   369,   267,  -425,  2056,
    2056,   264,  2056,  2056,   284,   124,   124,  -425,  -425,   284,
     284,   122,   122,   122,    66,    66,    66,    66,  1904,  1904,
    1904,  2291,  2237,   318,  1940,   284,   284,  -425,   323,  -425,
     276,  -425,  -425,  -425,  -425,  -425,  -425,  -425,  -425,  -425,
    -425,  -425,  -425,  -425,  -425,  -425,  -425,    33,   319,   297,
    -425,  2056,  2056,  2056,  -425,  -425,  -425,  -425,  1435,   230,
      23,  1435,   798,  1435,  -425,  1435,  -425,  1897,    79,  -425,
     326,  -425,   298,   321,  2056,  2056,  1897,  2056,   327,  -425,
      38,    88,  1512,   324,  -425,  -425,  -425,  1435,  -425,  1435,
     389,   861,  1435,   924,  -425,  -425,  -425,  -425,  2056,  1897,
    1897,  -425,   339,  -425,   154,  1820,  2056,  -425,    92,  -425,
     111,  -425,  1589,  1666,  -425,  1435,  -425,    23,   987,   344,
     342,  -425,  -425,  1897,  1820,  1820,   159,  -425,   120,  -425,
    -425,  -425,  1743,  -425,  -425,  -425,  1897,  -425,  1820,  1820,
    -425,  -425,  -425,  1820
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -425,  -425,  -272,    -7,  -263,  -265,  -294,   -32,  -179,  -425,
    -425,   199,   206,  -425,  -425,   271,   412,  2052,  -180,    -3,
    -425,  -425,  -425,   250,    50,  -425,  -425,  -425,  -425,  -424,
     -23,  -425,   -11,  -425,  -425,  -425,  -425,  -425,  -425,  -425,
    -425,   -35,  -273,   425,  -425,  -425,  -425,   426,  -425,   -26,
    -425,   388
};

/* YYTABLE[YYPACT[STATE-NUM]].  What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule which
   number is the opposite.  If zero, do what YYDEFACT says.
   If YYTABLE_NINF, syntax error.  */
#define YYTABLE_NINF -227
static const yytype_int16 yytable[] =
{
      76,    72,   277,   114,    70,   106,   142,   362,   116,   288,
     196,   359,   152,    86,   153,   199,   365,   119,   120,    79,
     182,   121,   122,   171,   172,   173,   108,   480,    82,   117,
     151,    58,   183,   100,   144,   393,   208,   174,   175,   106,
     399,   142,   401,   402,   403,   404,   405,   406,   407,   408,
     409,   410,   411,   412,   498,   218,   179,   180,   447,   448,
     108,   219,   167,   476,   448,   432,   121,   122,   434,   176,
     141,   436,   185,   214,   187,   289,   201,   143,   222,   144,
     466,   197,    80,   420,   203,   204,   200,   431,   207,   428,
      81,    83,   355,   435,   215,   433,   439,   290,   291,    84,
      71,   292,   293,   243,   294,   295,   296,   297,   298,   248,
     250,   449,   143,   447,   144,   141,   477,   447,    75,   256,
     257,   258,   259,   260,   261,   262,   263,   264,   265,   266,
     267,   268,   398,   168,   458,   169,   476,   461,   144,   463,
     177,   464,   144,   252,   351,   476,   254,   202,   309,   310,
     311,   467,    77,   290,   291,   419,   457,   292,   293,   292,
     293,   462,   182,   484,   459,   486,   479,   182,   488,   182,
     497,   471,    78,   275,   276,   336,   337,   338,   144,   354,
     482,   418,    87,   346,   352,    88,    86,   485,    99,   499,
     440,   503,     1,   443,     3,     4,     5,     6,   510,   207,
     209,   209,    73,    61,   170,   209,   311,   335,   311,   210,
     272,   502,   495,    74,   421,    74,    19,    20,    21,    22,
      23,    24,    25,    26,    27,   119,   120,   494,   144,   121,
     122,   508,   509,   144,   126,   127,   128,   356,   145,   115,
     166,   145,   146,    28,   147,   149,   513,   150,   339,   340,
     341,   181,   186,    62,    30,    31,   144,    32,    33,    34,
     280,   216,   281,   110,    36,   472,    63,   205,    38,   111,
     206,   366,     1,   368,     3,    66,    68,    69,   141,   144,
     367,   282,   144,    61,   284,   312,   253,   313,   490,   211,
      89,    90,    91,    92,    93,    94,    95,    96,   144,   144,
     332,   333,   255,   349,    27,   350,   280,   278,   360,    86,
     425,   400,   426,   212,   427,   290,   291,   271,   274,   292,
     293,   416,   283,    28,   296,   297,   298,   370,   285,   371,
     116,   118,   327,    62,    30,    31,   334,    32,    33,    34,
     280,   144,   429,   438,    36,   329,    63,   347,    38,   190,
     144,   117,   446,   119,   120,   343,   358,   121,   122,   123,
     124,   125,   126,   127,   128,   348,   353,    86,   311,   442,
      86,   280,   144,   453,   469,   357,   364,   369,   372,   373,
     413,   414,   415,   417,   422,   437,   454,   455,   456,   423,
     430,   444,    67,    67,    67,   445,   452,   470,   468,   116,
     475,   483,   487,   116,   139,   140,   141,    67,    67,    67,
      67,    67,    67,    67,    67,   493,   505,   345,   506,   270,
     117,   441,   342,   460,   117,   116,   465,   478,    64,    65,
     116,     0,     0,     0,     0,   473,     0,     0,     0,     0,
       0,     0,    86,   106,   474,     0,   117,     0,     0,     0,
     116,   117,     0,   116,     0,     0,     0,     0,   491,   492,
       0,     0,   106,   214,   108,    86,   194,     0,     0,     0,
     116,   117,     0,   496,   117,     0,   214,   106,     0,     0,
     504,   214,   507,   108,   215,     0,     0,     0,     0,     0,
       0,   117,     0,     0,     0,   512,     0,   215,   108,     0,
       0,     0,   215,     0,     0,     0,    67,    67,    67,    67,
      67,    67,    67,    67,    67,    67,    67,    67,    67,    67,
      67,    67,    67,    67,    67,    67,     0,    67,    67,    67,
     223,   224,   225,   226,   227,   228,   229,   230,   231,   232,
     233,   234,   235,   236,   237,   238,   239,   240,   241,   242,
       0,   244,   245,   246,     0,     0,     0,     0,     0,     0,
     190,   190,   190,   190,   190,   190,   190,   190,   190,   190,
     190,   190,   190,   190,   190,   190,   190,   190,   190,   190,
     190,   190,   190,     0,   190,     0,   190,   190,   190,   190,
     190,   190,   190,   190,   190,   190,   190,   190,     1,     0,
       3,     4,     5,     6,     0,     0,     0,     0,     0,    61,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    19,    20,    21,    22,    23,    24,    25,    26,
      27,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     190,     0,     0,     0,     0,     0,     0,     0,     0,    28,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    62,
      30,    31,     0,    32,    33,    34,     0,     0,     0,   220,
      36,     0,    63,     0,    38,   221,     0,    67,    67,    67,
      67,    67,    67,    67,    67,    67,    67,    67,    67,    67,
      67,    67,    67,    67,    67,    67,   394,    67,    67,    67,
       0,   394,     0,   394,   394,   394,   394,   394,   394,   394,
     394,   394,   394,   394,   394,   190,   152,     0,   153,     0,
       0,     0,     0,  -226,     0,   314,     0,     0,     0,     0,
       0,  -226,     0,     0,     0,     0,     0,     0,     0,     0,
     315,   316,   317,   318,   319,   320,   321,   322,   323,   324,
     325,   326,     0,     0,     0,     0,     0,   394,  -226,  -226,
    -226,  -226,  -226,  -226,  -226,  -226,  -226,  -226,  -226,  -226,
    -226,  -226,  -226,  -226,  -226,  -226,     0,  -226,  -226,  -226,
    -226,  -226,  -226,  -226,  -226,  -226,     0,     0,     0,     0,
     118,     0,     0,  -226,     0,     0,  -226,     0,     0,  -206,
       0,     0,     0,  -226,  -226,  -226,  -226,  -206,     0,     0,
       0,     0,   119,   120,     0,     0,   121,   122,   123,   124,
     125,   126,   127,   128,   129,   130,   131,   132,   133,   134,
     135,   136,   394,     0,  -206,  -206,  -206,  -206,  -206,  -206,
    -206,  -206,  -206,  -206,  -206,  -206,  -206,  -206,  -206,  -206,
    -206,  -206,     0,  -206,  -206,  -206,  -206,  -206,  -206,  -206,
    -206,  -206,  -207,   139,   140,   141,     0,     0,     0,  -206,
    -207,     0,  -206,     0,     0,     0,     0,     0,     0,  -206,
    -206,  -206,  -206,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,  -207,  -207,  -207,
    -207,  -207,  -207,  -207,  -207,  -207,  -207,  -207,  -207,  -207,
    -207,  -207,  -207,  -207,  -207,     0,  -207,  -207,  -207,  -207,
    -207,  -207,  -207,  -207,  -207,  -208,     0,     0,     0,     0,
       0,     0,  -207,  -208,     0,  -207,     0,     0,     0,     0,
       0,     0,  -207,  -207,  -207,  -207,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
    -208,  -208,  -208,  -208,  -208,  -208,  -208,  -208,  -208,  -208,
    -208,  -208,  -208,  -208,  -208,  -208,  -208,  -208,     0,  -208,
    -208,  -208,  -208,  -208,  -208,  -208,  -208,  -208,  -209,     0,
       0,     0,     0,     0,     0,  -208,  -209,     0,  -208,     0,
       0,     0,     0,     0,     0,  -208,  -208,  -208,  -208,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,  -209,  -209,  -209,  -209,  -209,  -209,  -209,
    -209,  -209,  -209,  -209,  -209,  -209,  -209,  -209,  -209,  -209,
    -209,     0,  -209,  -209,  -209,  -209,  -209,  -209,  -209,  -209,
    -209,     1,     0,     3,     4,     5,     6,     0,  -209,     0,
       0,  -209,    61,   118,     0,     0,     0,     0,  -209,  -209,
    -209,  -209,     0,     0,     0,    19,    20,    21,    22,    23,
      24,    25,    26,    27,     0,   119,   120,     0,     0,   121,
     122,   123,   124,   125,   126,   127,   128,   129,   130,   131,
     132,     0,    28,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    62,    30,    31,     0,    32,    33,    34,     0,
       0,     0,   110,    36,     0,    63,     0,    38,   344,     1,
       0,     3,     4,     5,     6,     0,   139,   140,   141,   152,
      61,   153,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    19,    20,    21,    22,    23,    24,    25,
      26,    27,     0,   154,   155,   156,   157,   158,   159,   160,
     161,   162,   163,   164,   165,     0,     0,     0,     0,     0,
      28,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      62,    30,    31,     0,    32,    33,    34,     0,     0,     0,
     220,    36,     0,    63,     0,    38,   424,     1,     2,     3,
       4,     5,     6,     0,     7,     8,     0,     0,     9,    10,
       0,    11,    12,    13,    14,    15,    16,    17,    18,     0,
       0,    19,    20,    21,    22,    23,    24,    25,    26,    27,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    28,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   101,   102,
     103,     0,    32,    33,    34,     0,    35,     0,     0,    36,
       0,    37,   104,    38,     1,     2,     3,     4,     5,     6,
       0,     7,     8,     0,     0,     9,    10,     0,    11,    12,
      13,    14,    15,    16,    17,    18,     0,     0,    19,    20,
      21,    22,    23,    24,    25,    26,    27,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    28,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    29,    30,    31,     0,    32,
      33,    34,     0,    35,     0,     0,    36,     0,    37,   178,
      38,     1,     2,     3,     4,     5,     6,     0,     7,     8,
       0,     0,     9,    10,     0,    11,    12,    13,    14,    15,
      16,    17,    18,     0,     0,    19,    20,    21,    22,    23,
      24,    25,    26,    27,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    28,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    29,    30,    31,     0,    32,    33,    34,     0,
      35,     0,     0,    36,     0,    37,   213,    38,     1,     2,
       3,     4,     5,     6,     0,     7,     8,     0,     0,     9,
      10,     0,    11,    12,    13,    14,    15,    16,    17,    18,
       0,     0,    19,    20,    21,    22,    23,    24,    25,    26,
      27,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    28,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    29,
      30,    31,     0,    32,    33,    34,     0,    35,     0,     0,
      36,     0,    37,   361,    38,     1,     2,     3,     4,     5,
       6,     0,     7,     8,     0,     0,     9,    10,     0,    11,
      12,    13,    14,    15,    16,    17,    18,     0,     0,    19,
      20,    21,    22,    23,    24,    25,    26,    27,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    28,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    29,    30,    31,     0,
      32,    33,    34,     0,    35,     0,     0,    36,     0,    37,
     481,    38,     1,     2,     3,     4,     5,     6,     0,     7,
       8,     0,     0,     9,    10,     0,    11,    12,    13,    14,
      15,    16,    17,    18,     0,     0,    19,    20,    21,    22,
      23,    24,    25,    26,    27,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    28,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    29,    30,    31,     0,    32,    33,    34,
       0,    35,     0,     0,    36,     0,    37,   500,    38,     1,
       2,     3,     4,     5,     6,     0,     7,     8,     0,     0,
       9,    10,     0,    11,    12,    13,    14,    15,    16,    17,
      18,     0,     0,    19,    20,    21,    22,    23,    24,    25,
      26,    27,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      28,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      29,    30,    31,     0,    32,    33,    34,     0,    35,     0,
       0,    36,     0,    37,   501,    38,     1,     2,     3,     4,
       5,     6,     0,     7,     8,     0,     0,     9,    10,     0,
      11,    12,    13,    14,    15,    16,    17,    18,     0,     0,
      19,    20,    21,    22,    23,    24,    25,    26,    27,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    28,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    29,    30,    31,
       0,    32,    33,    34,     0,    35,     0,     0,    36,     0,
      37,   511,    38,     1,     2,     3,     4,     5,     6,     0,
       7,     8,     0,     0,     9,    10,     0,    11,    12,    13,
      14,    15,    16,    17,    18,     0,     0,    19,    20,    21,
      22,    23,    24,    25,    26,    27,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    28,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    29,    30,    31,     0,    32,    33,
      34,     0,    35,     0,     0,    36,     0,    37,     0,    38,
       1,     2,     3,     4,     5,     6,     0,     7,     8,     0,
       0,    61,    10,   289,    11,    12,    13,    14,    15,    16,
      17,    18,     0,     0,    19,    20,    21,    22,    23,    24,
      25,    26,    27,     0,     0,   290,   291,     0,     0,   292,
     293,     0,   294,   295,   296,   297,   298,   299,   300,   301,
     302,    28,     0,     1,   188,     3,     4,     5,     6,     0,
       0,    29,    30,    31,    61,    32,    33,    34,   152,    35,
     153,     0,    36,     0,    37,     0,    38,    19,    20,    21,
      22,    23,    24,    25,    26,    27,   309,   310,   311,     0,
       0,     0,   315,   316,   317,   318,   319,   320,   321,   322,
     323,   324,   325,   326,    28,     0,     1,     0,     3,     4,
       5,     6,     0,     0,    62,    30,    31,    61,    32,    33,
      34,     0,   189,     0,     0,    36,     0,    63,     0,    38,
      19,    20,    21,    22,    23,    24,    25,    26,    27,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    28,     0,     1,
       0,     3,     4,     5,     6,     0,     0,    62,    30,    31,
      61,    32,    33,    34,     0,     0,     0,     0,    36,   249,
      63,     0,    38,    19,    20,    21,    22,    23,    24,    25,
      26,    27,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      28,     0,     0,     0,   118,     0,     0,     0,     0,     0,
      62,    30,    31,     0,    32,    33,    34,     0,     0,     0,
       0,    36,     0,    63,     0,    38,   119,   120,     0,     0,
     121,   122,   123,   124,   125,   126,   127,   128,   129,   130,
     131,   132,   133,   134,   135,   136,   137,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   289,     0,
       0,     0,     0,     0,     0,     0,   138,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   139,   140,   141,
     290,   291,     0,     0,   292,   293,     0,   294,   295,   296,
     297,   298,   299,   300,   301,   302,   303,   304,   305,   306,
     307,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   118,     0,     0,     0,     0,     0,     0,     0,
     308,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   309,   310,   311,   119,   120,   289,     0,   121,   122,
     123,   124,   125,   126,   127,   128,   129,   130,   131,   132,
     133,   134,   135,     0,     0,     0,     0,     0,   290,   291,
       0,     0,   292,   293,     0,   294,   295,   296,   297,   298,
     299,   300,   301,   302,   303,   304,   305,   306,     0,     0,
       0,     0,     0,     0,     0,   139,   140,   141,     0,     0,
     289,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   309,
     310,   311,   290,   291,     0,     0,   292,   293,     0,   294,
     295,   296,   297,   298,   299,   300,   301,   302,   303,   304,
     305,   374,   375,   376,   377,   378,   379,   380,   381,   382,
     383,   384,   385,   386,   387,   388,   389,   390,   391,   392,
       0,   395,   396,   397,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   309,   310,   311
};

static const yytype_int16 yycheck[] =
{
      11,     8,   181,    38,     7,    37,     1,   279,    40,   189,
       1,   276,    28,    16,    30,     1,   281,    31,    32,     1,
      64,    35,    36,    64,    65,    66,    37,   451,     1,    40,
      56,    64,    76,    36,    74,   308,    76,    78,    64,    71,
     313,     1,   315,   316,   317,   318,   319,   320,   321,   322,
     323,   324,   325,   326,   478,    74,    12,    13,    25,    26,
      71,    80,     1,    25,    26,   359,    35,    36,   362,     1,
      84,   365,    75,   105,    77,     9,     1,    72,   113,    74,
       1,    72,    64,    78,    87,    88,    72,   359,    99,   354,
      72,    64,   271,   365,   105,   360,   369,    31,    32,    72,
      77,    35,    36,   138,    38,    39,    40,    41,    42,   144,
     145,    78,    72,    25,    74,    84,    78,    25,    75,   154,
     155,   156,   157,   158,   159,   160,   161,   162,   163,   164,
     165,   166,   312,    72,   428,    74,    25,   431,    74,   433,
      72,   435,    74,   146,    80,    25,   149,    72,    82,    83,
      84,    72,    75,    31,    32,   334,   428,    35,    36,    35,
      36,   433,    64,   457,   429,   459,    78,    64,   462,    64,
      78,   444,    75,   180,    76,   210,   211,   212,    74,    76,
     452,    76,    75,   218,    80,    75,   189,   459,    73,    78,
     370,   485,     3,   373,     5,     6,     7,     8,    78,   210,
      64,    64,    64,    14,    64,    64,    84,   210,    84,    73,
      73,   483,   475,    75,    73,    75,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    31,    32,    73,    74,    35,
      36,   494,    73,    74,    40,    41,    42,   272,    75,     0,
      52,    75,    79,    54,    81,    79,   509,    81,    64,    65,
      66,    75,    18,    64,    65,    66,    74,    68,    69,    70,
      74,    74,    76,    74,    75,   445,    77,    67,    79,    80,
      67,   282,     3,   284,     5,     4,     5,     6,    84,    74,
     283,    76,    74,    14,    76,    72,    64,    74,   468,    73,
      19,    20,    21,    22,    23,    24,    25,    26,    74,    74,
      76,    76,    64,    74,    35,    76,    74,    77,    76,   312,
     345,   314,   347,    73,   349,    31,    32,    75,    75,    35,
      36,   332,    75,    54,    40,    41,    42,    72,    64,    74,
     362,     9,    72,    64,    65,    66,    75,    68,    69,    70,
      74,    74,    76,    76,    75,    72,    77,    73,    79,    78,
      74,   362,    76,    31,    32,    78,    64,    35,    36,    37,
      38,    39,    40,    41,    42,    72,    72,   370,    84,   372,
     373,    74,    74,    76,    76,    72,    64,    52,    37,    72,
      72,    72,    72,    77,    73,    16,   421,   422,   423,    73,
      76,    73,     4,     5,     6,    72,    77,    76,    72,   431,
      73,    77,    13,   435,    82,    83,    84,    19,    20,    21,
      22,    23,    24,    25,    26,    76,    72,   218,    76,   169,
     431,   371,   216,   430,   435,   457,   437,   450,     3,     3,
     462,    -1,    -1,    -1,    -1,   446,    -1,    -1,    -1,    -1,
      -1,    -1,   445,   475,   447,    -1,   457,    -1,    -1,    -1,
     482,   462,    -1,   485,    -1,    -1,    -1,    -1,   469,   470,
      -1,    -1,   494,   495,   475,   468,    78,    -1,    -1,    -1,
     502,   482,    -1,   476,   485,    -1,   508,   509,    -1,    -1,
     487,   513,   493,   494,   495,    -1,    -1,    -1,    -1,    -1,
      -1,   502,    -1,    -1,    -1,   506,    -1,   508,   509,    -1,
      -1,    -1,   513,    -1,    -1,    -1,   118,   119,   120,   121,
     122,   123,   124,   125,   126,   127,   128,   129,   130,   131,
     132,   133,   134,   135,   136,   137,    -1,   139,   140,   141,
     118,   119,   120,   121,   122,   123,   124,   125,   126,   127,
     128,   129,   130,   131,   132,   133,   134,   135,   136,   137,
      -1,   139,   140,   141,    -1,    -1,    -1,    -1,    -1,    -1,
     289,   290,   291,   292,   293,   294,   295,   296,   297,   298,
     299,   300,   301,   302,   303,   304,   305,   306,   307,   308,
     309,   310,   311,    -1,   313,    -1,   315,   316,   317,   318,
     319,   320,   321,   322,   323,   324,   325,   326,     3,    -1,
       5,     6,     7,     8,    -1,    -1,    -1,    -1,    -1,    14,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     369,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    64,
      65,    66,    -1,    68,    69,    70,    -1,    -1,    -1,    74,
      75,    -1,    77,    -1,    79,    80,    -1,   289,   290,   291,
     292,   293,   294,   295,   296,   297,   298,   299,   300,   301,
     302,   303,   304,   305,   306,   307,   308,   309,   310,   311,
      -1,   313,    -1,   315,   316,   317,   318,   319,   320,   321,
     322,   323,   324,   325,   326,   444,    28,    -1,    30,    -1,
      -1,    -1,    -1,     1,    -1,    37,    -1,    -1,    -1,    -1,
      -1,     9,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      52,    53,    54,    55,    56,    57,    58,    59,    60,    61,
      62,    63,    -1,    -1,    -1,    -1,    -1,   369,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,    -1,    55,    56,    57,
      58,    59,    60,    61,    62,    63,    -1,    -1,    -1,    -1,
       9,    -1,    -1,    71,    -1,    -1,    74,    -1,    -1,     1,
      -1,    -1,    -1,    81,    82,    83,    84,     9,    -1,    -1,
      -1,    -1,    31,    32,    -1,    -1,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,   444,    -1,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    -1,    55,    56,    57,    58,    59,    60,    61,
      62,    63,     1,    82,    83,    84,    -1,    -1,    -1,    71,
       9,    -1,    74,    -1,    -1,    -1,    -1,    -1,    -1,    81,
      82,    83,    84,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    -1,    55,    56,    57,    58,
      59,    60,    61,    62,    63,     1,    -1,    -1,    -1,    -1,
      -1,    -1,    71,     9,    -1,    74,    -1,    -1,    -1,    -1,
      -1,    -1,    81,    82,    83,    84,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      36,    37,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    -1,    55,
      56,    57,    58,    59,    60,    61,    62,    63,     1,    -1,
      -1,    -1,    -1,    -1,    -1,    71,     9,    -1,    74,    -1,
      -1,    -1,    -1,    -1,    -1,    81,    82,    83,    84,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,    -1,    55,    56,    57,    58,    59,    60,    61,    62,
      63,     3,    -1,     5,     6,     7,     8,    -1,    71,    -1,
      -1,    74,    14,     9,    -1,    -1,    -1,    -1,    81,    82,
      83,    84,    -1,    -1,    -1,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    -1,    31,    32,    -1,    -1,    35,
      36,    37,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    -1,    54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    64,    65,    66,    -1,    68,    69,    70,    -1,
      -1,    -1,    74,    75,    -1,    77,    -1,    79,    80,     3,
      -1,     5,     6,     7,     8,    -1,    82,    83,    84,    28,
      14,    30,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    -1,    52,    53,    54,    55,    56,    57,    58,
      59,    60,    61,    62,    63,    -1,    -1,    -1,    -1,    -1,
      54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      64,    65,    66,    -1,    68,    69,    70,    -1,    -1,    -1,
      74,    75,    -1,    77,    -1,    79,    80,     3,     4,     5,
       6,     7,     8,    -1,    10,    11,    -1,    -1,    14,    15,
      -1,    17,    18,    19,    20,    21,    22,    23,    24,    -1,
      -1,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    64,    65,
      66,    -1,    68,    69,    70,    -1,    72,    -1,    -1,    75,
      -1,    77,    78,    79,     3,     4,     5,     6,     7,     8,
      -1,    10,    11,    -1,    -1,    14,    15,    -1,    17,    18,
      19,    20,    21,    22,    23,    24,    -1,    -1,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    54,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    64,    65,    66,    -1,    68,
      69,    70,    -1,    72,    -1,    -1,    75,    -1,    77,    78,
      79,     3,     4,     5,     6,     7,     8,    -1,    10,    11,
      -1,    -1,    14,    15,    -1,    17,    18,    19,    20,    21,
      22,    23,    24,    -1,    -1,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    64,    65,    66,    -1,    68,    69,    70,    -1,
      72,    -1,    -1,    75,    -1,    77,    78,    79,     3,     4,
       5,     6,     7,     8,    -1,    10,    11,    -1,    -1,    14,
      15,    -1,    17,    18,    19,    20,    21,    22,    23,    24,
      -1,    -1,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    64,
      65,    66,    -1,    68,    69,    70,    -1,    72,    -1,    -1,
      75,    -1,    77,    78,    79,     3,     4,     5,     6,     7,
       8,    -1,    10,    11,    -1,    -1,    14,    15,    -1,    17,
      18,    19,    20,    21,    22,    23,    24,    -1,    -1,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    64,    65,    66,    -1,
      68,    69,    70,    -1,    72,    -1,    -1,    75,    -1,    77,
      78,    79,     3,     4,     5,     6,     7,     8,    -1,    10,
      11,    -1,    -1,    14,    15,    -1,    17,    18,    19,    20,
      21,    22,    23,    24,    -1,    -1,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    54,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    64,    65,    66,    -1,    68,    69,    70,
      -1,    72,    -1,    -1,    75,    -1,    77,    78,    79,     3,
       4,     5,     6,     7,     8,    -1,    10,    11,    -1,    -1,
      14,    15,    -1,    17,    18,    19,    20,    21,    22,    23,
      24,    -1,    -1,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      64,    65,    66,    -1,    68,    69,    70,    -1,    72,    -1,
      -1,    75,    -1,    77,    78,    79,     3,     4,     5,     6,
       7,     8,    -1,    10,    11,    -1,    -1,    14,    15,    -1,
      17,    18,    19,    20,    21,    22,    23,    24,    -1,    -1,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    64,    65,    66,
      -1,    68,    69,    70,    -1,    72,    -1,    -1,    75,    -1,
      77,    78,    79,     3,     4,     5,     6,     7,     8,    -1,
      10,    11,    -1,    -1,    14,    15,    -1,    17,    18,    19,
      20,    21,    22,    23,    24,    -1,    -1,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    54,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    64,    65,    66,    -1,    68,    69,
      70,    -1,    72,    -1,    -1,    75,    -1,    77,    -1,    79,
       3,     4,     5,     6,     7,     8,    -1,    10,    11,    -1,
      -1,    14,    15,     9,    17,    18,    19,    20,    21,    22,
      23,    24,    -1,    -1,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    -1,    -1,    31,    32,    -1,    -1,    35,
      36,    -1,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    54,    -1,     3,     4,     5,     6,     7,     8,    -1,
      -1,    64,    65,    66,    14,    68,    69,    70,    28,    72,
      30,    -1,    75,    -1,    77,    -1,    79,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    82,    83,    84,    -1,
      -1,    -1,    52,    53,    54,    55,    56,    57,    58,    59,
      60,    61,    62,    63,    54,    -1,     3,    -1,     5,     6,
       7,     8,    -1,    -1,    64,    65,    66,    14,    68,    69,
      70,    -1,    72,    -1,    -1,    75,    -1,    77,    -1,    79,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,     3,
      -1,     5,     6,     7,     8,    -1,    -1,    64,    65,    66,
      14,    68,    69,    70,    -1,    -1,    -1,    -1,    75,    76,
      77,    -1,    79,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      54,    -1,    -1,    -1,     9,    -1,    -1,    -1,    -1,    -1,
      64,    65,    66,    -1,    68,    69,    70,    -1,    -1,    -1,
      -1,    75,    -1,    77,    -1,    79,    31,    32,    -1,    -1,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,     9,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    71,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    82,    83,    84,
      31,    32,    -1,    -1,    35,    36,    -1,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,     9,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      71,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    82,    83,    84,    31,    32,     9,    -1,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    -1,    -1,    -1,    -1,    -1,    31,    32,
      -1,    -1,    35,    36,    -1,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    82,    83,    84,    -1,    -1,
       9,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    82,
      83,    84,    31,    32,    -1,    -1,    35,    36,    -1,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,   289,   290,   291,   292,   293,   294,   295,   296,   297,
     298,   299,   300,   301,   302,   303,   304,   305,   306,   307,
      -1,   309,   310,   311,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    82,    83,    84
};

/* YYSTOS[STATE-NUM] -- The (internal number of the) accessing
   symbol of state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,     3,     4,     5,     6,     7,     8,    10,    11,    14,
      15,    17,    18,    19,    20,    21,    22,    23,    24,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    54,    64,
      65,    66,    68,    69,    70,    72,    75,    77,    79,    93,
      94,    95,    99,   101,   106,   107,   108,   111,   117,   118,
     120,   123,   124,   133,   135,   139,   140,   143,    64,   113,
     115,    14,    64,    77,   135,   139,   107,   143,   107,   107,
     111,    77,    95,    64,    75,    75,   124,    75,    75,     1,
      64,    72,     1,    64,    72,   110,   111,    75,    75,   107,
     107,   107,   107,   107,   107,   107,   107,   136,   137,    73,
     111,    64,    65,    66,    78,    96,    99,   104,   124,   138,
      74,    80,   102,   103,   133,     0,    99,   124,     9,    31,
      32,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    71,    82,
      83,    84,     1,    72,    74,    75,    79,    81,   141,    79,
      81,   141,    28,    30,    52,    53,    54,    55,    56,    57,
      58,    59,    60,    61,    62,    63,    52,     1,    72,    74,
      64,    64,    65,    66,    78,   141,     1,    72,    78,    12,
      13,    75,    64,    76,   100,   111,    18,   111,     4,    72,
     107,   109,   112,   134,   143,   127,     1,    72,   129,     1,
      72,     1,    72,   111,   111,    67,    67,   124,    76,    64,
      73,    73,    73,    78,    99,   124,    74,   105,    74,    80,
      74,    80,   133,   108,   108,   108,   108,   108,   108,   108,
     108,   108,   108,   108,   108,   108,   108,   108,   108,   108,
     108,   108,   108,   133,   108,   108,   108,   126,   133,    76,
     133,   142,   111,    64,   111,    64,   133,   133,   133,   133,
     133,   133,   133,   133,   133,   133,   133,   133,   133,   125,
     115,    75,    73,   132,    75,    95,    76,   100,    77,    97,
      74,    76,    76,    75,    76,    64,   114,   116,   110,     9,
      31,    32,    35,    36,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    71,    82,
      83,    84,    72,    74,    37,    52,    53,    54,    55,    56,
      57,    58,    59,    60,    61,    62,    63,    72,   128,    72,
     130,   131,    76,    76,    75,   111,   133,   133,   133,    64,
      65,    66,   104,    78,    80,   103,   133,    73,    72,    74,
      76,    80,    80,    72,    76,   100,   133,    72,    64,    97,
      76,    78,    94,    98,    64,    97,   124,   111,   124,    52,
      72,    74,    37,    72,   109,   109,   109,   109,   109,   109,
     109,   109,   109,   109,   109,   109,   109,   109,   109,   109,
     109,   109,   109,   134,   143,   109,   109,   109,   110,   134,
     111,   134,   134,   134,   134,   134,   134,   134,   134,   134,
     134,   134,   134,    72,    72,    72,   124,    77,    76,   100,
      78,    73,    73,    73,    80,   133,   133,   133,    97,    76,
      76,    94,    98,    97,    98,    94,    98,    16,    76,   134,
     110,   116,   111,   110,    73,    72,    76,    25,    26,    78,
     121,   122,    77,    76,   133,   133,   133,    94,    98,    97,
      95,    98,    94,    98,    98,   124,     1,    72,    72,    76,
      76,   134,   110,   124,   111,    73,    25,    78,   122,    78,
     121,    78,    94,    77,    98,    94,    98,    13,    98,   119,
     110,   124,   124,    76,    73,    96,   111,    78,   121,    78,
      78,    78,    94,    98,    95,    72,    76,   124,    96,    73,
      78,    78,   124,    96
};

#define yyerrok		(yyerrstatus = 0)
#define yyclearin	(yychar = YYEMPTY)
#define YYEMPTY		(-2)
#define YYEOF		0

#define YYACCEPT	goto yyacceptlab
#define YYABORT		goto yyabortlab
#define YYERROR		goto yyerrorlab


/* Like YYERROR except do call yyerror.  This remains here temporarily
   to ease the transition to the new meaning of YYERROR, for GCC.
   Once GCC version 2 has supplanted version 1, this can go.  */

#define YYFAIL		goto yyerrlab

#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)					\
do								\
  if (yychar == YYEMPTY && yylen == 1)				\
    {								\
      yychar = (Token);						\
      yylval = (Value);						\
      yytoken = YYTRANSLATE (yychar);				\
      YYPOPSTACK (1);						\
      goto yybackup;						\
    }								\
  else								\
    {								\
      yyerror (self, YY_("syntax error: cannot back up")); \
      YYERROR;							\
    }								\
while (YYID (0))


#define YYTERROR	1
#define YYERRCODE	256


/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#define YYRHSLOC(Rhs, K) ((Rhs)[K])
#ifndef YYLLOC_DEFAULT
# define YYLLOC_DEFAULT(Current, Rhs, N)				\
    do									\
      if (YYID (N))                                                    \
	{								\
	  (Current).first_line   = YYRHSLOC (Rhs, 1).first_line;	\
	  (Current).first_column = YYRHSLOC (Rhs, 1).first_column;	\
	  (Current).last_line    = YYRHSLOC (Rhs, N).last_line;		\
	  (Current).last_column  = YYRHSLOC (Rhs, N).last_column;	\
	}								\
      else								\
	{								\
	  (Current).first_line   = (Current).last_line   =		\
	    YYRHSLOC (Rhs, 0).last_line;				\
	  (Current).first_column = (Current).last_column =		\
	    YYRHSLOC (Rhs, 0).last_column;				\
	}								\
    while (YYID (0))
#endif


/* YY_LOCATION_PRINT -- Print the location on the stream.
   This macro was not mandated originally: define only if we know
   we won't break user code: when these are the locations we know.  */

#ifndef YY_LOCATION_PRINT
# if YYLTYPE_IS_TRIVIAL
#  define YY_LOCATION_PRINT(File, Loc)			\
     fprintf (File, "%d.%d-%d.%d",			\
	      (Loc).first_line, (Loc).first_column,	\
	      (Loc).last_line,  (Loc).last_column)
# else
#  define YY_LOCATION_PRINT(File, Loc) ((void) 0)
# endif
#endif


/* YYLEX -- calling `yylex' with the right arguments.  */

#ifdef YYLEX_PARAM
# define YYLEX yylex (&yylval, YYLEX_PARAM)
#else
# define YYLEX yylex (&yylval)
#endif

/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)			\
do {						\
  if (yydebug)					\
    YYFPRINTF Args;				\
} while (YYID (0))

# define YY_SYMBOL_PRINT(Title, Type, Value, Location)			  \
do {									  \
  if (yydebug)								  \
    {									  \
      YYFPRINTF (stderr, "%s ", Title);					  \
      yy_symbol_print (stderr,						  \
		  Type, Value, self); \
      YYFPRINTF (stderr, "\n");						  \
    }									  \
} while (YYID (0))


/*--------------------------------.
| Print this symbol on YYOUTPUT.  |
`--------------------------------*/

/*ARGSUSED*/
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_symbol_value_print (FILE *yyoutput, int yytype, YYSTYPE const * const yyvaluep, jsFParser *self)
#else
static void
yy_symbol_value_print (yyoutput, yytype, yyvaluep, self)
    FILE *yyoutput;
    int yytype;
    YYSTYPE const * const yyvaluep;
    jsFParser *self;
#endif
{
  if (!yyvaluep)
    return;
  YYUSE (self);
# ifdef YYPRINT
  if (yytype < YYNTOKENS)
    YYPRINT (yyoutput, yytoknum[yytype], *yyvaluep);
# else
  YYUSE (yyoutput);
# endif
  switch (yytype)
    {
      default:
	break;
    }
}


/*--------------------------------.
| Print this symbol on YYOUTPUT.  |
`--------------------------------*/

#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_symbol_print (FILE *yyoutput, int yytype, YYSTYPE const * const yyvaluep, jsFParser *self)
#else
static void
yy_symbol_print (yyoutput, yytype, yyvaluep, self)
    FILE *yyoutput;
    int yytype;
    YYSTYPE const * const yyvaluep;
    jsFParser *self;
#endif
{
  if (yytype < YYNTOKENS)
    YYFPRINTF (yyoutput, "token %s (", yytname[yytype]);
  else
    YYFPRINTF (yyoutput, "nterm %s (", yytname[yytype]);

  yy_symbol_value_print (yyoutput, yytype, yyvaluep, self);
  YYFPRINTF (yyoutput, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_stack_print (yytype_int16 *yybottom, yytype_int16 *yytop)
#else
static void
yy_stack_print (yybottom, yytop)
    yytype_int16 *yybottom;
    yytype_int16 *yytop;
#endif
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)				\
do {								\
  if (yydebug)							\
    yy_stack_print ((Bottom), (Top));				\
} while (YYID (0))


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_reduce_print (YYSTYPE *yyvsp, int yyrule, jsFParser *self)
#else
static void
yy_reduce_print (yyvsp, yyrule, self)
    YYSTYPE *yyvsp;
    int yyrule;
    jsFParser *self;
#endif
{
  int yynrhs = yyr2[yyrule];
  int yyi;
  unsigned long int yylno = yyrline[yyrule];
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %lu):\n",
	     yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr, yyrhs[yyprhs[yyrule] + yyi],
		       &(yyvsp[(yyi + 1) - (yynrhs)])
		       		       , self);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)		\
do {					\
  if (yydebug)				\
    yy_reduce_print (yyvsp, Rule, self); \
} while (YYID (0))

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args)
# define YY_SYMBOL_PRINT(Title, Type, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef	YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif



#if YYERROR_VERBOSE

# ifndef yystrlen
#  if defined __GLIBC__ && defined _STRING_H
#   define yystrlen strlen
#  else
/* Return the length of YYSTR.  */
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static YYSIZE_T
yystrlen (const char *yystr)
#else
static YYSIZE_T
yystrlen (yystr)
    const char *yystr;
#endif
{
  YYSIZE_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
#  endif
# endif

# ifndef yystpcpy
#  if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#   define yystpcpy stpcpy
#  else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static char *
yystpcpy (char *yydest, const char *yysrc)
#else
static char *
yystpcpy (yydest, yysrc)
    char *yydest;
    const char *yysrc;
#endif
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
#  endif
# endif

# ifndef yytnamerr
/* Copy to YYRES the contents of YYSTR after stripping away unnecessary
   quotes and backslashes, so that it's suitable for yyerror.  The
   heuristic is that double-quoting is unnecessary unless the string
   contains an apostrophe, a comma, or backslash (other than
   backslash-backslash).  YYSTR is taken from yytname.  If YYRES is
   null, do not copy; instead, return the length of what the result
   would have been.  */
static YYSIZE_T
yytnamerr (char *yyres, const char *yystr)
{
  if (*yystr == '"')
    {
      YYSIZE_T yyn = 0;
      char const *yyp = yystr;

      for (;;)
	switch (*++yyp)
	  {
	  case '\'':
	  case ',':
	    goto do_not_strip_quotes;

	  case '\\':
	    if (*++yyp != '\\')
	      goto do_not_strip_quotes;
	    /* Fall through.  */
	  default:
	    if (yyres)
	      yyres[yyn] = *yyp;
	    yyn++;
	    break;

	  case '"':
	    if (yyres)
	      yyres[yyn] = '\0';
	    return yyn;
	  }
    do_not_strip_quotes: ;
    }

  if (! yyres)
    return yystrlen (yystr);

  return yystpcpy (yyres, yystr) - yyres;
}
# endif

/* Copy into YYRESULT an error message about the unexpected token
   YYCHAR while in state YYSTATE.  Return the number of bytes copied,
   including the terminating null byte.  If YYRESULT is null, do not
   copy anything; just return the number of bytes that would be
   copied.  As a special case, return 0 if an ordinary "syntax error"
   message will do.  Return YYSIZE_MAXIMUM if overflow occurs during
   size calculation.  */
static YYSIZE_T
yysyntax_error (char *yyresult, int yystate, int yychar)
{
  int yyn = yypact[yystate];

  if (! (YYPACT_NINF < yyn && yyn <= YYLAST))
    return 0;
  else
    {
      int yytype = YYTRANSLATE (yychar);
      YYSIZE_T yysize0 = yytnamerr (0, yytname[yytype]);
      YYSIZE_T yysize = yysize0;
      YYSIZE_T yysize1;
      int yysize_overflow = 0;
      enum { YYERROR_VERBOSE_ARGS_MAXIMUM = 5 };
      char const *yyarg[YYERROR_VERBOSE_ARGS_MAXIMUM];
      int yyx;

# if 0
      /* This is so xgettext sees the translatable formats that are
	 constructed on the fly.  */
      YY_("syntax error, unexpected %s");
      YY_("syntax error, unexpected %s, expecting %s");
      YY_("syntax error, unexpected %s, expecting %s or %s");
      YY_("syntax error, unexpected %s, expecting %s or %s or %s");
      YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s");
# endif
      char *yyfmt;
      char const *yyf;
      static char const yyunexpected[] = "syntax error, unexpected %s";
      static char const yyexpecting[] = ", expecting %s";
      static char const yyor[] = " or %s";
      char yyformat[sizeof yyunexpected
		    + sizeof yyexpecting - 1
		    + ((YYERROR_VERBOSE_ARGS_MAXIMUM - 2)
		       * (sizeof yyor - 1))];
      char const *yyprefix = yyexpecting;

      /* Start YYX at -YYN if negative to avoid negative indexes in
	 YYCHECK.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;

      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yycount = 1;

      yyarg[0] = yytname[yytype];
      yyfmt = yystpcpy (yyformat, yyunexpected);

      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
	if (yycheck[yyx + yyn] == yyx && yyx != YYTERROR)
	  {
	    if (yycount == YYERROR_VERBOSE_ARGS_MAXIMUM)
	      {
		yycount = 1;
		yysize = yysize0;
		yyformat[sizeof yyunexpected - 1] = '\0';
		break;
	      }
	    yyarg[yycount++] = yytname[yyx];
	    yysize1 = yysize + yytnamerr (0, yytname[yyx]);
	    yysize_overflow |= (yysize1 < yysize);
	    yysize = yysize1;
	    yyfmt = yystpcpy (yyfmt, yyprefix);
	    yyprefix = yyor;
	  }

      yyf = YY_(yyformat);
      yysize1 = yysize + yystrlen (yyf);
      yysize_overflow |= (yysize1 < yysize);
      yysize = yysize1;

      if (yysize_overflow)
	return YYSIZE_MAXIMUM;

      if (yyresult)
	{
	  /* Avoid sprintf, as that infringes on the user's name space.
	     Don't have undefined behavior even if the translation
	     produced a string with the wrong number of "%s"s.  */
	  char *yyp = yyresult;
	  int yyi = 0;
	  while ((*yyp = *yyf) != '\0')
	    {
	      if (*yyp == '%' && yyf[1] == 's' && yyi < yycount)
		{
		  yyp += yytnamerr (yyp, yyarg[yyi++]);
		  yyf += 2;
		}
	      else
		{
		  yyp++;
		  yyf++;
		}
	    }
	}
      return yysize;
    }
}
#endif /* YYERROR_VERBOSE */


/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

/*ARGSUSED*/
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yydestruct (const char *yymsg, int yytype, YYSTYPE *yyvaluep, jsFParser *self)
#else
static void
yydestruct (yymsg, yytype, yyvaluep, self)
    const char *yymsg;
    int yytype;
    YYSTYPE *yyvaluep;
    jsFParser *self;
#endif
{
  YYUSE (yyvaluep);
  YYUSE (self);

  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yytype, yyvaluep, yylocationp);

  switch (yytype)
    {
      case 64: /* "jsFParser_TOKEN_IDENTIFIER" */

	{ FString_Delete((yyvaluep->fString)); };

	break;
      case 65: /* "jsFParser_TOKEN_STRINGLITERAL" */

	{ FString_Delete((yyvaluep->fString)); };

	break;
      case 94: /* "SourceElements" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 95: /* "Block" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 96: /* "StatementList" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 99: /* "FunctionDeclaration" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 100: /* "FormalParameterList" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 101: /* "ArrayLiteral" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 102: /* "ElementList" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 103: /* "Elision" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 106: /* "PostfixExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 107: /* "UnaryExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 108: /* "BinaryExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 109: /* "BinaryExpressionNoIn" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 110: /* "Expression_opt" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 111: /* "Expression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 112: /* "ExpressionNoIn" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 113: /* "VariableDeclarationList" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 114: /* "VariableDeclarationListNoIn" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 115: /* "VariableDeclaration" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 116: /* "VariableDeclarationNoIn" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 117: /* "IfStatement" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 118: /* "IterationStatement" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 120: /* "SwitchStatement" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 121: /* "CaseClauses" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 122: /* "DefaultClause" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 123: /* "TryStatement" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 124: /* "Statement" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 133: /* "AssignmentExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 134: /* "AssignmentExpressionNoIn" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 135: /* "MemberExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 138: /* "PropertyNameAndValueList" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 139: /* "NewExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 140: /* "CallExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 141: /* "Arguments" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 142: /* "ArgumentList" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 143: /* "LeftHandSideExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;

      default:
	break;
    }
}

/* Prevent warnings from -Wmissing-prototypes.  */
#ifdef YYPARSE_PARAM
#if defined __STDC__ || defined __cplusplus
int yyparse (void *YYPARSE_PARAM);
#else
int yyparse ();
#endif
#else /* ! YYPARSE_PARAM */
#if defined __STDC__ || defined __cplusplus
int yyparse (jsFParser *self);
#else
int yyparse ();
#endif
#endif /* ! YYPARSE_PARAM */





/*-------------------------.
| yyparse or yypush_parse.  |
`-------------------------*/



#define jsFParser_AutoSemiIns(self)\
{\
    if (!jsFScanner_InsertSemi(&((jsFParser*)(self))->fScannerObject, yychar)) {\
        YYABORT;\
    }\
    yyclearin;\
    yyerrok;\
}
#define jsFParser_StartRegExp(self) jsFScanner_StartRegExp(&(sii_reint_cast(jsFParser *, (self))->fScannerObject))
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
#define jsFParser_EnterFunction(self) ((self)->fFunctionNestCount++, FStringBuilder_Length(&(self)->fFunctionSourceCodeBuilder) + self->fFunctionSourceCodeBufferCurrentLength)
#define jsFParser_ExitFunction(self) ((self)->fFunctionNestCount--, FStringBuilder_Length(&(self)->fFunctionSourceCodeBuilder) + self->fFunctionSourceCodeBufferCurrentLength)
#define jsFParser_SetPrevChar(self, c) ((void)((self)->fPrevChar = (c)))
#define jsFParser_PrevChar(self) ((self)->fPrevChar)
#endif
#define jsFParser_ForceSemiIns(self)\
{\
    jsFScanner_ForceInsertSemi(&((jsFParser*)(self))->fScannerObject, yychar);\
    yyclearin;\
    yyerrok;\
}
#define jsFParser_AbortWithMemoryError(self)\
{\
    (self)->fMemoryError = sii_true;\
    YYABORT;\
}

/*           */
/* jsParserY */
/*           */

sii_enum(jsFParserY_STATE) {
    jsFParserY_STATE_YYNEWSTATE,
    jsFParserY_STATE_YYBACKUP1,
    jsFParserY_STATE_YYDEFAULT,
    jsFParserY_STATE_YYACCEPT,
    jsFParserY_STATE_YYABORT,
    jsFParserY_STATE_YYEXHAUSTED,
    jsFParserY_STATE_NEXTTOKEN,
    jsFParserY_STATE_DONE,
    jsFParserY_STATE_ERROR,
    jsFParserY_STATE_ENUMS
};

sii_enum(jsFParserY_LABEL) {
    jsFParserY_LABEL_NONE,
    jsFParserY_LABEL_YYDEFAULT,
    jsFParserY_LABEL_YYACCEPT,
    jsFParserY_LABEL_YYABORT,
    jsFParserY_LABEL_YYEXHAUSTED,
    jsFParserY_LABLE_ENUMS
};

struct jsFParserY_ {
    jsFParserY_STATE fState;

    /* yyparse local variables */
    int yychar;
    YYSTYPE yylval;
    int yynerrs;
    int yystate;
    int yyn;
    int yyerrstatus;
    int yytoken;

    yytype_int16 yyssa[YYINITDEPTH];
    yytype_int16 *yyss;
    yytype_int16 *yyssp;
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs;
    YYSTYPE *yyvsp;

    YYSIZE_T yystacksize;
    int yylen;
};
typedef struct jsFParserY_ jsFParserY;

#define jsFParserY_DECL_LOCAL_VARS() \
    int yychar;\
    YYSTYPE yylval;\
    int yynerrs;\
    int yystate;\
    int yyn;\
    int yyerrstatus;\
    int yytoken;\
    yytype_int16 *yyss;\
    yytype_int16 *yyssp;\
    YYSTYPE *yyvs;\
    YYSTYPE *yyvsp;\
    YYSIZE_T yystacksize;\
    int yylen;

#define jsFParserY_INIT_LOCAL_VARS(parsery) (\
    yychar = (parsery)->yychar,\
    yylval = (parsery)->yylval,\
    yynerrs = (parsery)->yynerrs,\
    yystate = (parsery)->yystate,\
    yyn = (parsery)->yyn,\
    yyerrstatus = (parsery)->yyerrstatus,\
    yytoken = (parsery)->yytoken,\
    yyss = (parsery)->yyss,\
    yyssp = (parsery)->yyssp,\
    yyvs = (parsery)->yyvs,\
    yyvsp = (parsery)->yyvsp,\
    yystacksize = (parsery)->yystacksize,\
    yylen = (parsery)->yylen )

#define jsFParserY_FIN_LOCAL_VARS(parsery) (\
    (parsery)->yychar = yychar,\
    (parsery)->yylval = yylval,\
    (parsery)->yynerrs = yynerrs,\
    (parsery)->yystate = yystate,\
    (parsery)->yyn = yyn,\
    (parsery)->yyerrstatus = yyerrstatus,\
    (parsery)->yytoken = yytoken,\
    (parsery)->yyss = yyss,\
    (parsery)->yyssp = yyssp,\
    (parsery)->yyvs = yyvs,\
    (parsery)->yyvsp = yyvsp,\
    (parsery)->yystacksize = yystacksize,\
    (parsery)->yylen = yylen )

#define jsFParserY_SetState(parsery, state) ((parsery)->fState = (state), sii_true)
#define jsFParserY_IsParseEnd(parsery) ((parsery)->fState == jsFParserY_STATE_DONE || (parsery)->fState == jsFParserY_STATE_ERROR)
static sii_bool jsFParserY_ParsePreLex(jsFParserY *parsery, jsFParser *self, sii_bool in_setstate);
static sii_bool jsFParserY_ParsePostLex(jsFParserY *parsery, jsFParser *self, jsFParserY_LABEL in_label);

static void
jsFParserY_Initialize(jsFParserY *self, jsFParser *parser)
{
    self->yytoken = 0;
    self->yyss = self->yyssa;
    self->yyvs = self->yyvsa;
    self->yystacksize = YYINITDEPTH;
    self->yylen = 0;

    self->yystate = 0;
    self->yyerrstatus = 0;
    self->yynerrs = 0;
    self->yychar = YYEMPTY;

    self->yyssp = self->yyss;
    self->yyvsp = self->yyvs;

    jsFParserY_ParsePreLex(self, parser, sii_true);
    SII_ASSERT(self->fState == jsFParserY_STATE_NEXTTOKEN);
}

static void
jsFParserY_Finalize(jsFParserY *self, jsFParser *parser)
{
}

/* call state function */
static sii_bool
jsFParserY_DoState(jsFParserY *self, jsFParser *parser)
{
    sii_bool ok;

    switch (self->fState) {
    case jsFParserY_STATE_YYNEWSTATE:
        ok = jsFParserY_ParsePreLex(self, parser, sii_false);
        break;
    case jsFParserY_STATE_YYBACKUP1:
        ok = jsFParserY_ParsePostLex(self, parser, jsFParserY_LABEL_NONE);
        break;
    case jsFParserY_STATE_YYDEFAULT:
        ok = jsFParserY_ParsePostLex(self, parser, jsFParserY_LABEL_YYDEFAULT);
        break;
    case jsFParserY_STATE_YYACCEPT:
        ok = jsFParserY_ParsePostLex(self, parser, jsFParserY_LABEL_YYACCEPT);
        break;
    case jsFParserY_STATE_YYABORT:
        ok = jsFParserY_ParsePostLex(self, parser, jsFParserY_LABEL_YYABORT);
        break;
    case jsFParserY_STATE_YYEXHAUSTED:
        ok = jsFParserY_ParsePostLex(self, parser, jsFParserY_LABEL_YYEXHAUSTED);
        break;
    default:
        SII_ASSERT(self->fState == jsFParserY_STATE_ERROR);
        ok = sii_false;
        break;
    }

    return ok;
}

static sii_bool
jsFParserY_Parse(jsFParserY *parsery, jsFParser *self)
{
    SII_ASSERT(parsery->fState == jsFParserY_STATE_NEXTTOKEN);

    jsFParserY_SetState(parsery, jsFParserY_STATE_YYBACKUP1);

    for (;;) {
        if (!jsFParserY_DoState(parsery, self))
            return sii_false;

        if (parsery->fState == jsFParserY_STATE_NEXTTOKEN || parsery->fState == jsFParserY_STATE_DONE) {
            break;
        }
    }

    return sii_true;
}


/*                      */
/* Bison generated code */
/*                      */

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

/*------------------------------------------------------------.
| yynewstate -- Push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
static sii_bool
jsFParserY_ParsePreLex(jsFParserY *parsery, jsFParser *self, sii_bool in_setstate)
{
  jsFParserY_DECL_LOCAL_VARS();
  jsFParserY_INIT_LOCAL_VARS(parsery);

  if (in_setstate)
    goto yysetstate;

  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;

 yysetstate:
  *yyssp = sii_reint_cast(yytype_int16, yystate);

  if (yyss + yystacksize - 1 <= yyssp)
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYSIZE_T yysize = yyssp - yyss + 1;

#ifdef yyoverflow
      {
    /* Give user a chance to reallocate the stack.  Use copies of
       these so that the &'s don't force the real ones into
       memory.  */
    YYSTYPE *yyvs1 = yyvs;
    yytype_int16 *yyss1 = yyss;


	/* Each stack pointer address is followed by the size of the
	   data in use in that stack, in bytes.  This used to be a
	   conditional around just the two extra args, but that might
	   be undefined if yyoverflow is a macro.  */
	yyoverflow (YY_("memory exhausted"),
		    &yyss1, yysize * sizeof (*yyssp),
		    &yyvs1, yysize * sizeof (*yyvsp),
		    &yystacksize);

    yyss = yyss1;
    yyvs = yyvs1;
      }
#else /* no yyoverflow */
# ifndef YYSTACK_RELOCATE
      jsFParserY_FIN_LOCAL_VARS(parsery);
      return jsFParserY_SetState(parsery, jsFParserY_STATE_YYEXHAUSTED);
# else
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize) {
          jsFParserY_FIN_LOCAL_VARS(parsery);
          return jsFParserY_SetState(parsery, jsFParserY_STATE_YYEXHAUSTED);
      }
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
    yystacksize = YYMAXDEPTH;

      {
    yytype_int16 *yyss1 = yyss;
    union yyalloc *yyptr =
      (union yyalloc *) YYSTACK_ALLOC (YYSTACK_BYTES (yystacksize));
    if (! yyptr) {
        jsFParserY_FIN_LOCAL_VARS(parsery);
        return jsFParserY_SetState(parsery, jsFParserY_STATE_YYEXHAUSTED);
    }
	YYSTACK_RELOCATE (yyss_alloc, yyss);
	YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
    if (yyss1 != parsery->yyssa)
      YYSTACK_FREE (yyss1);
      }
# endif
#endif /* no yyoverflow */

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YYDPRINTF ((stderr, "Stack size increased to %lu\n",
          (unsigned long int) yystacksize));

      if (yyss + yystacksize - 1 <= yyssp)
    YYABORT;
    }

  YYDPRINTF ((stderr, "Entering state %d\n", yystate));

  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;

/*-----------.
| yybackup.  |
`-----------*/
yybackup:

  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yyn == YYPACT_NINF) {
    jsFParserY_FIN_LOCAL_VARS(parsery);
    return jsFParserY_SetState(parsery, jsFParserY_STATE_YYDEFAULT);
  }

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either YYEMPTY or YYEOF or a valid lookahead symbol.  */
  if (yychar == YYEMPTY)
    {
      jsFParserY_FIN_LOCAL_VARS(parsery);
      return jsFParserY_SetState(parsery, jsFParserY_STATE_NEXTTOKEN);
    }
  jsFParserY_FIN_LOCAL_VARS(parsery);
  return jsFParserY_SetState(parsery, jsFParserY_STATE_YYBACKUP1);

yyacceptlab:
  jsFParserY_FIN_LOCAL_VARS(parsery);
  return jsFParserY_SetState(parsery, jsFParserY_STATE_YYACCEPT);

yyabortlab:
  jsFParserY_FIN_LOCAL_VARS(parsery);
  return jsFParserY_SetState(parsery, jsFParserY_STATE_YYABORT);
}

static sii_bool
jsFParserY_ParsePostLex(jsFParserY *parsery, jsFParser *self, jsFParserY_LABEL in_label)
{
  sii_int yyresult;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;

  jsFParserY_DECL_LOCAL_VARS();
  jsFParserY_INIT_LOCAL_VARS(parsery);

  switch (in_label) {
  case jsFParserY_LABEL_YYDEFAULT:
    goto yydefault;
  case jsFParserY_LABEL_YYACCEPT:
    goto yyacceptlab;
  case jsFParserY_LABEL_YYABORT:
    goto yyabortlab;
  case jsFParserY_LABEL_YYEXHAUSTED:
    goto yyexhaustedlab;
  default:
    SII_ASSERT(in_label == jsFParserY_LABEL_NONE);
  }

  if (yychar <= YYEOF)
    {
      yychar = yytoken = YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yyn == 0 || yyn == YYTABLE_NINF)
    goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);

  /* Discard the shifted token.  */
  yychar = YYEMPTY;

  yystate = yyn;
  *++yyvsp = yylval;

  jsFParserY_FIN_LOCAL_VARS(parsery);
  return jsFParserY_SetState(parsery, jsFParserY_STATE_YYNEWSTATE);


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- Do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     `$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);

/* import switch table generated by bison */
  switch (yyn)
    {
        case 2:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_PROGRAM);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), node);
;}
    break;

  case 3:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_PROGRAM, (yyvsp[(1) - (1)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), node);
;}
    break;

  case 4:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 5:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 6:

    {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (2)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, (yyvsp[(2) - (2)].fSynNode));
    (yyval.fSynNode) = node_list;
;}
    break;

  case 7:

    {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (2)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, (yyvsp[(2) - (2)].fSynNode));
    (yyval.fSynNode) = node_list;
;}
    break;

  case 8:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BLOCK);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    /* TODO: Is this needed? */
    (yyval.fSynNode) = node;
;}
    break;

  case 9:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BLOCK, (yyvsp[(2) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    /* TODO: Is this needed? */
    (yyval.fSynNode) = node;
;}
    break;

  case 10:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 11:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 12:

    {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (2)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, (yyvsp[(2) - (2)].fSynNode));
    (yyval.fSynNode) = node_list;
;}
    break;

  case 13:

    {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (2)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, (yyvsp[(2) - (2)].fSynNode));
    (yyval.fSynNode) = node_list;
;}
    break;

  case 14:

    {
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
    (yyval.fPos) = jsFParser_EnterFunction(self);
#else
    (yyval.fPos) = 0;
#endif
;}
    break;

  case 15:

    {
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    (yyval.fPos) = jsFParser_ExitFunction(self);
#else
    (yyval.fPos) = 1;
#endif
;}
    break;

  case 16:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(5) - (6)].fPos), (yyvsp[(6) - (6)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (6)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FUNC_DEF, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 17:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(5) - (7)].fPos), (yyvsp[(7) - (7)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FUNC_DEF, (yyvsp[(6) - (7)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 18:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(6) - (7)].fPos), (yyvsp[(7) - (7)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FUNC_DEF, (yyvsp[(4) - (7)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 19:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(6) - (8)].fPos), (yyvsp[(8) - (8)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (8)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FUNC_DEF, (yyvsp[(4) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 20:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (1)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FPARAM);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FPARAM_LIST, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 21:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(3) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FPARAM);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 22:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ARRAY_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 23:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ARRAY_LITERAL, (yyvsp[(2) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 24:

    {(yyval.fSynNode) = (yyvsp[(2) - (3)].fSynNode);;}
    break;

  case 25:

    {(yyval.fSynNode) = (yyvsp[(2) - (4)].fSynNode);;}
    break;

  case 26:

    {
    jsFSyntaxNode *node, *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(2) - (5)].fSynNode));
    node = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(4) - (5)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    (yyval.fSynNode) = node_list;
;}
    break;

  case 27:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ARRAY_LITERAL, (yyvsp[(1) - (1)].fSynNode));
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 28:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ARRAY_LITERAL, (yyvsp[(1) - (2)].fSynNode), (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 29:

    {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, (yyvsp[(3) - (3)].fSynNode));
    (yyval.fSynNode) = node_list;
;}
    break;

  case 30:

    {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (4)].fSynNode));
    jsFSyntaxTree_ChainChildren2(jsFParser_SyntaxTree(self), node_list, (yyvsp[(3) - (4)].fSynNode), (yyvsp[(4) - (4)].fSynNode));
    (yyval.fSynNode) = node_list;
;}
    break;

  case 31:

    {
    jsFSyntaxNode *node, *node_list;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ELISION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ELISION_LIST, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 32:

    {
    jsFSyntaxNode *node, *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (2)].fSynNode));
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ELISION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    (yyval.fSynNode) = node_list;
;}
    break;

  case 33:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    if (FString_EqualSS((yyvsp[(1) - (6)].fString), SII_VCNAM_JSPARSERID_get, SII_VCLEN_JSPARSERID_get)) {
        node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC);
        if (!node) {
            FString_Delete((yyvsp[(1) - (6)].fString));
            FString_Delete((yyvsp[(2) - (6)].fString));
            jsFParser_AbortWithMemoryError(self);
        }
    } else if (FString_EqualSS((yyvsp[(1) - (6)].fString), SII_VCNAM_JSPARSERID_set, SII_VCLEN_JSPARSERID_set)) {
        node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC);
        if (!node) {
            FString_Delete((yyvsp[(1) - (6)].fString));
            FString_Delete((yyvsp[(2) - (6)].fString));
            jsFParser_AbortWithMemoryError(self);
        }
    } else {
        node = sii_nil;
    }
    FString_Delete((yyvsp[(1) - (6)].fString));
    if (!node) {
        FString_Delete((yyvsp[(2) - (6)].fString));
        YYABORT; /* neithher get nor set */
    }
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (6)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 34:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    if (FString_EqualSS((yyvsp[(1) - (7)].fString), SII_VCNAM_JSPARSERID_get, SII_VCLEN_JSPARSERID_get)) {
        node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, (yyvsp[(6) - (7)].fSynNode));
    } else if (FString_EqualSS((yyvsp[(1) - (7)].fString), SII_VCNAM_JSPARSERID_set, SII_VCLEN_JSPARSERID_set)) {
        node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, (yyvsp[(6) - (7)].fSynNode));
    } else {
        node = sii_nil;
    }
    FString_Delete((yyvsp[(1) - (7)].fString));
    if (!node) {
        FString_Delete((yyvsp[(2) - (7)].fString));
        jsFParser_AbortWithMemoryError(self);
    }
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 35:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    if (FString_EqualSS((yyvsp[(1) - (7)].fString), SII_VCNAM_JSPARSERID_get, SII_VCLEN_JSPARSERID_get)) {
        node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, (yyvsp[(4) - (7)].fSynNode));
    } else if (FString_EqualSS((yyvsp[(1) - (7)].fString), SII_VCNAM_JSPARSERID_set, SII_VCLEN_JSPARSERID_set)) {
        node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, (yyvsp[(4) - (7)].fSynNode));
    } else {
        node = sii_nil;
    }
    FString_Delete((yyvsp[(1) - (7)].fString));
    if (!node) {
        FString_Delete((yyvsp[(2) - (7)].fString));
        jsFParser_AbortWithMemoryError(self);
    }
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 36:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    if (FString_EqualSS((yyvsp[(1) - (8)].fString), SII_VCNAM_JSPARSERID_get, SII_VCLEN_JSPARSERID_get)) {
        node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, (yyvsp[(4) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode));
    } else if (FString_EqualSS((yyvsp[(1) - (8)].fString), SII_VCNAM_JSPARSERID_set, SII_VCLEN_JSPARSERID_set)) {
        node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, (yyvsp[(4) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode));
    } else {
        node = sii_nil;
    }
    FString_Delete((yyvsp[(1) - (8)].fString));
    if (!node) {
        FString_Delete((yyvsp[(2) - (8)].fString));
        jsFParser_AbortWithMemoryError(self);
    }
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (8)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 37:

    {
;}
    break;

  case 38:

    {
;}
    break;

  case 39:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 40:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_POSTEXP_PLUSPLUS_EXPRESSION, (yyvsp[(1) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 41:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_POSTEXP_MINUSMINUS_EXPRESSION, (yyvsp[(1) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 42:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 43:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_UNEXP_DELETE_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 44:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_UNEXP_VOID_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 45:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_UNEXP_TYPEOF_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 46:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_UNEXP_PLUSPLUS_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 47:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_UNEXP_PLUSPLUS_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 48:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_UNEXP_MINUSMINUS_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 49:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_UNEXP_MINUSMINUS_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 50:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_UNEXP_PLUS_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 51:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_UNEXP_MINUS_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 52:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_UNEXP_TILDE_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 53:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_UNEXP_BANG_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 54:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 55:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_STAR_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 56:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_SLASH_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 57:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_PERCENT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 58:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_PLUS_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 59:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_MINUS_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 60:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_LTLT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 61:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_GTGT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 62:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_GTGTGT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 63:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_LT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 64:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_GT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 65:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_LTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 66:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_GTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 67:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_INSTANCEOF_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 68:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_IN_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 69:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_EQEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 70:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_BANGEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 71:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_EQEQEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 72:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_BANGEQEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 73:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_AMP_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 74:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_HAT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 75:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_BAR_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 76:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_BARBAR_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 77:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_AMPAMP_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 78:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 79:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_STAR_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 80:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_SLASH_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 81:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_PERCENT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 82:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_PLUS_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 83:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_MINUS_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 84:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_LTLT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 85:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_GTGT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 86:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_GTGTGT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 87:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_LT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 88:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_GT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 89:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_LTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 90:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_GTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 91:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_INSTANCEOF_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 92:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_EQEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 93:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_BANGEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 94:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_EQEQEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 95:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_BANGEQEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 96:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_AMP_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 97:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_HAT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 98:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_BAR_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 99:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_BARBAR_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 100:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BINEXP_AMPAMP_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 101:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_EMPTY_EXPRESSION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 102:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 103:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_EXPRESSION, (yyvsp[(1) - (1)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 104:

    {
    jsFSyntaxNode *node;
    node = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node, (yyvsp[(3) - (3)].fSynNode));
    (yyval.fSynNode) = node;
;}
    break;

  case 105:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_EXPRESSION, (yyvsp[(1) - (1)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 106:

    {
    jsFSyntaxNode *node;
    node = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node, (yyvsp[(3) - (3)].fSynNode));
    (yyval.fSynNode) = node;
;}
    break;

  case 107:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_VAR_DECL_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 108:

    {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, (yyvsp[(3) - (3)].fSynNode));
    (yyval.fSynNode) = node_list;
;}
    break;

  case 109:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_VAR_DECL_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 110:

    {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, (yyvsp[(3) - (3)].fSynNode));
    (yyval.fSynNode) = node_list;
;}
    break;

  case 111:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (1)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_VAR_DECL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 112:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_VAR_DECL, (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 113:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (1)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_VAR_DECL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 114:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_VAR_DECL, (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 115:

    {
    jsFSyntaxNode *node, *child1, *child2;
    child1 = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(5) - (7)].fSynNode));
    if (!child1) {
        jsFParser_AbortWithMemoryError(self);
    }
    child2 = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(7) - (7)].fSynNode));
    if (!child2) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_IF_STATEMENT, (yyvsp[(3) - (7)].fSynNode), child1, child2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 116:

    {
    jsFSyntaxNode *node, *child;
    child = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(5) - (5)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_IF_STATEMENT, (yyvsp[(3) - (5)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 117:

    {jsFParser_ForceSemiIns(self);;}
    break;

  case 118:

    {
    jsFSyntaxNode *node, *child;
    child = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(2) - (9)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_DO_STATEMENT, child, (yyvsp[(5) - (9)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 119:

    {
    jsFSyntaxNode *node, *child;
    child = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(2) - (7)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_DO_STATEMENT, child, (yyvsp[(5) - (7)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 120:

    {
    jsFSyntaxNode *node, *child;
    child = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(5) - (5)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_WHILE_STATEMENT, (yyvsp[(3) - (5)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 121:

    {
    jsFSyntaxNode *node, *child;
    child = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(8) - (8)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FOR_STATEMENT, (yyvsp[(4) - (8)].fSynNode), (yyvsp[(6) - (8)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 122:

    {
    jsFSyntaxNode *node, *child;
    child = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(9) - (9)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode4(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FOR_STATEMENT, (yyvsp[(3) - (9)].fSynNode), (yyvsp[(5) - (9)].fSynNode), (yyvsp[(7) - (9)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 123:

    {
    jsFSyntaxNode *node, *child;
    child = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(10) - (10)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode4(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FOR_STATEMENT, (yyvsp[(4) - (10)].fSynNode), (yyvsp[(6) - (10)].fSynNode), (yyvsp[(8) - (10)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 124:

    {
    jsFSyntaxNode *node, *child;
    child = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(7) - (7)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FOR_IN_STATEMENT, (yyvsp[(3) - (7)].fSynNode), (yyvsp[(5) - (7)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 125:

    {
    jsFSyntaxNode *node, *child;
    child = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(8) - (8)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FOR_VAR_IN_STATEMENT, (yyvsp[(4) - (8)].fSynNode), (yyvsp[(6) - (8)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 126:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SWITCH_STATEMENT, (yyvsp[(3) - (6)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 127:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SWITCH_STATEMENT, (yyvsp[(3) - (7)].fSynNode), (yyvsp[(6) - (7)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 128:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SWITCH_STATEMENT, (yyvsp[(3) - (7)].fSynNode), (yyvsp[(6) - (7)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 129:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SWITCH_STATEMENT, (yyvsp[(3) - (8)].fSynNode), (yyvsp[(6) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 130:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SWITCH_STATEMENT, (yyvsp[(3) - (8)].fSynNode), (yyvsp[(6) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 131:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode4(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SWITCH_STATEMENT, (yyvsp[(3) - (9)].fSynNode), (yyvsp[(6) - (9)].fSynNode), (yyvsp[(7) - (9)].fSynNode), (yyvsp[(8) - (9)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 132:

    {
    jsFSyntaxNode *node, *node_list;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_CASE_CLAUSE, (yyvsp[(2) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_CASE_CLAUSE_LIST, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 133:

    {
    jsFSyntaxNode *node, *node_list;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_CASE_CLAUSE, (yyvsp[(2) - (4)].fSynNode), (yyvsp[(4) - (4)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_CASE_CLAUSE_LIST, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 134:

    {
    jsFSyntaxNode *node, *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (4)].fSynNode));
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_CASE_CLAUSE, (yyvsp[(3) - (4)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    (yyval.fSynNode) = (yyvsp[(1) - (4)].fSynNode);
;}
    break;

  case 135:

    {
    jsFSyntaxNode *node, *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (5)].fSynNode));
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_CASE_CLAUSE, (yyvsp[(3) - (5)].fSynNode), (yyvsp[(5) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    (yyval.fSynNode) = (yyvsp[(1) - (5)].fSynNode);
;}
    break;

  case 136:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_DEFAULT_CLAUSE);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 137:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_DEFAULT_CLAUSE, (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 138:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(5) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_TRY_CATCH_STATEMENT, (yyvsp[(2) - (7)].fSynNode), (yyvsp[(7) - (7)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 139:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_TRY_FINALLY_STATEMENT, (yyvsp[(2) - (4)].fSynNode), (yyvsp[(4) - (4)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 140:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(5) - (9)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_TRY_CATCH_FINALLY_STATEMENT, (yyvsp[(2) - (9)].fSynNode), (yyvsp[(7) - (9)].fSynNode), (yyvsp[(9) - (9)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 141:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 142:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 143:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_VAR_STATEMENT, (yyvsp[(2) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 144:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_VAR_STATEMENT, (yyvsp[(2) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 145:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_EMPTY_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 146:

    {(yyval.fSynNode) = (yyvsp[(1) - (2)].fSynNode);;}
    break;

  case 147:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 148:

    {(yyval.fSynNode) = (yyvsp[(1) - (4)].fSynNode);;}
    break;

  case 149:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 150:

    { (yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 151:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_CONTINUE_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 152:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 153:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_CONTINUE_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 154:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_CONTINUE_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 155:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 156:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (5)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_CONTINUE_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 157:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BREAK_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 158:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 159:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BREAK_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 160:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BREAK_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 161:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 162:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (5)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BREAK_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 163:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_RETURN_STATEMENT, (yyvsp[(2) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 164:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 165:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_RETURN_STATEMENT, (yyvsp[(2) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 166:

    {
    jsFSyntaxNode *node, *child;
    child = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(5) - (5)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_WITH_STATEMENT, (yyvsp[(3) - (5)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 167:

    {
    jsFSyntaxNode *node, *child;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    child = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(3) - (3)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_LABELLED_STATEMENT, child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 168:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 169:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_THROW_STATEMENT, (yyvsp[(2) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 170:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 171:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_THROW_STATEMENT, (yyvsp[(2) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 172:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 173:

    {
    jsFSyntaxNode *node_block, *node_labelled_statement, *node_expression_statement;
    jsFSyntaxTokenIdentifier *token;

    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (5)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_expression_statement = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(4) - (5)].fSynNode));
    if (!node_expression_statement) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_labelled_statement = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_LABELLED_STATEMENT, node_expression_statement);
    if (!node_labelled_statement) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_labelled_statement->fNodeValue = &token->b;
    node_block = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BLOCK, node_labelled_statement);
    if (!node_block) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_block;
;}
    break;

  case 174:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 175:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_STAREQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 176:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_SLASHEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 177:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_PERCENTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 178:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_PLUSEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 179:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_MINUSEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 180:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_LTLTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 181:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_GTGTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 182:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_GTGTGTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 183:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_AMPEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 184:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_HATEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 185:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_BAREQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 186:

    { (yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 187:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_COND_EXPRESSION, (yyvsp[(1) - (5)].fSynNode), (yyvsp[(3) - (5)].fSynNode), (yyvsp[(5) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 188:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 189:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_STAREQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 190:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_SLASHEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 191:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_PERCENTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 192:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_PLUSEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 193:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_MINUSEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 194:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_LTLTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 195:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_GTGTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 196:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_GTGTGTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 197:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_AMPEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 198:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_HATEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 199:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_BAREQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 200:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 201:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ASSIGN_COND_EXPRESSION, (yyvsp[(1) - (5)].fSynNode), (yyvsp[(3) - (5)].fSynNode), (yyvsp[(5) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 202:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(4) - (5)].fPos), (yyvsp[(5) - (5)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FUNC_EXPRESSION, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 203:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(4) - (6)].fPos), (yyvsp[(6) - (6)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FUNC_EXPRESSION, (yyvsp[(5) - (6)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 204:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(5) - (6)].fPos), (yyvsp[(6) - (6)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FUNC_EXPRESSION, (yyvsp[(3) - (6)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 205:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(5) - (7)].fPos), (yyvsp[(7) - (7)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FUNC_EXPRESSION, (yyvsp[(3) - (7)].fSynNode), (yyvsp[(6) - (7)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 206:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(5) - (6)].fPos), (yyvsp[(6) - (6)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (6)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FUNC_EXPRESSION, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 207:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(5) - (7)].fPos), (yyvsp[(7) - (7)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FUNC_EXPRESSION, (yyvsp[(6) - (7)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 208:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(6) - (7)].fPos), (yyvsp[(7) - (7)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FUNC_EXPRESSION, (yyvsp[(4) - (7)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 209:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(6) - (8)].fPos), (yyvsp[(8) - (8)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (8)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FUNC_EXPRESSION, (yyvsp[(4) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 210:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BRACKET_PROPERTY, (yyvsp[(1) - (4)].fSynNode), (yyvsp[(3) - (4)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 211:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(3) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_DOT_PROPERTY, (yyvsp[(1) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 212:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_NEW_EXPRESSION, (yyvsp[(2) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 213:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_THIS_KEYWORD);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 214:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (1)].fString)); /* TODO */
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_MEMBER_EXPRESSION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 215:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_NULL_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 216:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_TRUE_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 217:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_FALSE_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 218:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenNumber *token;
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), (yyvsp[(1) - (1)].fNumber));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_MEMBER_EXPRESSION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 219:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenString *token;
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), (yyvsp[(1) - (1)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_MEMBER_EXPRESSION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 220:

    {if (!jsFParser_StartRegExp(self)){YYABORT;};}
    break;

  case 221:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenRegExp *token;
    token = jsFSyntaxTree_NewTokenRegExp(jsFParser_SyntaxTree(self), (yyvsp[(3) - (3)].fRegExp));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_REGEXP_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 222:

    {if (!jsFParser_StartRegExp(self)){YYABORT;};}
    break;

  case 223:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenRegExp *token;
    token = jsFSyntaxTree_NewTokenRegExp(jsFParser_SyntaxTree(self), (yyvsp[(3) - (3)].fRegExp));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_REGEXP_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 224:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 225:

    {(yyval.fSynNode) = (yyvsp[(2) - (3)].fSynNode);;}
    break;

  case 226:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 227:

    {(yyval.fSynNode) = (yyvsp[(2) - (4)].fSynNode);;}
    break;

  case 228:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 229:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenString *token;
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), (yyvsp[(1) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 230:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenNumber *token;
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), (yyvsp[(1) - (3)].fNumber));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 231:

    {
    jsFSyntaxNode *node, *node_list;
    node = (yyvsp[(1) - (1)].fSynNode);
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 232:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(3) - (5)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (5)].fSynNode));
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, (yyvsp[(5) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 233:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenString *token;
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), (yyvsp[(3) - (5)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (5)].fSynNode));
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, (yyvsp[(5) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 234:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenNumber *token;
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), (yyvsp[(3) - (5)].fNumber));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (5)].fSynNode));
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, (yyvsp[(5) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 235:

    {
    jsFSyntaxNode *node, *node_list;
    node = (yyvsp[(3) - (3)].fSynNode);
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    (yyval.fSynNode) = node_list;
;}
    break;

  case 236:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 237:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_NEW_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 238:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_CALL_EXPRESSION, (yyvsp[(1) - (2)].fSynNode), (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 239:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_CALL_EXPRESSION, (yyvsp[(1) - (2)].fSynNode), (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 240:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_BRACKET_PROPERTY, (yyvsp[(1) - (4)].fSynNode), (yyvsp[(3) - (4)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node;
;}
    break;

  case 241:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(3) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_DOT_PROPERTY, (yyvsp[(1) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 242:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ARGUMENT_LIST);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 243:

    {(yyval.fSynNode) = (yyvsp[(2) - (3)].fSynNode);;}
    break;

  case 244:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_ARGUMENT_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 245:

    {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, (yyvsp[(3) - (3)].fSynNode));
    (yyval.fSynNode) = node_list;
;}
    break;

  case 246:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 247:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;



      default: break;
    }


  YY_SYMBOL_PRINT ("-> $$ =", yyr1[yyn], &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);

  *++yyvsp = yyval;

  /* Now `shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */

  yyn = yyr1[yyn];

  yystate = yypgoto[yyn - YYNTOKENS] + *yyssp;
  if (0 <= yystate && yystate <= YYLAST && yycheck[yystate] == *yyssp)
    yystate = yytable[yystate];
  else
    yystate = yydefgoto[yyn - YYNTOKENS];

  jsFParserY_FIN_LOCAL_VARS(parsery);
  return jsFParserY_SetState(parsery, jsFParserY_STATE_YYNEWSTATE);


/*------------------------------------.
| yyerrlab -- here on detecting error |
`------------------------------------*/
yyerrlab:
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
#if ! YYERROR_VERBOSE
      yyerror (self, YY_("syntax error"));
#else
      {
    YYSIZE_T yysize = yysyntax_error (0, yystate, yychar);
    if (yymsg_alloc < yysize && yymsg_alloc < YYSTACK_ALLOC_MAXIMUM)
      {
        YYSIZE_T yyalloc = 2 * yysize;
        if (! (yysize <= yyalloc && yyalloc <= YYSTACK_ALLOC_MAXIMUM))
          yyalloc = YYSTACK_ALLOC_MAXIMUM;
        if (yymsg != yymsgbuf)
          YYSTACK_FREE (yymsg);
        yymsg = (char *) YYSTACK_ALLOC (yyalloc);
        if (yymsg)
          yymsg_alloc = yyalloc;
        else
          {
        yymsg = yymsgbuf;
        yymsg_alloc = sizeof yymsgbuf;
          }
      }

    if (0 < yysize && yysize <= yymsg_alloc)
      {
        (void) yysyntax_error (yymsg, yystate, yychar);
        yyerror (self, yymsg);
      }
    else
      {
        yyerror (self, YY_("syntax error"));
        if (yysize != 0)
          goto yyexhaustedlab;
      }
      }
#endif
    }



  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
     error, discard it.  */

      if (yychar <= YYEOF)
    {
      /* Return failure if at end of input.  */
      if (yychar == YYEOF)
        YYABORT;
    }
      else
    {
      yydestruct ("Error: discarding",
              yytoken, &yylval, self);
      yychar = YYEMPTY;
    }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:

  /* Pacify compilers like GCC when the user code never invokes
     YYERROR and the label yyerrorlab therefore never appears in user
     code.  */
  if (/*CONSTCOND*/ 0)
     goto yyerrorlab;

  /* Do not reclaim the symbols of the rule which action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;    /* Each real token shifted decrements this.  */

  for (;;)
    {
      yyn = yypact[yystate];
      if (yyn != YYPACT_NINF)
    {
      yyn += YYTERROR;
      if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYTERROR)
        {
          yyn = yytable[yyn];
          if (0 < yyn)
        break;
        }
    }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
    YYABORT;


      yydestruct ("Error: popping",
          yystos[yystate], yyvsp, self);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  *++yyvsp = yylval;


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", yystos[yyn], yyvsp, yylsp);

  yystate = yyn;
  jsFParserY_FIN_LOCAL_VARS(parsery);
  return jsFParserY_SetState(parsery, jsFParserY_STATE_YYNEWSTATE);


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturn;

/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturn;

#if !defined(yyoverflow) || YYERROR_VERBOSE
/*-------------------------------------------------.
| yyexhaustedlab -- memory exhaustion comes here.  |
`-------------------------------------------------*/
yyexhaustedlab:
  yyerror (self, YY_("memory exhausted"));
  yyresult = 2;
  /* Fall through.  */
#endif

yyreturn:
  if (yychar != YYEMPTY)
     yydestruct ("Cleanup: discarding lookahead",
         yytoken, &yylval, self);
  /* Do not reclaim the symbols of the rule which action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
          yystos[*yyssp], yyvsp, self);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != parsery->yyssa)
    YYSTACK_FREE (yyss);
#endif
#if YYERROR_VERBOSE
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
#endif
  /* Make sure YYID is used.  */
  if (YYID(yyresult) > 0) {
      parsery->fState = jsFParserY_STATE_ERROR;
  } else {
      parsery->fState = jsFParserY_STATE_DONE;
  }

  jsFParserY_FIN_LOCAL_VARS(parsery);
  return sii_true;
}


/*           */
/* jsFParser */
/*           */

jsFParser *
jsFParser_New(jsFState *in_js, jsFProgram *in_program)
{
    jsFParser *self;
    jsFParserY *parsery;

    self = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self) + sii_sizeof(jsFParserY));
    if (!self)
        goto error_exit0;

    if (jsFScanner_Initialize(&self->fScannerObject, self) != SII_E_OK)
        goto error_exit1;

    if (!FSourceString_Initialize(&self->fScannerObject.fSourceStringObject,
                                  jsFGlobalState_VarBag(jsFState_GlobalState(in_js))))
        goto error_exit2;

#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    if (!FStringBuilder_Initialize(&self->fFunctionSourceCodeBuilder))
        goto error_exit3;
#endif
    self->fState = in_js;
    self->fProgram = in_program;
    self->fMemoryError = sii_false;

    parsery = sii_reint_cast(jsFParserY *, &self->fParserY);
    jsFParserY_Initialize(parsery, self);

#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    self->fFunctionNestCount = 0;
    self->fFunctionSourceCodeBuffer = sii_nil; /* Allocated on demand. */
    self->fFunctionSourceCodeBufferCurrentLength = 0;
    self->fPrevChar = jsFScanner_EOF; /* Suppress uninitialized value warning. */
#endif

    return self;

#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
 error_exit3:
    FSourceString_Finalize(&self->fScannerObject.fSourceStringObject);
#endif

 error_exit2:
    jsFScanner_Finalize(&self->fScannerObject);

 error_exit1:
    jsFState_FreeGlobalItem(in_js, self);

 error_exit0:
    return sii_nil;
}

static void
jsFParser_ForceAbort(jsFParser *self)
{
    jsFParserY *parsery;

    parsery = sii_reint_cast(jsFParserY *, &self->fParserY);
    parsery->fState = jsFParserY_STATE_YYABORT;
    SII_VERIFY(jsFParserY_DoState(parsery, self)); /* YYABORT must be single step. */
    SII_ASSERT(parsery->fState == jsFParserY_STATE_ERROR);
}

void
jsFParser_Delete(jsFParser *self)
{
    jsFParserY *parsery;

    parsery = sii_reint_cast(jsFParserY *, &self->fParserY);
    if (!jsFParserY_IsParseEnd(parsery)) {
        jsFParser_ForceAbort(self);
    }
    jsFParserY_Finalize(parsery, self);
    FSourceString_Finalize(&self->fScannerObject.fSourceStringObject);
    jsFScanner_Finalize(&self->fScannerObject);
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    FStringBuilder_Finalize(&self->fFunctionSourceCodeBuilder);
    if (self->fFunctionSourceCodeBuffer)
        jsFState_FreeGlobalItem(self->fState, self->fFunctionSourceCodeBuffer);
#endif
    jsFState_FreeGlobalItem(self->fState, self);
}

sii_bool
jsFParser_AppendText(jsFParser *self, FString *in_s)
{
    if (!FSourceString_Append(&self->fScannerObject.fSourceStringObject, in_s))
        return sii_false;
    return sii_true;
}

void
jsFParser_SetDoubleToLVal(jsFParser *self, sii_double in_dbl)
{
    sii_reint_cast(jsFParserY *, &self->fParserY)->yylval.fNumber = in_dbl;
}

void
jsFParser_SetStringToLVal(jsFParser *self, FString *in_str)
{
    sii_reint_cast(jsFParserY *, &self->fParserY)->yylval.fString = in_str;
}

void
jsFParser_SetRegExpObjectToLVal(jsFParser *self, jsFCellObject *in_reobj)
{
    sii_reint_cast(jsFParserY *, &self->fParserY)->yylval.fRegExp = in_reobj;
}

jsFParser_POLL
jsFParser_Progress(jsFParser *self)
{
    jsFParserY *parsery;
    sii_int i, ch;
    sii_bool reject;
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    FString *s;
#endif

#if YYDEBUG != 0
    yydebug = YYDEBUG; /* for debugging */
#endif

    parsery = sii_reint_cast(jsFParserY *, &self->fParserY);
    i = 0;

    for (;;) {
        if (jsFScanner_GetBufferedToken(&self->fScannerObject, &parsery->yychar))
            goto do_parse;

        while (i < jsFParser_MAX_PROGRESS_CHARS) {
            if (FSourceString_HasContent(&self->fScannerObject.fSourceStringObject)) {
                ch = FSourceString_GetChar(&self->fScannerObject.fSourceStringObject);
            } else {
                ch = jsFScanner_EOF;
            }

            if (!jsFScanner_EnsureBufferCapacity(&self->fScannerObject))
                return jsFParser_POLL_FATAL_ERROR;
            if (!jsFScanner_ScanChar(&self->fScannerObject, ch, &parsery->yychar, &reject)) {
                jsFParser_ForceAbort(self);
                return jsFParser_POLL_FATAL_ERROR;
            }
            if (reject)
                goto do_reject;
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
            if (self->fFunctionNestCount > 0) {
                SII_ASSERT(jsFParser_PrevChar(self) != jsFScanner_EOF);
                SII_ASSERT(self->fFunctionSourceCodeBuffer != sii_nil);
                SII_ASSERT(self->fFunctionSourceCodeBufferCurrentLength < jsFParser_FUNCTION_SOURCECODE_BUFSIZE);
                self->fFunctionSourceCodeBuffer[self->fFunctionSourceCodeBufferCurrentLength++] = jsFParser_PrevChar(self);
                if (self->fFunctionSourceCodeBufferCurrentLength == jsFParser_FUNCTION_SOURCECODE_BUFSIZE) {
                    if (!FStringBuilder_AppendSS(&self->fFunctionSourceCodeBuilder, self->fFunctionSourceCodeBuffer, self->fFunctionSourceCodeBufferCurrentLength))
                        return jsFParser_POLL_FATAL_ERROR;
                    self->fFunctionSourceCodeBufferCurrentLength = 0;
                }
            }
            jsFParser_SetPrevChar(self, ch);
#endif
            if (parsery->yychar >= 0)
                goto do_parse;
            i++;
        }
        break;

 do_parse:
        jsFParserY_Parse(parsery, self);
        if (parsery->fState == jsFParserY_STATE_DONE) {
            goto poll_done;
        } else if (parsery->fState == jsFParserY_STATE_ERROR) {
            if (self->fMemoryError)
                return jsFParser_POLL_FATAL_ERROR;
            else
                return jsFParser_POLL_PARSER_ERROR;
        }
    }
    SII_ASSERT(parsery->yychar < 0);
    return jsFParser_POLL_CONTINUE;

 do_reject:
    jsFParser_ForceAbort(self);
    return jsFParser_POLL_SCANNER_ERROR;

 poll_done:
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    if (self->fFunctionSourceCodeBufferCurrentLength > 0)
        if (!FStringBuilder_AppendSS(&self->fFunctionSourceCodeBuilder, self->fFunctionSourceCodeBuffer, self->fFunctionSourceCodeBufferCurrentLength))
            return jsFParser_POLL_PARSER_ERROR;
    if (self->fFunctionSourceCodeBuffer != sii_nil) {
        jsFState_FreeGlobalItem(self->fState, self->fFunctionSourceCodeBuffer);
        self->fFunctionSourceCodeBuffer = sii_nil;
    }
    if (FStringBuilder_Length(&self->fFunctionSourceCodeBuilder) > 0) {
        s = FStringBuilder_ExportString(&self->fFunctionSourceCodeBuilder);
        if (!s)
            return jsFParser_POLL_PARSER_ERROR;
        jsFProgram_SetFunctionSourceCode(self->fProgram, s);
    }
#endif
    return jsFParser_POLL_DONE;
}







void
yyerror(void *self, char const *error)
{
}



