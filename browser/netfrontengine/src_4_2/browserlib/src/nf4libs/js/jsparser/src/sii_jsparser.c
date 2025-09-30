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



#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union YYSTYPE
{


    jsFSyntaxNode *fSynNode;
    sii_double fNumber;
    jsFCellString *fString;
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
#define YYFINAL  118
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   3212

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  93
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  53
/* YYNRULES -- Number of rules.  */
#define YYNRULES  258
/* YYNRULES -- Number of states.  */
#define YYNSTATES  545

/* YYTRANSLATE(YYLEX) -- Bison symbol number corresponding to YYLEX.  */
#define YYUNDEFTOK  2
#define YYMAXUTOK   347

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
      85,    86,    87,    88,    89,    90,    91,    92
};

#if YYDEBUG
/* YYPRHS[YYN] -- Index of the first RHS symbol of rule number YYN in
   YYRHS.  */
static const yytype_uint16 yyprhs[] =
{
       0,     0,     3,     4,     6,     8,    10,    13,    16,    19,
      23,    25,    27,    30,    33,    35,    37,    44,    52,    60,
      69,    71,    75,    78,    82,    86,    91,    97,    99,   102,
     106,   111,   113,   116,   123,   131,   139,   148,   155,   163,
     171,   180,   187,   195,   203,   212,   213,   215,   217,   220,
     223,   225,   228,   231,   234,   237,   240,   243,   246,   249,
     252,   255,   258,   260,   264,   268,   272,   276,   280,   284,
     288,   292,   296,   300,   304,   308,   312,   316,   320,   324,
     328,   332,   336,   340,   344,   348,   352,   354,   358,   362,
     366,   370,   374,   378,   382,   386,   390,   394,   398,   402,
     406,   410,   414,   418,   422,   426,   430,   434,   438,   442,
     443,   445,   447,   451,   453,   457,   459,   463,   465,   469,
     471,   475,   477,   481,   489,   495,   496,   506,   514,   520,
     529,   539,   550,   558,   567,   574,   582,   590,   599,   608,
     618,   622,   627,   632,   638,   641,   645,   653,   658,   668,
     670,   671,   677,   681,   683,   686,   687,   692,   694,   696,
     699,   700,   705,   709,   710,   716,   719,   720,   725,   729,
     730,   736,   740,   741,   747,   753,   757,   759,   763,   764,
     770,   772,   778,   781,   782,   787,   791,   795,   799,   803,
     807,   811,   815,   819,   823,   827,   831,   835,   837,   843,
     847,   851,   855,   859,   863,   867,   871,   875,   879,   883,
     887,   891,   893,   899,   905,   912,   919,   927,   934,   942,
     950,   959,   964,   968,   972,   974,   976,   978,   980,   982,
     984,   986,   987,   991,   992,   996,   998,  1002,  1005,  1010,
    1014,  1018,  1022,  1024,  1030,  1036,  1042,  1046,  1048,  1051,
    1054,  1057,  1062,  1066,  1069,  1073,  1075,  1079,  1081
};

/* YYRHS -- A `-1'-separated list of the rules' RHS.  */
static const yytype_int16 yyrhs[] =
{
      94,     0,    -1,    -1,    95,    -1,   100,    -1,   125,    -1,
      95,   100,    -1,    95,   125,    -1,    78,    79,    -1,    78,
      97,    79,    -1,   100,    -1,   125,    -1,    97,   100,    -1,
      97,   125,    -1,    78,    -1,    79,    -1,    14,    64,    76,
      77,    98,    99,    -1,    14,    64,    76,    77,    98,    95,
      99,    -1,    14,    64,    76,   101,    77,    98,    99,    -1,
      14,    64,    76,   101,    77,    98,    95,    99,    -1,    64,
      -1,   101,    75,    64,    -1,    80,    81,    -1,    80,   104,
      81,    -1,    80,   103,    81,    -1,    80,   103,    75,    81,
      -1,    80,   103,    75,   104,    81,    -1,   135,    -1,   104,
     135,    -1,   103,    75,   135,    -1,   103,    75,   104,   135,
      -1,    75,    -1,   104,    75,    -1,    64,    64,    76,    77,
      78,    79,    -1,    64,    64,    76,    77,    78,    95,    79,
      -1,    64,    64,    76,   101,    77,    78,    79,    -1,    64,
      64,    76,   101,    77,    78,    95,    79,    -1,    64,    65,
      76,    77,    78,    79,    -1,    64,    65,    76,    77,    78,
      95,    79,    -1,    64,    65,    76,   101,    77,    78,    79,
      -1,    64,    65,    76,   101,    77,    78,    95,    79,    -1,
      64,    66,    76,    77,    78,    79,    -1,    64,    66,    76,
      77,    78,    95,    79,    -1,    64,    66,    76,   101,    77,
      78,    79,    -1,    64,    66,    76,   101,    77,    78,    95,
      79,    -1,    -1,    75,    -1,   145,    -1,   145,    28,    -1,
     145,    30,    -1,   107,    -1,     6,   108,    -1,     7,   108,
      -1,     8,   108,    -1,    27,   108,    -1,    28,   108,    -1,
      29,   108,    -1,    30,   108,    -1,    31,   108,    -1,    32,
     108,    -1,    33,   108,    -1,    34,   108,    -1,   108,    -1,
     109,    85,   109,    -1,   109,    35,   109,    -1,   109,    36,
     109,    -1,   109,    31,   109,    -1,   109,    32,   109,    -1,
     109,    40,   109,    -1,   109,    41,   109,    -1,   109,    42,
     109,    -1,   109,    39,   109,    -1,   109,    38,   109,    -1,
     109,    84,   109,    -1,   109,    83,   109,    -1,   109,     9,
     109,    -1,   109,    37,   109,    -1,   109,    43,   109,    -1,
     109,    44,   109,    -1,   109,    45,   109,    -1,   109,    46,
     109,    -1,   109,    47,   109,    -1,   109,    48,   109,    -1,
     109,    49,   109,    -1,   109,    51,   109,    -1,   109,    50,
     109,    -1,   108,    -1,   110,    85,   110,    -1,   110,    35,
     110,    -1,   110,    36,   110,    -1,   110,    31,   110,    -1,
     110,    32,   110,    -1,   110,    40,   110,    -1,   110,    41,
     110,    -1,   110,    42,   110,    -1,   110,    39,   110,    -1,
     110,    38,   110,    -1,   110,    84,   110,    -1,   110,    83,
     110,    -1,   110,     9,   110,    -1,   110,    43,   110,    -1,
     110,    44,   110,    -1,   110,    45,   110,    -1,   110,    46,
     110,    -1,   110,    47,   110,    -1,   110,    48,   110,    -1,
     110,    49,   110,    -1,   110,    51,   110,    -1,   110,    50,
     110,    -1,    -1,   112,    -1,   135,    -1,   112,    75,   135,
      -1,   136,    -1,   113,    75,   136,    -1,   116,    -1,   114,
      75,   116,    -1,   117,    -1,   115,    75,   117,    -1,    64,
      -1,    64,    52,   135,    -1,    64,    -1,    64,    52,   136,
      -1,    15,    76,   112,    77,   125,    16,   125,    -1,    15,
      76,   112,    77,   125,    -1,    -1,    17,   125,    18,    76,
     112,    77,     1,   120,    73,    -1,    17,   125,    18,    76,
     112,    77,    73,    -1,    18,    76,   112,    77,   125,    -1,
      19,    76,    73,   111,    73,   111,    77,   125,    -1,    19,
      76,   113,    73,   111,    73,   111,    77,   125,    -1,    19,
      76,     4,   115,    73,   111,    73,   111,    77,   125,    -1,
      19,    76,   145,    37,   112,    77,   125,    -1,    19,    76,
       4,   117,    37,   112,    77,   125,    -1,    24,    76,   112,
      77,    78,    79,    -1,    24,    76,   112,    77,    78,   122,
      79,    -1,    24,    76,   112,    77,    78,   123,    79,    -1,
      24,    76,   112,    77,    78,   122,   123,    79,    -1,    24,
      76,   112,    77,    78,   123,   122,    79,    -1,    24,    76,
     112,    77,    78,   122,   123,   122,    79,    -1,    25,   112,
      74,    -1,    25,   112,    74,    97,    -1,   122,    25,   112,
      74,    -1,   122,    25,   112,    74,    97,    -1,    26,    74,
      -1,    26,    74,    97,    -1,    11,    96,    12,    76,    64,
      77,    96,    -1,    11,    96,    13,    96,    -1,    11,    96,
      12,    76,    64,    77,    96,    13,    96,    -1,    96,    -1,
      -1,     4,   114,     1,   126,    73,    -1,     4,   114,    73,
      -1,    73,    -1,   112,    73,    -1,    -1,   112,     1,   127,
      73,    -1,   118,    -1,   119,    -1,    20,    73,    -1,    -1,
      20,     1,   128,    73,    -1,    20,    64,    73,    -1,    -1,
      20,    64,     1,   129,    73,    -1,    21,    73,    -1,    -1,
      21,     1,   130,    73,    -1,    21,    64,    73,    -1,    -1,
      21,    64,     1,   131,    73,    -1,    22,   111,    73,    -1,
      -1,    22,   111,     1,   132,    73,    -1,    23,    76,   112,
      77,   125,    -1,    64,    74,   125,    -1,   121,    -1,    10,
     112,    73,    -1,    -1,    10,   112,     1,   133,    73,    -1,
     124,    -1,    78,    64,    74,   112,    79,    -1,    71,    73,
      -1,    -1,    71,     1,   134,    73,    -1,   145,    52,   135,
      -1,   145,    53,   135,    -1,   145,    54,   135,    -1,   145,
      55,   135,    -1,   145,    56,   135,    -1,   145,    57,   135,
      -1,   145,    58,   135,    -1,   145,    59,   135,    -1,   145,
      60,   135,    -1,   145,    61,   135,    -1,   145,    62,   135,
      -1,   145,    63,   135,    -1,   109,    -1,   109,    72,   135,
      74,   135,    -1,   145,    52,   136,    -1,   145,    53,   136,
      -1,   145,    54,   136,    -1,   145,    55,   136,    -1,   145,
      56,   136,    -1,   145,    57,   136,    -1,   145,    58,   136,
      -1,   145,    59,   136,    -1,   145,    60,   136,    -1,   145,
      61,   136,    -1,   145,    62,   136,    -1,   145,    63,   136,
      -1,   110,    -1,   110,    72,   136,    74,   136,    -1,    14,
      76,    77,    98,    99,    -1,    14,    76,    77,    98,    95,
      99,    -1,    14,    76,   101,    77,    98,    99,    -1,    14,
      76,   101,    77,    98,    95,    99,    -1,    14,    64,    76,
      77,    98,    99,    -1,    14,    64,    76,    77,    98,    95,
      99,    -1,    14,    64,    76,   101,    77,    98,    99,    -1,
      14,    64,    76,   101,    77,    98,    95,    99,    -1,   137,
      80,   112,    81,    -1,   137,    82,    64,    -1,     5,   137,
     143,    -1,     3,    -1,    64,    -1,    68,    -1,    69,    -1,
      70,    -1,    66,    -1,    65,    -1,    -1,    35,   138,    67,
      -1,    -1,    54,   139,    67,    -1,   102,    -1,    76,   112,
      77,    -1,    78,    79,    -1,    78,   140,   106,    79,    -1,
      64,    74,   135,    -1,    65,    74,   135,    -1,    66,    74,
     135,    -1,   105,    -1,   140,    75,    64,    74,   135,    -1,
     140,    75,    65,    74,   135,    -1,   140,    75,    66,    74,
     135,    -1,   140,    75,   105,    -1,   137,    -1,     5,   141,
      -1,   137,   143,    -1,   142,   143,    -1,   142,    80,   112,
      81,    -1,   142,    82,    64,    -1,    76,    77,    -1,    76,
     144,    77,    -1,   135,    -1,   144,    75,   135,    -1,   141,
      -1,   142,    -1
};

