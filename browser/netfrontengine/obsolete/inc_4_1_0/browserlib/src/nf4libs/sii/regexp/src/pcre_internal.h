/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD. All rights reserved.
 *
 * This is a derivative work of the original copyrighted work of
 * University of Cambridge, the copyright of which is reserved
 * by University of Cambridge.
 *
 */

/*************************************************
*      Perl-Compatible Regular Expressions       *
*************************************************/


/* PCRE is a library of functions to support regular expressions whose syntax
and semantics are as close as possible to those of the Perl 5 language.

                       Written by Philip Hazel
           Copyright (c) 1997-2008 University of Cambridge

-----------------------------------------------------------------------------
Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice,
      this list of conditions and the following disclaimer.

    * Redistributions in binary form must reproduce the above copyright
      notice, this list of conditions and the following disclaimer in the
      documentation and/or other materials provided with the distribution.

    * Neither the name of the University of Cambridge nor the names of its
      contributors may be used to endorse or promote products derived from
      this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
-----------------------------------------------------------------------------
*/

/* This header contains definitions that are shared between the different
modules, but which are not relevant to the exported API. This includes some
functions whose names all begin with "pcre_". */

#ifndef SII_PCRE_INTERNAL_H
#define SII_PCRE_INTERNAL_H

/* The original PCRE version information. */

#define PCRE_MAJOR          7
#define PCRE_MINOR          6
#define PCRE_PRERELEASE
#define PCRE_DATE           2008-01-28

SII_BEGIN_C_LINKAGE

#define FPCRE_DPRINTF(p) /* Nothing */

/* PCRE keeps offsets in its compiled code as 2-byte quantities (always stored
in big-endian order) by default. These are used, for example, to link from the
start of a subpattern to its alternatives and its end. The use of 2 bytes per
offset limits the size of the compiled regex to around 64K, which is big enough
for almost everybody. However, I received a request for an even bigger limit.
For this reason, and also to make the code easier to maintain, the storing and
loading of offsets from the byte string is now handled by the macros that are
defined here. */

#if FPCRE_LINK_SIZE == 2

#define FPCRE_PUT(a,n,d) \
    ((a)[(n)] = (sii_byte)((d) >> 8));\
    ((a)[(n)+1] = (sii_byte)((d) & 0xff))

#define FPCRE_GET(a,n) \
    (((a)[(n)] << 8) | (a)[(n)+1])

#define FPCRE_MAX_PATTERN_SIZE (1 << 16)

#elif FPCRE_LINK_SIZE == 3

#define FPCRE_PUT(a,n,d) \
    ((a)[(n)] = (sii_byte)((d) >> 16));\
    ((a)[(n)+1] = (sii_byte)((d) >> 8));\
    ((a)[(n)+2] = (sii_byte)((d) & 0xff))

#define FPCRE_GET(a,n) \
    (((a)[(n)] << 16) | ((a)[(n)+1] << 8) | (a)[(n)+2])

#define FPCRE_MAX_PATTERN_SIZE (1 << 24)

#elif FPCRE_LINK_SIZE == 4

#define FPCRE_PUT(a,n,d) \
    ((a)[(n)] = (sii_byte)((d) >> 24));\
    ((a)[(n)+1] = (sii_byte)((d) >> 16));\
    ((a)[(n)+2] = (sii_byte)((d) >> 8));\
    ((a)[(n)+3] = (sii_byte)((d) & 0xff))

#define FPCRE_GET(a,n) \
    (((a)[(n)] << 24) | ((a)[(n)+1] << 16) | ((a)[(n)+2] << 8) | (a)[(n)+3])

#define FPCRE_MAX_PATTERN_SIZE (1 << 30)   /* Keep it positive */

#else
#error FPCRE_LINK_SIZE must be either 2, 3, or 4
#endif

#define FPCRE_PUTINC(a,n,d)   FPCRE_PUT((a),(n),(d)); (a) += FPCRE_LINK_SIZE

/* PCRE uses some other 2-byte quantities that do not change when the size of
offsets changes. There are used for repeat counts and for other things such as
capturing parenthesis numbers in back references. */

#define FPCRE_PUT2(a,n,d) \
    (a)[(n)] = (sii_byte)((d) >> 8);\
    (a)[(n)+1] = (sii_byte)((d) & 0xff)

#define FPCRE_GET2(a,n) \
    (((a)[(n)] << 8) | (a)[(n)+1])