/* YYRLINE[YYN] -- source line where rule number YYN was defined.  */
static const yytype_uint16 yyrline[] =
{
       0,    98,    98,   106,   117,   125,   133,   139,   150,   159,
     171,   179,   187,   193,   201,   219,   230,   254,   278,   302,
     328,   346,   369,   377,   385,   386,   387,   397,   405,   413,
     419,   428,   440,   453,   469,   485,   501,   517,   533,   549,
     565,   581,   597,   613,   629,   649,   651,   657,   658,   666,
     678,   679,   687,   695,   703,   711,   719,   727,   735,   743,
     751,   759,   770,   772,   780,   788,   797,   805,   814,   822,
     830,   839,   847,   855,   863,   871,   879,   887,   895,   903,
     911,   919,   927,   935,   943,   951,   962,   964,   972,   980,
     989,   997,  1006,  1014,  1022,  1031,  1039,  1047,  1055,  1063,
    1071,  1079,  1087,  1095,  1103,  1111,  1119,  1127,  1135,  1148,
    1156,  1160,  1168,  1177,  1185,  1196,  1204,  1213,  1221,  1230,
    1245,  1262,  1277,  1294,  1310,  1325,  1325,  1337,  1349,  1361,
    1373,  1385,  1397,  1409,  1424,  1432,  1440,  1448,  1456,  1464,
    1475,  1487,  1499,  1509,  1522,  1530,  1541,  1555,  1563,  1582,
    1585,  1584,  1594,  1604,  1613,  1614,  1614,  1615,  1616,  1617,
    1625,  1625,  1633,  1647,  1647,  1661,  1669,  1669,  1677,  1691,
    1691,  1705,  1713,  1713,  1721,  1733,  1751,  1752,  1760,  1760,
    1768,  1770,  1794,  1802,  1802,  1815,  1823,  1831,  1839,  1847,
    1855,  1863,  1871,  1879,  1887,  1895,  1903,  1912,  1913,  1924,
    1932,  1940,  1948,  1956,  1964,  1972,  1980,  1988,  1996,  2004,
    2012,  2021,  2022,  2036,  2054,  2072,  2090,  2108,  2132,  2156,
    2180,  2204,  2212,  2226,  2235,  2243,  2258,  2266,  2274,  2282,
    2296,  2310,  2310,  2324,  2324,  2338,  2339,  2341,  2349,  2354,
    2372,  2390,  2408,  2417,  2433,  2449,  2465,  2475,  2476,  2487,
    2495,  2503,  2511,  2528,  2536,  2540,  2548,  2557,  2558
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
  "jsFParser_TOKEN_DEBUGGER", "jsFParser_SYM_QUESTION",
  "jsFParser_SYM_SEMI", "jsFParser_SYM_COLON", "jsFParser_SYM_COMMA",
  "jsFParser_SYM_LPAREN", "jsFParser_SYM_RPAREN", "jsFParser_SYM_LBRACE",
  "jsFParser_SYM_RBRACE", "jsFParser_SYM_LBRACKET",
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
  "$@6", "$@7", "$@8", "$@9", "$@10", "AssignmentExpression",
  "AssignmentExpressionNoIn", "MemberExpression", "$@11", "$@12",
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
     345,   346,   347
};
# endif

/* YYR1[YYN] -- Symbol number of symbol that rule YYN derives.  */
static const yytype_uint8 yyr1[] =
{
       0,    93,    94,    94,    95,    95,    95,    95,    96,    96,
      97,    97,    97,    97,    98,    99,   100,   100,   100,   100,
     101,   101,   102,   102,   102,   102,   102,   103,   103,   103,
     103,   104,   104,   105,   105,   105,   105,   105,   105,   105,
     105,   105,   105,   105,   105,   106,   106,   107,   107,   107,
     108,   108,   108,   108,   108,   108,   108,   108,   108,   108,
     108,   108,   109,   109,   109,   109,   109,   109,   109,   109,
     109,   109,   109,   109,   109,   109,   109,   109,   109,   109,
     109,   109,   109,   109,   109,   109,   110,   110,   110,   110,
     110,   110,   110,   110,   110,   110,   110,   110,   110,   110,
     110,   110,   110,   110,   110,   110,   110,   110,   110,   111,
     111,   112,   112,   113,   113,   114,   114,   115,   115,   116,
     116,   117,   117,   118,   118,   120,   119,   119,   119,   119,
     119,   119,   119,   119,   121,   121,   121,   121,   121,   121,
     122,   122,   122,   122,   123,   123,   124,   124,   124,   125,
     126,   125,   125,   125,   125,   127,   125,   125,   125,   125,
     128,   125,   125,   129,   125,   125,   130,   125,   125,   131,
     125,   125,   132,   125,   125,   125,   125,   125,   133,   125,
     125,   125,   125,   134,   125,   135,   135,   135,   135,   135,
     135,   135,   135,   135,   135,   135,   135,   135,   135,   136,
     136,   136,   136,   136,   136,   136,   136,   136,   136,   136,
     136,   136,   136,   137,   137,   137,   137,   137,   137,   137,
     137,   137,   137,   137,   137,   137,   137,   137,   137,   137,
     137,   138,   137,   139,   137,   137,   137,   137,   137,   140,
     140,   140,   140,   140,   140,   140,   140,   141,   141,   142,
     142,   142,   142,   143,   143,   144,   144,   145,   145
};

/* YYR2[YYN] -- Number of symbols composing right hand side of rule YYN.  */
static const yytype_uint8 yyr2[] =
{
       0,     2,     0,     1,     1,     1,     2,     2,     2,     3,
       1,     1,     2,     2,     1,     1,     6,     7,     7,     8,
       1,     3,     2,     3,     3,     4,     5,     1,     2,     3,
       4,     1,     2,     6,     7,     7,     8,     6,     7,     7,
       8,     6,     7,     7,     8,     0,     1,     1,     2,     2,
       1,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     1,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     1,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     0,
       1,     1,     3,     1,     3,     1,     3,     1,     3,     1,
       3,     1,     3,     7,     5,     0,     9,     7,     5,     8,
       9,    10,     7,     8,     6,     7,     7,     8,     8,     9,
       3,     4,     4,     5,     2,     3,     7,     4,     9,     1,
       0,     5,     3,     1,     2,     0,     4,     1,     1,     2,
       0,     4,     3,     0,     5,     2,     0,     4,     3,     0,
       5,     3,     0,     5,     5,     3,     1,     3,     0,     5,
       1,     5,     2,     0,     4,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     1,     5,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     1,     5,     5,     6,     6,     7,     6,     7,     7,
       8,     4,     3,     3,     1,     1,     1,     1,     1,     1,
       1,     0,     3,     0,     3,     1,     3,     2,     4,     3,
       3,     3,     1,     5,     5,     5,     3,     1,     2,     2,
       2,     4,     3,     2,     3,     1,     3,     1,     1
};

/* YYDEFACT[STATE-NAME] -- Default rule to reduce with in state
   STATE-NUM when YYTABLE doesn't specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint16 yydefact[] =
{
       2,   224,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   109,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   231,   233,   225,
     230,   229,   226,   227,   228,     0,   153,     0,     0,     0,
       0,     3,   149,     4,   235,    50,    62,   197,     0,   157,
     158,   176,   180,     5,   111,   247,   257,   258,    47,   119,
       0,   115,     0,   225,     0,   247,   248,    51,    47,    52,
      53,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     160,     0,   159,   166,     0,   165,     0,   110,     0,     0,
      54,    55,    56,    57,    58,    59,    60,    61,     0,     0,
       0,   183,   182,     0,   225,   230,   229,     8,     0,    10,
     242,    11,    45,    31,    22,     0,     0,    27,     1,     6,
       7,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   155,   154,     0,     0,     0,
       0,   249,     0,     0,   250,    48,    49,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     150,   152,     0,     0,     0,     0,     0,   237,   223,   178,
     177,     8,     0,     0,     0,    20,     0,     0,     0,     0,
       0,     0,   109,    86,   211,     0,   113,    47,     0,   163,
     162,     0,   169,   168,   172,   171,     0,     0,   232,   234,
     175,     0,   236,     0,     0,     0,     0,     0,     0,     9,
      12,    13,    46,     0,     0,    24,    32,    23,    28,    75,
      66,    67,    64,    65,    76,    72,    71,    68,    69,    70,
      77,    78,    79,    80,    81,    82,    83,    85,    84,     0,
      74,    73,    63,     0,   112,   253,   255,     0,     0,   222,
       0,   252,   185,   186,   187,   188,   189,   190,   191,   192,
     193,   194,   195,   196,   120,     0,   116,     0,     0,     0,
       0,   147,     0,     0,    14,     0,     0,     0,     0,     0,
       0,   121,     0,   117,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   109,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   161,     0,   167,     0,     0,     0,     0,
     184,     0,     0,     0,     0,   111,   240,   241,     0,     0,
       0,   246,   238,    25,     0,    29,     0,   156,     0,   254,
     221,   251,   151,     0,     0,   239,   179,     0,     0,     0,
      15,     0,   213,    21,     0,   124,     0,   128,     0,   109,
       0,     0,   109,    99,    90,    91,    88,    89,    96,    95,
      92,    93,    94,   100,   101,   102,   103,   104,   105,   106,
     108,   107,     0,    47,    98,    97,    87,     0,   114,     0,
     199,   200,   201,   202,   203,   204,   205,   206,   207,   208,
     209,   210,   164,   170,   173,   174,     0,     0,     0,     0,
       0,     0,     0,   181,     0,     0,     0,    26,    30,   198,
     256,     0,     0,     0,     0,    16,     0,   214,     0,   215,
       0,     0,   122,     0,   118,     0,     0,     0,   109,     0,
       0,     0,   134,     0,     0,     0,     0,     0,     0,     0,
       0,   243,   244,   245,     0,   217,     0,   146,    17,     0,
      18,   216,   123,   125,   127,   109,     0,     0,   212,     0,
     132,     0,   144,     0,   135,     0,   136,     0,    33,     0,
       0,    37,     0,     0,    41,     0,     0,   218,     0,   219,
       0,    19,     0,     0,   133,   129,     0,   140,   145,     0,
     137,     0,   138,    34,    35,     0,    38,    39,     0,    42,
      43,     0,   220,   148,   126,     0,   130,   141,   142,   139,
      36,    40,    44,   131,   143
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
      -1,    40,    41,    42,   108,   285,   372,    43,   187,    44,
     115,   116,   110,   223,    45,    46,    47,   194,    86,    48,
     195,    60,   292,    61,   293,    49,    50,   512,    51,   463,
     464,    52,    53,   275,   253,   198,   334,   201,   336,   337,
     279,   211,    54,   196,    55,    98,    99,   112,    56,    57,
     151,   257,    58
};

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
#define YYPACT_NINF -454
static const yytype_int16 yypact[] =
{
    2588,  -454,   -33,  2802,  2896,  2896,  2896,  2896,   -38,   -44,
     -16,  2666,   -12,    86,    13,    28,  2896,    96,   147,  2896,
    2896,  2896,  2896,  2896,  2896,  2896,  2896,  -454,  -454,    91,
    -454,  -454,  -454,  -454,  -454,    20,  -454,  2896,  1340,  1024,
      53,  2588,  -454,  -454,  -454,  -454,  -454,  2946,     9,  -454,
    -454,  -454,  -454,  -454,  -454,   109,  -454,   127,   870,   117,
      12,  -454,   -26,  -454,   -42,   109,  -454,  -454,   160,  -454,
    -454,    43,  1418,    23,   166,   -30,  2896,   231,  2896,  2744,
    -454,    32,  -454,  -454,    44,  -454,    47,   179,  2896,  2896,
    -454,  -454,  -454,  -454,  -454,  -454,  -454,  -454,   188,   192,
    2666,  -454,  -454,   125,   259,   186,   193,   691,  1496,  -454,
    -454,  -454,   197,  -454,  -454,   102,  1103,  -454,  -454,  -454,
    -454,  2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,
    2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,
    2896,  2896,  2896,  2896,  2896,  -454,  -454,  2896,  2820,  2896,
     216,  -454,  2896,   230,  -454,  -454,  -454,  2896,  2896,  2896,
    2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,
    -454,  -454,   -33,   219,   265,   186,   193,  -454,  -454,  -454,
    -454,  -454,   227,   -38,   -23,  -454,   229,   189,   224,   245,
     225,   268,  2896,  -454,  3001,   253,  -454,  1011,   271,  -454,
    -454,   275,  -454,  -454,  -454,  -454,   260,   270,  -454,  -454,
    -454,   282,  -454,   290,   303,   304,  2666,  2896,  2896,  -454,
    -454,  -454,   -49,   326,  1182,  -454,  -454,  -454,  -454,    94,
     128,   128,  -454,  -454,    94,    94,    94,   180,   180,   180,
     599,   599,   599,   599,   672,   672,   672,   753,   190,   339,
      94,    94,  -454,   349,  -454,  -454,  -454,   274,   105,  -454,
     170,  -454,  -454,  -454,  -454,  -454,  -454,  -454,  -454,  -454,
    -454,  -454,  -454,  -454,  -454,   350,  -454,   -21,  2896,   351,
     357,  -454,   229,   284,  -454,  1574,   361,   229,  2666,  2896,
    2666,   374,   289,   391,   356,  2896,  2896,  2896,  2896,  2896,
    2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,
    2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,
    2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896,
    2896,  2896,  2896,  -454,   358,  -454,   359,   362,  2666,   352,
    -454,   -18,    89,   107,    27,  -454,  -454,  -454,   276,   360,
     364,  -454,  -454,  -454,  1261,  -454,  2896,  -454,  2896,  -454,
    -454,  -454,  -454,   229,   288,  -454,  -454,   363,  1574,   229,
    -454,  1574,  -454,  -454,  1574,   420,   300,  -454,  2896,  2896,
     268,  2896,  2896,   221,   139,   139,  -454,  -454,   221,   221,
     261,   261,   261,    72,    72,    72,    72,   273,   273,   273,
    3080,  3056,   368,   934,   221,   221,  -454,   370,  -454,   301,
    -454,  -454,  -454,  -454,  -454,  -454,  -454,  -454,  -454,  -454,
    -454,  -454,  -454,  -454,  -454,  -454,   -22,   366,   334,   367,
     335,   369,   342,  -454,  2896,  2896,  2896,  -454,  -454,  -454,
    -454,  1574,   229,   -38,  1574,   770,  1574,  -454,  1574,  -454,
    2666,    50,  -454,   373,  -454,   343,   372,  2896,  2896,  2666,
    2896,   376,  -454,    73,   -24,  1652,   375,  1730,   378,  1808,
     379,  -454,  -454,  -454,  1574,  -454,  1574,   438,   834,  1574,
     898,  -454,  -454,  -454,  -454,  2896,  2666,  2666,  -454,   377,
    -454,    58,  2588,  2896,  -454,   -17,  -454,     0,  -454,  1886,
    1964,  -454,  2042,  2120,  -454,  2198,  2276,  -454,  1574,  -454,
     -38,   962,   385,   384,  -454,  -454,  2666,  2588,  2588,   145,
    -454,    99,  -454,  -454,  -454,  2354,  -454,  -454,  2432,  -454,
    -454,  2510,  -454,  -454,  -454,  2666,  -454,  2588,  2588,  -454,
    -454,  -454,  -454,  -454,  2588
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -454,  -454,  -259,    -2,  -324,  -275,  -198,    11,  -182,  -454,
    -454,   228,   242,  -454,  -454,   348,  3045,  2895,  -187,     2,
    -454,  -454,  -454,   293,    87,  -454,  -454,  -454,  -454,  -453,
       3,  -454,   -11,  -454,  -454,  -454,  -454,  -454,  -454,  -454,
    -454,  -454,   -20,  -256,   466,  -454,  -454,  -454,   467,  -454,
      93,  -454,   264
};

/* YYTABLE[YYPACT[STATE-NUM]].  What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule which
   number is the opposite.  If zero, do what YYDEFACT says.
   If YYTABLE_NINF, syntax error.  */