#define FPCRE_PUT2INC(a,n,d) FPCRE_PUT2((a),(n),(d)); (a) += 2

/* Private flags containing information about the compiled regex. */

#define FPCRE_PRIVATE_FLAG_HASSTEPSTONE  0x0001

/* Escape items that are just an encoding of a particular data value. */

#define FPCRE_ESC_f '\f'
#define FPCRE_ESC_n '\n'
#define FPCRE_ESC_r '\r'
#define FPCRE_ESC_v '\v'
#define FPCRE_ESC_t '\t'

/* Flag bits and data types for the extended class (OP_XCLASS). */

#define FPCRE_XCL_FLAG_NOT    0x01    /* Flag: this is a negative class */
#define FPCRE_XCL_FLAG_MAP    0x02    /* Flag: a 16-byte map is present */

#define FPCRE_XCL_TYPE_END       0    /* Marks end of individual items */
#define FPCRE_XCL_TYPE_SINGLE    1    /* Single item (one char) follows */
#define FPCRE_XCL_TYPE_RANGE     2    /* A range (two chars) follows */

/* Define compile-time and exec-time options */

#define FPCRE_PUBLIC_COMPILE_OPTIONS \
    (FRegExp_FLAG_CASELESS|FRegExp_FLAG_MULTILINE|FRegExp_FLAG_DOTALL|FRegExp_FLAG_EXTENDED|FRegExp_FLAG_ANCHORED)
#define FPCRE_PUBLIC_EXEC_OPTIONS (FRegExp_FLAG_ANCHORED)

/* These are escaped items that aren't just an encoding of a particular data
value such as \n. They must have non-zero values, as check_escape() returns
their negation. Also, they must appear in the same order as in the opcode
definitions below, up to FPCRE_ESC_dum1. There's a FPCRE_ESC_dot for OP_ANY because it
corresponds to "." rather than an escape sequence. The final one must be
FPCRE_ESC_REF as subsequent values are used for backreferences (\1, \2, \3, etc).
There are two tests in the code for an escape greater than FPCRE_ESC_b and less than
FPCRE_ESC_dum1 to detect the types that may be repeated. These are the types that
consume characters. If any new escapes are put in between that don't consume a
character, that code will have to change. */

enum {
    FPCRE_ESC_B = 1, FPCRE_ESC_b,
    FPCRE_ESC_D, FPCRE_ESC_d,
    FPCRE_ESC_S, FPCRE_ESC_s,
    FPCRE_ESC_W, FPCRE_ESC_w,
    FPCRE_ESC_dot,
    FPCRE_ESC_dum1,
    FPCRE_ESC_REF
};

/* Opcode table: Starting from 1 (i.e. after FPCRE_OP_END), the values up to
FPCRE_OP_EOD must correspond in order to the list of escapes immediately above.

*** NOTE NOTE NOTE *** Whenever this list is updated, the two macro definitions
that follow must also be updated to match. */

enum {
    FPCRE_OP_END,                /*  0 End of pattern */

    /* Values corresponding to backslashed metacharacters */

    FPCRE_OP_NOT_WORD_BOUNDARY,  /*  1 \B */
    FPCRE_OP_WORD_BOUNDARY,      /*  2 \b */
    FPCRE_OP_NOT_DIGIT,          /*  3 \D */
    FPCRE_OP_DIGIT,              /*  4 \d */
    FPCRE_OP_NOT_WHITESPACE,     /*  5 \S */
    FPCRE_OP_WHITESPACE,         /*  6 \s */
    FPCRE_OP_NOT_WORDCHAR,       /*  7 \W */
    FPCRE_OP_WORDCHAR,           /*  8 \w */
    FPCRE_OP_ANY,                /*  9 Match any character */

    FPCRE_OP_CIRC,           /* 10 Start of line - varies with multiline switch */
    FPCRE_OP_DOLL,           /* 11 End of line - varies with multiline switch */
    FPCRE_OP_CHAR,           /* 12 Match one character, casefully */
    FPCRE_OP_CHARNC,         /* 13 Match one character, caselessly */
    FPCRE_OP_NOT,            /* 14 Match one character, not the following one */

    FPCRE_OP_STAR,           /* 15 The maximizing and minimizing versions of */
    FPCRE_OP_MINSTAR,        /* 16 these six opcodes must come in pairs, with */
    FPCRE_OP_PLUS,           /* 17 the minimizing one second. */
    FPCRE_OP_MINPLUS,        /* 18 This first set applies to single characters.*/
    FPCRE_OP_QUERY,          /* 19 */
    FPCRE_OP_MINQUERY,       /* 20 */