#define YYTABLE_NINF -238
static const yytype_int16 yytable[] =
{
      77,   460,   283,   460,   461,   294,    73,   368,   460,    71,
     145,   497,   374,   170,    80,   348,   349,   350,    87,   117,
      74,   101,   174,   175,   176,   493,   371,   111,   145,    83,
     120,    59,    75,   199,   185,   182,   183,   177,   173,   103,
      72,   185,   521,   185,   179,   202,   185,   186,   204,   109,
      75,   483,   119,   118,   282,   496,   363,   462,   402,   427,
      76,   111,   520,   408,    78,   410,   411,   412,   413,   414,
     415,   416,   417,   418,   419,   420,   421,    81,   188,   522,
     190,   295,   146,   109,   147,   171,    82,   172,   441,   210,
     206,   207,    84,   102,   446,   364,   228,   221,   493,   461,
     146,    85,   147,   296,   297,   200,   433,   298,   299,   444,
     300,   301,   302,   303,   304,   448,   180,   203,   147,   220,
     205,   249,   452,   484,   493,   122,   123,   254,   256,   124,
     125,   407,   517,   147,   129,   130,   131,   262,   263,   264,
     265,   266,   267,   268,   269,   270,   271,   272,   273,   274,
     154,   258,   494,   185,   260,   315,   316,   317,   178,   428,
     430,   432,    79,   124,   125,   100,   429,   476,   518,   169,
     445,   185,    88,   447,   298,   299,   449,   224,   539,   144,
     147,   281,   474,   225,   431,   148,   360,   479,   155,   149,
     156,   150,   453,   537,    87,   456,   345,   346,   347,   121,
     147,   488,   212,   148,   355,   210,   499,   152,   502,   153,
     505,   122,   123,   144,   544,   124,   125,   508,   344,   538,
     147,   122,   123,    89,   317,   124,   125,   126,   127,   128,
     129,   130,   131,   132,   133,   134,   135,   136,   137,   138,
     139,   525,   184,   475,   528,   147,   478,   531,   480,   189,
     481,   361,   296,   297,   147,   208,   298,   299,   365,   209,
     217,   302,   303,   304,   286,   144,   287,   218,    68,    68,
      68,   489,   222,   142,   143,   144,   507,   375,   509,   377,
     259,   511,   295,    68,    68,    68,    68,    68,    68,    68,
      68,   376,   296,   297,   261,   277,   298,   299,   513,   147,
     147,   288,   290,   280,   296,   297,   317,   284,   298,   299,
     532,   300,   301,   302,   303,   304,   305,   306,   307,   308,
      87,   289,   409,   213,   214,   215,   318,   425,   319,   213,
     214,   215,   291,   216,   438,   147,   439,   338,   440,   278,
     213,   214,   215,   197,   333,   147,   317,   339,   335,   358,
     434,   359,    67,    69,    70,   340,   315,   316,   317,   286,
     120,   369,   379,   286,   380,   442,   341,    90,    91,    92,
      93,    94,    95,    96,    97,   147,   147,   451,   459,   342,
     343,    87,   119,   455,    87,    68,    68,    68,    68,    68,
      68,    68,    68,    68,    68,    68,    68,    68,    68,    68,
      68,    68,    68,    68,    68,   352,    68,    68,    68,   286,
     286,   466,   468,   356,   471,   472,   473,   286,   147,   470,
     486,   367,   357,   362,   366,   373,   378,   193,   381,   382,
     426,   422,   423,   120,   435,   424,   450,   120,   436,   482,
     443,   477,   457,   458,   465,   467,   485,   469,   490,   487,
     492,   510,   354,   500,   516,   119,   503,   506,   534,   119,
      87,   535,   491,   120,   351,   276,   495,   454,   120,    65,
      66,     0,     0,     0,     0,   514,   515,     0,     0,     0,
       0,   111,     0,     0,     0,   119,     0,    87,   120,     0,
     119,   120,     0,     0,   120,   519,     0,   120,     0,     0,
       0,     0,     0,   109,     0,   536,   111,   221,   533,     0,
     119,     0,     0,   119,   120,     0,   119,   120,     0,   119,
     120,     0,     0,     0,   543,     0,   221,   111,   109,   220,
       0,     0,     0,   221,     0,     0,   119,     0,     0,   119,
       0,     0,   119,     0,     0,     0,     0,     0,   220,   109,
       0,     0,     0,     0,     0,   220,     0,     0,     0,    68,
      68,    68,    68,    68,    68,    68,    68,    68,    68,    68,
      68,    68,    68,    68,    68,    68,    68,    68,   403,    68,
      68,    68,     0,   403,     0,   403,   403,   403,   403,   403,
     403,   403,   403,   403,   403,   403,   403,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   121,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     122,   123,     0,     0,   124,   125,   126,   127,   128,   129,
     130,   131,   403,   193,   193,   193,   193,   193,   193,   193,
     193,   193,   193,   193,   193,   193,   193,   193,   193,   193,
     193,   193,   193,   193,   193,   193,     0,   193,     0,   193,
     193,   193,   193,   193,   193,   193,   193,   193,   193,   193,
     193,   121,   142,   143,   144,     0,     0,     0,     0,     0,
       0,     0,  -237,     0,     0,     0,     0,     0,     0,     0,
    -237,     0,     0,   122,   123,     0,     0,   124,   125,   126,
     127,   128,   129,   130,   131,   132,   133,   134,   135,     0,
       0,   403,     0,     0,     0,     0,   193,  -237,  -237,  -237,
    -237,  -237,  -237,  -237,  -237,  -237,  -237,  -237,  -237,  -237,
    -237,  -237,  -237,  -237,  -237,     0,  -237,  -237,  -237,  -237,
    -237,  -237,  -237,  -237,  -237,   142,   143,   144,     0,     0,
       0,     0,   121,  -237,     0,     0,  -237,     0,     0,     0,
       0,  -217,     0,  -237,  -237,  -237,  -237,     0,     0,  -217,
       0,     0,     0,     0,   122,   123,     0,     0,   124,   125,
     126,   127,   128,   129,   130,   131,   132,   133,   134,   135,
     136,   137,   138,     0,     0,   193,  -217,  -217,  -217,  -217,
    -217,  -217,  -217,  -217,  -217,  -217,  -217,  -217,  -217,  -217,
    -217,  -217,  -217,  -217,     0,  -217,  -217,  -217,  -217,  -217,
    -217,  -217,  -217,  -217,     0,  -218,   142,   143,   144,     0,
       0,     0,  -217,  -218,     0,  -217,     0,     0,     0,     0,
       0,     0,  -217,  -217,  -217,  -217,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
    -218,  -218,  -218,  -218,  -218,  -218,  -218,  -218,  -218,  -218,
    -218,  -218,  -218,  -218,  -218,  -218,  -218,  -218,     0,  -218,
    -218,  -218,  -218,  -218,  -218,  -218,  -218,  -218,   155,  -219,
     156,     0,     0,     0,     0,     0,  -218,  -219,     0,  -218,
       0,     0,     0,     0,     0,     0,  -218,  -218,  -218,  -218,
       0,     0,   157,   158,   159,   160,   161,   162,   163,   164,
     165,   166,   167,   168,  -219,  -219,  -219,  -219,  -219,  -219,
    -219,  -219,  -219,  -219,  -219,  -219,  -219,  -219,  -219,  -219,
    -219,  -219,     0,  -219,  -219,  -219,  -219,  -219,  -219,  -219,
    -219,  -219,   155,  -220,   156,     0,     0,     0,     0,     0,
    -219,  -220,     0,  -219,     0,     0,     0,     0,     0,     0,
    -219,  -219,  -219,  -219,     0,     0,   321,   322,   323,   324,
     325,   326,   327,   328,   329,   330,   331,   332,  -220,  -220,
    -220,  -220,  -220,  -220,  -220,  -220,  -220,  -220,  -220,  -220,
    -220,  -220,  -220,  -220,  -220,  -220,     0,  -220,  -220,  -220,
    -220,  -220,  -220,  -220,  -220,  -220,     0,     1,     0,     3,
       4,     5,     6,     0,  -220,     0,     0,  -220,    62,   155,
       0,   156,     0,     0,  -220,  -220,  -220,  -220,   320,     0,
       0,    19,    20,    21,    22,    23,    24,    25,    26,    27,
       0,     0,     0,   321,   322,   323,   324,   325,   326,   327,
     328,   329,   330,   331,   332,     0,     0,     0,    28,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    63,    30,
      31,     0,    32,    33,    34,     0,     0,     0,     0,   113,
      37,     0,    64,     0,    39,   114,     1,     0,     3,     4,
       5,     6,     0,     0,     0,     0,     0,    62,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      19,    20,    21,    22,    23,    24,    25,    26,    27,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    28,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    63,    30,    31,
       0,    32,    33,    34,     0,     0,     0,     0,   226,    37,
       0,    64,     0,    39,   227,     1,     0,     3,     4,     5,
       6,     0,     0,     0,     0,     0,    62,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    19,
      20,    21,    22,    23,    24,    25,    26,    27,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    28,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    63,    30,    31,     0,
      32,    33,    34,     0,     0,     0,     0,   113,    37,     0,
      64,     0,    39,   353,     1,     0,     3,     4,     5,     6,
       0,     0,     0,     0,     0,    62,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    19,    20,
      21,    22,    23,    24,    25,    26,    27,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    28,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    63,    30,    31,     0,    32,
      33,    34,     0,     0,     0,     0,   226,    37,     0,    64,
       0,    39,   437,     1,     2,     3,     4,     5,     6,     0,
       7,     8,     0,     0,     9,    10,     0,    11,    12,    13,
      14,    15,    16,    17,    18,     0,     0,    19,    20,    21,
      22,    23,    24,    25,    26,    27,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    28,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   104,   105,   106,     0,    32,    33,
      34,    35,     0,    36,     0,     0,    37,     0,    38,   107,
      39,     1,     2,     3,     4,     5,     6,     0,     7,     8,
       0,     0,     9,    10,     0,    11,    12,    13,    14,    15,
      16,    17,    18,     0,     0,    19,    20,    21,    22,    23,
      24,    25,    26,    27,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    28,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    29,    30,    31,     0,    32,    33,    34,    35,
       0,    36,     0,     0,    37,     0,    38,   181,    39,     1,
       2,     3,     4,     5,     6,     0,     7,     8,     0,     0,
       9,    10,     0,    11,    12,    13,    14,    15,    16,    17,
      18,     0,     0,    19,    20,    21,    22,    23,    24,    25,
      26,    27,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      28,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      29,    30,    31,     0,    32,    33,    34,    35,     0,    36,
       0,     0,    37,     0,    38,   219,    39,     1,     2,     3,
       4,     5,     6,     0,     7,     8,     0,     0,     9,    10,
       0,    11,    12,    13,    14,    15,    16,    17,    18,     0,
       0,    19,    20,    21,    22,    23,    24,    25,    26,    27,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    28,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    29,    30,
      31,     0,    32,    33,    34,    35,     0,    36,     0,     0,
      37,     0,    38,   370,    39,     1,     2,     3,     4,     5,
       6,     0,     7,     8,     0,     0,     9,    10,     0,    11,
      12,    13,    14,    15,    16,    17,    18,     0,     0,    19,
      20,    21,    22,    23,    24,    25,    26,    27,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    28,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    29,    30,    31,     0,
      32,    33,    34,    35,     0,    36,     0,     0,    37,     0,
      38,   498,    39,     1,     2,     3,     4,     5,     6,     0,
       7,     8,     0,     0,     9,    10,     0,    11,    12,    13,
      14,    15,    16,    17,    18,     0,     0,    19,    20,    21,
      22,    23,    24,    25,    26,    27,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    28,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    29,    30,    31,     0,    32,    33,
      34,    35,     0,    36,     0,     0,    37,     0,    38,   501,
      39,     1,     2,     3,     4,     5,     6,     0,     7,     8,
       0,     0,     9,    10,     0,    11,    12,    13,    14,    15,
      16,    17,    18,     0,     0,    19,    20,    21,    22,    23,
      24,    25,    26,    27,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    28,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    29,    30,    31,     0,    32,    33,    34,    35,
       0,    36,     0,     0,    37,     0,    38,   504,    39,     1,
       2,     3,     4,     5,     6,     0,     7,     8,     0,     0,
       9,    10,     0,    11,    12,    13,    14,    15,    16,    17,
      18,     0,     0,    19,    20,    21,    22,    23,    24,    25,
      26,    27,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      28,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      29,    30,    31,     0,    32,    33,    34,    35,     0,    36,
       0,     0,    37,     0,    38,   523,    39,     1,     2,     3,
       4,     5,     6,     0,     7,     8,     0,     0,     9,    10,
       0,    11,    12,    13,    14,    15,    16,    17,    18,     0,
       0,    19,    20,    21,    22,    23,    24,    25,    26,    27,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    28,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    29,    30,
      31,     0,    32,    33,    34,    35,     0,    36,     0,     0,
      37,     0,    38,   524,    39,     1,     2,     3,     4,     5,
       6,     0,     7,     8,     0,     0,     9,    10,     0,    11,
      12,    13,    14,    15,    16,    17,    18,     0,     0,    19,
      20,    21,    22,    23,    24,    25,    26,    27,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    28,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    29,    30,    31,     0,
      32,    33,    34,    35,     0,    36,     0,     0,    37,     0,
      38,   526,    39,     1,     2,     3,     4,     5,     6,     0,
       7,     8,     0,     0,     9,    10,     0,    11,    12,    13,
      14,    15,    16,    17,    18,     0,     0,    19,    20,    21,
      22,    23,    24,    25,    26,    27,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    28,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    29,    30,    31,     0,    32,    33,
      34,    35,     0,    36,     0,     0,    37,     0,    38,   527,
      39,     1,     2,     3,     4,     5,     6,     0,     7,     8,
       0,     0,     9,    10,     0,    11,    12,    13,    14,    15,
      16,    17,    18,     0,     0,    19,    20,    21,    22,    23,
      24,    25,    26,    27,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    28,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    29,    30,    31,     0,    32,    33,    34,    35,
       0,    36,     0,     0,    37,     0,    38,   529,    39,     1,
       2,     3,     4,     5,     6,     0,     7,     8,     0,     0,
       9,    10,     0,    11,    12,    13,    14,    15,    16,    17,
      18,     0,     0,    19,    20,    21,    22,    23,    24,    25,
      26,    27,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      28,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      29,    30,    31,     0,    32,    33,    34,    35,     0,    36,
       0,     0,    37,     0,    38,   530,    39,     1,     2,     3,
       4,     5,     6,     0,     7,     8,     0,     0,     9,    10,
       0,    11,    12,    13,    14,    15,    16,    17,    18,     0,
       0,    19,    20,    21,    22,    23,    24,    25,    26,    27,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    28,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    29,    30,
      31,     0,    32,    33,    34,    35,     0,    36,     0,     0,
      37,     0,    38,   540,    39,     1,     2,     3,     4,     5,
       6,     0,     7,     8,     0,     0,     9,    10,     0,    11,
      12,    13,    14,    15,    16,    17,    18,     0,     0,    19,
      20,    21,    22,    23,    24,    25,    26,    27,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    28,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    29,    30,    31,     0,
      32,    33,    34,    35,     0,    36,     0,     0,    37,     0,
      38,   541,    39,     1,     2,     3,     4,     5,     6,     0,
       7,     8,     0,     0,     9,    10,     0,    11,    12,    13,
      14,    15,    16,    17,    18,     0,     0,    19,    20,    21,
      22,    23,    24,    25,    26,    27,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    28,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    29,    30,    31,     0,    32,    33,
      34,    35,     0,    36,     0,     0,    37,     0,    38,   542,
      39,     1,     2,     3,     4,     5,     6,     0,     7,     8,
       0,     0,     9,    10,     0,    11,    12,    13,    14,    15,
      16,    17,    18,     0,     0,    19,    20,    21,    22,    23,
      24,    25,    26,    27,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    28,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    29,    30,    31,     0,    32,    33,    34,    35,
       0,    36,     0,     0,    37,     0,    38,     0,    39,     1,
       2,     3,     4,     5,     6,     0,     7,     8,     0,     0,
      62,    10,     0,    11,    12,    13,    14,    15,    16,    17,
      18,     0,     0,    19,    20,    21,    22,    23,    24,    25,
      26,    27,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      28,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      29,    30,    31,     0,    32,    33,    34,    35,     0,    36,
       0,     0,    37,     0,    38,     0,    39,     1,   191,     3,
       4,     5,     6,     0,     0,     0,     0,     0,    62,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    19,    20,    21,    22,    23,    24,    25,    26,    27,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    28,     0,
       0,     0,     0,     0,     0,     1,     0,     3,    63,    30,
      31,     0,    32,    33,    34,     0,    62,   192,     0,     0,
      37,     0,    64,     1,    39,     3,     4,     5,     6,     0,
       0,     0,     0,     0,    62,     0,     0,    27,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    63,    30,    31,     0,
      32,    33,    34,     0,    28,     0,     0,     0,    37,     0,
      64,     0,    39,     0,    63,    30,    31,     0,    32,    33,
      34,     0,     0,     0,     0,     0,    37,   255,    64,     1,
      39,     3,     4,     5,     6,     0,     0,     0,     0,     0,
      62,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    19,    20,    21,    22,    23,    24,    25,
      26,    27,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      28,     0,     0,     0,     0,   121,     0,     0,     0,     0,
      63,    30,    31,     0,    32,    33,    34,     0,     0,     0,
       0,     0,    37,     0,    64,     0,    39,   122,   123,     0,
       0,   124,   125,   126,   127,   128,   129,   130,   131,   132,
     133,   134,   135,   136,   137,   138,   139,   140,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     295,     0,     0,     0,     0,     0,     0,     0,   141,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   142,
     143,   144,   296,   297,     0,     0,   298,   299,     0,   300,
     301,   302,   303,   304,   305,   306,   307,   308,   309,   310,
     311,   312,   313,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   295,     0,     0,     0,     0,
       0,     0,     0,   314,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   315,   316,   317,   296,   297,   295,
       0,   298,   299,     0,   300,   301,   302,   303,   304,   305,
     306,   307,   308,   309,   310,   311,   312,     0,     0,     0,
       0,   296,   297,     0,     0,   298,   299,     0,   300,   301,
     302,   303,   304,   305,   306,   307,   308,   309,   310,   311,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   315,
     316,   317,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   315,   316,   317,   229,   230,   231,   232,
     233,   234,   235,   236,   237,   238,   239,   240,   241,   242,
     243,   244,   245,   246,   247,   248,     0,   250,   251,   252,
     383,   384,   385,   386,   387,   388,   389,   390,   391,   392,
     393,   394,   395,   396,   397,   398,   399,   400,   401,     0,
     404,   405,   406
};

static const yytype_int16 yycheck[] =
{
      11,    25,   184,    25,    26,   192,     8,   282,    25,     7,
       1,   464,   287,     1,     1,    64,    65,    66,    16,    39,
      64,     1,    64,    65,    66,    25,   285,    38,     1,     1,
      41,    64,    76,     1,    64,    12,    13,    79,    64,    37,
      78,    64,   495,    64,     1,     1,    64,    77,     1,    38,
      76,     1,    41,     0,    77,    79,    77,    79,   314,    77,
      76,    72,    79,   319,    76,   321,   322,   323,   324,   325,
     326,   327,   328,   329,   330,   331,   332,    64,    76,    79,
      78,     9,    73,    72,    75,    73,    73,    75,   363,   100,
      88,    89,    64,    73,   369,   277,   116,   108,    25,    26,
      73,    73,    75,    31,    32,    73,    79,    35,    36,   368,
      38,    39,    40,    41,    42,   374,    73,    73,    75,   108,
      73,   141,   378,    73,    25,    31,    32,   147,   148,    35,
      36,   318,    74,    75,    40,    41,    42,   157,   158,   159,
     160,   161,   162,   163,   164,   165,   166,   167,   168,   169,
      57,   149,    79,    64,   152,    83,    84,    85,    65,   341,
     342,   343,    76,    35,    36,    74,    77,   442,   492,    52,
     368,    64,    76,   371,    35,    36,   374,    75,    79,    85,
      75,   183,   441,    81,    77,    76,    81,   446,    28,    80,
      30,    82,   379,   517,   192,   382,   216,   217,   218,     9,
      75,   457,    77,    76,   224,   216,   465,    80,   467,    82,
     469,    31,    32,    85,   538,    35,    36,   476,   216,    74,
      75,    31,    32,    76,    85,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,   500,    76,   441,   503,    75,   444,   506,   446,    18,
     448,    81,    31,    32,    75,    67,    35,    36,   278,    67,
      74,    40,    41,    42,    75,    85,    77,    74,     4,     5,
       6,   458,    75,    83,    84,    85,   474,   288,   476,   290,
      64,   479,     9,    19,    20,    21,    22,    23,    24,    25,
      26,   289,    31,    32,    64,    76,    35,    36,   485,    75,
      75,    77,    77,    76,    31,    32,    85,    78,    35,    36,
     508,    38,    39,    40,    41,    42,    43,    44,    45,    46,
     318,    76,   320,    64,    65,    66,    73,   338,    75,    64,
      65,    66,    64,    74,   354,    75,   356,    77,   358,    74,
      64,    65,    66,    79,    73,    75,    85,    77,    73,    75,
      74,    77,     4,     5,     6,    73,    83,    84,    85,    75,
     371,    77,    73,    75,    75,    77,    76,    19,    20,    21,
      22,    23,    24,    25,    26,    75,    75,    77,    77,    76,
      76,   379,   371,   381,   382,   121,   122,   123,   124,   125,
     126,   127,   128,   129,   130,   131,   132,   133,   134,   135,
     136,   137,   138,   139,   140,    79,   142,   143,   144,    75,
      75,    77,    77,    74,   434,   435,   436,    75,    75,    77,
      77,    64,    73,    73,    73,    64,    52,    79,    37,    73,
      78,    73,    73,   444,    74,    73,    16,   448,    74,   450,
      77,   443,    74,    73,    78,    78,    73,    78,   459,    77,
      74,    13,   224,    78,    77,   444,    78,    78,    73,   448,
     458,    77,   460,   474,   222,   172,   463,   380,   479,     3,
       3,    -1,    -1,    -1,    -1,   486,   487,    -1,    -1,    -1,
      -1,   492,    -1,    -1,    -1,   474,    -1,   485,   499,    -1,
     479,   502,    -1,    -1,   505,   493,    -1,   508,    -1,    -1,
      -1,    -1,    -1,   492,    -1,   516,   517,   518,   510,    -1,
     499,    -1,    -1,   502,   525,    -1,   505,   528,    -1,   508,
     531,    -1,    -1,    -1,   535,    -1,   537,   538,   517,   518,
      -1,    -1,    -1,   544,    -1,    -1,   525,    -1,    -1,   528,
      -1,    -1,   531,    -1,    -1,    -1,    -1,    -1,   537,   538,
      -1,    -1,    -1,    -1,    -1,   544,    -1,    -1,    -1,   295,
     296,   297,   298,   299,   300,   301,   302,   303,   304,   305,
     306,   307,   308,   309,   310,   311,   312,   313,   314,   315,
     316,   317,    -1,   319,    -1,   321,   322,   323,   324,   325,
     326,   327,   328,   329,   330,   331,   332,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,     9,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      31,    32,    -1,    -1,    35,    36,    37,    38,    39,    40,
      41,    42,   378,   295,   296,   297,   298,   299,   300,   301,
     302,   303,   304,   305,   306,   307,   308,   309,   310,   311,
     312,   313,   314,   315,   316,   317,    -1,   319,    -1,   321,
     322,   323,   324,   325,   326,   327,   328,   329,   330,   331,
     332,     9,    83,    84,    85,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,     1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
       9,    -1,    -1,    31,    32,    -1,    -1,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    -1,
      -1,   457,    -1,    -1,    -1,    -1,   378,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    -1,    55,    56,    57,    58,
      59,    60,    61,    62,    63,    83,    84,    85,    -1,    -1,
      -1,    -1,     9,    72,    -1,    -1,    75,    -1,    -1,    -1,
      -1,     1,    -1,    82,    83,    84,    85,    -1,    -1,     9,
      -1,    -1,    -1,    -1,    31,    32,    -1,    -1,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    -1,    -1,   457,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    -1,    55,    56,    57,    58,    59,
      60,    61,    62,    63,    -1,     1,    83,    84,    85,    -1,
      -1,    -1,    72,     9,    -1,    75,    -1,    -1,    -1,    -1,
      -1,    -1,    82,    83,    84,    85,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      36,    37,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    -1,    55,
      56,    57,    58,    59,    60,    61,    62,    63,    28,     1,
      30,    -1,    -1,    -1,    -1,    -1,    72,     9,    -1,    75,
      -1,    -1,    -1,    -1,    -1,    -1,    82,    83,    84,    85,
      -1,    -1,    52,    53,    54,    55,    56,    57,    58,    59,
      60,    61,    62,    63,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    -1,    55,    56,    57,    58,    59,    60,    61,
      62,    63,    28,     1,    30,    -1,    -1,    -1,    -1,    -1,
      72,     9,    -1,    75,    -1,    -1,    -1,    -1,    -1,    -1,
      82,    83,    84,    85,    -1,    -1,    52,    53,    54,    55,
      56,    57,    58,    59,    60,    61,    62,    63,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,    -1,    55,    56,    57,
      58,    59,    60,    61,    62,    63,    -1,     3,    -1,     5,
       6,     7,     8,    -1,    72,    -1,    -1,    75,    14,    28,
      -1,    30,    -1,    -1,    82,    83,    84,    85,    37,    -1,
      -1,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      -1,    -1,    -1,    52,    53,    54,    55,    56,    57,    58,
      59,    60,    61,    62,    63,    -1,    -1,    -1,    54,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    64,    65,
      66,    -1,    68,    69,    70,    -1,    -1,    -1,    -1,    75,
      76,    -1,    78,    -1,    80,    81,     3,    -1,     5,     6,
       7,     8,    -1,    -1,    -1,    -1,    -1,    14,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    64,    65,    66,
      -1,    68,    69,    70,    -1,    -1,    -1,    -1,    75,    76,
      -1,    78,    -1,    80,    81,     3,    -1,     5,     6,     7,
       8,    -1,    -1,    -1,    -1,    -1,    14,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    64,    65,    66,    -1,
      68,    69,    70,    -1,    -1,    -1,    -1,    75,    76,    -1,
      78,    -1,    80,    81,     3,    -1,     5,     6,     7,     8,
      -1,    -1,    -1,    -1,    -1,    14,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    54,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    64,    65,    66,    -1,    68,
      69,    70,    -1,    -1,    -1,    -1,    75,    76,    -1,    78,
      -1,    80,    81,     3,     4,     5,     6,     7,     8,    -1,
      10,    11,    -1,    -1,    14,    15,    -1,    17,    18,    19,
      20,    21,    22,    23,    24,    -1,    -1,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    54,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    64,    65,    66,    -1,    68,    69,
      70,    71,    -1,    73,    -1,    -1,    76,    -1,    78,    79,
      80,     3,     4,     5,     6,     7,     8,    -1,    10,    11,
      -1,    -1,    14,    15,    -1,    17,    18,    19,    20,    21,
      22,    23,    24,    -1,    -1,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    64,    65,    66,    -1,    68,    69,    70,    71,
      -1,    73,    -1,    -1,    76,    -1,    78,    79,    80,     3,
       4,     5,     6,     7,     8,    -1,    10,    11,    -1,    -1,
      14,    15,    -1,    17,    18,    19,    20,    21,    22,    23,
      24,    -1,    -1,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      64,    65,    66,    -1,    68,    69,    70,    71,    -1,    73,
      -1,    -1,    76,    -1,    78,    79,    80,     3,     4,     5,
       6,     7,     8,    -1,    10,    11,    -1,    -1,    14,    15,
      -1,    17,    18,    19,    20,    21,    22,    23,    24,    -1,
      -1,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    64,    65,
      66,    -1,    68,    69,    70,    71,    -1,    73,    -1,    -1,
      76,    -1,    78,    79,    80,     3,     4,     5,     6,     7,
       8,    -1,    10,    11,    -1,    -1,    14,    15,    -1,    17,
      18,    19,    20,    21,    22,    23,    24,    -1,    -1,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    64,    65,    66,    -1,
      68,    69,    70,    71,    -1,    73,    -1,    -1,    76,    -1,
      78,    79,    80,     3,     4,     5,     6,     7,     8,    -1,
      10,    11,    -1,    -1,    14,    15,    -1,    17,    18,    19,
      20,    21,    22,    23,    24,    -1,    -1,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    54,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    64,    65,    66,    -1,    68,    69,
      70,    71,    -1,    73,    -1,    -1,    76,    -1,    78,    79,
      80,     3,     4,     5,     6,     7,     8,    -1,    10,    11,
      -1,    -1,    14,    15,    -1,    17,    18,    19,    20,    21,
      22,    23,    24,    -1,    -1,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    64,    65,    66,    -1,    68,    69,    70,    71,
      -1,    73,    -1,    -1,    76,    -1,    78,    79,    80,     3,
       4,     5,     6,     7,     8,    -1,    10,    11,    -1,    -1,
      14,    15,    -1,    17,    18,    19,    20,    21,    22,    23,
      24,    -1,    -1,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      64,    65,    66,    -1,    68,    69,    70,    71,    -1,    73,
      -1,    -1,    76,    -1,    78,    79,    80,     3,     4,     5,
       6,     7,     8,    -1,    10,    11,    -1,    -1,    14,    15,
      -1,    17,    18,    19,    20,    21,    22,    23,    24,    -1,
      -1,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    64,    65,
      66,    -1,    68,    69,    70,    71,    -1,    73,    -1,    -1,
      76,    -1,    78,    79,    80,     3,     4,     5,     6,     7,
       8,    -1,    10,    11,    -1,    -1,    14,    15,    -1,    17,
      18,    19,    20,    21,    22,    23,    24,    -1,    -1,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    64,    65,    66,    -1,
      68,    69,    70,    71,    -1,    73,    -1,    -1,    76,    -1,
      78,    79,    80,     3,     4,     5,     6,     7,     8,    -1,
      10,    11,    -1,    -1,    14,    15,    -1,    17,    18,    19,
      20,    21,    22,    23,    24,    -1,    -1,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    54,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    64,    65,    66,    -1,    68,    69,
      70,    71,    -1,    73,    -1,    -1,    76,    -1,    78,    79,
      80,     3,     4,     5,     6,     7,     8,    -1,    10,    11,
      -1,    -1,    14,    15,    -1,    17,    18,    19,    20,    21,
      22,    23,    24,    -1,    -1,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    64,    65,    66,    -1,    68,    69,    70,    71,
      -1,    73,    -1,    -1,    76,    -1,    78,    79,    80,     3,
       4,     5,     6,     7,     8,    -1,    10,    11,    -1,    -1,
      14,    15,    -1,    17,    18,    19,    20,    21,    22,    23,
      24,    -1,    -1,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      64,    65,    66,    -1,    68,    69,    70,    71,    -1,    73,
      -1,    -1,    76,    -1,    78,    79,    80,     3,     4,     5,
       6,     7,     8,    -1,    10,    11,    -1,    -1,    14,    15,
      -1,    17,    18,    19,    20,    21,    22,    23,    24,    -1,
      -1,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    64,    65,
      66,    -1,    68,    69,    70,    71,    -1,    73,    -1,    -1,
      76,    -1,    78,    79,    80,     3,     4,     5,     6,     7,
       8,    -1,    10,    11,    -1,    -1,    14,    15,    -1,    17,
      18,    19,    20,    21,    22,    23,    24,    -1,    -1,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    64,    65,    66,    -1,
      68,    69,    70,    71,    -1,    73,    -1,    -1,    76,    -1,
      78,    79,    80,     3,     4,     5,     6,     7,     8,    -1,
      10,    11,    -1,    -1,    14,    15,    -1,    17,    18,    19,
      20,    21,    22,    23,    24,    -1,    -1,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    54,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    64,    65,    66,    -1,    68,    69,
      70,    71,    -1,    73,    -1,    -1,    76,    -1,    78,    79,
      80,     3,     4,     5,     6,     7,     8,    -1,    10,    11,
      -1,    -1,    14,    15,    -1,    17,    18,    19,    20,    21,
      22,    23,    24,    -1,    -1,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    64,    65,    66,    -1,    68,    69,    70,    71,
      -1,    73,    -1,    -1,    76,    -1,    78,    -1,    80,     3,
       4,     5,     6,     7,     8,    -1,    10,    11,    -1,    -1,
      14,    15,    -1,    17,    18,    19,    20,    21,    22,    23,
      24,    -1,    -1,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      64,    65,    66,    -1,    68,    69,    70,    71,    -1,    73,
      -1,    -1,    76,    -1,    78,    -1,    80,     3,     4,     5,
       6,     7,     8,    -1,    -1,    -1,    -1,    -1,    14,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,    -1,
      -1,    -1,    -1,    -1,    -1,     3,    -1,     5,    64,    65,
      66,    -1,    68,    69,    70,    -1,    14,    73,    -1,    -1,
      76,    -1,    78,     3,    80,     5,     6,     7,     8,    -1,
      -1,    -1,    -1,    -1,    14,    -1,    -1,    35,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    54,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    64,    65,    66,    -1,
      68,    69,    70,    -1,    54,    -1,    -1,    -1,    76,    -1,
      78,    -1,    80,    -1,    64,    65,    66,    -1,    68,    69,
      70,    -1,    -1,    -1,    -1,    -1,    76,    77,    78,     3,
      80,     5,     6,     7,     8,    -1,    -1,    -1,    -1,    -1,
      14,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      54,    -1,    -1,    -1,    -1,     9,    -1,    -1,    -1,    -1,
      64,    65,    66,    -1,    68,    69,    70,    -1,    -1,    -1,
      -1,    -1,    76,    -1,    78,    -1,    80,    31,    32,    -1,
      -1,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
       9,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    72,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    83,
      84,    85,    31,    32,    -1,    -1,    35,    36,    -1,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,     9,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    72,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    83,    84,    85,    31,    32,     9,
      -1,    35,    36,    -1,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    -1,    -1,    -1,
      -1,    31,    32,    -1,    -1,    35,    36,    -1,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    83,
      84,    85,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    83,    84,    85,   121,   122,   123,   124,
     125,   126,   127,   128,   129,   130,   131,   132,   133,   134,
     135,   136,   137,   138,   139,   140,    -1,   142,   143,   144,
     295,   296,   297,   298,   299,   300,   301,   302,   303,   304,
     305,   306,   307,   308,   309,   310,   311,   312,   313,    -1,
     315,   316,   317
};