    FPCRE_OP_UPTO,           /* 21 From 0 to n matches */
    FPCRE_OP_MINUPTO,        /* 22 */
    FPCRE_OP_EXACT,          /* 23 Exactly n matches */

    FPCRE_OP_POSSTAR,        /* 24 Possessified star */
    FPCRE_OP_POSPLUS,        /* 25 Possessified plus */
    FPCRE_OP_POSQUERY,       /* 26 Posesssified query */
    FPCRE_OP_POSUPTO,        /* 27 Possessified upto */

    FPCRE_OP_NOTSTAR,        /* 28 The maximizing and minimizing versions of */
    FPCRE_OP_NOTMINSTAR,     /* 29 these six opcodes must come in pairs, with */
    FPCRE_OP_NOTPLUS,        /* 30 the minimizing one second. They must be in */
    FPCRE_OP_NOTMINPLUS,     /* 31 exactly the same order as those above. */
    FPCRE_OP_NOTQUERY,       /* 32 This set applies to "not" single characters. */
    FPCRE_OP_NOTMINQUERY,    /* 33 */

    FPCRE_OP_NOTUPTO,        /* 34 From 0 to n matches */
    FPCRE_OP_NOTMINUPTO,     /* 35 */
    FPCRE_OP_NOTEXACT,       /* 36 Exactly n matches */

    FPCRE_OP_NOTPOSSTAR,     /* 37 Possessified versions */
    FPCRE_OP_NOTPOSPLUS,     /* 38 */
    FPCRE_OP_NOTPOSQUERY,    /* 39 */
    FPCRE_OP_NOTPOSUPTO,     /* 40 */

    FPCRE_OP_TYPESTAR,       /* 41 The maximizing and minimizing versions of */
    FPCRE_OP_TYPEMINSTAR,    /* 42 these six opcodes must come in pairs, with */
    FPCRE_OP_TYPEPLUS,       /* 43 the minimizing one second. These codes must */
    FPCRE_OP_TYPEMINPLUS,    /* 44 be in exactly the same order as those above. */
    FPCRE_OP_TYPEQUERY,      /* 45 This set applies to character types such as \d */
    FPCRE_OP_TYPEMINQUERY,   /* 46 */

    FPCRE_OP_TYPEUPTO,       /* 47 From 0 to n matches */
    FPCRE_OP_TYPEMINUPTO,    /* 48 */
    FPCRE_OP_TYPEEXACT,      /* 49 Exactly n matches */

    FPCRE_OP_TYPEPOSSTAR,    /* 50 Possessified versions */
    FPCRE_OP_TYPEPOSPLUS,    /* 51 */
    FPCRE_OP_TYPEPOSQUERY,   /* 52 */
    FPCRE_OP_TYPEPOSUPTO,    /* 53 */

    FPCRE_OP_CRSTAR,         /* 54 The maximizing and minimizing versions of */
    FPCRE_OP_CRMINSTAR,      /* 55 all these opcodes must come in pairs, with */
    FPCRE_OP_CRPLUS,         /* 56 the minimizing one second. These codes must */
    FPCRE_OP_CRMINPLUS,      /* 57 be in exactly the same order as those above. */
    FPCRE_OP_CRQUERY,        /* 58 These are for character classes and back refs */
    FPCRE_OP_CRMINQUERY,     /* 59 */
    FPCRE_OP_CRRANGE,        /* 60 These are different to the three sets above. */
    FPCRE_OP_CRMINRANGE,     /* 61 */

    FPCRE_OP_CLASS,          /* 62 Match a character class, chars < 128 only */
    FPCRE_OP_NCLASS,         /* 63 Same, but the bitmap was created from a negative class */

    FPCRE_OP_XCLASS,         /* 64 Extended class for handling chars >= 128 within the
                             class. This does both positive and negative. */

    FPCRE_OP_REF,            /* 65 Match a back reference */

    FPCRE_OP_ALT,            /* 66 Start of alternation */

    FPCRE_OP_KET,            /* 67 End of group that doesn't have an unbounded repeat */
    FPCRE_OP_KETRMAX,        /* 68 These two must remain together and in this */
    FPCRE_OP_KETRMIN,        /* 69 order. They are for groups the repeat for ever. */