/* YYSTOS[STATE-NUM] -- The (internal number of the) accessing
   symbol of state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,     3,     4,     5,     6,     7,     8,    10,    11,    14,
      15,    17,    18,    19,    20,    21,    22,    23,    24,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    54,    64,
      65,    66,    68,    69,    70,    71,    73,    76,    78,    80,
      94,    95,    96,   100,   102,   107,   108,   109,   112,   118,
     119,   121,   124,   125,   135,   137,   141,   142,   145,    64,
     114,   116,    14,    64,    78,   137,   141,   108,   145,   108,
     108,   112,    78,    96,    64,    76,    76,   125,    76,    76,
       1,    64,    73,     1,    64,    73,   111,   112,    76,    76,
     108,   108,   108,   108,   108,   108,   108,   108,   138,   139,
      74,     1,    73,   112,    64,    65,    66,    79,    97,   100,
     105,   125,   140,    75,    81,   103,   104,   135,     0,   100,
     125,     9,    31,    32,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    72,    83,    84,    85,     1,    73,    75,    76,    80,
      82,   143,    80,    82,   143,    28,    30,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    52,
       1,    73,    75,    64,    64,    65,    66,    79,   143,     1,
      73,    79,    12,    13,    76,    64,    77,   101,   112,    18,
     112,     4,    73,   108,   110,   113,   136,   145,   128,     1,
      73,   130,     1,    73,     1,    73,   112,   112,    67,    67,
     125,   134,    77,    64,    65,    66,    74,    74,    74,    79,
     100,   125,    75,   106,    75,    81,    75,    81,   135,   109,
     109,   109,   109,   109,   109,   109,   109,   109,   109,   109,
     109,   109,   109,   109,   109,   109,   109,   109,   109,   135,
     109,   109,   109,   127,   135,    77,   135,   144,   112,    64,
     112,    64,   135,   135,   135,   135,   135,   135,   135,   135,
     135,   135,   135,   135,   135,   126,   116,    76,    74,   133,
      76,    96,    77,   101,    78,    98,    75,    77,    77,    76,
      77,    64,   115,   117,   111,     9,    31,    32,    35,    36,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    72,    83,    84,    85,    73,    75,
      37,    52,    53,    54,    55,    56,    57,    58,    59,    60,
      61,    62,    63,    73,   129,    73,   131,   132,    77,    77,
      73,    76,    76,    76,   112,   135,   135,   135,    64,    65,
      66,   105,    79,    81,   104,   135,    74,    73,    75,    77,
      81,    81,    73,    77,   101,   135,    73,    64,    98,    77,
      79,    95,    99,    64,    98,   125,   112,   125,    52,    73,
      75,    37,    73,   110,   110,   110,   110,   110,   110,   110,
     110,   110,   110,   110,   110,   110,   110,   110,   110,   110,
     110,   110,   136,   145,   110,   110,   110,   111,   136,   112,
     136,   136,   136,   136,   136,   136,   136,   136,   136,   136,
     136,   136,    73,    73,    73,   125,    78,    77,   101,    77,
     101,    77,   101,    79,    74,    74,    74,    81,   135,   135,
     135,    98,    77,    77,    95,    99,    98,    99,    95,    99,
      16,    77,   136,   111,   117,   112,   111,    74,    73,    77,
      25,    26,    79,   122,   123,    78,    77,    78,    77,    78,
      77,   135,   135,   135,    95,    99,    98,    96,    99,    95,
      99,    99,   125,     1,    73,    73,    77,    77,   136,   111,
     125,   112,    74,    25,    79,   123,    79,   122,    79,    95,
      78,    79,    95,    78,    79,    95,    78,    99,    95,    99,
      13,    99,   120,   111,   125,   125,    77,    74,    97,   112,
      79,   122,    79,    79,    79,    95,    79,    79,    95,    79,
      79,    95,    99,    96,    73,    77,   125,    97,    74,    79,
      79,    79,    79,   125,    97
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
      case 95: /* "SourceElements" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 96: /* "Block" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 97: /* "StatementList" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 100: /* "FunctionDeclaration" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 101: /* "FormalParameterList" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 102: /* "ArrayLiteral" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 103: /* "ElementList" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 104: /* "Elision" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 105: /* "PropertyGetSetFunc" */

		  { if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 107: /* "PostfixExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 108: /* "UnaryExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 109: /* "BinaryExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 110: /* "BinaryExpressionNoIn" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 111: /* "Expression_opt" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 112: /* "Expression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 113: /* "ExpressionNoIn" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 114: /* "VariableDeclarationList" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 115: /* "VariableDeclarationListNoIn" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 116: /* "VariableDeclaration" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 117: /* "VariableDeclarationNoIn" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 118: /* "IfStatement" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 119: /* "IterationStatement" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 121: /* "SwitchStatement" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 122: /* "CaseClauses" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 123: /* "DefaultClause" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 124: /* "TryStatement" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 125: /* "Statement" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 135: /* "AssignmentExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 136: /* "AssignmentExpressionNoIn" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 137: /* "MemberExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 140: /* "PropertyNameAndValueList" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 141: /* "NewExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 142: /* "CallExpression" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 143: /* "Arguments" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 144: /* "ArgumentList" */

	{ if (jsFSyntaxTree_Root(jsFParser_SyntaxTree(self))) {jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), jsFSyntaxTree_Root(jsFParser_SyntaxTree(self)), ((yyvaluep->fSynNode)));} else {jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), ((yyvaluep->fSynNode)));} };

	break;
      case 145: /* "LeftHandSideExpression" */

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