    /* These three must follow the previous three, in the same order. There's a
    check for >= SKET to distinguish the three sets. */

    FPCRE_OP_SKET,           /* 70 End of group that doesn't have an unbounded repeat, check empty */
    FPCRE_OP_SKETRMAX,       /* 71 These two must remain together and in this */
    FPCRE_OP_SKETRMIN,       /* 72 order. They are for groups the repeat for ever. check empty */

    /* The assertions must come before BRA and CBRA.*/

    FPCRE_OP_ASSERT,         /* 73 Positive lookahead */
    FPCRE_OP_ASSERT_NOT,     /* 74 Negative lookahead */

    /* BRA and CBRA must come after the assertions, with BRA first,
    as there's a test for >= BRA for a subpattern that isn't an assertion. */

    FPCRE_OP_BRA,            /* 75 Start of non-capturing bracket */
    FPCRE_OP_CBRA,           /* 76 Start of capturing bracket */

    /* These two must follow the previous two, in the same order. */

    FPCRE_OP_SBRA,           /* 77 Start of non-capturing bracket, check empty  */
    FPCRE_OP_SCBRA,          /* 78 Start of capturing bracket, check empty */

    /* These four must follow the previous four, in the same order. There's a
    check for >= RBRA to distinguish the four sets. */

    FPCRE_OP_RBRA,           /* 79 Start of non-capturing bracket, repeat group */
    FPCRE_OP_RCBRA,          /* 80 Start of capturing bracket, repeat group */
    FPCRE_OP_RSBRA,          /* 81 Start of non-capturing bracket, check empty, repeat group */
    FPCRE_OP_RSCBRA,         /* 82 Start of capturing bracket, check empty, repeat group */

    FPCRE_OP_BRAZERO,        /* 83 These two must remain together and in this */
    FPCRE_OP_BRAMINZERO,     /* 84 order. */

    /* These are forced failure verbs */

    FPCRE_OP_FAIL           /* 85 */
#ifndef STB_PATCHES_ST20
,
#endif /* STB_PATCHES_ST20 */
};

/* This macro defines the length of fixed length operations in the compiled
regex. The lengths are used when searching for specific things. We use a macro
so that it can be defined close to the definitions of the opcodes themselves.

As things have been extended, some of these are no longer fixed lenths, but are
minima instead. For example, the length of a single-character repeat may vary
in defined SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR. The code that uses this
table must know about such things. */

#define FPCRE_OP_LENGTHS \
    1,                             /* End                            */ \
    1, 1,                          /* \B, \b                         */ \
    1, 1, 1, 1, 1, 1,              /* \D, \d, \S, \s, \W, \w         */ \
    1,                             /* Any                            */ \
    1, 1,                          /* ^, $                           */ \
    3,                             /* Char  - the minimum length     */ \
    3,                             /* Charnc  - the minimum length   */ \
    2,                             /* not                            */ \
    /* Positive single-char repeats - the minimum length             */ \
    3, 3, 3, 3, 3, 3,              /* *, *?, +, +?, ?, ??            */ \
    5, 5, 5,                       /* upto, minupto, exact           */ \
    3, 3, 3, 5,                    /* *+, ++, ?+, upto+              */ \
    /* Negative single-char repeats - only for chars < 128           */ \
    2, 2, 2, 2, 2, 2,              /* NOT *, *?, +, +?, ?, ??        */ \
    4, 4, 4,                       /* NOT upto, minupto, exact       */ \
    2, 2, 2, 4,                    /* Possessive *, +, ?, upto       */ \
    /* Positive type repeats                                         */ \
    2, 2, 2, 2, 2, 2,              /* Type *, *?, +, +?, ?, ??       */ \
    4, 4, 4,                       /* Type upto, minupto, exact      */ \
    2, 2, 2, 4,                    /* Possessive *+, ++, ?+, upto+   */ \
    /* Character class & ref repeats                                 */ \
    1, 1, 1, 1, 1, 1,              /* *, *?, +, +?, ?, ??            */ \
    5, 5,                          /* CRRANGE, CRMINRANGE            */ \
    16 + 1,                        /* CLASS                          */ \
    16 + 1,                        /* NCLASS                         */ \
    0,                             /* XCLASS - variable length       */ \
    3,                             /* REF                            */ \
    1 + FPCRE_LINK_SIZE,           /* Alt                            */ \
    1 + FPCRE_LINK_SIZE,           /* Ket                            */ \
    1 + FPCRE_LINK_SIZE,           /* KetRmax                        */ \
    1 + FPCRE_LINK_SIZE,           /* KetRmin                        */ \
    1 + FPCRE_LINK_SIZE,           /* SKet                           */ \
    1 + FPCRE_LINK_SIZE,           /* SKetRmax                       */ \
    1 + FPCRE_LINK_SIZE,           /* SKetRmin                       */ \
    5 + FPCRE_LINK_SIZE,           /* Assert                         */ \
    5 + FPCRE_LINK_SIZE,           /* Assert not                     */ \
    5 + FPCRE_LINK_SIZE,           /* BRA                            */ \
    5 + FPCRE_LINK_SIZE,           /* CBRA                           */ \
    5 + FPCRE_LINK_SIZE,           /* SBRA                           */ \
    5 + FPCRE_LINK_SIZE,           /* SCBRA                          */ \
    5 + FPCRE_LINK_SIZE,           /* RBRA                           */ \
    5 + FPCRE_LINK_SIZE,           /* RCBRA                          */ \
    5 + FPCRE_LINK_SIZE,           /* RSBRA                          */ \
    5 + FPCRE_LINK_SIZE,           /* RSCBRA                         */ \
    1, 1,                          /* BRAZERO, BRAMINZERO            */ \
    1                              /* FAIL                           */

/* The real format of the start of the pcre block; the index of the
code vector run on as long as necessary after the end. */

/* [0]: strat offset , [1]: end offset , [2]: working offset , [3]: captured state for repeat */
#define FPCRE_VECTOR_ITEMS 4

typedef struct FPCRE_ FPCRE;
struct FPCRE_ {
    FRegExp fBase;
    sii_int fOptions;            /* Public options */
    sii_int fPrivateFlags;       /* Private flags */
    sii_int fTopBracket;
    sii_int fTopBackref;
    sii_int fMatchedLastIndex;
    sii_int fCodeStartOffset;
    sii_byte fStepStoneBitmap[16];
    sii_int fVectorArray[FPCRE_VECTOR_ITEMS];     /* Must be tail because it's variable length */
};

/* Structure for passing "static" information around between the functions
doing the compiling, so that they are thread-safe. */

typedef struct FPCRECompileData_ FPCRECompileData;
struct FPCRECompileData_ {
    FBag *fBag;
    sii_int fCaputeringParentheses;/* Number of capturing parenthesis in pattern */
    sii_int fBraCount;             /* Count of capturing parens as we compile */
    sii_int fCompileCallDepth;     /* As it says */
    sii_int fTopBackref;           /* Maximum back reference */
    sii_int fOptions;              /* Options */
    sii_byte *fStartWorkspace;     /* The start of working space */
    sii_wchar *fEndPattern;        /* The end of the pattern */
    sii_word fBackRefMap;          /* Bitmap of low back refs */
};

/* Structure for building a chain of data for holding the values of the subject
pointer at the start of each subpattern, so as to detect when an empty string
has been matched by a subpattern - to break infinite loops. */

typedef struct FPCRESubjectPtrBlock_ FPCRESubjectPtrBlock;
struct FPCRESubjectPtrBlock_ {
    FPCRESubjectPtrBlock *fPrev;
    sii_wchar *fSavedSubjectPtr;
};

/* Structure for passing "static" information around between the functions
doing traditional NFA matching, so that they are thread-safe. */

typedef struct FPCREMatchData_ FPCREMatchData;
struct FPCREMatchData_ {
    FBag *fBag;
    sii_int fMatchCallCount;         /* As it says */
    sii_int fMatchCallDepth;         /* As it says */
    sii_int *fOffsetVector;          /* Offset vector */
    sii_byte *fStartCode;            /* For use when recursing */
    sii_wchar *fStartSubject;        /* Start of the subject string */
    sii_wchar *fEndSubject;          /* End of the subject string */
    sii_wchar *fStartMatchPtr;       /* Start of matched string */
    sii_wchar *fEndMatchPtr;         /* Subject position at end match */
    sii_int fEndOffsetTop;           /* Highwater mark at end of match */
    sii_int fOptions;                /* options */
};

/* Internal shared data tables. These are tables that are used by more than one
of the exported public functions. They have to be "external" in the C sense,
but are not part of the PCRE public API. The data for these tables is in the
pcre_util.c module. */

extern SII_ROM sii_byte cFPCRE_OPLengths[];