typedef struct jsFParserY_ jsFParserY;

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
#endif
#ifdef SII_JS_PARSER_PRESERVE_PREVCHAR
#define jsFParser_SetPrevChar(self, c) ((void)((self)->fScannerObject.fPrevChar = (c)))
#define jsFParser_PrevChar(self) ((self)->fScannerObject.fPrevChar)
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
#define jsFParser_ParserY(self) sii_reint_cast(jsFParserY *, (sii_reint_cast(sii_byte *, self) + sii_sizeof(jsFParser)))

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

	int yylinenum;
	int yylinepos;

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
	int yylinenum;\
	int yylinepos;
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
    yylen = (parsery)->yylen ,\
	yylinenum = (parsery)->yylinenum,\
	yylinepos = (parsery)->yylinepos)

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
	(parsery)->yylen = yylen,\
	(parsery)->yylinenum = yylinenum,\
    (parsery)->yylinepos = yylinepos )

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

	self->yylinenum = 0;
	self->yylinepos= 0;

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

#ifdef SII_CONFIG_JS_DEBUG
  yylval.fDebugParams.fLineCol= self->fScannerObject.fAcceptedTokenLinePos;
  yylval.fDebugParams.fLineNumber= self->fScannerObject.fAcceptedTokenLineNumber;
#endif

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
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_PROGRAM);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), node);
;}
    break;

  case 3:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_PROGRAM, (yyvsp[(1) - (1)].fSynNode));
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
    jsFSyntaxTree_SetRootNode(jsFParser_SyntaxTree(self), node);
;}
    break;

  case 4:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node_list;
;}
    break;

  case 5:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_BLOCK);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    /* TODO: Is this needed? */
    (yyval.fSynNode) = node;