/* The following defines handles UTF-16 character for sii_byte pointer.
These are used for a character in PCRE compiled code. */

/* Put a const character, and advancing a pointer. c must be less than 0x10000. */
#define FPCRE_BCHAR_CONST_PUT_FORWARD(c, p) {*(p)++ = (c) >> 8; *(p)++ = (c) & 0xff;}

#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
/* Get a character. */
#define FPCRE_BCHAR_GET(c, p) \
{\
    (c) = *(p);\
    if (0xd8 <= (c) && (c) <= 0xdb) {\
        (c) = ((((c) << 8) + *((p) + 1)) - 0xd7c0) << 10;\
        (c) += (*((p) + 2) & 0x03) << 8;\
        (c) += *((p) + 3);\
    } else {\
        (c) = ((c) << 8) + *((p) + 1);\
    }\
}
/* Get a character, and advancing a pointer. */
#define FPCRE_BCHAR_GET_FORWARD(c, p) \
{\
    (c) = *((p)++);\
    if (0xd8 <= (c) && (c) <= 0xdb) {\
        (c) = ((((c) << 8) + *((p)++)) - 0xd7c0) << 10;\
        (c) += (*((p)++) & 0x03) << 8;\
        (c) += *((p)++);\
    } else {\
        (c) = ((c) << 8) + *((p)++);\
    }\
}
/* Back a pointer, get a character, and advance a pointer. */
#define BCHAR_BACKWARD_GET_FORWARD(c, p) \
{\
    (c) = *((p) - 2);\
    if (((c) & 0xfc) == 0xdc) {\
        (c) = ((((*((p) - 4) << 8) + *((p) - 3)) - 0xd7c0) << 10) + ((((c) << 8) + *((p) - 1)) & 0x03ff);\
    } else {\
        (c) = ((c) << 8) + *((p) - 1);\
    }\
}
/* Get length of a character. */
#define FPCRE_BCHAR_LEN(p, len) \
{\
    (len) = (*(p) & 0xfc) != 0xd8 ? 2 : 4;\
}
/* Put a character, and advancing a pointer. */
#define FPCRE_BCHAR_PUT_FORWARD(c, p) \
{\
    if ((c) > 0xffff) {\
        *(p)++ = (sii_byte)((((c) >> 10) + 0xd7c0) >> 8);\
        *(p)++ = (sii_byte)((((c) >> 10) + 0xd7c0) & 0xff);\
        *(p)++ = (sii_byte)((((c) & 0x03ff) + 0xdc00) >> 8);\
        *(p)++ = (sii_byte)((((c) & 0x03ff) + 0xdc00) & 0xff);\
    } else {\
        *(p)++ = (sii_byte)((c) >> 8);\
        *(p)++ = (sii_byte)((c) & 0xff);\
    }\
}
#else
/* Get a character. */
#define FPCRE_BCHAR_GET(c, p) {(c) = (*(p) << 8); (c) += *((p) + 1);}
/* Get a character, advancing a pointer. */
#define FPCRE_BCHAR_GET_FORWARD(c, p) {(c) = (*((p)++) << 8); (c) += *((p)++);}
/* Back a pointer, get a character, and advance a pointer. */
#define BCHAR_BACKWARD_GET_FORWARD(c, p) {(c) = (*((p) - 2) << 8) + *((p) - 1);}
/* Get length of a character. */
#define FPCRE_BCHAR_LEN(p, len) {(len) = 2;}
/* Put a character, and advancing a pointer. */
#define FPCRE_BCHAR_PUT_FORWARD(c, p) {*(p)++ = (sii_byte)((c) >> 8); *(p)++ = (sii_byte)((c) & 0xff);}
#endif

/* Convenience macros */

#define FPCRE_IS_CASELESS(p)  (sii_bool)((p)->fOptions & FRegExp_FLAG_CASELESS)
#define FPCRE_IS_MULTILINE(p) (sii_bool)((p)->fOptions & FRegExp_FLAG_MULTILINE)
#define FPCRE_IS_DOTALL(p)    (sii_bool)((p)->fOptions & FRegExp_FLAG_DOTALL)
#define FPCRE_IS_EXTENDED(p)  (sii_bool)((p)->fOptions & FRegExp_FLAG_EXTENDED)
#define FPCRE_IS_ANCHORED(p)  (sii_bool)((p)->fOptions & FRegExp_FLAG_ANCHORED)

SII_END_C_LINKAGE

#endif