;}
    break;

  case 9:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_BLOCK, (yyvsp[(2) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    /* TODO: Is this needed? */
    (yyval.fSynNode) = node;
;}
    break;

  case 10:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 11:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	source_node->fLineNumber = yyval.fDebugParams.fLineNumber;
	source_node->fLinePos = yyval.fDebugParams.fLineCol;
	source_node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (6)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_FUNC_DEF, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	source_node->fLineNumber = yyval.fDebugParams.fLineNumber;
	source_node->fLinePos = yyval.fDebugParams.fLineCol;
	source_node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_FUNC_DEF, (yyvsp[(6) - (7)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	source_node->fLineNumber = yyval.fDebugParams.fLineNumber;
	source_node->fLinePos = yyval.fDebugParams.fLineCol;
	source_node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_FUNC_DEF, (yyvsp[(4) - (7)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	source_node->fLineNumber = yyval.fDebugParams.fLineNumber;
	source_node->fLinePos = yyval.fDebugParams.fLineCol;
	source_node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (8)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_FUNC_DEF, (yyvsp[(4) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_FPARAM);
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_FPARAM_LIST, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_FPARAM);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 22:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_ARRAY_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 23:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_ARRAY_LITERAL, (yyvsp[(2) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_ARRAY_LITERAL, (yyvsp[(1) - (1)].fSynNode));
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node_list;
;}
    break;

  case 28:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ARRAY_LITERAL, (yyvsp[(1) - (2)].fSynNode), (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_ELISION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_ELISION_LIST, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node_list;
;}
    break;

  case 32:

    {
    jsFSyntaxNode *node, *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (2)].fSynNode));
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_ELISION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    (yyval.fSynNode) = node_list;
;}
    break;

  case 33:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    if (!jsFParser_NewGetSetFunctionNode(self, (yyvsp[(1) - (6)].fString), &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    if (!jsFParser_NewGetSetFunctionNode1(self, (yyvsp[(1) - (7)].fString), (yyvsp[(6) - (7)].fSynNode), &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    if (!jsFParser_NewGetSetFunctionNode1(self, (yyvsp[(1) - (7)].fString), (yyvsp[(4) - (7)].fSynNode), &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    if (!jsFParser_NewGetSetFunctionNode2(self, (yyvsp[(1) - (8)].fString), (yyvsp[(4) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode), &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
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
    jsFSyntaxNode *node;
    jsFSyntaxTokenString *token;
    if (!jsFParser_NewGetSetFunctionNode(self, (yyvsp[(1) - (6)].fString), &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), (yyvsp[(2) - (6)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 38:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenString *token;
    if (!jsFParser_NewGetSetFunctionNode1(self, (yyvsp[(1) - (7)].fString), (yyvsp[(6) - (7)].fSynNode), &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 39:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenString *token;
    if (!jsFParser_NewGetSetFunctionNode1(self, (yyvsp[(1) - (7)].fString), (yyvsp[(4) - (7)].fSynNode), &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 40:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenString *token;
    if (!jsFParser_NewGetSetFunctionNode2(self, (yyvsp[(1) - (8)].fString), (yyvsp[(4) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode), &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), (yyvsp[(2) - (8)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 41:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenNumber *token;
    if (!jsFParser_NewGetSetFunctionNode(self, (yyvsp[(1) - (6)].fString), &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
#ifdef STB_PATCHES_230
    sii_double d;
    SII_PEEK_DOUBLE(d, (yyvsp[(2) - (6)].fNumber));
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), d);
#else
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), (yyvsp[(2) - (6)].fNumber));
#endif
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 42:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenNumber *token;
    if (!jsFParser_NewGetSetFunctionNode1(self, (yyvsp[(1) - (7)].fString), (yyvsp[(6) - (7)].fSynNode), &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
#ifdef STB_PATCHES_230
    sii_double d;
    SII_PEEK_DOUBLE(d, (yyvsp[(2) - (7)].fNumber));
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), d);
#else
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fNumber));
#endif
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 43:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenNumber *token;
    if (!jsFParser_NewGetSetFunctionNode1(self, (yyvsp[(1) - (7)].fString), (yyvsp[(4) - (7)].fSynNode), &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
#ifdef STB_PATCHES_230
    sii_double d;
    SII_PEEK_DOUBLE(d, (yyvsp[(2) - (7)].fNumber));
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), d);
#else
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fNumber));
#endif
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }

    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 44:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenNumber *token;
    if (!jsFParser_NewGetSetFunctionNode2(self, (yyvsp[(1) - (8)].fString), (yyvsp[(4) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode), &node)) {
        jsFParser_AbortWithMemoryError(self);
    }
    if (!node) {
        YYABORT; /* neither get nor set */
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
#ifdef STB_PATCHES_230
    sii_double d;
    SII_PEEK_DOUBLE(d, (yyvsp[(2) - (8)].fNumber));
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), d);
#else
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), (yyvsp[(2) - (8)].fNumber));
#endif
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 45:

    {
;}
    break;

  case 46:

    {
;}
    break;

  case 47:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 48:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_POSTEXP_PLUSPLUS_EXPRESSION, (yyvsp[(1) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 49:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_POSTEXP_MINUSMINUS_EXPRESSION, (yyvsp[(1) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 50:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 51:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_DELETE_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 52:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_VOID_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 53:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_TYPEOF_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 54:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_PLUSPLUS_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 55:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_PLUSPLUS_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 56:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_MINUSMINUS_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 57:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_MINUSMINUS_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 58:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_PLUS_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 59:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_MINUS_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 60:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_TILDE_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 61:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_UNEXP_BANG_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 62:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 63:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_STAR_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 64:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_SLASH_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 65:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_PERCENT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 66:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_PLUS_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 67:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_MINUS_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 68:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_LTLT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 69:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GTGT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 70:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GTGTGT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 71:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_LT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 72:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 73:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_LTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 74:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 75:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_INSTANCEOF_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 76:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_IN_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 77:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_EQEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 78:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BANGEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 79:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_EQEQEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 80:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BANGEQEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 81:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_AMP_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 82:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_HAT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 83:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BAR_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 84:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BARBAR_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 85:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_AMPAMP_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 86:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 87:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_STAR_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 88:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_SLASH_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 89:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_PERCENT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 90:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_PLUS_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 91:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_MINUS_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 92:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_LTLT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 93:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GTGT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 94:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GTGTGT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 95:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_LT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 96:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 97:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_LTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 98:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_GTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 99:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_INSTANCEOF_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 100:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_EQEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 101:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BANGEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 102:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_EQEQEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 103:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BANGEQEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 104:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_AMP_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 105:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_HAT_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 106:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BAR_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 107:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_BARBAR_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 108:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BINEXP_AMPAMP_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 109:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_EMPTY_EXPRESSION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 110:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 111:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_EXPRESSION, (yyvsp[(1) - (1)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 112:

    {
    jsFSyntaxNode *node;
    node = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node, (yyvsp[(3) - (3)].fSynNode));
    (yyval.fSynNode) = node;
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
;}
    break;

  case 113:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_EXPRESSION, (yyvsp[(1) - (1)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 114:

    {
    jsFSyntaxNode *node;
    node = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node, (yyvsp[(3) - (3)].fSynNode));
    (yyval.fSynNode) = node;
#ifdef SII_CONFIG_JS_DEBUG
		node->fLineNumber = yyval.fDebugParams.fLineNumber;
		node->fLinePos = yyval.fDebugParams.fLineCol;
		node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
;}
    break;

  case 115:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_VAR_DECL_LIST, (yyvsp[(1) - (1)].fSynNode));
#ifdef SII_CONFIG_JS_DEBUG
		node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
		node_list->fLinePos = yyval.fDebugParams.fLineCol;
		node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 116:

    {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, (yyvsp[(3) - (3)].fSynNode));
    (yyval.fSynNode) = node_list;
#ifdef SII_CONFIG_JS_DEBUG
		node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
		node_list->fLinePos = yyval.fDebugParams.fLineCol;
		node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
;}
    break;

  case 117:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_VAR_DECL_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
		node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
		node_list->fLinePos = yyval.fDebugParams.fLineCol;
		node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node_list;
;}
    break;

  case 118:

    {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, (yyvsp[(3) - (3)].fSynNode));
    (yyval.fSynNode) = node_list;
#ifdef SII_CONFIG_JS_DEBUG
		node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
		node_list->fLinePos = yyval.fDebugParams.fLineCol;
		node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
;}
    break;

  case 119:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (1)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_VAR_DECL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 120:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_VAR_DECL, (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 121:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (1)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_VAR_DECL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 122:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_VAR_DECL, (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 123:

    {
    jsFSyntaxNode *node, *child1, *child2;
    child1 = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(5) - (7)].fSynNode));
    if (!child1) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	child1->fLineNumber = yyval.fDebugParams.fLineNumber;
	child1->fLinePos = yyval.fDebugParams.fLineCol;
	child1->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    child2 = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(7) - (7)].fSynNode));
    if (!child2) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	child2->fLineNumber = yyval.fDebugParams.fLineNumber;
	child2->fLinePos = yyval.fDebugParams.fLineCol;
	child2->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_IF_STATEMENT, (yyvsp[(3) - (7)].fSynNode), child1, child2);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 124:

    {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(5) - (5)].fSynNode));
#ifdef SII_CONFIG_JS_DEBUG
	child->fLineNumber = yyval.fDebugParams.fLineNumber;
	child->fLinePos = yyval.fDebugParams.fLineCol;
	child->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_IF_STATEMENT, (yyvsp[(3) - (5)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 125:

    {jsFParser_ForceSemiIns(self);;}
    break;

  case 126:

    {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(2) - (9)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	child->fLineNumber = yyval.fDebugParams.fLineNumber;
	child->fLinePos = yyval.fDebugParams.fLineCol;
	child->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_DO_STATEMENT, child, (yyvsp[(5) - (9)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 127:

    {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(2) - (7)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_DO_STATEMENT, child, (yyvsp[(5) - (7)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 128:

    {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(5) - (5)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_WHILE_STATEMENT, (yyvsp[(3) - (5)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 129:

    {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(8) - (8)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_FOR_STATEMENT, (yyvsp[(4) - (8)].fSynNode), (yyvsp[(6) - (8)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 130:

    {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(9) - (9)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode4(self, jsFSyntaxNode_TYPE_FOR_STATEMENT, (yyvsp[(3) - (9)].fSynNode), (yyvsp[(5) - (9)].fSynNode), (yyvsp[(7) - (9)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 131:

    {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(10) - (10)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode4(self, jsFSyntaxNode_TYPE_FOR_STATEMENT, (yyvsp[(4) - (10)].fSynNode), (yyvsp[(6) - (10)].fSynNode), (yyvsp[(8) - (10)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 132:

    {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(7) - (7)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_FOR_IN_STATEMENT, (yyvsp[(3) - (7)].fSynNode), (yyvsp[(5) - (7)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 133:

    {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(8) - (8)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_FOR_VAR_IN_STATEMENT, (yyvsp[(4) - (8)].fSynNode), (yyvsp[(6) - (8)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 134:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_SWITCH_STATEMENT, (yyvsp[(3) - (6)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 135:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_SWITCH_STATEMENT, (yyvsp[(3) - (7)].fSynNode), (yyvsp[(6) - (7)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 136:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_SWITCH_STATEMENT, (yyvsp[(3) - (7)].fSynNode), (yyvsp[(6) - (7)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 137:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_SWITCH_STATEMENT, (yyvsp[(3) - (8)].fSynNode), (yyvsp[(6) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 138:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_SWITCH_STATEMENT, (yyvsp[(3) - (8)].fSynNode), (yyvsp[(6) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 139:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode4(self, jsFSyntaxNode_TYPE_SWITCH_STATEMENT, (yyvsp[(3) - (9)].fSynNode), (yyvsp[(6) - (9)].fSynNode), (yyvsp[(7) - (9)].fSynNode), (yyvsp[(8) - (9)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 140:

    {
    jsFSyntaxNode *node, *node_list;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_CASE_CLAUSE, (yyvsp[(2) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_CASE_CLAUSE_LIST, node);
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 141:

    {
    jsFSyntaxNode *node, *node_list;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_CASE_CLAUSE, (yyvsp[(2) - (4)].fSynNode), (yyvsp[(4) - (4)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_CASE_CLAUSE_LIST, node);
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
    (yyval.fSynNode) = node_list;
;}
    break;

  case 142:

    {
    jsFSyntaxNode *node, *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (4)].fSynNode));
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_CASE_CLAUSE, (yyvsp[(3) - (4)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    (yyval.fSynNode) = (yyvsp[(1) - (4)].fSynNode);
;}
    break;

  case 143:

    {
    jsFSyntaxNode *node, *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (5)].fSynNode));
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_CASE_CLAUSE, (yyvsp[(3) - (5)].fSynNode), (yyvsp[(5) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    (yyval.fSynNode) = (yyvsp[(1) - (5)].fSynNode);
;}
    break;

  case 144:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_DEFAULT_CLAUSE);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 145:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_DEFAULT_CLAUSE, (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 146:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(5) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_TRY_CATCH_STATEMENT, (yyvsp[(2) - (7)].fSynNode), (yyvsp[(7) - (7)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 147:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_TRY_FINALLY_STATEMENT, (yyvsp[(2) - (4)].fSynNode), (yyvsp[(4) - (4)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 148:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(5) - (9)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_TRY_CATCH_FINALLY_STATEMENT, (yyvsp[(2) - (9)].fSynNode), (yyvsp[(7) - (9)].fSynNode), (yyvsp[(9) - (9)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 149:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 150:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 151:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_VAR_STATEMENT, (yyvsp[(2) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 152:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_VAR_STATEMENT, (yyvsp[(2) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 153:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_EMPTY_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 154:

    {(yyval.fSynNode) = (yyvsp[(1) - (2)].fSynNode);;}
    break;

  case 155:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 156:

    {(yyval.fSynNode) = (yyvsp[(1) - (4)].fSynNode);;}
    break;

  case 157:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 158:

    { (yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 159:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_CONTINUE_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 160:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 161:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_CONTINUE_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 162:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_CONTINUE_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 163:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 164:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (5)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_CONTINUE_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 165:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_BREAK_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 166:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 167:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_BREAK_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 168:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_BREAK_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 169:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 170:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (5)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_BREAK_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 171:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_RETURN_STATEMENT, (yyvsp[(2) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 172:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 173:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_RETURN_STATEMENT, (yyvsp[(2) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 174:

    {
    jsFSyntaxNode *node, *child;
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(5) - (5)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_WITH_STATEMENT, (yyvsp[(3) - (5)].fSynNode), child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 175:

    {
    jsFSyntaxNode *node, *child;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    child = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(3) - (3)].fSynNode));
    if (!child) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_LABELLED_STATEMENT, child);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 176:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 177:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_THROW_STATEMENT, (yyvsp[(2) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 178:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 179:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_THROW_STATEMENT, (yyvsp[(2) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 180:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 181:

    {
    jsFSyntaxNode *node_block, *node_labelled_statement, *node_expression_statement;
    jsFSyntaxTokenIdentifier *token;

    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (5)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_expression_statement = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_STATEMENT, (yyvsp[(4) - (5)].fSynNode));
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
    (yyval.fSynNode) = node_block;
;}
    break;

  case 182:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_EMPTY_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 183:

    {jsFParser_AutoSemiIns(self);;}
    break;

  case 184:

    {
    jsFSyntaxNode *node;
    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), jsFSyntaxNode_TYPE_EMPTY_STATEMENT);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 185:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 186:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_STAREQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 187:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_SLASHEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 188:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_PERCENTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 189:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_PLUSEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 190:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_MINUSEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 191:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_LTLTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 192:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_GTGTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 193:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_GTGTGTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 194:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_AMPEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 195:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_HATEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 196:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_BAREQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 197:

    { (yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 198:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_ASSIGN_COND_EXPRESSION, (yyvsp[(1) - (5)].fSynNode), (yyvsp[(3) - (5)].fSynNode), (yyvsp[(5) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 199:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_EQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 200:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_STAREQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 201:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_SLASHEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 202:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_PERCENTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 203:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_PLUSEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 204:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_MINUSEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 205:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_LTLTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 206:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_GTGTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 207:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_GTGTGTEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 208:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_AMPEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 209:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_HATEQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 210:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_ASSIGN_BAREQ_EXPRESSION, (yyvsp[(1) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 211:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 212:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_ASSIGN_COND_EXPRESSION, (yyvsp[(1) - (5)].fSynNode), (yyvsp[(3) - (5)].fSynNode), (yyvsp[(5) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 213:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(4) - (5)].fPos), (yyvsp[(5) - (5)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	source_node->fLineNumber = yyval.fDebugParams.fLineNumber;
	source_node->fLinePos = yyval.fDebugParams.fLineCol;
	source_node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    source_node->fNodeValue = &source_token->b;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 214:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(4) - (6)].fPos), (yyvsp[(6) - (6)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	source_node->fLineNumber = yyval.fDebugParams.fLineNumber;
	source_node->fLinePos = yyval.fDebugParams.fLineCol;
	source_node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    source_node->fNodeValue = &source_token->b;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, (yyvsp[(5) - (6)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 215:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(5) - (6)].fPos), (yyvsp[(6) - (6)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	source_node->fLineNumber = yyval.fDebugParams.fLineNumber;
	source_node->fLinePos = yyval.fDebugParams.fLineCol;
	source_node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    source_node->fNodeValue = &source_token->b;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, (yyvsp[(3) - (6)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 216:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(5) - (7)].fPos), (yyvsp[(7) - (7)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	source_node->fLineNumber = yyval.fDebugParams.fLineNumber;
	source_node->fLinePos = yyval.fDebugParams.fLineCol;
	source_node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    source_node->fNodeValue = &source_token->b;
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, (yyvsp[(3) - (7)].fSynNode), (yyvsp[(6) - (7)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 217:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(5) - (6)].fPos), (yyvsp[(6) - (6)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	source_node->fLineNumber = yyval.fDebugParams.fLineNumber;
	source_node->fLinePos = yyval.fDebugParams.fLineCol;
	source_node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (6)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 218:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(5) - (7)].fPos), (yyvsp[(7) - (7)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	source_node->fLineNumber = yyval.fDebugParams.fLineNumber;
	source_node->fLinePos = yyval.fDebugParams.fLineCol;
	source_node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, (yyvsp[(6) - (7)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 219:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(6) - (7)].fPos), (yyvsp[(7) - (7)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	source_node->fLineNumber = yyval.fDebugParams.fLineNumber;
	source_node->fLinePos = yyval.fDebugParams.fLineCol;
	source_node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (7)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, (yyvsp[(4) - (7)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 220:

    {
    jsFSyntaxNode *node, *source_node;
    jsFSyntaxTokenIdentifier *token;
    jsFSyntaxTokenSourceCode *source_token;
    source_token = jsFSyntaxTree_NewTokenSourceCode(jsFParser_SyntaxTree(self), (yyvsp[(6) - (8)].fPos), (yyvsp[(8) - (8)].fPos));
    if (!source_token) {
        jsFParser_AbortWithMemoryError(self);
    }
    source_node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_SOURCECODE);
    if (!source_node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	source_node->fLineNumber = yyval.fDebugParams.fLineNumber;
	source_node->fLinePos = yyval.fDebugParams.fLineCol;
	source_node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    source_node->fNodeValue = &source_token->b;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(2) - (8)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode3(self, jsFSyntaxNode_TYPE_FUNC_EXPRESSION, (yyvsp[(4) - (8)].fSynNode), (yyvsp[(7) - (8)].fSynNode), source_node);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 221:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BRACKET_PROPERTY, (yyvsp[(1) - (4)].fSynNode), (yyvsp[(3) - (4)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 222:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(3) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_DOT_PROPERTY, (yyvsp[(1) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 223:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_NEW_EXPRESSION, (yyvsp[(2) - (3)].fSynNode), (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 224:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_THIS_KEYWORD);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 225:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (1)].fString)); /* TODO */
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_MEMBER_EXPRESSION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 226:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_NULL_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 227:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_TRUE_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 228:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_FALSE_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 229:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenNumber *token;
#ifdef STB_PATCHES_230
    sii_double d;
    SII_PEEK_DOUBLE(d, (yyvsp[(1) - (1)].fNumber));
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), d);
#else
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), (yyvsp[(1) - (1)].fNumber));
#endif
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_MEMBER_EXPRESSION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 230:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenString *token;
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), (yyvsp[(1) - (1)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_MEMBER_EXPRESSION);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 231:

    {if (!jsFParser_StartRegExp(self)){YYABORT;};}
    break;

  case 232:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenRegExp *token;
    token = jsFSyntaxTree_NewTokenRegExp(jsFParser_SyntaxTree(self), (yyvsp[(3) - (3)].fRegExp));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_REGEXP_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 233:

    {if (!jsFParser_StartRegExp(self)){YYABORT;};}
    break;

  case 234:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenRegExp *token;
    token = jsFSyntaxTree_NewTokenRegExp(jsFParser_SyntaxTree(self), (yyvsp[(3) - (3)].fRegExp));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_REGEXP_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 235:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 236:

    {(yyval.fSynNode) = (yyvsp[(2) - (3)].fSynNode);;}
    break;

  case 237:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL);
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 238:

    {(yyval.fSynNode) = (yyvsp[(2) - (4)].fSynNode);;}
    break;

  case 239:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(1) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 240:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenString *token;
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), (yyvsp[(1) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 241:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenNumber *token;
#ifdef STB_PATCHES_230
    sii_double d;
    SII_PEEK_DOUBLE(d, (yyvsp[(1) - (3)].fNumber));
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), d);
#else
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), (yyvsp[(1) - (3)].fNumber));
#endif
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, (yyvsp[(3) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 242:

    {
    jsFSyntaxNode *node, *node_list;
    node = (yyvsp[(1) - (1)].fSynNode);
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL, node);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node_list;
;}
    break;

  case 243:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(3) - (5)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (5)].fSynNode));
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, (yyvsp[(5) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 244:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenString *token;
    token = jsFSyntaxTree_NewTokenString(jsFParser_SyntaxTree(self), (yyvsp[(3) - (5)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (5)].fSynNode));
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, (yyvsp[(5) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 245:

    {
    jsFSyntaxNode *node, *node_list;
    jsFSyntaxTokenNumber *token;
#ifdef STB_PATCHES_230
    sii_double d;
    SII_PEEK_DOUBLE(d, (yyvsp[(3) - (5)].fNumber));
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), d);
#else
    token = jsFSyntaxTree_NewTokenNumber(jsFParser_SyntaxTree(self), (yyvsp[(3) - (5)].fNumber));
#endif
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (5)].fSynNode));
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP, (yyvsp[(5) - (5)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node_list;
;}
    break;

  case 246:

    {
    jsFSyntaxNode *node, *node_list;
    node = (yyvsp[(3) - (3)].fSynNode);
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, node);
    (yyval.fSynNode) = node_list;
;}
    break;

  case 247:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 248:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_NEW_EXPRESSION, (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 249:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_CALL_EXPRESSION, (yyvsp[(1) - (2)].fSynNode), (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 250:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_CALL_EXPRESSION, (yyvsp[(1) - (2)].fSynNode), (yyvsp[(2) - (2)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 251:

    {
    jsFSyntaxNode *node;
    node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_BRACKET_PROPERTY, (yyvsp[(1) - (4)].fSynNode), (yyvsp[(3) - (4)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node;
;}
    break;

  case 252:

    {
    jsFSyntaxNode *node;
    jsFSyntaxTokenIdentifier *token;
    token = jsFSyntaxTree_NewTokenIdentifier(jsFParser_SyntaxTree(self), (yyvsp[(3) - (3)].fString));
    if (!token) {
        jsFParser_AbortWithMemoryError(self);
    }
    node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_DOT_PROPERTY, (yyvsp[(1) - (3)].fSynNode));
    if (!node) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node->fLineNumber = yyval.fDebugParams.fLineNumber;
	node->fLinePos = yyval.fDebugParams.fLineCol;
	node->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    node->fNodeValue = &token->b;
    (yyval.fSynNode) = node;
;}
    break;

  case 253:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_ARGUMENT_LIST);
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node_list;
;}
    break;

  case 254:

    {(yyval.fSynNode) = (yyvsp[(2) - (3)].fSynNode);;}
    break;

  case 255:

    {
    jsFSyntaxNode *node_list;
    node_list = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_ARGUMENT_LIST, (yyvsp[(1) - (1)].fSynNode));
    if (!node_list) {
        jsFParser_AbortWithMemoryError(self);
    }
#ifdef SII_CONFIG_JS_DEBUG
	node_list->fLineNumber = yyval.fDebugParams.fLineNumber;
	node_list->fLinePos = yyval.fDebugParams.fLineCol;
	node_list->fScriptPix = self->fProgram->fThreadScriptPix;
#endif
    (yyval.fSynNode) = node_list;
;}
    break;

  case 256:

    {
    jsFSyntaxNode *node_list;
    node_list = sii_reint_cast(jsFSyntaxNode *, (yyvsp[(1) - (3)].fSynNode));
    jsFSyntaxTree_ChainChildren1(jsFParser_SyntaxTree(self), node_list, (yyvsp[(3) - (3)].fSynNode));
    (yyval.fSynNode) = node_list;
;}
    break;

  case 257:

    {(yyval.fSynNode) = (yyvsp[(1) - (1)].fSynNode);;}
    break;

  case 258:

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

    /* Allocate jsFParser and its accompanying jsFParserY */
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

    parsery = jsFParser_ParserY(self);
    jsFParserY_Initialize(parsery, self);

#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    self->fFunctionNestCount = 0;
    self->fFunctionSourceCodeBuffer = sii_nil; /* Allocated on demand. */
    self->fFunctionSourceCodeBufferCurrentLength = 0;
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

    parsery = jsFParser_ParserY(self);
    parsery->fState = jsFParserY_STATE_YYABORT;
    SII_VERIFY(jsFParserY_DoState(parsery, self)); /* YYABORT must be single step. */
    SII_ASSERT(parsery->fState == jsFParserY_STATE_ERROR);
}

void
jsFParser_Delete(jsFParser *self)
{
    jsFParserY *parsery;

    parsery = jsFParser_ParserY(self);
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
jsFParser_AppendText(jsFParser *self, sii_wchar *in_s, sii_int in_len)
{
    FString *fs;

    fs = FString_NewSS(in_s, in_len);
    if (!fs)
        return sii_false;
    if (!FSourceString_Append(&self->fScannerObject.fSourceStringObject, fs)) {
        FString_Delete(fs);
        return sii_false;
    }
    return sii_true;
}

void
jsFParser_SetDoubleToLVal(jsFParser *self, sii_double in_dbl)
{
#ifdef STB_PATCHES_230
	SII_POKE_DOUBLE(jsFParser_ParserY(self)->yylval.fNumber, in_dbl);
#else
    jsFParser_ParserY(self)->yylval.fNumber = in_dbl;
#endif
}

void
jsFParser_SetStringToLVal(jsFParser *self, jsFCellString *in_str)
{
    jsFParser_ParserY(self)->yylval.fString = in_str;
}

void
jsFParser_SetRegExpObjectToLVal(jsFParser *self, jsFCellObject *in_reobj)
{
    jsFParser_ParserY(self)->yylval.fRegExp = in_reobj;
}

void
jsFParser_SetErrorMessage(jsFParser *self, sii_int in_errmsgid)
{
    self->fProgram->fErrorMessageID = in_errmsgid;
}

void
jsFParser_SetErrorMessageS(jsFParser *self, sii_int in_errmsgid, jsFCellString *in_str)
{
    self->fProgram->fErrorMessageID = in_errmsgid;
    self->fProgram->fErrorInfo[0].fString = in_str;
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

    parsery = jsFParser_ParserY(self);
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
#endif
#ifdef SII_JS_PARSER_PRESERVE_PREVCHAR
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
            if (parsery->yychar == jsFParser_TOKEN_IDENTIFIER)
                self->fProgram->fErrorMessageID = SII_VCID_JSERRMSGID_SyntaxError_UnexpectedIdentifier;
            else if (ch == jsFScanner_EOF)
                self->fProgram->fErrorMessageID = SII_VCID_JSERRMSGID_SyntaxError_UnexpectedEndOfInput;
            else
                self->fProgram->fErrorMessageID = SII_VCID_JSERRMSGID_SyntaxError_UnexpectedToken;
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

sii_bool
jsFParser_NewGetSetFunctionNode(jsFParser *self, jsFCellString *in_getset, jsFSyntaxNode **out_node)
{
    jsFSyntaxNode *node;

    if (jsFCellString_EqualSS(in_getset, SII_VCNAM_JSPARSERID_get, SII_VCLEN_JSPARSERID_get)) {
        node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC);
    } else if (jsFCellString_EqualSS(in_getset, SII_VCNAM_JSPARSERID_set, SII_VCLEN_JSPARSERID_set)) {
        node = jsFParser_NewSyntaxTreeNode(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC);
    } else {
        *out_node = sii_nil;
        return sii_true; /* neither get nor set */
    }
    if (!node) {
        return sii_false;
    }
    
    *out_node = node;
    return sii_true;
}

sii_bool
jsFParser_NewGetSetFunctionNode1(jsFParser *self, jsFCellString *in_getset, jsFSyntaxNode *in_node, jsFSyntaxNode **out_node)
{
    jsFSyntaxNode *node;

    if (jsFCellString_EqualSS(in_getset, SII_VCNAM_JSPARSERID_get, SII_VCLEN_JSPARSERID_get)) {
        node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, in_node);
    } else if (jsFCellString_EqualSS(in_getset, SII_VCNAM_JSPARSERID_set, SII_VCLEN_JSPARSERID_set)) {
        node = jsFParser_NewSyntaxTreeChainedNode1(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, in_node);
    } else {
        *out_node = sii_nil;
        return sii_true; /* neither get nor set */
    }
    if (!node) {
        return sii_false;
    }
    
    *out_node = node;
    return sii_true;
}

sii_bool
jsFParser_NewGetSetFunctionNode2(jsFParser *self, jsFCellString *in_getset, jsFSyntaxNode *in_node1, jsFSyntaxNode *in_node2, jsFSyntaxNode **out_node)
{
    jsFSyntaxNode *node;

    if (jsFCellString_EqualSS(in_getset, SII_VCNAM_JSPARSERID_get, SII_VCLEN_JSPARSERID_get)) {
        node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC, in_node1, in_node2);
    } else if (jsFCellString_EqualSS(in_getset, SII_VCNAM_JSPARSERID_set, SII_VCLEN_JSPARSERID_set)) {
        node = jsFParser_NewSyntaxTreeChainedNode2(self, jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC, in_node1, in_node2);
    } else {
        *out_node = sii_nil;
        return sii_true; /* neither get nor set */
    }
    if (!node) {
        return sii_false;
    }
    
    *out_node = node;
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG
jsFSyntaxNode *
jsFParser_NewSyntaxTreeNode(jsFParser *self, jsFSyntaxNode_EType in_type)
{
    jsFSyntaxNode *node;

    node = jsFSyntaxTree_NewNode(jsFParser_SyntaxTree(self), in_type);
    if (!node)
        return sii_nil;
#ifdef SLIM_CONFIG_LOOM_DEBUG
    node->fLineNumber = self->fScannerObject.fLineNumber;
    node->fLinePos = self->fScannerObject.fLinePos;
#endif /* SLIM_CONFIG_LOOM_DEBUG */
    return node;
}

jsFSyntaxNode *
jsFParser_NewSyntaxTreeChainedNode1(jsFParser *self, jsFSyntaxNode_EType in_type, jsFSyntaxNode *in_child_1)
{
    jsFSyntaxNode *node;

    node = jsFSyntaxTree_NewChainedNode1(jsFParser_SyntaxTree(self), in_type, in_child_1);
    if (!node)
        return sii_nil;
#ifdef SLIM_CONFIG_LOOM_DEBUG
    node->fLineNumber = self->fScannerObject.fLineNumber;
    node->fLinePos = self->fScannerObject.fLinePos;
#endif /* SLIM_CONFIG_LOOM_DEBUG */
    return node;
}

jsFSyntaxNode *
jsFParser_NewSyntaxTreeChainedNode2(jsFParser *self, jsFSyntaxNode_EType in_type, jsFSyntaxNode *in_child_1, jsFSyntaxNode *in_child_2)
{
    jsFSyntaxNode *node;

    node = jsFSyntaxTree_NewChainedNode2(jsFParser_SyntaxTree(self), in_type, in_child_1, in_child_2);
    if (!node)
        return sii_nil;
#ifdef SLIM_CONFIG_LOOM_DEBUG
    node->fLineNumber = self->fScannerObject.fLineNumber;
    node->fLinePos = self->fScannerObject.fLinePos;
#endif /* SLIM_CONFIG_LOOM_DEBUG */
    return node;
}

jsFSyntaxNode *
jsFParser_NewSyntaxTreeChainedNode3(jsFParser *self, jsFSyntaxNode_EType in_type, jsFSyntaxNode *in_child_1, jsFSyntaxNode *in_child_2, jsFSyntaxNode *in_child_3)
{
    jsFSyntaxNode *node;

    node = jsFSyntaxTree_NewChainedNode3(jsFParser_SyntaxTree(self), in_type, in_child_1, in_child_2, in_child_3);
    if (!node)
        return sii_nil;
#ifdef SLIM_CONFIG_LOOM_DEBUG
    node->fLineNumber = self->fScannerObject.fLineNumber;
    node->fLinePos = self->fScannerObject.fLinePos;
#endif /* SLIM_CONFIG_LOOM_DEBUG */
    return node;
}

jsFSyntaxNode *
jsFParser_NewSyntaxTreeChainedNode4(jsFParser *self, jsFSyntaxNode_EType in_type, jsFSyntaxNode *in_child_1, jsFSyntaxNode *in_child_2, jsFSyntaxNode *in_child_3, jsFSyntaxNode *in_child_4)
{
    jsFSyntaxNode *node;

    node = jsFSyntaxTree_NewChainedNode4(jsFParser_SyntaxTree(self), in_type, in_child_1, in_child_2, in_child_3, in_child_4);
    if (!node)
        return sii_nil;
#ifdef SLIM_CONFIG_LOOM_DEBUG
    node->fLineNumber = self->fScannerObject.fLineNumber;
    node->fLinePos = self->fScannerObject.fLinePos;
#endif /* SLIM_CONFIG_LOOM_DEBUG */
    return node;
}
#endif







void
yyerror(void *self, char const *error)
{
}


