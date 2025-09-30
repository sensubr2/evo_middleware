/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/jsre.h>

/*                                   */
/* Virtual functions table of FJSRE */
/*                                   */

/* For virtual machine's execution */
static void FJSREVM_Delete(FJSRE *self_);
static sii_int FJSREVM_Exec(FJSRE *self_, sii_wchar *in_subject, sii_int in_chars, sii_int in_offset);
static sii_bool FJSREVM_MatchedOffset(FJSRE *self_, sii_int in_index, sii_int *out_head, sii_int *out_tail);
static sii_int FJSREVM_MaxOffsets(FJSRE *self_);
SII_PRIVATE SII_ROM FJSREVTable cFJSREVM_VTable = {
    FJSREVM_Delete,
    FJSREVM_Exec,
    FJSREVM_MaxOffsets,
    FJSREVM_MatchedOffset,
};


/*                      */
/* Configuration stuffs */
/*                      */

#define FJSRE_BYTECODE_BUFFER_RESERVE_SIZE          32 /* Must be 0 and above. */
#define FJSRE_BYTECODE_ASCII_STRING_MAX_LENGTH     127 /* Must be 1 and above. */

#define FJSREVMMatchState_LIMIT_OF_CALLING_MATCH 1000000 /* The execution limit number of FJSREVMMatchState_CALL() in a calling of FJSREVM_EXEC(). */
#define FJSREVMMatchState_LIMIT_OF_CALLING_DEPTH   10000 /* Note; Only a value less than FJSREVM_LIMIT_OF_CALLING_MATCH has a meaning. */


/*               */
/* Common stuffs */
/*               */

#define FJSRE_NEVER_REACH_HERE                          SII_ASSERT_MSG(sii_false, "Never reach here !!!")

#define FJSRE_WCHAR_GET(p)                              (*(p))
#define FJSRE_WCHAR_GET_FORWARD(p)                      (*((p)++))
#define FJSRE_WCHAR_BACKWARD_GET(p)                     (*(--(p)))
#define FJSRE_WCHAR_BACKWARD_GET_FORWARD(p)             (*((p)-1))
#define FJSRE_WCHAR_FORWARD(p)                          (void)((p)++)
#define FJSRE_WCHAR_BACKWARD(p)                         (void)((p)--)

#define FJSRE_BITMAP_SET_BIT(p,c)                       (void)((p)[(c)>>3]=sii_reint_cast(sii_byte,(p)[(c)>>3]|(1<<((c)&7))))
#define FJSRE_BITMAP_HIT_BIT(p,c)                       (sii_bool)((p)[(c)>>3]&(1<<((c)&7)))

#define FJSRE_BYTECODE_SET_2BYTES(p,r,n)                (void)((p)[(r)]=(sii_byte)((n)>>8),(p)[(r)+1]=(sii_byte)((n)&0xff))
#define FJSRE_BYTECODE_GET_2BYTES(p,r)                  (((p)[(r)]<<8)|(p)[(r)+1])

#define FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE             2
#define FJSRE_BYTECODE_BRANCH_RELATIVE_LIMIT            ((1<<(FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE*8))-1)
#define FJSRE_BYTECODE_SET_BRANCH_RELATIVE(p,n)         FJSRE_BYTECODE_SET_2BYTES(p,1,n)
#define FJSRE_BYTECODE_GET_BRANCH_RELATIVE(p)           FJSRE_BYTECODE_GET_2BYTES(p,1)

#define FJSRE_BYTECODE_CAPTURE_INDEX_SIZE               2
#define FJSRE_BYTECODE_CAPTURE_INDEX_LIMIT              ((1 << (FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE * 8)) - 1)
#define FJSRE_BYTECODE_SET_HEAD_CAPTURE_INDEX(p,n)      FJSRE_BYTECODE_SET_2BYTES(p,1+FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE,n)
#define FJSRE_BYTECODE_GET_HEAD_CAPTURE_INDEX(p)        FJSRE_BYTECODE_GET_2BYTES(p,1+FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE)
#define FJSRE_BYTECODE_SET_TAIL_CAPTURE_INDEX(p,n)      FJSRE_BYTECODE_SET_2BYTES(p,1+FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE*2,n)
#define FJSRE_BYTECODE_GET_TAIL_CAPTURE_INDEX(p)        FJSRE_BYTECODE_GET_2BYTES(p,1+FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE*2)

#define FJSRE_BYTECODE_SET_REFERENCE_INDEX(p,n)         FJSRE_BYTECODE_SET_2BYTES(p,1,n)
#define FJSRE_BYTECODE_GET_REFERENCE_INDEX(p)           FJSRE_BYTECODE_GET_2BYTES(p,1)

#define FJSRE_BYTECODE_QUANTIFIER_SIZE                  2
#define FJSRE_BYTECODE_QUANTIFIER_LIMIT                 ((1<<(FJSRE_BYTECODE_QUANTIFIER_SIZE*8))-1)
#define FJSRE_BYTECODE_SET_QUANTIFIER_MIN(p,n)          FJSRE_BYTECODE_SET_2BYTES(p,1,n)
#define FJSRE_BYTECODE_GET_QUANTIFIER_MIN(p)            FJSRE_BYTECODE_GET_2BYTES(p,1)
#define FJSRE_BYTECODE_SET_QUANTIFIER_MAX(p,n)          FJSRE_BYTECODE_SET_2BYTES(p,1+FJSRE_BYTECODE_QUANTIFIER_SIZE,n)
#define FJSRE_BYTECODE_GET_QUANTIFIER_MAX(p)            FJSRE_BYTECODE_GET_2BYTES(p,1+FJSRE_BYTECODE_QUANTIFIER_SIZE)

#define FJSRE_BYTECODE_CHAR_SIZE                        2
#define FJSRE_BYTECODE_CHAR_LIMIT                       ((1<<(FJSRE_BYTECODE_CHAR_SIZE*8))-1)
#define FJSRE_BYTECODE_SET_CHAR(p,c)                    FJSRE_BYTECODE_SET_2BYTES(p,1,c)
#define FJSRE_BYTECODE_GET_CHAR(p)                      FJSRE_BYTECODE_GET_2BYTES(p,1)

#define FJSRE_BYTECODE_XCLASS_DATA_LENGTH_SIZE          2
#define FJSRE_BYTECODE_XCLASS_DATA_LENGTH_LIMIT         ((1<<(FJSRE_BYTECODE_XCLASS_DATA_LENGTH_SIZE*8))-1)
#define FJSRE_BYTECODE_SET_XCLASS_DATA_LENGTH(p,n)      FJSRE_BYTECODE_SET_2BYTES(p,0,n)
#define FJSRE_BYTECODE_GET_XCLASS_DATA_LENGTH(p)        FJSRE_BYTECODE_GET_2BYTES(p,0)
#define FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE            FJSRE_BYTECODE_CHAR_SIZE
#define FJSRE_BYTECODE_XCLASS_DATA_CHAR_LIMIT           FJSRE_BYTECODE_CHAR_LIMIT
#define FJSRE_BYTECODE_SET_XCLASS_DATA_CHAR(p,c)        FJSRE_BYTECODE_SET_2BYTES(p,0,c)
#define FJSRE_BYTECODE_GET_XCLASS_DATA_CHAR(p)          FJSRE_BYTECODE_GET_2BYTES(p,0)

/* ByteCode OP */
enum {
    /* 0x01 ~ FJSRE_BYTECODE_ASCII_STRING_MAX_LENGTH are treated as matching of ASCII strng. */
    /* Note; Because 0x00 means a empty string, it is never used. */
    FJSRE_BYTECODE_OP_ASCII_STRING_ONE = 1,
    FJSRE_BYTECODE_OP_ASCII_STRING_MAX_LENGTH = FJSRE_BYTECODE_ASCII_STRING_MAX_LENGTH,
    /* bytecode end marker */
    FJSRE_BYTECODE_OP_END,
    /* branch */
    FJSRE_BYTECODE_OP_BRANCH,                                       /* |    */
    /* assertion */
    FJSRE_BYTECODE_OP_STARTING_POSITION,                            /* ^    */
    FJSRE_BYTECODE_OP_ENDING_POSITION,                              /* $    */
    FJSRE_BYTECODE_OP_WORD_BOUNDARY,                                /* \b    */
    FJSRE_BYTECODE_OP_NOT_WORD_BOUNDARY,                            /* \B    */
    /* character */
    FJSRE_BYTECODE_OP_CHAR,
    /* any character */
    FJSRE_BYTECODE_OP_ANY_CHAR,                                     /* .    */
    /* character escape class */
    FJSRE_BYTECODE_OP_DIGIT_CHAR,                                   /* \d   */
    FJSRE_BYTECODE_OP_NOT_DIGIT_CHAR,                               /* \D   */
    FJSRE_BYTECODE_OP_WHITESPACE_CHAR,                              /* \s   */
    FJSRE_BYTECODE_OP_NOT_WHITESPACE_CHAR,                          /* \S   */
    FJSRE_BYTECODE_OP_WORD_CHAR,                                    /* \w   */
    FJSRE_BYTECODE_OP_NOT_WORD_CHAR,                                /* \W   */
    /* character class */
    FJSRE_BYTECODE_OP_CLASS,                                        /* []               */
    FJSRE_BYTECODE_OP_CLASS_NON_ASCII,                              /* e.g. [\D] [\W]   */
    FJSRE_BYTECODE_OP_CLASS_WHITESPACE,                             /* e.g. [\s]        */
    FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE,                         /* e.g. [\S]        */
    FJSRE_BYTECODE_OP_XCLASS,
    FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    FJSRE_BYTECODE_OP_XCLASS_WHITESPACE,
    FJSRE_BYTECODE_OP_XCLASS_NOT_WHITESPACE,
    FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    FJSRE_BYTECODE_OP_NEGATE_XCLASS_NON_ASCII,
    FJSRE_BYTECODE_OP_NEGATE_XCLASS_WHITESPACE,
    FJSRE_BYTECODE_OP_NEGATE_XCLASS_NOT_WHITESPACE,
    /* back reference */
    FJSRE_BYTECODE_OP_BACK_REFERENCE,                               /* \m   */
    /* group */
    FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE,                              /* (?:)                                             */
    FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_ONCE,               /* (?:)?                                            */
    FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_ONCE,            /* (?:)??                                           */
    FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_MORE,               /* (?:)*                                            */
    FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_MORE,            /* (?:)*?                                           */
    FJSRE_BYTECODE_OP_OPEN_GROUP_EXPANDED_ONCE,                     /* Part of (?:)+ , (?:){m} , (?:){m,} or (?:){m,n}  */
    FJSRE_BYTECODE_OP_CLOSE_GROUP_ONCE,
    FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_ONCE,
    FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_ONCE,
    FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_MORE,
    FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_MORE,
    FJSRE_BYTECODE_OP_CLOSE_GROUP_EXPANDED_ONCE,
    /* capture group */
    FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_ONCE,                      /* ()                                       */
    FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE,       /* ()?                                      */
    FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE,    /* ()??                                     */
    FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE,       /* ()*                                      */
    FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE,    /* ()*?                                     */
    FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_EXPANDED_ONCE,             /* Part of ()+ , (){m} , (){m,} or (){m,n}  */
    FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_ONCE,
    FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE,
    FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE,
    FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE,
    FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE,
    FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_EXPANDED_ONCE,
    /* lookahead group */
    FJSRE_BYTECODE_OP_OPEN_POSITIVE_LOOKAHEAD_GROUP,                /* (?=) */
    FJSRE_BYTECODE_OP_OPEN_NEGATIVE_LOOKAHEAD_GROUP,                /* (?!) */
    FJSRE_BYTECODE_OP_CLOSE_POSITIVE_LOOKAHEAD_GROUP,
    FJSRE_BYTECODE_OP_CLOSE_NEGATIVE_LOOKAHEAD_GROUP,
    /* quantifier */
    FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ZERO_OR_ONCE,               /* ?        */
    FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ZERO_OR_ONCE,            /* ??       */
    FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ZERO_OR_MORE,               /* *        */
    FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ZERO_OR_MORE,            /* *?       */
    FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ONCE_OR_MORE,               /* +        */
    FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ONCE_OR_MORE,            /* +?       */
    FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_EXACT_OR_MORE,              /* {m,}     */
    FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_EXACT_OR_MORE,           /* {m,}?    */
    FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_RANGE,                      /* {m,n}    */
    FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_RANGE,                   /* {m,n}?   */
    FJSRE_BYTECODE_OP_QUANTIFIER_EXACT,                             /* {m}      */

    FJSRE_BYTECODE_OPs
};

/* XCLASS extended data OP */
enum {
    FJSRE_BYTECODE_XCLASS_DATA_OP_SINGLE,
    FJSRE_BYTECODE_XCLASS_DATA_OP_RANGE,
    FJSRE_BYTECODE_XCLASS_DATA_OP_END,

    FJSRE_BYTECODE_XCLASS_DATA_OPs
};

struct FJSREVMCaptureState_ {
    sii_int fMatchedHeadOffset;     /* -1 means undefined */
    sii_int fMatchedTailOffset;
    sii_int fSubjectOffsetAtOpend;  /* Internal variable for a match processing */
    sii_bool fMetaStable;           /* Internal variable for a compile or a match processing */
};
typedef struct FJSREVMCaptureState_ FJSREVMCaptureState;

struct FJSREVMMatchContextGroup_ {
    sii_int fTypeFlag;
    sii_int fMatchedHeadOffset;
    sii_int fMatchedTailOffset;
    sii_int fSubjectOffsetAtOpend;
    sii_bool fMetaStable;
};
typedef struct FJSREVMMatchContextGroup_ FJSREVMMatchContextGroup;

struct FJSREVMMatchContextQuantifier_ {
    sii_int fMax;
    sii_int fCount;
    sii_wchar *fSentinelSubject;
    sii_opaque fOpaque0;
    sii_opaque fOpaque1;
};
typedef struct FJSREVMMatchContextQuantifier_ FJSREVMMatchContextQuantifier;

struct FJSREVMMatchContext_ {
    sii_int fWhereCall;
    sii_byte *fByteCode;
    sii_byte *fOpenGroupByteCode;
    sii_wchar *fSubject;
    union {
        FJSREVMMatchContextGroup Group;
        FJSREVMMatchContextQuantifier Quantifier;
    } u;
};
typedef struct FJSREVMMatchContext_ FJSREVMMatchContext;

struct FJSREVM_ {
    FJSRE fBase;
    sii_byte *fByteCodeBuffer;
    sii_int fOptions;
    sii_int fCaptureGroupNumber;
    sii_int fExecResult;
    FJSREVMCaptureState *fCaptureStateBuffer;
    FJSREVMMatchContext *fMatchContextBuffer;
    sii_int fMatchContextBufferSize;
    sii_int fStepStoneNumber;            /* Either 0, 1 or 2 */
    sii_byte fFirstStepStoneBitmap[16];  /* There is not this if fStepStoneNumber is 0. */
    sii_byte fSecondStepStoneBitmap[16]; /* There is not this if fStepStoneNumber is either 0 or 1. */
};
typedef struct FJSREVM_ FJSREVM;

/* Escape character class's bitmaps */

SII_PRIVATE SII_ROM sii_byte cFJSRE_DigitCharBitmap[16] =           {0x00,0x00,0x00,0x00,0x00,0x00,0xff,0x03, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
SII_PRIVATE SII_ROM sii_byte cFJSRE_NotDigitCharBitmap[16] =        {0xff,0xff,0xff,0xff,0xff,0xff,0x00,0xfc, 0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff};
SII_PRIVATE SII_ROM sii_byte cFJSRE_WhitespaceCharBitmap[16] =      {0x00,0x3e,0x00,0x00,0x01,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
SII_PRIVATE SII_ROM sii_byte cFJSRE_NotWhitespaceCharBitmap[16] =   {0xff,0xc1,0xff,0xff,0xfe,0xff,0xff,0xff, 0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff};
SII_PRIVATE SII_ROM sii_byte cFJSRE_WordCharBitmap[16] =            {0x00,0x00,0x00,0x00,0x00,0x00,0xff,0x03, 0xfe,0xff,0xff,0x87,0xfe,0xff,0xff,0x07};
SII_PRIVATE SII_ROM sii_byte cFJSRE_NotWordCharBitmap[16] =         {0xff,0xff,0xff,0xff,0xff,0xff,0x00,0xfc, 0x01,0x00,0x00,0x78,0x01,0x00,0x00,0xf8};
SII_PRIVATE SII_ROM sii_byte cFJSRE_XDigitCharBitmap[16] =          {0x00,0x00,0x00,0x00,0x00,0x00,0xff,0x03, 0x7e,0x00,0x00,0x00,0x7e,0x00,0x00,0x00};

/* ASCII character's case conversion tables */

SII_PRIVATE SII_ROM sii_byte cFJSRE_ASCIIUpperCaseTable[128] = {
    0,  1,  2,  3,  4,  5,  6,  7,   8,  9, 10, 11, 12, 13, 14, 15,
   16, 17, 18, 19, 20, 21, 22, 23,  24, 25, 26, 27, 28, 29, 30, 31,
   32, 33, 34, 35, 36, 37, 38, 39,  40, 41, 42, 43, 44, 45, 46, 47,
   48, 49, 50, 51, 52, 53, 54, 55,  56, 57, 58, 59, 60, 61, 62, 63,
   64, 65, 66, 67, 68, 69, 70, 71,  72, 73, 74, 75, 76, 77, 78, 79,
   80, 81, 82, 83, 84, 85, 86, 87,  88, 89, 90, 91, 92, 93, 94, 95,
   96, 65, 66, 67, 68, 69, 70, 71,  72, 73, 74, 75, 76, 77, 78, 79,
   80, 81, 82, 83, 84, 85, 86, 87,  88, 89, 90,123,124,125,126,127
};
SII_PRIVATE SII_ROM sii_byte cFJSRE_ASCIIFlipCaseTable[128] = {
    0,  1,  2,  3,  4,  5,  6,  7,   8,  9, 10, 11, 12, 13, 14, 15,
   16, 17, 18, 19, 20, 21, 22, 23,  24, 25, 26, 27, 28, 29, 30, 31,
   32, 33, 34, 35, 36, 37, 38, 39,  40, 41, 42, 43, 44, 45, 46, 47,
   48, 49, 50, 51, 52, 53, 54, 55,  56, 57, 58, 59, 60, 61, 62, 63,
   64, 97, 98, 99,100,101,102,103, 104,105,106,107,108,109,110,111,
  112,113,114,115,116,117,118,119, 120,121,122, 91, 92, 93, 94, 95,
   96, 65, 66, 67, 68, 69, 70, 71,  72, 73, 74, 75, 76, 77, 78, 79,
   80, 81, 82, 83, 84, 85, 86, 87,  88, 89, 90,123,124,125,126,127
};

/* Utility functions of related newline */

static sii_bool
FJSRE_IsNewline(sii_wchar *in_s)
{
    sii_int c;

    c = FJSRE_WCHAR_GET(in_s);
    switch(c) {
    /* ECMA-262 3rd 7.3 Line Terminators */
    case 0x000d: /* CR */
    case 0x000a: /* LF */
    case 0x2028: /* LS */
    case 0x2029: /* PS */
        return sii_true;
    default:
        return sii_false;
    }
}

static sii_bool
FJSRE_WasNewline(sii_wchar *in_s)
{
    sii_int c;

    c = FJSRE_WCHAR_BACKWARD_GET(in_s);
    switch(c) {
    /* ECMA-262 3rd 7.3 Line Terminators */
    case 0x000d: /* CR */
    case 0x000a: /* LF */
    case 0x2028: /* LS */
    case 0x2029: /* PS */
        return sii_true;
    default:
        return sii_false;
    }
}

/* Utility functions of related non-ASCII upper case conversion and non-ASCII whitespace detection */

struct FJSRECharHashCell_ {
    sii_wchar fKey;
    sii_short fNext;
};
typedef struct FJSRECharHashCell_ FJSRECharHashCell;

/* The followings are automatically generated from the Unicode 5.1.0's UnicodeData.txt. */
/* Keys=963, Rows=1024, Cells=1064, Shift=11, UsedRowRate=90.14%, MaxCellsPerCol=4, AverageCellsPerCol=1.36 */
#define FJSRE_NON_ASCII_UPPER_CASE_HASH_SHIFT 11
#define FJSRE_NON_ASCII_UPPER_CASE_HASH_MASK 0x03ff
SII_PRIVATE SII_ROM FJSRECharHashCell cFJSRE_NonASCIIUpperCaseHashTable[1064] = {
    {0x2c35,-0x0001},{0x2c34,-0x0001},{0x2c37,-0x0001},{0x2c36,-0x0001},{0x2c31,-0x0001},{0x2c30,-0x0001},{0x2c33,-0x0001},{0x2c32,-0x0001},
    {0x2c3d,-0x0001},{0x2c3c,-0x0001},{0x2c3f,-0x0001},{0x2c3e,-0x0001},{0x2c39,-0x0001},{0x2c38,-0x0001},{0x2c3b,-0x0001},{0x2c3a,-0x0001},
    {0x2c45,-0x0001},{0x2c44,-0x0001},{0x2c47,-0x0001},{0x2c46,-0x0001},{0x2c41,-0x0001},{0x2c40,-0x0001},{0x2c43,-0x0001},{0x2c42,-0x0001},
    {0x2c4d,-0x0001},{0x2c4c,-0x0001},{0x2c4f,-0x0001},{0x2c4e,-0x0001},{0x2c49,-0x0001},{0x2c48,-0x0001},{0x2c4b,-0x0001},{0x2c4a,-0x0001},
    {0x2c55,-0x0001},{0x2c54,-0x0001},{0x2c57,-0x0001},{0x2c56,-0x0001},{0x2c51,-0x0001},{0x2c50,-0x0001},{0x2c53,-0x0001},{0x2c52,-0x0001},
    {0x2c5d,-0x0001},{0x2c5c,-0x0001},{0x2c5e,-0x0001},{0x2c59,-0x0001},{0x2c58,-0x0001},{0x2c5b,-0x0001},{0x2c5a,-0x0001},{0x2c66,-0x0001},
    {0x0430, 0x0000},{0x0431, 0x0001},{0x0432, 0x0002},{0x0433, 0x0003},{0x0434, 0x0004},{0x0435, 0x0005},{0x0436, 0x0006},{0x0437, 0x0007},
    {0x0438, 0x0008},{0x0439, 0x0009},{0x043a, 0x000a},{0x043b, 0x000b},{0x043c, 0x000c},{0x043d, 0x000d},{0x043e, 0x000e},{0x043f, 0x000f},
    {0x0440, 0x0010},{0x0441, 0x0011},{0x0442, 0x0012},{0x0443, 0x0013},{0x0444, 0x0014},{0x0445, 0x0015},{0x0446, 0x0016},{0x0447, 0x0017},
    {0x0448, 0x0018},{0x0449, 0x0019},{0x044a, 0x001a},{0x044b, 0x001b},{0x044c, 0x001c},{0x044d, 0x001d},{0x044e, 0x001e},{0x044f, 0x001f},
    {0x0450, 0x0020},{0x0451, 0x0021},{0x0452, 0x0022},{0x0453, 0x0023},{0x0454, 0x0024},{0x0455, 0x0025},{0x0456, 0x0026},{0x0457, 0x0027},
    {0x0458, 0x0028},{0x0459, 0x0029},{0x045a,-0x0001},{0x045b, 0x002a},{0x045c, 0x002b},{0x045d, 0x002c},{0x045e, 0x002d},{0x045f, 0x002e},
    {0x2c65,-0x0001},{0x0461,-0x0001},{0x2c6c,-0x0001},{0x0463, 0x002f},{0x2c61,-0x0001},{0x0465,-0x0001},{0x2c68,-0x0001},{0x0467,-0x0001},
    {0x2c6a,-0x0001},{0x0469, 0x0062},{0x2c76,-0x0001},{0x046b,-0x0001},{0x04b5,-0x0001},{0x046d, 0x0066},{0x2cc7,-0x0001},{0x046f, 0x0068},
    {0x2cc1,-0x0001},{0x0471,-0x0001},{0x2cc3,-0x0001},{0x0473, 0x006a},{0x2ccd,-0x0001},{0x0475,-0x0001},{0x2c73,-0x0001},{0x0477,-0x0001},
    {0x2ccf,-0x0001},{0x0479,-0x0001},{0x2cc9,-0x0001},{0x047b,-0x0001},{0x2ccb,-0x0001},{0x047d,-0x0001},{0x2cd5,-0x0001},{0x047f,-0x0001},
    {0x2c85,-0x0001},{0x0481,-0x0001},{0x2c87,-0x0001},{0x24d5,-0x0001},{0x2c81,-0x0001},{0x2cd7,-0x0001},{0x2c83,-0x0001},{0x24d7,-0x0001},
    {0x2c8d,-0x0001},{0x2cd1,-0x0001},{0x2c8f,-0x0001},{0x048b,-0x0001},{0x2c89,-0x0001},{0x048d,-0x0001},{0x2c8b,-0x0001},{0x048f,-0x0001},
    {0x2c95,-0x0001},{0x0491,-0x0001},{0x2c97,-0x0001},{0x0493,-0x0001},{0x2c91,-0x0001},{0x0495,-0x0001},{0x2c93,-0x0001},{0x0497,-0x0001},
    {0x2c9d,-0x0001},{0x0499,-0x0001},{0x2c9f,-0x0001},{0x049b,-0x0001},{0x2c99,-0x0001},{0x049d,-0x0001},{0x2c9b,-0x0001},{0x049f,-0x0001},
    {0x2ca5,-0x0001},{0x04a1,-0x0001},{0x2ca7,-0x0001},{0x04a3,-0x0001},{0x2ca1,-0x0001},{0x04a5,-0x0001},{0x2ca3,-0x0001},{0x04a7,-0x0001},
    {0x2cad,-0x0001},{0x04a9,-0x0001},{0x2caf,-0x0001},{0x04ab,-0x0001},{0x2ca9,-0x0001},{0x04ad,-0x0001},{0x2cab,-0x0001},{0x04af,-0x0001},
    {0x2cb5,-0x0001},{0x04b1,-0x0001},{0x2cb7,-0x0001},{0x04b3,-0x0001},{0x2cb1,-0x0001},{0x00b5, 0x006c},{0x2cb3,-0x0001},{0x04b7,-0x0001},
    {0x2cbd,-0x0001},{0x04b9,-0x0001},{0x2cbf,-0x0001},{0x04bb,-0x0001},{0x2cb9,-0x0001},{0x04bd,-0x0001},{0x2cbb,-0x0001},{0x04bf,-0x0001},
    {0x2cc5,-0x0001},{0x24d1,-0x0001},{0x04c2, 0x006e},{0x2cd3,-0x0001},{0x04c4, 0x0070},{0x24d3,-0x0001},{0x04c6, 0x0072},{0x2cdd,-0x0001},
    {0x04c8, 0x0074},{0x24dd,-0x0001},{0x04ca, 0x0078},{0x2cdf,-0x0001},{0x04cc, 0x007a},{0x24df,-0x0001},{0x04ce, 0x007c},{0x04cf,-0x0001},
    {0x24d4, 0x007e},{0x04d1, 0x0083},{0x24d6, 0x0085},{0x04d3, 0x0087},{0x24d0, 0x0089},{0x04d5, 0x00c1},{0x24d2, 0x00c3},{0x04d7, 0x00c5},
    {0x24dc, 0x00c7},{0x04d9, 0x00c9},{0x24de, 0x00cb},{0x04db, 0x00cd},{0x24d8, 0x0122},{0x04dd, 0x0128},{0x24da, 0x012a},{0x04df, 0x012c},
    {0x00e0, 0x012e},{0x00e1, 0x0400},{0x00e2, 0x0131},{0x00e3, 0x0401},{0x00e4, 0x0402},{0x00e5, 0x0403},{0x00e6, 0x0404},{0x00e7, 0x0405},
    {0x00e8,-0x0001},{0x00e9, 0x013b},{0x00ea,-0x0001},{0x00eb, 0x013d},{0x00ec, 0x013f},{0x00ed, 0x0406},{0x00ee,-0x0001},{0x00ef, 0x0143},
    {0x00f0,-0x0001},{0x00f1, 0x0145},{0x00f2,-0x0001},{0x00f3, 0x0147},{0x00f4,-0x0001},{0x00f5, 0x0149},{0x00f6,-0x0001},{0x04f7,-0x0001},
    {0x00f8,-0x0001},{0x00f9, 0x014c},{0x00fa,-0x0001},{0x00fb, 0x014e},{0x00fc,-0x0001},{0x00fd, 0x0150},{0x00fe,-0x0001},{0x00ff, 0x0152},
    {0x2d05,-0x0001},{0x0101, 0x0407},{0x2d07,-0x0001},{0x0103, 0x0408},{0x2d01,-0x0001},{0x0105, 0x0409},{0x2d03,-0x0001},{0x0107, 0x040a},
    {0x2d0d,-0x0001},{0x0109, 0x040b},{0x2d0f,-0x0001},{0x010b, 0x040c},{0x2d09,-0x0001},{0x010d, 0x040d},{0x2d0b,-0x0001},{0x010f, 0x040e},
    {0x2d15,-0x0001},{0x0111, 0x040f},{0x2d17,-0x0001},{0x0113, 0x0410},{0x2d11,-0x0001},{0x0115, 0x0411},{0x2d13,-0x0001},{0x0117, 0x0412},
    {0x2d1d,-0x0001},{0x0119, 0x0413},{0x2d1f,-0x0001},{0x011b, 0x0414},{0x2d19,-0x0001},{0x011d, 0x0415},{0x2d1b,-0x0001},{0x011f, 0x0416},
    {0x2d25,-0x0001},{0x0121, 0x0417},{0x2cd9,-0x0001},{0x0123, 0x0194},{0x2d21,-0x0001},{0x0125, 0x0196},{0x2d23,-0x0001},{0x0127, 0x0197},
    {0x24d9,-0x0001},{0x0129,-0x0001},{0x2cdb,-0x0001},{0x012b,-0x0001},{0x24db,-0x0001},{0x012d,-0x0001},{0x24e4,-0x0001},{0x012f,-0x0001},
    {0x24e5,-0x0001},{0x24e6,-0x0001},{0x24e7,-0x0001},{0x0133,-0x0001},{0x2ce1,-0x0001},{0x0135,-0x0001},{0x24e1,-0x0001},{0x0137,-0x0001},
    {0x2ce3,-0x0001},{0x24e3,-0x0001},{0x013a,-0x0001},{0x04e9,-0x0001},{0x013c,-0x0001},{0x04eb,-0x0001},{0x013e,-0x0001},{0x24e8,-0x0001},
    {0x0140,-0x0001},{0x24e9,-0x0001},{0x0142,-0x0001},{0x04ef,-0x0001},{0x0144,-0x0001},{0x04f1,-0x0001},{0x0146,-0x0001},{0x04f3,-0x0001},
    {0x0148,-0x0001},{0x04f5,-0x0001},{0x214e,-0x0001},{0x014b,-0x0001},{0x04f9,-0x0001},{0x014d,-0x0001},{0x04fb,-0x0001},{0x014f,-0x0001},
    {0x04fd,-0x0001},{0x0151,-0x0001},{0x04ff,-0x0001},{0x0153,-0x0001},{0x2d04,-0x0001},{0x0155,-0x0001},{0x2d06,-0x0001},{0x0157,-0x0001},
    {0x2d00,-0x0001},{0x0159,-0x0001},{0x2d02,-0x0001},{0x015b,-0x0001},{0x2d0c,-0x0001},{0x015d,-0x0001},{0x2d0e,-0x0001},{0x015f,-0x0001},
    {0x2d08,-0x0001},{0x0161, 0x0198},{0x0562,-0x0001},{0x0163, 0x019b},{0x0564,-0x0001},{0x0165, 0x019c},{0x0566,-0x0001},{0x0167, 0x019d},
    {0x0568,-0x0001},{0x0169, 0x019f},{0x056a,-0x0001},{0x016b, 0x01a0},{0x056c,-0x0001},{0x016d, 0x01a2},{0x056e,-0x0001},{0x016f, 0x01a4},
    {0x0570, 0x01a6},{0x0171, 0x0418},{0x0572, 0x01a9},{0x0173, 0x0419},{0x0574, 0x01ab},{0x0175, 0x041a},{0x0576, 0x01ae},{0x0177, 0x041b},
    {0x0578, 0x01b1},{0x0579, 0x01b2},{0x017a, 0x041c},{0x057b, 0x01b5},{0x017c, 0x041e},{0x057d, 0x01b8},{0x017e, 0x041f},{0x057f, 0x01bb},
    {0x0180, 0x0421},{0x0581,-0x0001},{0x0582,-0x0001},{0x0183, 0x01be},{0x0584,-0x0001},{0x0185, 0x01c0},{0x0586,-0x0001},{0x2d0a,-0x0001},
    {0x0188,-0x0001},{0x2d14,-0x0001},{0x2d16,-0x0001},{0x2d10,-0x0001},{0x018c,-0x0001},{0x2d12,-0x0001},{0x2d1c,-0x0001},{0x2d1e,-0x0001},
    {0x2d18,-0x0001},{0x2d1a,-0x0001},{0x0192,-0x0001},{0x2d24,-0x0001},{0x0523,-0x0001},{0x0195,-0x0001},{0x2d20,-0x0001},{0x2d22,-0x0001},
    {0x0561,-0x0001},{0x0199,-0x0001},{0x019a,-0x0001},{0x0563,-0x0001},{0x0565,-0x0001},{0x0567,-0x0001},{0x019e,-0x0001},{0x0569,-0x0001},
    {0x056b,-0x0001},{0x01a1,-0x0001},{0x056d,-0x0001},{0x01a3,-0x0001},{0x056f,-0x0001},{0x01a5,-0x0001},{0x2174,-0x0001},{0x2175,-0x0001},
    {0x01a8,-0x0001},{0x2176,-0x0001},{0x2177,-0x0001},{0x2170,-0x0001},{0x2171,-0x0001},{0x01ad,-0x0001},{0x2172,-0x0001},{0x2173,-0x0001},
    {0x01b0,-0x0001},{0x217c,-0x0001},{0x217d,-0x0001},{0x217e,-0x0001},{0x01b4,-0x0001},{0x217f,-0x0001},{0x01b6,-0x0001},{0x2178,-0x0001},
    {0x2179,-0x0001},{0x01b9,-0x0001},{0x217a,-0x0001},{0x217b,-0x0001},{0x2184,-0x0001},{0x01bd,-0x0001},{0x0583,-0x0001},{0x01bf,-0x0001},
    {0x0585,-0x0001},{0x1e3f,-0x0001},{0x1e41,-0x0001},{0xa653,-0x0001},{0xa65d,-0x0001},{0x01c5,-0x0001},{0x01c6,-0x0001},{0xa65f,-0x0001},
    {0x01c8,-0x0001},{0x01c9,-0x0001},{0xa659,-0x0001},{0x01cb,-0x0001},{0x01cc,-0x0001},{0xa65b,-0x0001},{0x01ce,-0x0001},{0x1e53,-0x0001},
    {0x01d0,-0x0001},{0xa645,-0x0001},{0x01d2,-0x0001},{0xa647,-0x0001},{0x01d4,-0x0001},{0x1e57,-0x0001},{0x01d6,-0x0001},{0x1e55,-0x0001},
    {0x01d8,-0x0001},{0xa643,-0x0001},{0x01da,-0x0001},{0xa64d,-0x0001},{0x01dc,-0x0001},{0x01dd,-0x0001},{0xa64f,-0x0001},{0x01df,-0x0001},
    {0x1e63,-0x0001},{0x01e1,-0x0001},{0x1e6b,-0x0001},{0x01e3,-0x0001},{0xa665,-0x0001},{0x01e5,-0x0001},{0x1e71,-0x0001},{0x01e7,-0x0001},
    {0xa669,-0x0001},{0x01e9,-0x0001},{0x1e83,-0x0001},{0x01eb,-0x0001},{0xa697,-0x0001},{0x01ed,-0x0001},{0x1e8b,-0x0001},{0x01ef,-0x0001},
    {0x1e89,-0x0001},{0x1e8f,-0x0001},{0x01f2,-0x0001},{0x01f3,-0x0001},{0x1e91,-0x0001},{0x01f5,-0x0001},{0xa735,-0x0001},{0xa737,-0x0001},
    {0xa733,-0x0001},{0x01f9,-0x0001},{0xa725,-0x0001},{0x01fb,-0x0001},{0xa727,-0x0001},{0x01fd,-0x0001},{0xa723,-0x0001},{0x01ff,-0x0001},
    {0x1e03,-0x0001},{0x0201,-0x0001},{0x1e01,-0x0001},{0x0203,-0x0001},{0x1e07,-0x0001},{0x0205,-0x0001},{0x1e05,-0x0001},{0x0207,-0x0001},
    {0x1e0b,-0x0001},{0x0209,-0x0001},{0x1e09,-0x0001},{0x020b,-0x0001},{0x1e0f,-0x0001},{0x020d,-0x0001},{0x1e0d,-0x0001},{0x020f,-0x0001},
    {0x1e13,-0x0001},{0x0211,-0x0001},{0x1e11,-0x0001},{0x0213,-0x0001},{0x1e17,-0x0001},{0x0215,-0x0001},{0x1e15,-0x0001},{0x0217,-0x0001},
    {0x1e1b,-0x0001},{0x0219,-0x0001},{0x1e19,-0x0001},{0x021b,-0x0001},{0x1e1f,-0x0001},{0x021d,-0x0001},{0x1e1d,-0x0001},{0x021f,-0x0001},
    {0x1e23,-0x0001},{0xa755,-0x0001},{0x1e21,-0x0001},{0x0223,-0x0001},{0x1e27,-0x0001},{0x0225,-0x0001},{0x1e25,-0x0001},{0x0227,-0x0001},
    {0x1e2b,-0x0001},{0x0229,-0x0001},{0x1e29,-0x0001},{0x022b,-0x0001},{0x1e2f,-0x0001},{0x022d,-0x0001},{0x1e2d,-0x0001},{0x022f,-0x0001},
    {0x1e33,-0x0001},{0x0231,-0x0001},{0x1e31,-0x0001},{0x0233,-0x0001},{0x1e37,-0x0001},{0xa757,-0x0001},{0x1e35,-0x0001},{0xff5a,-0x0001},
    {0x1e3b,-0x0001},{0xff59,-0x0001},{0x1e39,-0x0001},{0xff58,-0x0001},{0x023c, 0x01c1},{0xff56,-0x0001},{0x1e3d,-0x0001},{0xff54,-0x0001},
    {0x1e43,-0x0001},{0xa655,-0x0001},{0x0242, 0x01c2},{0xa657,-0x0001},{0x1e47,-0x0001},{0xa651,-0x0001},{0x1e45,-0x0001},{0x0247, 0x01c3},
    {0x1e4b,-0x0001},{0x0249, 0x01c4},{0x1e49,-0x0001},{0x024b, 0x01c7},{0x1e4f,-0x0001},{0x024d, 0x01ca},{0x1e4d,-0x0001},{0x024f, 0x01cd},
    {0x0250, 0x01cf},{0x0251, 0x01d1},{0x1e51,-0x0001},{0x0253, 0x01d3},{0x0254, 0x01d5},{0xa641,-0x0001},{0x0256, 0x01d7},{0x0257, 0x01d9},
    {0x1e5b,-0x0001},{0x0259, 0x01db},{0x1e59,-0x0001},{0x025b, 0x01de},{0x1e5f,-0x0001},{0xa649,-0x0001},{0x1e5d,-0x0001},{0xa64b,-0x0001},
    {0x0260, 0x01e0},{0xff52,-0x0001},{0x1e61,-0x0001},{0x0263,-0x0001},{0x1e67,-0x0001},{0xff50,-0x0001},{0x1e65,-0x0001},{0xff4f,-0x0001},
    {0x0268, 0x01e2},{0x0269,-0x0001},{0x1e69,-0x0001},{0x026b,-0x0001},{0x1e6f,-0x0001},{0xff4e,-0x0001},{0x1e6d,-0x0001},{0x026f,-0x0001},
    {0x1e73,-0x0001},{0x0271, 0x01e4},{0x0272, 0x01e6},{0xa667,-0x0001},{0x1e77,-0x0001},{0x0275,-0x0001},{0x1e75,-0x0001},{0xa663,-0x0001},
    {0x1e7b,-0x0001},{0xa66d,-0x0001},{0x1e79,-0x0001},{0xff4d,-0x0001},{0x1e7f,-0x0001},{0x027d, 0x01e8},{0x1e7d,-0x0001},{0xa66b,-0x0001},
    {0x0280, 0x01ea},{0xa695,-0x0001},{0x1e81,-0x0001},{0x0283, 0x01ec},{0x1e87,-0x0001},{0xa691,-0x0001},{0x1e85,-0x0001},{0xa693,-0x0001},
    {0x0288, 0x01ee},{0x0289,-0x0001},{0x028a, 0x01f0},{0x028b,-0x0001},{0x028c, 0x01f1},{0xff4c,-0x0001},{0x1e8d,-0x0001},{0xff4b,-0x0001},
    {0x1e93,-0x0001},{0xa685,-0x0001},{0x0292, 0x01f4},{0xa687,-0x0001},{0xff4a,-0x0001},{0xa681,-0x0001},{0x1e95,-0x0001},{0xa683,-0x0001},
    {0x1e9b,-0x0001},{0xa68d,-0x0001},{0xff49,-0x0001},{0xa68f,-0x0001},{0xff48,-0x0001},{0xa689,-0x0001},{0xff46,-0x0001},{0xa68b,-0x0001},
    {0x1ea3,-0x0001},{0xff44,-0x0001},{0x1ea1,-0x0001},{0xff42,-0x0001},{0x1ea7,-0x0001},{0xa765,-0x0001},{0x1ea5,-0x0001},{0xa767,-0x0001},
    {0x1eab,-0x0001},{0xa761,-0x0001},{0x1ea9,-0x0001},{0xa763,-0x0001},{0x1eaf,-0x0001},{0xa76d,-0x0001},{0x1ead,-0x0001},{0xa76f,-0x0001},
    {0x1eb3,-0x0001},{0xa769,-0x0001},{0x1eb1,-0x0001},{0xa76b,-0x0001},{0x1eb7,-0x0001},{0xa785,-0x0001},{0x1eb5,-0x0001},{0xa787,-0x0001},
    {0x1ebb,-0x0001},{0xa781,-0x0001},{0x1eb9,-0x0001},{0xa783,-0x0001},{0x1ebf,-0x0001},{0x1fb1,-0x0001},{0x1ebd,-0x0001},{0x1fb0,-0x0001},
    {0x1ec3,-0x0001},{0x1fbe,-0x0001},{0x1ec1,-0x0001},{0x1fc3,-0x0001},{0x1ec7,-0x0001},{0x1fe0,-0x0001},{0x1ec5,-0x0001},{0x1ff3,-0x0001},
    {0x1ecb,-0x0001},{0x0000,-0x0002},{0x1ec9,-0x0001},{0x0000,-0x0002},{0x1ecf,-0x0001},{0x0000,-0x0002},{0x1ecd,-0x0001},{0x0000,-0x0002},
    {0x1ed3,-0x0001},{0x0000,-0x0002},{0x1ed1,-0x0001},{0x0000,-0x0002},{0x1ed7,-0x0001},{0x0000,-0x0002},{0x1ed5,-0x0001},{0x0000,-0x0002},
    {0x1edb,-0x0001},{0x0000,-0x0002},{0x1ed9,-0x0001},{0x0000,-0x0002},{0x1edf,-0x0001},{0x0000,-0x0002},{0x1edd,-0x0001},{0x0000,-0x0002},
    {0x1ee3,-0x0001},{0x0000,-0x0002},{0x1ee1,-0x0001},{0x0000,-0x0002},{0x1ee7,-0x0001},{0x0000,-0x0002},{0x1ee5,-0x0001},{0x0000,-0x0002},
    {0x1eeb,-0x0001},{0x0000,-0x0002},{0x1ee9,-0x0001},{0x0000,-0x0002},{0x1eef,-0x0001},{0x0000,-0x0002},{0x1eed,-0x0001},{0x0000,-0x0002},
    {0x1ef3,-0x0001},{0x0000,-0x0002},{0x1ef1,-0x0001},{0x0000,-0x0002},{0x1ef7,-0x0001},{0x0000,-0x0002},{0x1ef5,-0x0001},{0x0000,-0x0002},
    {0x1efb,-0x0001},{0x0000,-0x0002},{0x1ef9,-0x0001},{0x0000,-0x0002},{0x1eff,-0x0001},{0x0000,-0x0002},{0x1efd,-0x0001},{0x0000,-0x0002},
    {0x1f03,-0x0001},{0x1f02,-0x0001},{0x1f01,-0x0001},{0x1f00,-0x0001},{0x1f07,-0x0001},{0x1f06,-0x0001},{0x1f05,-0x0001},{0x1f04,-0x0001},
    {0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},
    {0x1f13,-0x0001},{0x1f12,-0x0001},{0x1f11,-0x0001},{0x1f10,-0x0001},{0x0000,-0x0002},{0x0000,-0x0002},{0x1f15,-0x0001},{0x1f14,-0x0001},
    {0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},
    {0x1f23,-0x0001},{0x1f22, 0x01f6},{0x1f21,-0x0001},{0x1f20, 0x01f7},{0x1f27,-0x0001},{0x1f26,-0x0001},{0x1f25,-0x0001},{0x1f24, 0x01f8},
    {0x0000,-0x0002},{0xa73d,-0x0001},{0x0000,-0x0002},{0xa73f,-0x0001},{0x0000,-0x0002},{0xa739,-0x0001},{0x0000,-0x0002},{0xa73b,-0x0001},
    {0x1f33,-0x0001},{0x1f32, 0x01fa},{0x1f31,-0x0001},{0x1f30, 0x01fc},{0x1f37,-0x0001},{0x1f36,-0x0001},{0x1f35,-0x0001},{0x1f34, 0x01fe},
    {0x0000,-0x0002},{0xa72d,-0x0001},{0x0000,-0x0002},{0xa72f,-0x0001},{0x0000,-0x0002},{0xa729,-0x0001},{0x0000,-0x0002},{0xa72b,-0x0001},
    {0x1f43,-0x0001},{0x1f42, 0x0221},{0x1f41,-0x0001},{0x1f40, 0x0235},{0x0000,-0x0002},{0x0345, 0x0422},{0x1f45, 0x0239},{0x1f44, 0x0423},
    {0xff57,-0x0001},{0xa75d, 0x023d},{0xff55,-0x0001},{0xa75f, 0x023f},{0xff53,-0x0001},{0xa759, 0x0261},{0xff51,-0x0001},{0xa75b, 0x0265},
    {0x1f53, 0x0267},{0xa745, 0x026d},{0x1f51, 0x027b},{0xa747, 0x028d},{0x1f57, 0x028f},{0xa741, 0x0294},{0x1f55, 0x029a},{0xa743, 0x029c},
    {0xff47,-0x0001},{0xa74d, 0x029e},{0xff45,-0x0001},{0xa74f, 0x02a1},{0xff43,-0x0001},{0xa749, 0x02a3},{0xff41,-0x0001},{0xa74b,-0x0001},
    {0x1f63,-0x0001},{0x1f62,-0x0001},{0x1f61,-0x0001},{0x1f60,-0x0001},{0x1f67,-0x0001},{0x1f66,-0x0001},{0x1f65,-0x0001},{0x1f64,-0x0001},
    {0xa77c,-0x0001},{0x0000,-0x0002},{0x0000,-0x0002},{0xa77f,-0x0001},{0x0000,-0x0002},{0x0000,-0x0002},{0xa77a,-0x0001},{0x0000,-0x0002},
    {0x1f73,-0x0001},{0x0371, 0x0424},{0x1f71,-0x0001},{0x0373, 0x0425},{0x1f77,-0x0001},{0x1f76, 0x02a9},{0x1f75,-0x0001},{0x0377, 0x0426},
    {0x1f7b,-0x0001},{0x1f7a, 0x02ad},{0x1f79,-0x0001},{0x037b, 0x0427},{0x037c,-0x0001},{0x037d, 0x02b1},{0x1f7d,-0x0001},{0x1f7c, 0x02b3},
    {0x1f83,-0x0001},{0x1f82,-0x0001},{0x1f81,-0x0001},{0x1f80,-0x0001},{0x1f87,-0x0001},{0x1f86,-0x0001},{0x1f85,-0x0001},{0x1f84,-0x0001},
    {0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},
    {0x1f93,-0x0001},{0x1f92, 0x02b5},{0x1f91,-0x0001},{0x1f90, 0x02b7},{0x1f97,-0x0001},{0x1f96, 0x02b9},{0x1f95,-0x0001},{0x1f94, 0x02bb},
    {0xa78c,-0x0001},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},
    {0x1fa3,-0x0001},{0x1fa2,-0x0001},{0x1fa1,-0x0001},{0x1fa0,-0x0001},{0x1fa7,-0x0001},{0x1fa6,-0x0001},{0x1fa5,-0x0001},{0x1fa4,-0x0001},
    {0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x03ac,-0x0001},{0x03ad,-0x0001},{0x03ae,-0x0001},{0x03af,-0x0001},
    {0x1fb3,-0x0001},{0x03b1,-0x0001},{0x03b2, 0x02bd},{0x03b3, 0x02bf},{0x03b4,-0x0001},{0x03b5,-0x0001},{0x03b6,-0x0001},{0x03b7,-0x0001},
    {0x03b8,-0x0001},{0x03b9,-0x0001},{0x03ba,-0x0001},{0x03bb,-0x0001},{0x03bc,-0x0001},{0x03bd, 0x02c1},{0x03be,-0x0001},{0x03bf,-0x0001},
    {0x03c0, 0x02c3},{0x03c1,-0x0001},{0x03c2,-0x0001},{0x03c3,-0x0001},{0x03c4,-0x0001},{0x03c5,-0x0001},{0x03c6,-0x0001},{0x03c7,-0x0001},
    {0x03c8,-0x0001},{0x03c9,-0x0001},{0x03ca,-0x0001},{0x03cb,-0x0001},{0x03cc,-0x0001},{0x03cd,-0x0001},{0x03ce,-0x0001},{0x0000,-0x0002},
    {0x03d0,-0x0001},{0x03d1,-0x0001},{0x1fd1,-0x0001},{0x1fd0,-0x0001},{0x0000,-0x0002},{0x03d5,-0x0001},{0x03d6,-0x0001},{0x03d7,-0x0001},
    {0x0000,-0x0002},{0x03d9,-0x0001},{0x0000,-0x0002},{0x03db,-0x0001},{0x0000,-0x0002},{0x03dd,-0x0001},{0x0000,-0x0002},{0x03df,-0x0001},
    {0x0000,-0x0002},{0x03e1,-0x0001},{0x1fe1,-0x0001},{0x03e3, 0x02c5},{0x0000,-0x0002},{0x03e5,-0x0001},{0x1fe5,-0x0001},{0x03e7,-0x0001},
    {0x0000,-0x0002},{0x03e9,-0x0001},{0x0000,-0x0002},{0x03eb,-0x0001},{0x0000,-0x0002},{0x03ed,-0x0001},{0x0000,-0x0002},{0x03ef,-0x0001},
    {0x03f0, 0x02c7},{0x03f1,-0x0001},{0x03f2,-0x0001},{0x0000,-0x0002},{0x0000,-0x0002},{0x03f5,-0x0001},{0x0000,-0x0002},{0x0000,-0x0002},
    {0x03f8,-0x0001},{0x0000,-0x0002},{0x0000,-0x0002},{0x03fb,-0x0001},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},
    {0x04e1, 0x0130},{0x04e3, 0x0132},{0x24e0, 0x0134},{0x04e5, 0x0136},{0x24e2, 0x0138},{0x04e7, 0x0139},{0x04ed, 0x0141},{0x0501, 0x0154},
    {0x0503, 0x0156},{0x0505, 0x0158},{0x0507, 0x015a},{0x0509, 0x015c},{0x050b, 0x015e},{0x050d, 0x0160},{0x050f, 0x0187},{0x0511, 0x0189},
    {0x0513, 0x018a},{0x0515, 0x018b},{0x0517, 0x018d},{0x0519, 0x018e},{0x051b, 0x018f},{0x051d, 0x0190},{0x051f, 0x0191},{0x0521, 0x0193},
    {0x0571, 0x01a7},{0x0573, 0x01aa},{0x0575, 0x01ac},{0x0577, 0x01af},{0x057a, 0x041d},{0x1d79, 0x01b3},{0x057c, 0x01b7},{0x057e, 0x0420},
    {0x1d7d, 0x01ba},{0x0580, 0x01bc},{0xa751, 0x0237},{0xa753, 0x023b},{0x1f72, 0x02a5},{0x1f70, 0x02a7},{0x1f74, 0x02ab},{0x1f78, 0x02af}
};
SII_PRIVATE SII_ROM sii_wchar cFJSRE_NonASCIIUpperCaseDataTable[1064] = {
    0x2c05,0x2c04,0x2c07,0x2c06,0x2c01,0x2c00,0x2c03,0x2c02,
    0x2c0d,0x2c0c,0x2c0f,0x2c0e,0x2c09,0x2c08,0x2c0b,0x2c0a,
    0x2c15,0x2c14,0x2c17,0x2c16,0x2c11,0x2c10,0x2c13,0x2c12,
    0x2c1d,0x2c1c,0x2c1f,0x2c1e,0x2c19,0x2c18,0x2c1b,0x2c1a,
    0x2c25,0x2c24,0x2c27,0x2c26,0x2c21,0x2c20,0x2c23,0x2c22,
    0x2c2d,0x2c2c,0x2c2e,0x2c29,0x2c28,0x2c2b,0x2c2a,0x023e,
    0x0410,0x0411,0x0412,0x0413,0x0414,0x0415,0x0416,0x0417,
    0x0418,0x0419,0x041a,0x041b,0x041c,0x041d,0x041e,0x041f,
    0x0420,0x0421,0x0422,0x0423,0x0424,0x0425,0x0426,0x0427,
    0x0428,0x0429,0x042a,0x042b,0x042c,0x042d,0x042e,0x042f,
    0x0400,0x0401,0x0402,0x0403,0x0404,0x0405,0x0406,0x0407,
    0x0408,0x0409,0x040a,0x040b,0x040c,0x040d,0x040e,0x040f,
    0x023a,0x0460,0x2c6b,0x0462,0x2c60,0x0464,0x2c67,0x0466,
    0x2c69,0x0468,0x2c75,0x046a,0x04b4,0x046c,0x2cc6,0x046e,
    0x2cc0,0x0470,0x2cc2,0x0472,0x2ccc,0x0474,0x2c72,0x0476,
    0x2cce,0x0478,0x2cc8,0x047a,0x2cca,0x047c,0x2cd4,0x047e,
    0x2c84,0x0480,0x2c86,0x24bb,0x2c80,0x2cd6,0x2c82,0x24bd,
    0x2c8c,0x2cd0,0x2c8e,0x048a,0x2c88,0x048c,0x2c8a,0x048e,
    0x2c94,0x0490,0x2c96,0x0492,0x2c90,0x0494,0x2c92,0x0496,
    0x2c9c,0x0498,0x2c9e,0x049a,0x2c98,0x049c,0x2c9a,0x049e,
    0x2ca4,0x04a0,0x2ca6,0x04a2,0x2ca0,0x04a4,0x2ca2,0x04a6,
    0x2cac,0x04a8,0x2cae,0x04aa,0x2ca8,0x04ac,0x2caa,0x04ae,
    0x2cb4,0x04b0,0x2cb6,0x04b2,0x2cb0,0x039c,0x2cb2,0x04b6,
    0x2cbc,0x04b8,0x2cbe,0x04ba,0x2cb8,0x04bc,0x2cba,0x04be,
    0x2cc4,0x24b7,0x04c1,0x2cd2,0x04c3,0x24b9,0x04c5,0x2cdc,
    0x04c7,0x24c3,0x04c9,0x2cde,0x04cb,0x24c5,0x04cd,0x04c0,
    0x24ba,0x04d0,0x24bc,0x04d2,0x24b6,0x04d4,0x24b8,0x04d6,
    0x24c2,0x04d8,0x24c4,0x04da,0x24be,0x04dc,0x24c0,0x04de,
    0x00c0,0x00c1,0x00c2,0x00c3,0x00c4,0x00c5,0x00c6,0x00c7,
    0x00c8,0x00c9,0x00ca,0x00cb,0x00cc,0x00cd,0x00ce,0x00cf,
    0x00d0,0x00d1,0x00d2,0x00d3,0x00d4,0x00d5,0x00d6,0x04f6,
    0x00d8,0x00d9,0x00da,0x00db,0x00dc,0x00dd,0x00de,0x0178,
    0x10a5,0x0100,0x10a7,0x0102,0x10a1,0x0104,0x10a3,0x0106,
    0x10ad,0x0108,0x10af,0x010a,0x10a9,0x010c,0x10ab,0x010e,
    0x10b5,0x0110,0x10b7,0x0112,0x10b1,0x0114,0x10b3,0x0116,
    0x10bd,0x0118,0x10bf,0x011a,0x10b9,0x011c,0x10bb,0x011e,
    0x10c5,0x0120,0x2cd8,0x0122,0x10c1,0x0124,0x10c3,0x0126,
    0x24bf,0x0128,0x2cda,0x012a,0x24c1,0x012c,0x24ca,0x012e,
    0x24cb,0x24cc,0x24cd,0x0132,0x2ce0,0x0134,0x24c7,0x0136,
    0x2ce2,0x24c9,0x0139,0x04e8,0x013b,0x04ea,0x013d,0x24ce,
    0x013f,0x24cf,0x0141,0x04ee,0x0143,0x04f0,0x0145,0x04f2,
    0x0147,0x04f4,0x2132,0x014a,0x04f8,0x014c,0x04fa,0x014e,
    0x04fc,0x0150,0x04fe,0x0152,0x10a4,0x0154,0x10a6,0x0156,
    0x10a0,0x0158,0x10a2,0x015a,0x10ac,0x015c,0x10ae,0x015e,
    0x10a8,0x0160,0x0532,0x0162,0x0534,0x0164,0x0536,0x0166,
    0x0538,0x0168,0x053a,0x016a,0x053c,0x016c,0x053e,0x016e,
    0x0540,0x0170,0x0542,0x0172,0x0544,0x0174,0x0546,0x0176,
    0x0548,0x0549,0x0179,0x054b,0x017b,0x054d,0x017d,0x054f,
    0x0243,0x0551,0x0552,0x0182,0x0554,0x0184,0x0556,0x10aa,
    0x0187,0x10b4,0x10b6,0x10b0,0x018b,0x10b2,0x10bc,0x10be,
    0x10b8,0x10ba,0x0191,0x10c4,0x0522,0x01f6,0x10c0,0x10c2,
    0x0531,0x0198,0x023d,0x0533,0x0535,0x0537,0x0220,0x0539,
    0x053b,0x01a0,0x053d,0x01a2,0x053f,0x01a4,0x2164,0x2165,
    0x01a7,0x2166,0x2167,0x2160,0x2161,0x01ac,0x2162,0x2163,
    0x01af,0x216c,0x216d,0x216e,0x01b3,0x216f,0x01b5,0x2168,
    0x2169,0x01b8,0x216a,0x216b,0x2183,0x01bc,0x0553,0x01f7,
    0x0555,0x1e3e,0x1e40,0xa652,0xa65c,0x01c4,0x01c4,0xa65e,
    0x01c7,0x01c7,0xa658,0x01ca,0x01ca,0xa65a,0x01cd,0x1e52,
    0x01cf,0xa644,0x01d1,0xa646,0x01d3,0x1e56,0x01d5,0x1e54,
    0x01d7,0xa642,0x01d9,0xa64c,0x01db,0x018e,0xa64e,0x01de,
    0x1e62,0x01e0,0x1e6a,0x01e2,0xa664,0x01e4,0x1e70,0x01e6,
    0xa668,0x01e8,0x1e82,0x01ea,0xa696,0x01ec,0x1e8a,0x01ee,
    0x1e88,0x1e8e,0x01f1,0x01f1,0x1e90,0x01f4,0xa734,0xa736,
    0xa732,0x01f8,0xa724,0x01fa,0xa726,0x01fc,0xa722,0x01fe,
    0x1e02,0x0200,0x1e00,0x0202,0x1e06,0x0204,0x1e04,0x0206,
    0x1e0a,0x0208,0x1e08,0x020a,0x1e0e,0x020c,0x1e0c,0x020e,
    0x1e12,0x0210,0x1e10,0x0212,0x1e16,0x0214,0x1e14,0x0216,
    0x1e1a,0x0218,0x1e18,0x021a,0x1e1e,0x021c,0x1e1c,0x021e,
    0x1e22,0xa754,0x1e20,0x0222,0x1e26,0x0224,0x1e24,0x0226,
    0x1e2a,0x0228,0x1e28,0x022a,0x1e2e,0x022c,0x1e2c,0x022e,
    0x1e32,0x0230,0x1e30,0x0232,0x1e36,0xa756,0x1e34,0xff3a,
    0x1e3a,0xff39,0x1e38,0xff38,0x023b,0xff36,0x1e3c,0xff34,
    0x1e42,0xa654,0x0241,0xa656,0x1e46,0xa650,0x1e44,0x0246,
    0x1e4a,0x0248,0x1e48,0x024a,0x1e4e,0x024c,0x1e4c,0x024e,
    0x2c6f,0x2c6d,0x1e50,0x0181,0x0186,0xa640,0x0189,0x018a,
    0x1e5a,0x018f,0x1e58,0x0190,0x1e5e,0xa648,0x1e5c,0xa64a,
    0x0193,0xff32,0x1e60,0x0194,0x1e66,0xff30,0x1e64,0xff2f,
    0x0197,0x0196,0x1e68,0x2c62,0x1e6e,0xff2e,0x1e6c,0x019c,
    0x1e72,0x2c6e,0x019d,0xa666,0x1e76,0x019f,0x1e74,0xa662,
    0x1e7a,0xa66c,0x1e78,0xff2d,0x1e7e,0x2c64,0x1e7c,0xa66a,
    0x01a6,0xa694,0x1e80,0x01a9,0x1e86,0xa690,0x1e84,0xa692,
    0x01ae,0x0244,0x01b1,0x01b2,0x0245,0xff2c,0x1e8c,0xff2b,
    0x1e92,0xa684,0x01b7,0xa686,0xff2a,0xa680,0x1e94,0xa682,
    0x1e60,0xa68c,0xff29,0xa68e,0xff28,0xa688,0xff26,0xa68a,
    0x1ea2,0xff24,0x1ea0,0xff22,0x1ea6,0xa764,0x1ea4,0xa766,
    0x1eaa,0xa760,0x1ea8,0xa762,0x1eae,0xa76c,0x1eac,0xa76e,
    0x1eb2,0xa768,0x1eb0,0xa76a,0x1eb6,0xa784,0x1eb4,0xa786,
    0x1eba,0xa780,0x1eb8,0xa782,0x1ebe,0x1fb9,0x1ebc,0x1fb8,
    0x1ec2,0x0399,0x1ec0,0x1fcc,0x1ec6,0x1fe8,0x1ec4,0x1ffc,
    0x1eca,0x0000,0x1ec8,0x0000,0x1ece,0x0000,0x1ecc,0x0000,
    0x1ed2,0x0000,0x1ed0,0x0000,0x1ed6,0x0000,0x1ed4,0x0000,
    0x1eda,0x0000,0x1ed8,0x0000,0x1ede,0x0000,0x1edc,0x0000,
    0x1ee2,0x0000,0x1ee0,0x0000,0x1ee6,0x0000,0x1ee4,0x0000,
    0x1eea,0x0000,0x1ee8,0x0000,0x1eee,0x0000,0x1eec,0x0000,
    0x1ef2,0x0000,0x1ef0,0x0000,0x1ef6,0x0000,0x1ef4,0x0000,
    0x1efa,0x0000,0x1ef8,0x0000,0x1efe,0x0000,0x1efc,0x0000,
    0x1f0b,0x1f0a,0x1f09,0x1f08,0x1f0f,0x1f0e,0x1f0d,0x1f0c,
    0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
    0x1f1b,0x1f1a,0x1f19,0x1f18,0x0000,0x0000,0x1f1d,0x1f1c,
    0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
    0x1f2b,0x1f2a,0x1f29,0x1f28,0x1f2f,0x1f2e,0x1f2d,0x1f2c,
    0x0000,0xa73c,0x0000,0xa73e,0x0000,0xa738,0x0000,0xa73a,
    0x1f3b,0x1f3a,0x1f39,0x1f38,0x1f3f,0x1f3e,0x1f3d,0x1f3c,
    0x0000,0xa72c,0x0000,0xa72e,0x0000,0xa728,0x0000,0xa72a,
    0x1f4b,0x1f4a,0x1f49,0x1f48,0x0000,0x0399,0x1f4d,0x1f4c,
    0xff37,0xa75c,0xff35,0xa75e,0xff33,0xa758,0xff31,0xa75a,
    0x1f5b,0xa744,0x1f59,0xa746,0x1f5f,0xa740,0x1f5d,0xa742,
    0xff27,0xa74c,0xff25,0xa74e,0xff23,0xa748,0xff21,0xa74a,
    0x1f6b,0x1f6a,0x1f69,0x1f68,0x1f6f,0x1f6e,0x1f6d,0x1f6c,
    0xa77b,0x0000,0x0000,0xa77e,0x0000,0x0000,0xa779,0x0000,
    0x1fc9,0x0370,0x1fbb,0x0372,0x1fdb,0x1fda,0x1fcb,0x0376,
    0x1feb,0x1fea,0x1ff9,0x03fd,0x03fe,0x03ff,0x1ffb,0x1ffa,
    0x1f8b,0x1f8a,0x1f89,0x1f88,0x1f8f,0x1f8e,0x1f8d,0x1f8c,
    0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
    0x1f9b,0x1f9a,0x1f99,0x1f98,0x1f9f,0x1f9e,0x1f9d,0x1f9c,
    0xa78b,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
    0x1fab,0x1faa,0x1fa9,0x1fa8,0x1faf,0x1fae,0x1fad,0x1fac,
    0x0000,0x0000,0x0000,0x0000,0x0386,0x0388,0x0389,0x038a,
    0x1fbc,0x0391,0x0392,0x0393,0x0394,0x0395,0x0396,0x0397,
    0x0398,0x0399,0x039a,0x039b,0x039c,0x039d,0x039e,0x039f,
    0x03a0,0x03a1,0x03a3,0x03a3,0x03a4,0x03a5,0x03a6,0x03a7,
    0x03a8,0x03a9,0x03aa,0x03ab,0x038c,0x038e,0x038f,0x0000,
    0x0392,0x0398,0x1fd9,0x1fd8,0x0000,0x03a6,0x03a0,0x03cf,
    0x0000,0x03d8,0x0000,0x03da,0x0000,0x03dc,0x0000,0x03de,
    0x0000,0x03e0,0x1fe9,0x03e2,0x0000,0x03e4,0x1fec,0x03e6,
    0x0000,0x03e8,0x0000,0x03ea,0x0000,0x03ec,0x0000,0x03ee,
    0x039a,0x03a1,0x03f9,0x0000,0x0000,0x0395,0x0000,0x0000,
    0x03f7,0x0000,0x0000,0x03fa,0x0000,0x0000,0x0000,0x0000,
    0x04e0,0x04e2,0x24c6,0x04e4,0x24c8,0x04e6,0x04ec,0x0500,
    0x0502,0x0504,0x0506,0x0508,0x050a,0x050c,0x050e,0x0510,
    0x0512,0x0514,0x0516,0x0518,0x051a,0x051c,0x051e,0x0520,
    0x0541,0x0543,0x0545,0x0547,0x054a,0xa77d,0x054c,0x054e,
    0x2c63,0x0550,0xa750,0xa752,0x1fc8,0x1fba,0x1fca,0x1ff8
};

static sii_int
FJSRE_GetNonASCIIUpperCase(sii_int in_c)
{
    sii_int i;

    SII_ASSERT(in_c >= 0x80);
    i = ((in_c >> FJSRE_NON_ASCII_UPPER_CASE_HASH_SHIFT) ^ in_c) & FJSRE_NON_ASCII_UPPER_CASE_HASH_MASK;
    do {
        if (in_c == cFJSRE_NonASCIIUpperCaseHashTable[i].fKey) {
            return cFJSRE_NonASCIIUpperCaseDataTable[i];
        }
        i = cFJSRE_NonASCIIUpperCaseHashTable[i].fNext;
    } while (i >= 0);
    return in_c;
}

/* The followings are automatically generated from the Unicode 5.1.0's UnicodeData.txt. */
/* Keys=21, Rows=32, Cells=33, Shift=3, UsedRowRate=62.50%, MaxCellsPerCol=3, AverageCellsPerCol=1.24 */
#define FJSRE_NON_ASCII_WHITESPACE_HASH_SHIFT 3
#define FJSRE_NON_ASCII_WHITESPACE_HASH_MASK 0x001f
SII_PRIVATE SII_ROM FJSRECharHashCell cFJSRE_NonASCIIWhitespaceHashTable[33] = {
    {0xfeff, 0x0020},{0xfffe, 0x0011},{0x2002,-0x0001},{0x2003,-0x0001},{0x2004,-0x0001},{0x2005,-0x0001},{0x2006,-0x0001},{0x2007,-0x0001},
    {0x2009,-0x0001},{0x2008,-0x0001},{0x202f,-0x0001},{0x200a,-0x0001},{0x2029,-0x0001},{0x2028,-0x0001},{0x3000,-0x0001},{0x180e,-0x0001},
    {0x1680,-0x0001},{0x2001,-0x0001},{0x205f,-0x0001},{0x0000,-0x0002},{0x00a0, 0x0012},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},
    {0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},{0x0000,-0x0002},
    {0x2000, 0x000e}
};

static sii_bool
FJSRE_IsNonASCIIWhitespace(sii_int in_c)
{
    sii_int i;

    SII_ASSERT(in_c >= 0x80);
    i = ((in_c >> FJSRE_NON_ASCII_WHITESPACE_HASH_SHIFT) ^ in_c) & FJSRE_NON_ASCII_WHITESPACE_HASH_MASK;
    do {
        if (in_c == cFJSRE_NonASCIIWhitespaceHashTable[i].fKey) {
            return sii_true;
        }
        i = cFJSRE_NonASCIIWhitespaceHashTable[i].fNext;
    } while (i >= 0);
    return sii_false;
}


/*                                */
/* Bytecode dump stuffs for debug */
/*                                */

#ifdef SII_CONFIG_DEBUG
static void
FJSREVM_DebugDumpChar(sii_int in_c)
{
    if (0x20 < in_c && in_c < 0x7f) {
        SII_DPW(("%c", in_c));
    } else {
        if (in_c < 0x100) {
            SII_DPW(("\\x{%02x}", in_c));
        } else {
            SII_DPW(("\\u{%04x}", in_c));
        }
    }
}

static void
FJSREVM_DebugDumpClassChar(sii_int in_c)
{
    if (in_c == '-') {
        SII_DPW(("\\-"));
    } else if (in_c == ']') {
        SII_DPW(("\\]"));
    } else {
        FJSREVM_DebugDumpChar(in_c);
    }
}

static void
FJSREVM_DebugDumpClass(sii_byte *in_bitmap)
{
    sii_int i, head, tail;
    sii_bool hit;

    head = tail = -1;
    for (i = 0; i < 128; i++) {
        hit = FJSRE_BITMAP_HIT_BIT(in_bitmap, i);
        if (hit) {
            if (head < 0) {
                head = tail = i;
            } else {
                tail = i;
            }
        } else {
            if (head >= 0) {
                if (head == tail) {
                    FJSREVM_DebugDumpClassChar(head);
                } else {
                    FJSREVM_DebugDumpClassChar(head);
                    if (tail - head > 1) {
                        SII_DPW(("-"));
                    }
                    FJSREVM_DebugDumpClassChar(tail);
                }
                head = tail = -1;
            }
        }
    }
    if (head >= 0) {
        if (head == tail) {
            FJSREVM_DebugDumpClassChar(head);
        } else {
            FJSREVM_DebugDumpClassChar(head);
            if (tail - head > 1) {
                SII_DPW(("-"));
            }
            FJSREVM_DebugDumpClassChar(tail);
        }
    }
}

static void
FJSREVM_DebugDumpXClass(sii_byte *in_bitmap)
{
    sii_byte *xdata;
    sii_int head, tail, op;

    FJSREVM_DebugDumpClass(in_bitmap);
    SII_DPW(("]["));
    xdata = in_bitmap + 16 + FJSRE_BYTECODE_XCLASS_DATA_LENGTH_SIZE;
    while ((op = *xdata++) != FJSRE_BYTECODE_XCLASS_DATA_OP_END) {
        if (op == FJSRE_BYTECODE_XCLASS_DATA_OP_SINGLE) {
            head = FJSRE_BYTECODE_GET_XCLASS_DATA_CHAR(xdata);
            xdata += FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE;
            FJSREVM_DebugDumpChar(head);
        } else {
            SII_ASSERT(op == FJSRE_BYTECODE_XCLASS_DATA_OP_RANGE);
            head = FJSRE_BYTECODE_GET_XCLASS_DATA_CHAR(xdata);
            xdata += FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE;
            tail = FJSRE_BYTECODE_GET_XCLASS_DATA_CHAR(xdata);
            xdata += FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE;
            FJSREVM_DebugDumpChar(head);
            SII_DPW(("-"));
            FJSREVM_DebugDumpChar(tail);
        }
    }
}

static sii_char *
FJSREVM_DebugDumpGetByteCodeName(sii_int in_op)
{
    sii_char *s;

    if (in_op <= FJSRE_BYTECODE_ASCII_STRING_MAX_LENGTH) {
        SII_ASSERT(in_op >= FJSRE_BYTECODE_OP_ASCII_STRING_ONE);
        s = SII_T("ASCII_STRING");
        return s;
    }
    switch (in_op) {
    /* end */
    case FJSRE_BYTECODE_OP_END:
        s = SII_T("END");
        break;
    /* branch */
    case FJSRE_BYTECODE_OP_BRANCH:
        s = SII_T("BRANCH");
        break;
    /* assertion */
    case FJSRE_BYTECODE_OP_STARTING_POSITION:
        s = SII_T("STARTING_POSITION");
        break;
    case FJSRE_BYTECODE_OP_ENDING_POSITION:
        s = SII_T("ENDING_POSITION");
        break;
    case FJSRE_BYTECODE_OP_WORD_BOUNDARY:
        s = SII_T("WORD_BOUNDARY");
        break;
    case FJSRE_BYTECODE_OP_NOT_WORD_BOUNDARY:
        s = SII_T("NOT_WORD_BOUNDARY");
        break;
    /* character */
    case FJSRE_BYTECODE_OP_CHAR:
        s = SII_T("CHAR");
        break;
    case FJSRE_BYTECODE_OP_ANY_CHAR:
        s = SII_T("ANY_CHAR");
        break;
    /* character class escape */
    case FJSRE_BYTECODE_OP_DIGIT_CHAR:
        s = SII_T("DIGIT_CHAR");
        break;
    case FJSRE_BYTECODE_OP_NOT_DIGIT_CHAR:
        s = SII_T("NOT_DIGIT_CHAR");
        break;
    case FJSRE_BYTECODE_OP_WHITESPACE_CHAR:
        s = SII_T("WHITESPACE_CHAR");
        break;
    case FJSRE_BYTECODE_OP_NOT_WHITESPACE_CHAR:
        s = SII_T("NOT_WHITESPACE_CHAR");
        break;
    case FJSRE_BYTECODE_OP_WORD_CHAR:
        s = SII_T("WORD_CHAR");
        break;
    case FJSRE_BYTECODE_OP_NOT_WORD_CHAR:
        s = SII_T("NOT_WORD_CHAR");
        break;
    /* character class  */
    case FJSRE_BYTECODE_OP_CLASS:
        s = SII_T("CLASS");
        break;
    case FJSRE_BYTECODE_OP_CLASS_NON_ASCII:
        s = SII_T("CLASS_NON_ASCII");
        break;
    case FJSRE_BYTECODE_OP_CLASS_WHITESPACE:
        s = SII_T("CLASS_WHITESPACE");
        break;
    case FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE:
        s = SII_T("CLASS_NOT_WHITESPACE");
        break;
    case FJSRE_BYTECODE_OP_XCLASS:
        s = SII_T("XCLASS");
        break;
    case FJSRE_BYTECODE_OP_XCLASS_NON_ASCII:
        s = SII_T("XCLASS_NON_ASCII");
        break;
    case FJSRE_BYTECODE_OP_XCLASS_WHITESPACE:
        s = SII_T("XCLASS_WHITESPACE");
        break;
    case FJSRE_BYTECODE_OP_XCLASS_NOT_WHITESPACE:
        s = SII_T("XCLASS_NOT_WHITESPACE");
        break;
    case FJSRE_BYTECODE_OP_NEGATE_XCLASS:
        s = SII_T("NEGATE_XCLASS");
        break;
    case FJSRE_BYTECODE_OP_NEGATE_XCLASS_NON_ASCII:
        s = SII_T("NEGATE_XCLASS_NON_ASCII");
        break;
    case FJSRE_BYTECODE_OP_NEGATE_XCLASS_WHITESPACE:
        s = SII_T("NEGATE_XCLASS_WHITESPACE");
        break;
    case FJSRE_BYTECODE_OP_NEGATE_XCLASS_NOT_WHITESPACE:
        s = SII_T("NEGATE_XCLASS_NOT_WHITESPACE");
        break;
    /* back referrence */
    case FJSRE_BYTECODE_OP_BACK_REFERENCE:
        s = SII_T("BACK_REFERENCE");
        break;
    /* group */
    case FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE:
        s = SII_T("OPEN_GROUP_ONCE");
        break;
    case FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_ONCE:
        s = SII_T("OPEN_GROUP_GREEDY_ZERO_OR_ONCE");
        break;
    case FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_ONCE:
        s = SII_T("OPEN_GROUP_RELUCTANT_ZERO_OR_ONCE");
        break;
    case FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_MORE:
        s = SII_T("OPEN_GROUP_GREEDY_ZERO_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_MORE:
        s = SII_T("OPEN_GROUP_RELUCTANT_ZERO_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_OPEN_GROUP_EXPANDED_ONCE:
        s = SII_T("OPEN_GROUP_EXPANDED_ONCE");
        break;
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_ONCE:
        s = SII_T("OPEN_CAPTURE_GROUP_ONCE");
        break;
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE:
        s = SII_T("OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE");
        break;
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE:
        s = SII_T("OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE");
        break;
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE:
        s = SII_T("OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE:
        s = SII_T("OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_EXPANDED_ONCE:
        s = SII_T("OPEN_CAPTURE_GROUP_EXPANDED_ONCE");
        break;
    case FJSRE_BYTECODE_OP_OPEN_POSITIVE_LOOKAHEAD_GROUP:
        s = SII_T("OPEN_POSITIVE_LOOKAHEAD_GROUP");
        break;
    case FJSRE_BYTECODE_OP_OPEN_NEGATIVE_LOOKAHEAD_GROUP:
        s = SII_T("OPEN_NEGATIVE_LOOKAHEAD_GROUP");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_GROUP_ONCE:
        s = SII_T("CLOSE_GROUP_ONCE");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_ONCE:
        s = SII_T("CLOSE_GROUP_GREEDY_ZERO_OR_ONCE");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_ONCE:
        s = SII_T("CLOSE_GROUP_RELUCTANT_ZERO_OR_ONCE");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_MORE:
        s = SII_T("CLOSE_GROUP_GREEDY_ZERO_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_MORE:
        s = SII_T("CLOSE_GROUP_RELUCTANT_ZERO_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_GROUP_EXPANDED_ONCE:
        s = SII_T("CLOSE_GROUP_EXPANDED_ONCE");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_ONCE:
        s = SII_T("CLOSE_CAPTURE_GROUP_ONCE");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE:
        s = SII_T("CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE:
        s = SII_T("CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE:
        s = SII_T("CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE:
        s = SII_T("CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_EXPANDED_ONCE:
        s = SII_T("CLOSE_CAPTURE_GROUP_EXPANDED_ONCE");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_POSITIVE_LOOKAHEAD_GROUP:
        s = SII_T("CLOSE_POSITIVE_LOOKAHEAD_GROUP");
        break;
    case FJSRE_BYTECODE_OP_CLOSE_NEGATIVE_LOOKAHEAD_GROUP:
        s = SII_T("CLOSE_NEGATIVE_LOOKAHEAD_GROUP");
        break;
    /* quantifier */
    case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ZERO_OR_ONCE:
        s = SII_T("QUANTIFIER_GREEDY_ZERO_OR_ONCE");
        break;
    case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ZERO_OR_ONCE:
        s = SII_T("QUANTIFIER_RELUCTANT_ZERO_OR_ONCE");
        break;
    case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ZERO_OR_MORE:
        s = SII_T("QUANTIFIER_GREEDY_ZERO_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ZERO_OR_MORE:
        s = SII_T("QUANTIFIER_RELUCTANT_ZERO_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ONCE_OR_MORE:
        s = SII_T("QUANTIFIER_GREEDY_ONCE_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ONCE_OR_MORE:
        s = SII_T("QUANTIFIER_RELUCTANT_ONCE_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_EXACT_OR_MORE:
        s = SII_T("QUANTIFIER_GREEDY_EXACT_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_EXACT_OR_MORE:
        s = SII_T("QUANTIFIER_RELUCTANT_EXACT_OR_MORE");
        break;
    case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_RANGE:
        s = SII_T("QUANTIFIER_GREEDY_RANGE");
        break;
    case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_RANGE:
        s = SII_T("QUANTIFIER_RELUCTANT_RANGE");
        break;
    case FJSRE_BYTECODE_OP_QUANTIFIER_EXACT:
        s = SII_T("QUANTIFIER_EXACT");
        break;
    /* unknow bytecode */
    default:
        s = SII_T("(unknow bytecode)");
        break;
    }
    return s;
}

static sii_bool
FJSREVM_DebugDumpByteCode(sii_byte *in_bytecode)
{
    sii_byte *bytecode;
    sii_char *s;
    sii_int op, c;
    sii_int quantifier_min, quantifier_max;
    sii_int branch_relative, head_capture_index, tail_capture_index, reference_index;

    bytecode = in_bytecode;
    for (;;) {
        op = *bytecode;
        s = FJSREVM_DebugDumpGetByteCodeName(op);
        if (op <= FJSRE_BYTECODE_ASCII_STRING_MAX_LENGTH) {
            SII_ASSERT(op >= FJSRE_BYTECODE_OP_ASCII_STRING_ONE);
            SII_DPW(("%4d:   ", bytecode - in_bytecode));
            bytecode += 1;
            while (op-- > 0) {
                c = *bytecode++;
                FJSREVM_DebugDumpChar(c);
            }
            SII_DP(("(%s)", s));
            continue;
        }
        SII_DPW(("%4d: ", bytecode - in_bytecode));
        switch (op) {
        /* end */
        case FJSRE_BYTECODE_OP_END:
            SII_DP(("%s", s));
            return sii_true;
        /* branch */
        case FJSRE_BYTECODE_OP_BRANCH:
            branch_relative = FJSRE_BYTECODE_GET_BRANCH_RELATIVE(bytecode);
            SII_DP(("%s (%d)", s, branch_relative));
            bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
            break;
        /* assertion */
        case FJSRE_BYTECODE_OP_STARTING_POSITION:
            SII_DP(("  ^(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_ENDING_POSITION:
            SII_DP(("  $(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_WORD_BOUNDARY:
            SII_DP(("  \\b(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_NOT_WORD_BOUNDARY:
            SII_DP(("  \\B(%s)", s));
            bytecode += 1;
            break;
        /* character */
        case FJSRE_BYTECODE_OP_CHAR:
            c = FJSRE_BYTECODE_GET_CHAR(bytecode);
            SII_DPW(("  "));
            FJSREVM_DebugDumpChar(c);
            SII_DP(("(%s)", s));
            bytecode += (1 + FJSRE_BYTECODE_CHAR_SIZE);
            break;
        /* any character */
        case FJSRE_BYTECODE_OP_ANY_CHAR:
            SII_DP(("  .(%s)", s));
            bytecode += 1;
            break;
        /* character class escape */
        case FJSRE_BYTECODE_OP_DIGIT_CHAR:
            SII_DP(("  \\d(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_NOT_DIGIT_CHAR:
            SII_DP(("  \\D(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_WHITESPACE_CHAR:
            SII_DP(("  \\s(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_NOT_WHITESPACE_CHAR:
            SII_DP(("  \\S(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_WORD_CHAR:
            SII_DP(("  \\w(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_NOT_WORD_CHAR:
            SII_DP(("  \\W(%s)", s));
            bytecode += 1;
            break;
        /* character class */
        case FJSRE_BYTECODE_OP_CLASS:
        case FJSRE_BYTECODE_OP_CLASS_NON_ASCII:
        case FJSRE_BYTECODE_OP_CLASS_WHITESPACE:
        case FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE:
            SII_DPW(("  ["));
            FJSREVM_DebugDumpClass(bytecode + 1);
            SII_DP(("](%s)", s));
            bytecode += (1 + 16);
            break;
        case FJSRE_BYTECODE_OP_XCLASS:
        case FJSRE_BYTECODE_OP_XCLASS_NON_ASCII:
        case FJSRE_BYTECODE_OP_XCLASS_WHITESPACE:
        case FJSRE_BYTECODE_OP_XCLASS_NOT_WHITESPACE:
        case FJSRE_BYTECODE_OP_NEGATE_XCLASS:
        case FJSRE_BYTECODE_OP_NEGATE_XCLASS_NON_ASCII:
        case FJSRE_BYTECODE_OP_NEGATE_XCLASS_WHITESPACE:
        case FJSRE_BYTECODE_OP_NEGATE_XCLASS_NOT_WHITESPACE:
            SII_DPW(("  ["));
            FJSREVM_DebugDumpXClass(bytecode + 1);
            SII_DP(("](%s)", s));
            bytecode += (1 + 16);
            bytecode += FJSRE_BYTECODE_GET_XCLASS_DATA_LENGTH(bytecode);
            break;
        /* back reference */
        case FJSRE_BYTECODE_OP_BACK_REFERENCE:
            reference_index = FJSRE_BYTECODE_GET_REFERENCE_INDEX(bytecode);
            SII_DP(("  \\%d(%s)", reference_index, s));
            bytecode += (1 + FJSRE_BYTECODE_CAPTURE_INDEX_SIZE);
            break;
        /* group, capture group and lookahead group */
        case FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_MORE:
        case FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_MORE:
        case FJSRE_BYTECODE_OP_OPEN_GROUP_EXPANDED_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE:
        case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE:
        case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_EXPANDED_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_POSITIVE_LOOKAHEAD_GROUP:
        case FJSRE_BYTECODE_OP_OPEN_NEGATIVE_LOOKAHEAD_GROUP:
            branch_relative = FJSRE_BYTECODE_GET_BRANCH_RELATIVE(bytecode);
            head_capture_index = FJSRE_BYTECODE_GET_HEAD_CAPTURE_INDEX(bytecode);
            tail_capture_index = FJSRE_BYTECODE_GET_TAIL_CAPTURE_INDEX(bytecode);
            SII_DP(("%s %d - %d (%d)", s, head_capture_index, tail_capture_index, branch_relative));
            bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE + FJSRE_BYTECODE_CAPTURE_INDEX_SIZE * 2);
            break;
        case FJSRE_BYTECODE_OP_CLOSE_GROUP_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_MORE:
        case FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_MORE:
        case FJSRE_BYTECODE_OP_CLOSE_GROUP_EXPANDED_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE:
        case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE:
        case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_EXPANDED_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_POSITIVE_LOOKAHEAD_GROUP:
        case FJSRE_BYTECODE_OP_CLOSE_NEGATIVE_LOOKAHEAD_GROUP:
            branch_relative = FJSRE_BYTECODE_GET_BRANCH_RELATIVE(bytecode);
            SII_DP(("%s (%d)", s, branch_relative));
            bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
            break;
        /* quantifier */
        case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ZERO_OR_ONCE:
            SII_DP((" ?(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ZERO_OR_ONCE:
            SII_DP((" ?""?(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ZERO_OR_MORE:
            SII_DP((" *(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ZERO_OR_MORE:
            SII_DP((" *?(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ONCE_OR_MORE:
            SII_DP((" +(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ONCE_OR_MORE:
            SII_DP((" +?(%s)", s));
            bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_EXACT_OR_MORE:
            quantifier_min = FJSRE_BYTECODE_GET_QUANTIFIER_MIN(bytecode);
            SII_DP((" {%d,}(%s)", quantifier_min, s));
            bytecode += (1 + FJSRE_BYTECODE_QUANTIFIER_SIZE);
            break;
        case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_EXACT_OR_MORE:
            quantifier_min = FJSRE_BYTECODE_GET_QUANTIFIER_MIN(bytecode);
            SII_DP((" {%d,}?(%s)", quantifier_min, s));
            bytecode += (1 + FJSRE_BYTECODE_QUANTIFIER_SIZE);
            break;
        case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_RANGE:
            quantifier_min = FJSRE_BYTECODE_GET_QUANTIFIER_MIN(bytecode);
            quantifier_max = FJSRE_BYTECODE_GET_QUANTIFIER_MAX(bytecode);
            SII_DP((" {%d,%d}(%s)", quantifier_min, quantifier_max, s));
            bytecode += (1 + FJSRE_BYTECODE_QUANTIFIER_SIZE * 2);
            break;
        case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_RANGE:
            quantifier_min = FJSRE_BYTECODE_GET_QUANTIFIER_MIN(bytecode);
            quantifier_max = FJSRE_BYTECODE_GET_QUANTIFIER_MAX(bytecode);
            SII_DP((" {%d,%d}?(%s)", quantifier_min, quantifier_max, s));
            bytecode += (1 + FJSRE_BYTECODE_QUANTIFIER_SIZE * 2);
            break;
        case FJSRE_BYTECODE_OP_QUANTIFIER_EXACT:
            quantifier_min = FJSRE_BYTECODE_GET_QUANTIFIER_MIN(bytecode);
            SII_DP((" {%d}(%s)", quantifier_min, s));
            bytecode += (1 + FJSRE_BYTECODE_QUANTIFIER_SIZE);
            break;
        /* unknow bytecode */
        default:
            FJSRE_NEVER_REACH_HERE;
            break;
        }
    }
}
#endif


/*                 */
/* Compiler stuffs */
/*                 */

#define FJSRE_BYTECODE_SIZE_LIMIT FJSRE_BYTECODE_BRANCH_RELATIVE_LIMIT
#define FJSRE_COMPILE_OPTIONS (FJSRE_OPTION_FLAG_CASELESS | FJSRE_OPTION_FLAG_MULTILINE | FJSRE_OPTION_FLAG_ANCHORED)

enum {
    /* Note; FJSRECompileState_GetEscapeValue() return a negative value actually, so it cannot use 0. */
    FJSRECompileState_ESCAPE_b = 1,
    FJSRECompileState_ESCAPE_B,
    FJSRECompileState_ESCAPE_d,
    FJSRECompileState_ESCAPE_D,
    FJSRECompileState_ESCAPE_s,
    FJSRECompileState_ESCAPE_S,
    FJSRECompileState_ESCAPE_w,
    FJSRECompileState_ESCAPE_W,
    FJSRECompileState_ESCAPE_BACK_REFERENCE_BIAS
};

#define FJSRECompileState_CLASS_FLAG_NONE           0x00
#define FJSRECompileState_CLASS_FLAG_NOT_WHITESPACE 0x01
#define FJSRECompileState_CLASS_FLAG_WHITESPACE     0x02
#define FJSRECompileState_CLASS_FLAG_NOT_WORD       0x04
#define FJSRECompileState_CLASS_FLAG_WORD           0x08
#define FJSRECompileState_CLASS_FLAG_NOT_DIGIT      0x10
#define FJSRECompileState_CLASS_FLAG_DIGIT          0x20
#define FJSRECompileState_CLASS_FLAG_NEGATE         0x40
#define FJSRECompileState_CLASS_FLAG_XCLASS         0x80

struct FJSRECompileContext_ {
    sii_int fOpenedGroupByteCodeOffset;
    sii_int fPreviousBranchByteCodeOffset;
};
typedef struct FJSRECompileContext_ FJSRECompileContext;

struct FJSRECompileState_ {
    /* The following variables will be initialized at FJSRE_New(). */
    FBag *fBag;
    sii_wchar *fHeadPattern;
    sii_wchar *fTailPattern;
    sii_int fOptions;
    /* The following variables will be initialized at FJSRECompileState_Open() */
    sii_int fGroupNumber;
    sii_int fCaptureGroupNumber;
    FJSRECompileContext *fContextBuffer;
    FJSRECompileContext *fContext;
    sii_byte *fXClassDataBuffer;
    sii_int fXClassDataBufferSize;
    sii_int fCurrentXClassDataLength;
    sii_byte *fByteCodeBuffer;
    sii_int fByteCodeBufferSize;
    sii_int fCurrentByteCodeLength;
    sii_char fASCIICharBuffer[FJSRE_BYTECODE_ASCII_STRING_MAX_LENGTH];
    sii_int fCurrentASCIICharLength;
    sii_int fQuantifiableByteCodeOffset;
    sii_int fOpenedCaptureGroupCount;
    sii_int fQuantifierCount;
    FJSREVMCaptureState *fCaptureStateBuffer;
    /* The following variables will be initialized at FJSRECompileState_FindStepStoneRoot(). */
    sii_int fStepStoneNumber;
    sii_byte fFirstStepStoneBitmap[16];
    sii_byte fSecondStepStoneBitmap[16];
    /* The following variables will be initialized at the place where an error occurred. */
    sii_int fErrorCode;
    sii_int fErrorOffset;
};
typedef struct FJSRECompileState_ FJSRECompileState;

SII_PRIVATE SII_ROM sii_byte cFJSRECompileState_ClassByteCodeOPTable[256] = {
        /* The followings are OP_CLASS_XXX. It means do not have extended data. */
    /* []               */  FJSRE_BYTECODE_OP_CLASS,
    /* [\S]             */  FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE,
    /* [\s]             */  FJSRE_BYTECODE_OP_CLASS_WHITESPACE,
    /* [\s\S]           */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\W]             */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\W\S]           */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\W\s]           */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\W\s\S]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\w]             */  FJSRE_BYTECODE_OP_CLASS,
    /* [\w\S]           */  FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE,
    /* [\w\s]           */  FJSRE_BYTECODE_OP_CLASS_WHITESPACE,
    /* [\w\s\S]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\w\W]           */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\w\W\S]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\w\W\s]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\w\W\s\S]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\D]             */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\D\S]           */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\D\s]           */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\D\s\S]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\D\W]           */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\D\W\S]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\D\W\s]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\D\W\s\S]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\D\w]           */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\D\w\S]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\D\w\s]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\D\w\s\S]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\D\w\W]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\D\w\W\S]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\D\w\W\s]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\D\w\W\s\S]     */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d]             */  FJSRE_BYTECODE_OP_CLASS,
    /* [\d\S]           */  FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE,
    /* [\d\s]           */  FJSRE_BYTECODE_OP_CLASS_WHITESPACE,
    /* [\d\s\S]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\W]           */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\d\W\S]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\d\W\s]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [\d\W\s\S]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\w]           */  FJSRE_BYTECODE_OP_CLASS,
    /* [\d\w\S]         */  FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE,
    /* [\d\w\s]         */  FJSRE_BYTECODE_OP_CLASS_WHITESPACE,
    /* [\d\w\s\S]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\w\W]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\w\W\S]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\w\W\s]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\w\W\s\S]     */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D]           */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\S]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\s]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\s\S]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\W]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\W\S]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\W\s]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\W\s\S]     */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\w]         */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\w\S]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\w\s]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\w\s\S]     */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\w\W]       */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\w\W\S]     */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\w\W\s]     */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [\d\D\w\W\s\S]   */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,      /* Note; Always match */
    /* [^]              */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [^\S]            */  FJSRE_BYTECODE_OP_CLASS_WHITESPACE,
    /* [^\s]            */  FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE,
    /* [^\s\S]          */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\W]            */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\W\S]          */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\W\s]          */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\W\s\S]        */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\w]            */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [^\w\S]          */  FJSRE_BYTECODE_OP_CLASS_WHITESPACE,
    /* [^\w\s]          */  FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE,
    /* [^\w\s\S]        */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\w\W]          */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\w\W\S]        */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\w\W\s]        */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\w\W\s\S]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\D]            */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\D\S]          */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\D\s]          */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\D\s\S]        */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\D\W]          */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\D\W\S]        */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\D\W\s]        */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\D\W\s\S]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\D\w]          */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\D\w\S]        */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\D\w\s]        */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\D\w\s\S]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\D\w\W]        */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\D\w\W\S]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\D\w\W\s]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\D\w\W\s\S]    */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d]            */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [^\d\S]          */  FJSRE_BYTECODE_OP_CLASS_WHITESPACE,
    /* [^\d\s]          */  FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE,
    /* [^\d\s\S]        */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\W]          */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\d\W\S]        */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\d\W\s]        */  FJSRE_BYTECODE_OP_CLASS,
    /* [^\d\W\s\S]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\w]          */  FJSRE_BYTECODE_OP_CLASS_NON_ASCII,
    /* [^\d\w\S]        */  FJSRE_BYTECODE_OP_CLASS_WHITESPACE,
    /* [^\d\w\s]        */  FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE,
    /* [^\d\w\s\S]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\w\W]        */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\w\W\S]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\w\W\s]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\w\W\s\S]    */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D]          */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\S]        */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\s]        */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\s\S]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\W]        */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\W\S]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\W\s]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\W\s\S]    */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\w]        */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\w\S]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\w\s]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\w\s\S]    */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\w\W]      */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\w\W\S]    */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\w\W\s]    */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */
    /* [^\d\D\w\W\s\S]  */  FJSRE_BYTECODE_OP_CLASS,                /* Note; Never match */

        /* The followings are OP_XCLASS_XXX or OP_NEGATE_XCLASS_XXX. It means have extended data. */
    /* []               */  FJSRE_BYTECODE_OP_XCLASS,
    /* [\S]             */  FJSRE_BYTECODE_OP_XCLASS_NOT_WHITESPACE,
    /* [\s]             */  FJSRE_BYTECODE_OP_XCLASS_WHITESPACE,
    /* [\s\S]           */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\W]             */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\W\S]           */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\W\s]           */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\W\s\S]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\w]             */  FJSRE_BYTECODE_OP_XCLASS,
    /* [\w\S]           */  FJSRE_BYTECODE_OP_XCLASS_NOT_WHITESPACE,
    /* [\w\s]           */  FJSRE_BYTECODE_OP_XCLASS_WHITESPACE,
    /* [\w\s\S]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\w\W]           */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\w\W\S]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\w\W\s]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\w\W\s\S]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\D]             */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\D\S]           */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\D\s]           */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\D\s\S]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\D\W]           */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\D\W\S]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\D\W\s]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\D\W\s\S]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\D\w]           */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\D\w\S]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\D\w\s]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\D\w\s\S]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\D\w\W]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\D\w\W\S]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\D\w\W\s]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\D\w\W\s\S]     */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d]             */  FJSRE_BYTECODE_OP_XCLASS,
    /* [\d\S]           */  FJSRE_BYTECODE_OP_XCLASS_NOT_WHITESPACE,
    /* [\d\s]           */  FJSRE_BYTECODE_OP_XCLASS_WHITESPACE,
    /* [\d\s\S]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\W]           */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\d\W\S]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\d\W\s]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,
    /* [\d\W\s\S]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\w]           */  FJSRE_BYTECODE_OP_XCLASS,
    /* [\d\w\S]         */  FJSRE_BYTECODE_OP_XCLASS_NOT_WHITESPACE,
    /* [\d\w\s]         */  FJSRE_BYTECODE_OP_XCLASS_WHITESPACE,
    /* [\d\w\s\S]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\w\W]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\w\W\S]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\w\W\s]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\w\W\s\S]     */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D]           */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\S]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\s]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\s\S]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\W]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\W\S]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\W\s]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\W\s\S]     */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\w]         */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\w\S]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\w\s]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\w\s\S]     */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\w\W]       */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\w\W\S]     */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\w\W\s]     */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [\d\D\w\W\s\S]   */  FJSRE_BYTECODE_OP_XCLASS_NON_ASCII,     /* Note; Always match */
    /* [^]              */  FJSRE_BYTECODE_OP_NEGATE_XCLASS_NON_ASCII,
    /* [^\S]            */  FJSRE_BYTECODE_OP_NEGATE_XCLASS_WHITESPACE,
    /* [^\s]            */  FJSRE_BYTECODE_OP_NEGATE_XCLASS_NOT_WHITESPACE,
    /* [^\s\S]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\W]            */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\W\S]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\W\s]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\W\s\S]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\w]            */  FJSRE_BYTECODE_OP_NEGATE_XCLASS_NON_ASCII,
    /* [^\w\S]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS_WHITESPACE,
    /* [^\w\s]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS_NOT_WHITESPACE,
    /* [^\w\s\S]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\w\W]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\w\W\S]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\w\W\s]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\w\W\s\S]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\D]            */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\D\S]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\D\s]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\D\s\S]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\D\W]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\D\W\S]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\D\W\s]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\D\W\s\S]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\D\w]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\D\w\S]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\D\w\s]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\D\w\s\S]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\D\w\W]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\D\w\W\S]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\D\w\W\s]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\D\w\W\s\S]    */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d]            */  FJSRE_BYTECODE_OP_NEGATE_XCLASS_NON_ASCII,
    /* [^\d\S]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS_WHITESPACE,
    /* [^\d\s]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS_NOT_WHITESPACE,
    /* [^\d\s\S]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\W]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\d\W\S]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\d\W\s]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,
    /* [^\d\W\s\S]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\w]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS_NON_ASCII,
    /* [^\d\w\S]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS_WHITESPACE,
    /* [^\d\w\s]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS_NOT_WHITESPACE,
    /* [^\d\w\s\S]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\w\W]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\w\W\S]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\w\W\s]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\w\W\s\S]    */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D]          */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\S]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\s]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\s\S]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\W]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\W\S]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\W\s]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\W\s\S]    */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\w]        */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\w\S]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\w\s]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\w\s\S]    */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\w\W]      */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\w\W\S]    */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\w\W\s]    */  FJSRE_BYTECODE_OP_NEGATE_XCLASS,        /* Note; Never match */
    /* [^\d\D\w\W\s\S]  */  FJSRE_BYTECODE_OP_NEGATE_XCLASS         /* Note; Never match */
};

static sii_int
FJSRECompileState_GetEscapeValue(FJSRECompileState *self, sii_wchar **inout_pattern, sii_bool in_class)
{
    sii_wchar *s, *t;
    sii_int c, cc, i;

    s = *inout_pattern; SII_ASSERT(s < self->fTailPattern);
    c = FJSRE_WCHAR_GET_FORWARD(s);
    switch (c) {
    /* Handle a literal character escape */
    case 'f':
        c = '\f';
        break;
    case 'n':
        c = '\n';
        break;
    case 'r':
        c = '\r';
        break;
    case 't':
        c = '\t';
        break;
    case 'v':
        c = '\v';
        break;
    /* Handle a character class escape */
    case 'B':
        c = in_class ? 'B' : -FJSRECompileState_ESCAPE_B;
        break;
    case 'b':
        c = in_class ? '\b' : -FJSRECompileState_ESCAPE_b;
        break;
    case 'D':
        c = -FJSRECompileState_ESCAPE_D;
        break;
    case 'd':
        c = -FJSRECompileState_ESCAPE_d;
        break;
    case 'S':
        c = -FJSRECompileState_ESCAPE_S;
        break;
    case 's':
        c = -FJSRECompileState_ESCAPE_s;
        break;
    case 'W':
        c = -FJSRECompileState_ESCAPE_W;
        break;
    case 'w':
        c = -FJSRECompileState_ESCAPE_w;
        break;
    /* Handle back reference escape */
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7':
    case '8':
    case '9':
        /* Note; It's standard implementation, not ECMA-262 3rd closely. */
        if (!in_class) {
            t = s;
            i = c - '0';
            for (;;) {
                if (s < self->fTailPattern) {
                    cc = FJSRE_WCHAR_GET_FORWARD(s);
                    if (cc < 0x80 && FJSRE_BITMAP_HIT_BIT(cFJSRE_DigitCharBitmap, cc)) {
                        i = i * 10 + cc - '0';
                        if (i <= FJSRE_BYTECODE_CAPTURE_INDEX_LIMIT) {
                            continue;
                        }
                    }
                    FJSRE_WCHAR_BACKWARD(s);
                }
                break;
            }
            if (i <= self->fCaptureGroupNumber) {
                c = -(i + FJSRECompileState_ESCAPE_BACK_REFERENCE_BIAS);
                break;
            }
            s = t;
        }
        if (c > '7') {
            break;
        }
        /* Fall through */
    /* Handle an octal escape sequence */
    case '0':
        c -= '0';
        for (i = 0; i < 2; i++) {
            if (s < self->fTailPattern) {
                cc = FJSRE_WCHAR_GET_FORWARD(s);
                if ('0' <= cc && cc <= '7') {
                    c = c * 8 + cc - '0';
                    continue;
                }
                FJSRE_WCHAR_BACKWARD(s);
            }
            break;
        }
        break;
    /* Handle a hex digit escape sequence */
    case 'x':
        /* Note; It's standard implementation, not ECMA-262 3rd closely. */
        t = s;
        c = 0;
        for (i = 0; i < 2; i++) {
            if (s < self->fTailPattern) {
                cc = FJSRE_WCHAR_GET_FORWARD(s);
                if (cc < 0x80 && FJSRE_BITMAP_HIT_BIT(cFJSRE_XDigitCharBitmap, cc)) {
                    cc = cFJSRE_ASCIIUpperCaseTable[cc];
                    c = c * 16 + cc - ((cc < 'A') ? '0' : ('A' - 10));
                    continue;
                }
            }
            c = 'x'; /* Treat as a literal character */
            s = t;
            break;
        }
        break;
    /* Handle an unicode escape sequence */
    case 'u':
        /* Note; It's standard implementation, not ECMA-262 3rd closely. */
        t = s;
        c = 0;
        for (i = 0; i < 4; i++) {
            if (s < self->fTailPattern) {
                cc = FJSRE_WCHAR_GET_FORWARD(s);
                if (cc < 0x80 && FJSRE_BITMAP_HIT_BIT(cFJSRE_XDigitCharBitmap, cc)) {
                    cc = cFJSRE_ASCIIUpperCaseTable[cc];
                    c = c * 16 + cc - ((cc < 'A') ? '0' : ('A' - 10));
                    continue;
                }
            }
            c = 'u'; /* Treat as a literal character */
            s = t;
            break;
        }
        break;
    /* Handle \c. */
    case 'c':
        /* Note; It's standard implementation, not ECMA-262 3rd closely. */
        if (s < self->fTailPattern) {
            c = FJSRE_WCHAR_GET_FORWARD(s);
            if (('A' <= c && c <= 'Z') || ('a' <= c && c <= 'z')) {
                c %= 32;
            } else {
                c = 'c'; /* Treat as a literal character */
                FJSRE_WCHAR_BACKWARD(s);
            }
        } else {
            /* Do nothing. \c at end of pattern treats as 'c'. */
        }
        break;
    /* Handle a literal character */
    default:
        /* Do nothing */
        break;
    }
    *inout_pattern = s;
    return c;
}

static sii_bool
FJSRECompileState_GetDigitsQuantifier(FJSRECompileState *self, sii_wchar **inout_pattern, sii_int *out_min, sii_int *out_max)
{
    sii_wchar *s;
    sii_int c, min, max;

    /* Note; It's standard implementation, not ECMA-262 3rd closely. */
    s = *inout_pattern;
    if (s >= self->fTailPattern) {
        return sii_false;
    }
    min = 0;
    max = -1;
    c = FJSRE_WCHAR_GET_FORWARD(s);
    if (c >= 0x80 || !FJSRE_BITMAP_HIT_BIT(cFJSRE_DigitCharBitmap, c)) {
        return sii_false;
    }
    do {
        if (min < FJSRE_BYTECODE_QUANTIFIER_LIMIT) {
            min = min * 10 + c - '0';
        }
        if (s >= self->fTailPattern) {
            return sii_false;
        }
        c = FJSRE_WCHAR_GET_FORWARD(s);
    } while (c < 0x80 && FJSRE_BITMAP_HIT_BIT(cFJSRE_DigitCharBitmap, c));
    if (c == '}') {
        max = min; /* {m} */
    } else {
        if (c != ',') {
            return sii_false;
        }
        if (s >= self->fTailPattern) {
            return sii_false;
        }
        c = FJSRE_WCHAR_GET_FORWARD(s);
        if (c != '}') {
            if (c >= 0x80 || !FJSRE_BITMAP_HIT_BIT(cFJSRE_DigitCharBitmap, c)) {
                return sii_false;
            }
            max = 0;
            do {
                if (max < FJSRE_BYTECODE_QUANTIFIER_LIMIT) {
                    max = max * 10 + c - '0';
                }
                if (s >= self->fTailPattern) {
                    return sii_false;
                }
                c = FJSRE_WCHAR_GET_FORWARD(s);
            } while (c < 0x80 && FJSRE_BITMAP_HIT_BIT(cFJSRE_DigitCharBitmap, c));
            if (c != '}') {
                return sii_false;
            }
        }
    }
    *inout_pattern = s;
    *out_min = min; /* {m} : m , {m,} : m  , {m,n} : m */
    *out_max = max; /* {m} : m , {m,} : -1 , {m,n} : n */
    return sii_true;
}

static void
FJSRECompileState_SetGroupNumber(FJSRECompileState *self)
{
    sii_wchar *s;
    sii_int c, group, capture_group;

    s = self->fHeadPattern;
    group = 0;
    capture_group = 0;
    while (s < self->fTailPattern) {
        c = FJSRE_WCHAR_GET_FORWARD(s);
        switch (c) {
        case '(':
            if (s < self->fTailPattern) {
                c = FJSRE_WCHAR_GET(s);
                if (c == '?') {
                    FJSRE_WCHAR_FORWARD(s);
                } else {
                    capture_group += 1;
                }
            }
            group += 1;
            break;
        case '\\':
            FJSRE_WCHAR_FORWARD(s);
            break;
        case '[':
            while (s < self->fTailPattern) {
                c = FJSRE_WCHAR_GET_FORWARD(s);
                if (c == '\\') {
                    FJSRE_WCHAR_FORWARD(s);
                } else if (c == ']') {
                    break;
                }
            }
            break;
        default:
            break;
        }
    }
    self->fGroupNumber = group;
    self->fCaptureGroupNumber = capture_group;
}

static sii_bool
FJSRECompileState_CheckByteCodeLength(FJSRECompileState *self)
{
     /* -1 is for OP_END. */
    return self->fCurrentByteCodeLength <= FJSRE_BYTECODE_SIZE_LIMIT - 1;
}

static sii_bool
FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(FJSRECompileState *self, sii_int in_more_size)
{
    SII_ASSERT(in_more_size > 0);
    if (in_more_size > SII_INT_MAX - self->fCurrentByteCodeLength) { /* Check an integer overflow */
        return sii_false;
    } else {
        return self->fByteCodeBufferSize >= self->fCurrentByteCodeLength + in_more_size;
    }
}

static sii_bool
FJSRECompileState_EnsureMoreByteCodeBufferCapacity(FJSRECompileState *self, sii_int in_more_size)
{
    sii_byte *p;
    sii_int sz;

    SII_ASSERT(!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, in_more_size));
    /* in_more_size more than FJSRE_BYTECODE_SIZE_LIMIT does an error at this time.
       As a result, the following does not need to consider an integer overflow. */
    if (in_more_size > FJSRE_BYTECODE_SIZE_LIMIT) {
        return sii_false;
    }
    sz = self->fCurrentByteCodeLength + in_more_size + FJSRE_BYTECODE_BUFFER_RESERVE_SIZE;
    p = FBag_ResizeItem(self->fBag, self->fByteCodeBuffer, self->fCurrentByteCodeLength, sz);
    if (!p) {
        return sii_false;
    }
    self->fByteCodeBuffer = p;
    self->fByteCodeBufferSize = sz;
    return sii_true;
}

static sii_bool
FJSRECompileState_IsQuantifiable(FJSRECompileState *self)
{
    return self->fCurrentASCIICharLength != 0 || self->fQuantifiableByteCodeOffset != -1;
}

static sii_bool
FJSRECompileState_IsGroupClosable(FJSRECompileState *self)
{
    return self->fContext != self->fContextBuffer;
}

static sii_bool
FJSRECompileState_FlushASCIICharBuffer(FJSRECompileState *self)
{
    sii_byte *p;
    sii_int sz;

    if (self->fCurrentASCIICharLength != 0) {
        sz = 1 + self->fCurrentASCIICharLength;
        if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
            if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
                return sii_false;
            }
        }
        p = &self->fByteCodeBuffer[self->fCurrentByteCodeLength];
        *p = sii_reint_cast(sii_byte, self->fCurrentASCIICharLength);
        p += 1;
        sii_memcpy(p, self->fASCIICharBuffer, self->fCurrentASCIICharLength);
        self->fCurrentASCIICharLength = 0;
        self->fQuantifiableByteCodeOffset = -1;
        self->fCurrentByteCodeLength += sz;
    }
    return sii_true;
}

static sii_bool
FJSRECompileState_PutOpenGroup(FJSRECompileState *self, sii_int in_op)
{
    sii_byte *p;
    sii_int sz;

    if (!FJSRECompileState_FlushASCIICharBuffer(self)) {
        return sii_false;
    }
    sz = 1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE + FJSRE_BYTECODE_CAPTURE_INDEX_SIZE * 2;
    if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
        if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
            return sii_false;
        }
    }
    p = &self->fByteCodeBuffer[self->fCurrentByteCodeLength];
    *p = sii_reint_cast(sii_byte, in_op);
    switch (in_op) {
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_ONCE:
        self->fOpenedCaptureGroupCount += 1;
        FJSRE_BYTECODE_SET_HEAD_CAPTURE_INDEX(p, self->fOpenedCaptureGroupCount);
        break;
    case FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE:
    case FJSRE_BYTECODE_OP_OPEN_POSITIVE_LOOKAHEAD_GROUP:
    case FJSRE_BYTECODE_OP_OPEN_NEGATIVE_LOOKAHEAD_GROUP:
        FJSRE_BYTECODE_SET_HEAD_CAPTURE_INDEX(p, self->fOpenedCaptureGroupCount);
        break;
    default:
        FJSRE_NEVER_REACH_HERE;
        break;
    }
    self->fContext++;
    self->fContext->fOpenedGroupByteCodeOffset = self->fCurrentByteCodeLength;
    self->fContext->fPreviousBranchByteCodeOffset = self->fCurrentByteCodeLength;
    self->fQuantifiableByteCodeOffset = -1;
    self->fCurrentByteCodeLength += sz;
    return sii_true;
}

static sii_bool
FJSRECompileState_PutCloseGroup(FJSRECompileState *self)
{
    sii_byte *p;
    sii_int sz, branch_relative, group_relative, capture_index;
    sii_byte close_op;

    if (!FJSRECompileState_FlushASCIICharBuffer(self)) {
        return sii_false;
    }
    sz = 1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE;
    if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
        if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
            return sii_false;
        }
    }
    p = &self->fByteCodeBuffer[self->fContext->fOpenedGroupByteCodeOffset];
    FJSRE_BYTECODE_SET_TAIL_CAPTURE_INDEX(p, self->fOpenedCaptureGroupCount);
    switch (*p) {
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_ONCE:
        capture_index = FJSRE_BYTECODE_GET_HEAD_CAPTURE_INDEX(p);
        self->fCaptureStateBuffer[capture_index].fMetaStable = sii_false;
        close_op = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_ONCE;
        break;
    case FJSRE_BYTECODE_OP_OPEN_POSITIVE_LOOKAHEAD_GROUP:
        close_op = FJSRE_BYTECODE_OP_CLOSE_POSITIVE_LOOKAHEAD_GROUP;
        break;
    case FJSRE_BYTECODE_OP_OPEN_NEGATIVE_LOOKAHEAD_GROUP:
        close_op = FJSRE_BYTECODE_OP_CLOSE_NEGATIVE_LOOKAHEAD_GROUP;
        break;
    default:
        SII_ASSERT(*p == FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE);
        close_op = FJSRE_BYTECODE_OP_CLOSE_GROUP_ONCE;
        break;
    }
    group_relative = self->fCurrentByteCodeLength - self->fContext->fOpenedGroupByteCodeOffset;
    p = &self->fByteCodeBuffer[self->fCurrentByteCodeLength];
    *p = close_op;
    FJSRE_BYTECODE_SET_BRANCH_RELATIVE(p, group_relative);
    branch_relative = self->fCurrentByteCodeLength - self->fContext->fPreviousBranchByteCodeOffset;
    p = &self->fByteCodeBuffer[self->fContext->fPreviousBranchByteCodeOffset];
    FJSRE_BYTECODE_SET_BRANCH_RELATIVE(p, branch_relative);
    self->fQuantifiableByteCodeOffset = self->fContext->fOpenedGroupByteCodeOffset;
    self->fContext--;
    self->fCurrentByteCodeLength += sz;
    return sii_true;
}

static sii_bool
FJSRECompileState_PutBranch(FJSRECompileState *self)
{
    sii_byte *p;
    sii_int sz, branch_relative;

    if (!FJSRECompileState_FlushASCIICharBuffer(self)) {
        return sii_false;
    }
    sz = 1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE;
    if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
        if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
            return sii_false;
        }
    }
    p = &self->fByteCodeBuffer[self->fCurrentByteCodeLength];
    *p = FJSRE_BYTECODE_OP_BRANCH;
    branch_relative = self->fCurrentByteCodeLength - self->fContext->fPreviousBranchByteCodeOffset;
    p = &self->fByteCodeBuffer[self->fContext->fPreviousBranchByteCodeOffset];
    FJSRE_BYTECODE_SET_BRANCH_RELATIVE(p, branch_relative);
    self->fContext->fPreviousBranchByteCodeOffset = self->fCurrentByteCodeLength;
    self->fQuantifiableByteCodeOffset = -1;
    self->fCurrentByteCodeLength += sz;
    return sii_true;
}

static sii_bool
FJSRECompileState_PutQuantifier(FJSRECompileState *self, sii_int in_min, sii_int in_max, sii_bool in_greedy)
{
    sii_byte *p, *q;
    sii_int sz, op, c, i, group_sz, close_op_relative;
    sii_byte quantifier_op, open_op0, close_op0, open_op1, close_op1;

    SII_ASSERT(in_min >= 0 && in_max >= -1);
    if (self->fCurrentASCIICharLength > 0) {
        self->fCurrentASCIICharLength--;
        c = self->fASCIICharBuffer[self->fCurrentASCIICharLength];
        if (!FJSRECompileState_FlushASCIICharBuffer(self)) {
            return sii_false;
        }
        sz = 1 + FJSRE_BYTECODE_CHAR_SIZE;
        if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
            if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
                return sii_false;
            }
        }
        p = &self->fByteCodeBuffer[self->fCurrentByteCodeLength];
        *p = FJSRE_BYTECODE_OP_CHAR;
        if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
            c = cFJSRE_ASCIIUpperCaseTable[c];
        }
        FJSRE_BYTECODE_SET_CHAR(p, c);
        self->fQuantifiableByteCodeOffset = self->fCurrentByteCodeLength;
        self->fCurrentByteCodeLength += sz;
    }
    op = self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset];
    switch (op) {
    case FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE:
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_ONCE:
        group_sz = self->fCurrentByteCodeLength - self->fQuantifiableByteCodeOffset;
        if (in_min > SII_INT_MAX / group_sz || in_max > SII_INT_MAX / group_sz) { /* Check an integer overflow */
            return sii_false;
        }
        close_op_relative = group_sz - (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
        if (in_min == 0) {
            if (in_max == -1) {
                if (op == FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE) {
                    if (in_greedy) {
                        open_op0 = FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_MORE;
                        close_op0 = FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_MORE;
                    } else {
                        open_op0 = FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_MORE;
                        close_op0 = FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_MORE;
                    }
                } else {
                    if (in_greedy) {
                        open_op0 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE;
                        close_op0 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE;
                    } else {
                        open_op0 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE;
                        close_op0 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE;
                    }
                }
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset] = open_op0;
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset + close_op_relative] = close_op0;
            } else if (in_max == 0) {
                self->fCurrentByteCodeLength = self->fQuantifiableByteCodeOffset; /* Omit the group */
            } else {
                if (op == FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE) {
                    if (in_greedy) {
                        open_op0 = FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_ONCE;
                        close_op0 = FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_ONCE;
                    } else {
                        open_op0 = FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_ONCE;
                        close_op0 = FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_ONCE;
                    }
                } else {
                    if (in_greedy) {
                        open_op0 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE;
                        close_op0 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE;
                    } else {
                        open_op0 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE;
                        close_op0 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE;
                    }
                }
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset] = open_op0;
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset + close_op_relative] = close_op0;
                if (in_max > 1) {
                    sz = group_sz * (in_max - 1);
                    if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
                        if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
                            return sii_false;
                        }
                    }
                    p = &self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset];
                    q = p + group_sz;
                    for (i = 0; i < in_max - 1; i++) {
                        sii_memcpy(q, p, group_sz);
                        q += group_sz;
                    }
                    self->fCurrentByteCodeLength += sz;
                }
            }
        } else if (in_min == 1) {
            if (in_max == -1) {
                if (op == FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE) {
                    open_op0 = FJSRE_BYTECODE_OP_OPEN_GROUP_EXPANDED_ONCE;
                    close_op0 = FJSRE_BYTECODE_OP_CLOSE_GROUP_EXPANDED_ONCE;
                    if (in_greedy) {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_MORE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_MORE;
                    } else {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_MORE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_MORE;
                    }
                } else {
                    open_op0 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_EXPANDED_ONCE;
                    close_op0 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_EXPANDED_ONCE;
                    if (in_greedy) {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE;
                    } else {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE;
                    }
                }
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset] = open_op0;
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset + close_op_relative] = close_op0;
                sz = group_sz;
                if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
                    if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
                        return sii_false;
                    }
                }
                p = &self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset];
                q = p + group_sz;
                sii_memcpy(q, p, group_sz);
                q[0] = open_op1;
                q[close_op_relative] = close_op1;
                self->fCurrentByteCodeLength += sz;
            } else {
                SII_ASSERT(in_max != 0);
                if (op == FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE) {
                    open_op0 = FJSRE_BYTECODE_OP_OPEN_GROUP_EXPANDED_ONCE;
                    close_op0 = FJSRE_BYTECODE_OP_CLOSE_GROUP_EXPANDED_ONCE;
                    if (in_greedy) {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_ONCE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_ONCE;
                    } else {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_ONCE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_ONCE;
                    }
                } else {
                    open_op0 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_EXPANDED_ONCE;
                    close_op0 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_EXPANDED_ONCE;
                    if (in_greedy) {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE;
                    } else {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE;
                    }
                }
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset] = open_op0;
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset + close_op_relative] = close_op0;
                if (in_max > 1) {
                    sz = group_sz * (in_max - 1);
                    if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
                        if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
                            return sii_false;
                        }
                    }
                    p = &self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset];
                    q = p + group_sz;
                    for (i = 0; i < in_max - 1; i++) {
                        sii_memcpy(q, p, group_sz);
                        q[0] = open_op1;
                        q[close_op_relative] = close_op1;
                        q += group_sz;
                    }
                    self->fCurrentByteCodeLength += sz;
                }
            }
        } else {
            if (in_max == -1) {
                if (op == FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE) {
                    open_op0 = FJSRE_BYTECODE_OP_OPEN_GROUP_EXPANDED_ONCE;
                    close_op0 = FJSRE_BYTECODE_OP_CLOSE_GROUP_EXPANDED_ONCE;
                    if (in_greedy) {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_MORE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_MORE;
                    } else {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_MORE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_MORE;
                    }
                } else {
                    open_op0 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_EXPANDED_ONCE;
                    close_op0 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_EXPANDED_ONCE;
                    if (in_greedy) {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE;
                    } else {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE;
                    }
                }
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset] = open_op0;
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset + close_op_relative] = close_op0;
                sz = group_sz * in_min;
                if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
                    if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
                        return sii_false;
                    }
                }
                p = &self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset];
                q = p + group_sz;
                for (i = 0; i < in_min - 1; i++) {
                    sii_memcpy(q, p, group_sz);
                    q += group_sz;
                }
                sii_memcpy(q, p, group_sz);
                q[0] = open_op1;
                q[close_op_relative] = close_op1;
                self->fCurrentByteCodeLength += sz;
            } else if (in_max == in_min) {
                if (op == FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE) {
                    open_op0 = FJSRE_BYTECODE_OP_OPEN_GROUP_EXPANDED_ONCE;
                    close_op0 = FJSRE_BYTECODE_OP_CLOSE_GROUP_EXPANDED_ONCE;
                } else {
                    open_op0 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_EXPANDED_ONCE;
                    close_op0 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_EXPANDED_ONCE;
                }
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset] = open_op0;
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset + close_op_relative] = close_op0;
                sz = group_sz * (in_min - 1);
                if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
                    if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
                        return sii_false;
                    }
                }
                p = &self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset];
                q = p + group_sz;
                for (i = 0; i < in_min - 1; i++) {
                    sii_memcpy(q, p, group_sz);
                    q += group_sz;
                }
                self->fCurrentByteCodeLength += sz;
            } else {
                SII_ASSERT(in_max > in_min);
                if (op == FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE) {
                    open_op0 = FJSRE_BYTECODE_OP_OPEN_GROUP_EXPANDED_ONCE;
                    close_op0 = FJSRE_BYTECODE_OP_CLOSE_GROUP_EXPANDED_ONCE;
                    if (in_greedy) {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_ONCE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_ONCE;
                    } else {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_ONCE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_ONCE;
                    }
                } else {
                    open_op0 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_EXPANDED_ONCE;
                    close_op0 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_EXPANDED_ONCE;
                    if (in_greedy) {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE;
                    } else {
                        open_op1 = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE;
                        close_op1 = FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE;
                    }
                }
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset] = open_op0;
                self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset + close_op_relative] = close_op0;
                sz = group_sz * (in_max - 1);
                if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
                    if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
                        return sii_false;
                    }
                }
                p = &self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset];
                q = p + group_sz;
                for (i = 0; i < in_min - 1; i++) {
                    sii_memcpy(q, p, group_sz);
                    q += group_sz;
                }
                for ( ; i < in_max - 1; i++) {
                    sii_memcpy(q, p, group_sz);
                    q[0] = open_op1;
                    q[close_op_relative] = close_op1;
                    q += group_sz;
                }
                self->fCurrentByteCodeLength += sz;
            }
        }
        break;
    case FJSRE_BYTECODE_OP_OPEN_POSITIVE_LOOKAHEAD_GROUP:
    case FJSRE_BYTECODE_OP_OPEN_NEGATIVE_LOOKAHEAD_GROUP:
        /* Note; It's standard implementation, ECMA-262 3rd dose not say it clearly. */
        if (in_min == 0) {
            self->fCurrentByteCodeLength = self->fQuantifiableByteCodeOffset; /* Omit the group */
        } else {
            /* Do nothing */
        }
        break;
    default:
        if (in_min == 0) {
            if (in_max == -1) {
                sz = 1;
                if (in_greedy) {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ZERO_OR_MORE;
                } else {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ZERO_OR_MORE;
                }
            } else if (in_max == 0) {
                sz = 0;
                self->fCurrentByteCodeLength = self->fQuantifiableByteCodeOffset; /* Omit the bytecode */
            } else if (in_max == 1) {
                sz = 1;
                if (in_greedy) {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ZERO_OR_ONCE;
                } else {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ZERO_OR_ONCE;
                }
            } else {
                sz = 1 + FJSRE_BYTECODE_QUANTIFIER_SIZE * 2;
                if (in_greedy) {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_RANGE;
                } else {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_RANGE;
                }
            }
        } else if (in_min == 1) {
            if (in_max == -1) {
                sz = 1;
                if (in_greedy) {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ONCE_OR_MORE;
                } else {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ONCE_OR_MORE;
                }
            } else if (in_max == 1) {
                sz = 0; /* Ignore the quantifier */
            } else {
                SII_ASSERT(in_max != 0);
                sz = 1 + FJSRE_BYTECODE_QUANTIFIER_SIZE * 2;
                if (in_greedy) {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_RANGE;
                } else {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_RANGE;
                }
            }
        } else {
            if (in_max == -1) {
                sz = 1 + FJSRE_BYTECODE_QUANTIFIER_SIZE;
                if (in_greedy) {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_EXACT_OR_MORE;
                } else {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_EXACT_OR_MORE;
                }
            } else if (in_max == in_min) {
                sz = 1 + FJSRE_BYTECODE_QUANTIFIER_SIZE;
                quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_EXACT;
            } else {
                SII_ASSERT(in_max > in_min);
                sz = 1 + FJSRE_BYTECODE_QUANTIFIER_SIZE * 2;
                if (in_greedy) {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_RANGE;
                } else {
                    quantifier_op = FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_RANGE;
                }
            }
        }
        if (sz > 0) {
            if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
                if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
                    return sii_false;
                }
            }
            p = &self->fByteCodeBuffer[self->fQuantifiableByteCodeOffset];
            q = p + sz;
            sii_memmove(q, p, self->fCurrentByteCodeLength - self->fQuantifiableByteCodeOffset);
            p[0] = quantifier_op;
            if (sz > 1) {
                FJSRE_BYTECODE_SET_QUANTIFIER_MIN(p, in_min);
                if (sz > 1 + FJSRE_BYTECODE_QUANTIFIER_SIZE) {
                    FJSRE_BYTECODE_SET_QUANTIFIER_MAX(p, in_max);
                }
            }
            self->fCurrentByteCodeLength += sz;
            self->fQuantifierCount += 1;
        }
        break;
    }
    self->fQuantifiableByteCodeOffset = -1;
    return sii_true;
}

static sii_bool
FJSRECompileState_PutChar(FJSRECompileState *self, sii_int in_c)
{
    sii_byte *p;
    sii_int sz;

    if (in_c < 0x80) {
        if (self->fCurrentASCIICharLength == FJSRE_BYTECODE_OP_ASCII_STRING_MAX_LENGTH) {
            if (!FJSRECompileState_FlushASCIICharBuffer(self)) {
                return sii_false;
            }
        }
        if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
            in_c = cFJSRE_ASCIIUpperCaseTable[in_c];
        }
        self->fASCIICharBuffer[self->fCurrentASCIICharLength] = sii_reint_cast(sii_char, in_c);
        self->fCurrentASCIICharLength += 1;
        self->fQuantifiableByteCodeOffset = -1;
    } else {
        SII_ASSERT(in_c <= FJSRE_BYTECODE_CHAR_LIMIT);
        if (!FJSRECompileState_FlushASCIICharBuffer(self)) {
            return sii_false;
        }
        sz = 1 + FJSRE_BYTECODE_CHAR_SIZE;
        if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
            if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
                return sii_false;
            }
        }
        p = &self->fByteCodeBuffer[self->fCurrentByteCodeLength];
        *p = FJSRE_BYTECODE_OP_CHAR;
        if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
            in_c = FJSRE_GetNonASCIIUpperCase(in_c);
        }
        FJSRE_BYTECODE_SET_CHAR(p, in_c);
        self->fQuantifiableByteCodeOffset = self->fCurrentByteCodeLength;
        self->fCurrentByteCodeLength += sz;
    }
    return sii_true;
}

static sii_bool
FJSRECompileState_PutBackReference(FJSRECompileState *self, sii_int in_index)
{
    sii_byte *p;
    sii_int sz;

    SII_ASSERT(0 < in_index && in_index <= self->fCaptureGroupNumber);
    /* If in_index is a forward reference such as /\1()/ or an own reference such as /(\1)/,
    change in_index into 0 forcibly to refer to \0 which is always undefined in the match processing.
    Because these reference always match an empty string. Note; Cannot delete these simply because
    a quantifier may be added to them. */
    if (self->fCaptureStateBuffer[in_index].fMetaStable) {
        in_index = 0;
    }
    if (!FJSRECompileState_FlushASCIICharBuffer(self)) {
        return sii_false;
    }
    sz = 1 + FJSRE_BYTECODE_CAPTURE_INDEX_SIZE;
    if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
        if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
            return sii_false;
        }
    }
    p = &self->fByteCodeBuffer[self->fCurrentByteCodeLength];
    *p = FJSRE_BYTECODE_OP_BACK_REFERENCE;
    FJSRE_BYTECODE_SET_REFERENCE_INDEX(p, in_index);
    self->fQuantifiableByteCodeOffset = self->fCurrentByteCodeLength;
    self->fCurrentByteCodeLength += sz;
    return sii_true;
}

static sii_bool
FJSRECompileState_PutOneByteCode(FJSRECompileState *self, sii_int in_op, sii_bool in_quantifiable)
{
    sii_byte *p;
    sii_int sz;

    if (!FJSRECompileState_FlushASCIICharBuffer(self)) {
        return sii_false;
    }
    sz = 1;
    if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
        if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
            return sii_false;
        }
    }
    p = &self->fByteCodeBuffer[self->fCurrentByteCodeLength];
    *p = sii_reint_cast(sii_byte, in_op);
    if (in_quantifiable) {
        self->fQuantifiableByteCodeOffset = self->fCurrentByteCodeLength;
    } else {
        self->fQuantifiableByteCodeOffset = -1;
    }
    self->fCurrentByteCodeLength += sz;
    return sii_true;
}

static sii_bool
FJSRECompileState_IsEnoughMoreXClassDataBufferCapacity(FJSRECompileState *self, sii_int in_more_size)
{
    SII_ASSERT(in_more_size > 0);
    if (in_more_size > SII_INT_MAX - self->fCurrentXClassDataLength) { /* Check an integer overflow */
        return sii_false;
    } else {
        return self->fXClassDataBufferSize >= self->fCurrentXClassDataLength + in_more_size;
    }
}

static sii_bool
FJSRECompileState_EnsureMoreXClassDataBufferCapacity(FJSRECompileState *self, sii_int in_more_size)
{
    sii_byte *p;
    sii_int sz;

    SII_ASSERT(!FJSRECompileState_IsEnoughMoreXClassDataBufferCapacity(self, in_more_size));
    /* in_more_size more than FJSRE_XCLASS_LENGTH_LIMIT does an error at this time.
       As a result, the following does not need to consider an integer overflow. */
    if (in_more_size > FJSRE_BYTECODE_XCLASS_DATA_LENGTH_LIMIT) {
        return sii_false;
    }
    sz = self->fCurrentXClassDataLength + in_more_size;
    p = FBag_ResizeItem(self->fBag, self->fXClassDataBuffer, self->fCurrentXClassDataLength, sz);
    if (!p) {
        return sii_false;
    }
    self->fXClassDataBuffer = p;
    self->fXClassDataBufferSize = sz;
    return sii_true;
}

static sii_bool
FJSRECompileState_PutXClassDataRawSingle(FJSRECompileState *self, sii_int in_c)
{
    sii_byte *p;
    sii_int sz;

    SII_ASSERT(0x80 <= in_c && in_c <= FJSRE_BYTECODE_XCLASS_DATA_CHAR_LIMIT);
    sz = (1 + FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE);
    if (!FJSRECompileState_IsEnoughMoreXClassDataBufferCapacity(self, sz)) {
        if (!FJSRECompileState_EnsureMoreXClassDataBufferCapacity(self, sz)) {
            return sii_false;
        }
    }
    p = &self->fXClassDataBuffer[self->fCurrentXClassDataLength];
    *p = FJSRE_BYTECODE_XCLASS_DATA_OP_SINGLE;
    FJSRE_BYTECODE_SET_XCLASS_DATA_CHAR(p + 1, in_c);
    self->fCurrentXClassDataLength += sz;
    return sii_true;
}

static sii_bool
FJSRECompileState_PutXClassDataRawRange(FJSRECompileState *self, sii_int in_head, sii_int in_tail)
{
    sii_byte *p;
    sii_int sz;

    SII_ASSERT(0x80 <= in_head && in_head <= FJSRE_BYTECODE_XCLASS_DATA_CHAR_LIMIT);
    SII_ASSERT(0x80 <= in_tail && in_tail <= FJSRE_BYTECODE_XCLASS_DATA_CHAR_LIMIT);
    if (in_head == in_tail) {
        return FJSRECompileState_PutXClassDataRawSingle(self, in_head);
    }
    sz = (1 + FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE * 2);
    if (!FJSRECompileState_IsEnoughMoreXClassDataBufferCapacity(self, sz)) {
        if (!FJSRECompileState_EnsureMoreXClassDataBufferCapacity(self, sz)) {
            return sii_false;
        }
    }
    p = &self->fXClassDataBuffer[self->fCurrentXClassDataLength];
    *p = FJSRE_BYTECODE_XCLASS_DATA_OP_RANGE;
    FJSRE_BYTECODE_SET_XCLASS_DATA_CHAR(p + 1, in_head);
    FJSRE_BYTECODE_SET_XCLASS_DATA_CHAR(p + 1 + FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE , in_tail);
    self->fCurrentXClassDataLength += sz;
    return sii_true;
}

static sii_bool
FJSRECompileState_PutXClassDataSingle(FJSRECompileState *self, sii_int in_c)
{
    sii_int c;

    if (!FJSRECompileState_PutXClassDataRawSingle(self, in_c)) {
        return sii_false;
    }
    if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
        c = FJSRE_GetNonASCIIUpperCase(in_c);
        if (in_c != c) {
            if (!FJSRECompileState_PutXClassDataRawSingle(self, c)) {
                return sii_false;
            }
        }
    }
    return sii_true;
}

static sii_bool
FJSRECompileState_PutXClassDataRange(FJSRECompileState *self, sii_int in_head, sii_int in_tail)
{
    sii_int other_head, other_tail, new_head, new_tail, c, cc;

    SII_ASSERT(in_head <= in_tail);
    new_head = in_head;
    new_tail = in_tail;
    if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
        for (c = in_head; c <= in_tail; c++) {
            cc = FJSRE_GetNonASCIIUpperCase(c);
            if (c == cc) {
                continue;
            }
            other_head = cc;
            other_tail = cc + 1;
            for (++c; c <= in_tail; c++) {
                cc = FJSRE_GetNonASCIIUpperCase(c);
                if (other_tail != cc) {
                    break;
                }
                other_tail++;
            }
            c--;
            other_tail--;
            if (other_head > new_tail || other_tail < new_head) {
                if (!FJSRECompileState_PutXClassDataRawRange(self, other_head, other_tail)) {
                    return sii_false;
                }
            } else {
                if (other_head < new_head) {
                    new_head = other_head;
                }
                if (other_tail > new_tail) {
                    new_tail = other_tail;
                }
            }
        }
    }
    if (!FJSRECompileState_PutXClassDataRawRange(self, new_head, new_tail)) {
        return sii_false;
    }
    return sii_true;
}

static sii_bool
FJSRECompileState_PutClass(FJSRECompileState *self, sii_int in_op, sii_byte *in_bitmap)
{
    sii_byte *p;
    sii_int sz, xdata_sz;

    if (!FJSRECompileState_FlushASCIICharBuffer(self)) {
        return sii_false;
    }
    if (self->fCurrentXClassDataLength > 0) {
        sz = (1 + 16 + FJSRE_BYTECODE_XCLASS_DATA_LENGTH_SIZE + self->fCurrentXClassDataLength + 1);
    } else {
        sz = (1 + 16);
    }
    if (!FJSRECompileState_IsEnoughMoreByteCodeBufferCapacity(self, sz)) {
        if (!FJSRECompileState_EnsureMoreByteCodeBufferCapacity(self, sz)) {
            return sii_false;
        }
    }
    p = &self->fByteCodeBuffer[self->fCurrentByteCodeLength];
    *p = sii_reint_cast(sii_byte, in_op);
    sii_memcpy(p + 1, in_bitmap, 16);
    if (self->fCurrentXClassDataLength > 0) {
        p += (1 + 16);
        xdata_sz = FJSRE_BYTECODE_XCLASS_DATA_LENGTH_SIZE + self->fCurrentXClassDataLength + 1;
        FJSRE_BYTECODE_SET_XCLASS_DATA_LENGTH(p, xdata_sz);
        p += FJSRE_BYTECODE_XCLASS_DATA_LENGTH_SIZE;
        sii_memcpy(p, self->fXClassDataBuffer, self->fCurrentXClassDataLength);
        p += self->fCurrentXClassDataLength;
        *p = FJSRE_BYTECODE_XCLASS_DATA_OP_END;
        self->fCurrentXClassDataLength = 0;
    }
    self->fQuantifiableByteCodeOffset = self->fCurrentByteCodeLength;
    self->fCurrentByteCodeLength += sz;
    return sii_true;
}

static sii_bool
FJSRECompileState_Open(FJSRECompileState *self)
{
    sii_byte *p;
    sii_int sz, i;

    self->fContextBuffer = sii_nil;
    self->fXClassDataBuffer = sii_nil;
    self->fByteCodeBuffer = sii_nil;
    self->fCaptureStateBuffer = sii_nil;

    FJSRECompileState_SetGroupNumber(self);
    /* Initialize related fContextBuffer */
    sz = (self->fGroupNumber + 1) * sii_sizeof(FJSRECompileContext);
    self->fContextBuffer = FBag_NewItem(self->fBag, sz);
    if (!self->fContextBuffer) {
        return sii_false;
    }
    self->fContext = self->fContextBuffer;
    self->fContext->fOpenedGroupByteCodeOffset = -1;
    self->fContext->fPreviousBranchByteCodeOffset = 0;
    /* Initialize related fXClassDataBuffer */
    self->fXClassDataBufferSize = 0;
    self->fCurrentXClassDataLength = 0;
    /* Initialize related fByteCodeBuffer */
    sz = 1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE;
    self->fByteCodeBuffer = FBag_NewItem(self->fBag, sz + FJSRE_BYTECODE_BUFFER_RESERVE_SIZE);
    if (!self->fByteCodeBuffer) {
        return sii_false;
    }
    p = self->fByteCodeBuffer;
    *p = FJSRE_BYTECODE_OP_BRANCH;
    self->fByteCodeBufferSize = sz + FJSRE_BYTECODE_BUFFER_RESERVE_SIZE;
    self->fCurrentByteCodeLength = sz;
    /* Initialize related fCaptureStateBuffer */
    sz = (self->fCaptureGroupNumber + 1) * sii_sizeof(FJSREVMCaptureState);
    self->fCaptureStateBuffer = FBag_NewItem(self->fBag, sz);
    if (!self->fCaptureStateBuffer) {
        return sii_false;
    }
    for (i = 1; i <= self->fCaptureGroupNumber; i++) {
        self->fCaptureStateBuffer[i].fMetaStable = sii_true;
    }
    /* Initialize other stuffs */
    self->fCurrentASCIICharLength = 0;
    self->fQuantifiableByteCodeOffset = -1;
    self->fOpenedCaptureGroupCount = 0;
    self->fQuantifierCount = 0;
    return sii_true;
}

static sii_bool
FJSRECompileState_Close(FJSRECompileState *self)
{
    sii_byte *p;
    sii_int sz, branch_relative;

    if (!FJSRECompileState_FlushASCIICharBuffer(self)) {
        return sii_false;
    }
    sz = self->fCurrentByteCodeLength + 1;
    p = FBag_ResizeItem(self->fBag, self->fByteCodeBuffer, self->fCurrentByteCodeLength, sz);
    if (!p) {
        return sii_false;
    }
    self->fByteCodeBuffer = p;
    branch_relative = self->fCurrentByteCodeLength - self->fContext->fPreviousBranchByteCodeOffset;
    p = &self->fByteCodeBuffer[self->fContext->fPreviousBranchByteCodeOffset];
    FJSRE_BYTECODE_SET_BRANCH_RELATIVE(p, branch_relative);
    p = &self->fByteCodeBuffer[self->fCurrentByteCodeLength];
    *p = FJSRE_BYTECODE_OP_END;
    self->fCurrentByteCodeLength = sz;
    FBag_DeleteItem(self->fBag, self->fContextBuffer);
    if (self->fXClassDataBuffer) {
        FBag_DeleteItem(self->fBag, self->fXClassDataBuffer);
    }
    return sii_true;
}

static void
FJSRECompileState_SetAutoAnchoredIfPossible(FJSRECompileState *self)
{
    sii_byte *bytecode;

    if (!(self->fOptions & (FJSRE_OPTION_FLAG_MULTILINE | FJSRE_OPTION_FLAG_ANCHORED))) {
        bytecode = self->fByteCodeBuffer; SII_ASSERT(*bytecode == FJSRE_BYTECODE_OP_BRANCH);
        do {
            /* Note; The following does not find OP_STARTING_POSITION in a group. A effect will be
            better if finding it. However, a recursion will be necessary for it. */
            if (*(bytecode + 1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE) != FJSRE_BYTECODE_OP_STARTING_POSITION) {
                return;
            }
            bytecode += FJSRE_BYTECODE_GET_BRANCH_RELATIVE(bytecode);
        } while (*bytecode == FJSRE_BYTECODE_OP_BRANCH);
        SII_ASSERT(*bytecode == FJSRE_BYTECODE_OP_END);
        self->fOptions |= FJSRE_OPTION_FLAG_ANCHORED;
    }
}

static sii_bool
FJSRECompileState_SetStepStoneBitmapByChar(FJSRECompileState *self, sii_byte *inout_bitmap, sii_int in_c)
{
    if (in_c < 0x80) {
        FJSRE_BITMAP_SET_BIT(inout_bitmap, in_c);
        if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
            in_c = cFJSRE_ASCIIFlipCaseTable[in_c];
            FJSRE_BITMAP_SET_BIT(inout_bitmap, in_c);
        }
        return sii_true;
    }
    return sii_false;
}

static void
FJSRECompileState_SetStepStoneBitmapByBitmap(FJSRECompileState *self, sii_byte *inout_bitmap, sii_byte *in_bitmap)
{
    sii_int i;

    for (i = 0; i < 16; i++) {
        inout_bitmap[i] |= in_bitmap[i];
    }
}

static sii_int
FJSRECompileState_FindStepStone(FJSRECompileState *self, sii_byte *in_bytecode)
{
    sii_int op, c, min;

    SII_ASSERT(*in_bytecode == FJSRE_BYTECODE_OP_BRANCH);
    in_bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);

find_first_step_stone:
    op = *in_bytecode;
    if (op <= FJSRE_BYTECODE_ASCII_STRING_MAX_LENGTH) {
        SII_ASSERT(op >= FJSRE_BYTECODE_OP_ASCII_STRING_ONE);
        in_bytecode += 1;
        c = *in_bytecode;
        SII_VERIFY(FJSRECompileState_SetStepStoneBitmapByChar(self, self->fFirstStepStoneBitmap, c));
        in_bytecode += 1;
        if (op > FJSRE_BYTECODE_OP_ASCII_STRING_ONE) {
            c = *in_bytecode;
            SII_VERIFY(FJSRECompileState_SetStepStoneBitmapByChar(self, self->fSecondStepStoneBitmap, c));
            return 2; /* Found first and second setp-stone */
        }
    } else {
        switch (op) {
        case FJSRE_BYTECODE_OP_STARTING_POSITION:
        case FJSRE_BYTECODE_OP_ENDING_POSITION:
        case FJSRE_BYTECODE_OP_WORD_BOUNDARY:
        case FJSRE_BYTECODE_OP_NOT_WORD_BOUNDARY:
            in_bytecode += 1;
            goto find_first_step_stone;
        case FJSRE_BYTECODE_OP_CHAR:
            c = FJSRE_BYTECODE_GET_CHAR(in_bytecode);
            if (!FJSRECompileState_SetStepStoneBitmapByChar(self, self->fFirstStepStoneBitmap, c)) {
                return 0; /* Not found first (or second) step-stone */
            }
            in_bytecode += (1 + FJSRE_BYTECODE_CHAR_SIZE);
            break;
        case FJSRE_BYTECODE_OP_DIGIT_CHAR:
            FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fFirstStepStoneBitmap, sii_const_cast(sii_byte *, cFJSRE_DigitCharBitmap));
            in_bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_WORD_CHAR:
            FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fFirstStepStoneBitmap, sii_const_cast(sii_byte *, cFJSRE_WordCharBitmap));
            in_bytecode += 1;
            break;
        case FJSRE_BYTECODE_OP_CLASS:
            FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fFirstStepStoneBitmap, in_bytecode + 1);
            in_bytecode += (1 + 16);
            break;
        case FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_GROUP_EXPANDED_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_EXPANDED_ONCE:
            /* Note; The following does not find a step-stone in a group including branch. A effect will be
            better if finding a step-stone included in it. However, a recursion will be necessary for it. */
            if (*(in_bytecode + FJSRE_BYTECODE_GET_BRANCH_RELATIVE(in_bytecode)) == FJSRE_BYTECODE_OP_BRANCH) {
                return 0; /* Not found first (or second) step-stone */
            }
            in_bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE + FJSRE_BYTECODE_CAPTURE_INDEX_SIZE * 2);
            goto find_first_step_stone;
        case FJSRE_BYTECODE_OP_CLOSE_GROUP_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_GROUP_EXPANDED_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_EXPANDED_ONCE:
            in_bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
            goto find_first_step_stone;
        case FJSRE_BYTECODE_OP_OPEN_POSITIVE_LOOKAHEAD_GROUP:
        case FJSRE_BYTECODE_OP_OPEN_NEGATIVE_LOOKAHEAD_GROUP:
            do {
                in_bytecode += FJSRE_BYTECODE_GET_BRANCH_RELATIVE(in_bytecode);
            } while (*in_bytecode == FJSRE_BYTECODE_OP_BRANCH);
            in_bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
            goto find_first_step_stone;
        case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ONCE_OR_MORE:
        case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ONCE_OR_MORE:
            in_bytecode += 1;
            op = *in_bytecode;
            switch (op) {
            case FJSRE_BYTECODE_OP_CHAR:
                c = FJSRE_BYTECODE_GET_CHAR(in_bytecode);
                if (!FJSRECompileState_SetStepStoneBitmapByChar(self, self->fFirstStepStoneBitmap, c)) {
                    return 0; /* Not found first (or second) step-stone */
                }
                break;
            case FJSRE_BYTECODE_OP_DIGIT_CHAR:
                FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fFirstStepStoneBitmap, sii_const_cast(sii_byte *, cFJSRE_DigitCharBitmap));
                break;
            case FJSRE_BYTECODE_OP_WORD_CHAR:
                FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fFirstStepStoneBitmap, sii_const_cast(sii_byte *, cFJSRE_WordCharBitmap));
                break;
            case FJSRE_BYTECODE_OP_CLASS:
                FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fFirstStepStoneBitmap, in_bytecode + 1);
                break;
            default:
                return 0; /* Not found first (or second) step-stone */
            }
            return 1; /* Found first step-stone only */
        case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_EXACT_OR_MORE:
        case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_EXACT_OR_MORE:
        case FJSRE_BYTECODE_OP_QUANTIFIER_EXACT:
            min = FJSRE_BYTECODE_GET_QUANTIFIER_MIN(in_bytecode);
            in_bytecode += (1 + FJSRE_BYTECODE_QUANTIFIER_SIZE);
            goto quantifier_first_step_stone;
        case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_RANGE:
        case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_RANGE:
            min = FJSRE_BYTECODE_GET_QUANTIFIER_MIN(in_bytecode);
            in_bytecode += (1 + FJSRE_BYTECODE_QUANTIFIER_SIZE * 2);
            goto quantifier_first_step_stone;
quantifier_first_step_stone:
            op = *in_bytecode;
            switch (op) {
            case FJSRE_BYTECODE_OP_CHAR:
                c = FJSRE_BYTECODE_GET_CHAR(in_bytecode);
                if (!FJSRECompileState_SetStepStoneBitmapByChar(self, self->fFirstStepStoneBitmap, c)) {
                    return 0; /* Not found first (or second) step-stone */
                }
                SII_VERIFY(FJSRECompileState_SetStepStoneBitmapByChar(self, self->fSecondStepStoneBitmap, c));
                break;
            case FJSRE_BYTECODE_OP_DIGIT_CHAR:
                FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fFirstStepStoneBitmap, sii_const_cast(sii_byte *, cFJSRE_DigitCharBitmap));
                FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fSecondStepStoneBitmap, sii_const_cast(sii_byte *, cFJSRE_DigitCharBitmap));
                break;
            case FJSRE_BYTECODE_OP_WORD_CHAR:
                FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fFirstStepStoneBitmap, sii_const_cast(sii_byte *, cFJSRE_WordCharBitmap));
                FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fSecondStepStoneBitmap, sii_const_cast(sii_byte *, cFJSRE_WordCharBitmap));
                break;
            case FJSRE_BYTECODE_OP_CLASS:
                FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fFirstStepStoneBitmap, in_bytecode + 1);
                FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fSecondStepStoneBitmap, in_bytecode + 1);
                break;
            default:
                return 0; /* Not found first (or second) step-stone */
            }
            if (min >= 2) {
                return 2; /* Found first and second setp-stone */
            } else if (min >= 1) {
                return 1; /* Found first step-stone only */
            } else {
                return 0; /* Not found first (or second) step-stone */
            }
        default:
            return 0; /* Not found first (or second) step-stone */
        }
    }

find_second_step_stone:
    op = *in_bytecode;
    if (op <= FJSRE_BYTECODE_ASCII_STRING_MAX_LENGTH) {
        SII_ASSERT(op >= FJSRE_BYTECODE_OP_ASCII_STRING_ONE);
        in_bytecode += 1;
        c = *in_bytecode;
        SII_VERIFY(FJSRECompileState_SetStepStoneBitmapByChar(self, self->fSecondStepStoneBitmap, c));
    } else {
        switch (op) {
        case FJSRE_BYTECODE_OP_STARTING_POSITION:
        case FJSRE_BYTECODE_OP_ENDING_POSITION:
        case FJSRE_BYTECODE_OP_WORD_BOUNDARY:
        case FJSRE_BYTECODE_OP_NOT_WORD_BOUNDARY:
            in_bytecode += 1;
            goto find_second_step_stone;
        case FJSRE_BYTECODE_OP_CHAR:
            c = FJSRE_BYTECODE_GET_CHAR(in_bytecode);
            if (!FJSRECompileState_SetStepStoneBitmapByChar(self, self->fSecondStepStoneBitmap, c)) {
                return 1; /* Found first step-stone only */
            }
            break;
        case FJSRE_BYTECODE_OP_DIGIT_CHAR:
            FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fSecondStepStoneBitmap, sii_const_cast(sii_byte *, cFJSRE_DigitCharBitmap));
            break;
        case FJSRE_BYTECODE_OP_WORD_CHAR:
            FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fSecondStepStoneBitmap, sii_const_cast(sii_byte *, cFJSRE_WordCharBitmap));
            break;
        case FJSRE_BYTECODE_OP_CLASS:
            FJSRECompileState_SetStepStoneBitmapByBitmap(self, self->fSecondStepStoneBitmap, in_bytecode + 1);
            break;
        case FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_GROUP_EXPANDED_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_ONCE:
        case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_EXPANDED_ONCE:
            /* Note; The following does not find a step-stone in a group including branch. A effect will be
            better if finding a step-stone included in it. However, a recursion will be necessary for it. */
            if (*(in_bytecode + FJSRE_BYTECODE_GET_BRANCH_RELATIVE(in_bytecode)) == FJSRE_BYTECODE_OP_BRANCH) {
                return 1; /* Found first step-stone only */
            }
            in_bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE + FJSRE_BYTECODE_CAPTURE_INDEX_SIZE * 2);
            goto find_second_step_stone;
        case FJSRE_BYTECODE_OP_CLOSE_GROUP_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_GROUP_EXPANDED_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_ONCE:
        case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_EXPANDED_ONCE:
            in_bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
            goto find_second_step_stone;
        case FJSRE_BYTECODE_OP_OPEN_POSITIVE_LOOKAHEAD_GROUP:
        case FJSRE_BYTECODE_OP_OPEN_NEGATIVE_LOOKAHEAD_GROUP:
            do {
                in_bytecode += FJSRE_BYTECODE_GET_BRANCH_RELATIVE(in_bytecode);
            } while (*in_bytecode == FJSRE_BYTECODE_OP_BRANCH);
            in_bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
            goto find_second_step_stone;
        default:
            return 1; /* Found first step-stone only */
        }
    }
    return 2; /* Found first and second setp-stones */
}

static void
FJSRECompileState_SetStepStoneIfPossible(FJSRECompileState *self)
{
    sii_byte *bytecode;
    sii_int n;

    if (self->fOptions & FJSRE_OPTION_FLAG_ANCHORED) {
        self->fStepStoneNumber = 0;
    } else {
        self->fStepStoneNumber = 2;
        sii_memset(self->fFirstStepStoneBitmap, 0, 16);
        sii_memset(self->fSecondStepStoneBitmap, 0, 16);
        bytecode = self->fByteCodeBuffer; SII_ASSERT(*bytecode == FJSRE_BYTECODE_OP_BRANCH);
        do {
            n = FJSRECompileState_FindStepStone(self, bytecode);
            if (n == 0) {
                self->fStepStoneNumber = 0;
                return; /* Not found first (or second) step-stone */
            }
            self->fStepStoneNumber = SII_MIN(self->fStepStoneNumber, n);
            bytecode += FJSRE_BYTECODE_GET_BRANCH_RELATIVE(bytecode);
        } while (*bytecode == FJSRE_BYTECODE_OP_BRANCH);
        SII_ASSERT(*bytecode == FJSRE_BYTECODE_OP_END);
    }
}

static sii_bool
FJSRECompileState_Compile(FJSRECompileState *self)
{
    sii_int c, cc, ccc, op, quantifier_min, quantifier_max, capture_index, class_flag, i;
    sii_wchar *s, *t;
    sii_bool quantifier_greedy, quantifiable;
    sii_byte class_bitmap[16];
    SII_ROM sii_byte *escape_class_bitmap;

    s = self->fHeadPattern;
    if (!FJSRECompileState_Open(self)) {
        self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
        goto compile_error_exit;
    }

    while (s < self->fTailPattern) {
        c = FJSRE_WCHAR_GET_FORWARD(s);
        switch (c) {
        /* Handle opening parenthesis (group) */
        case '(':
            if (s < self->fTailPattern) {
                c = FJSRE_WCHAR_GET(s);
            } else {
                self->fErrorCode = FJSRE_COMPILE_ERROR_MISSING_CLOSE_GROUP;
                goto compile_error_exit;
            }
            if (c == '?') {
                FJSRE_WCHAR_FORWARD(s);
                if (s < self->fTailPattern) {
                    c = FJSRE_WCHAR_GET_FORWARD(s);
                }
                if (c == ':') {
                    op = FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE;
                } else if (c == '=') {
                    op = FJSRE_BYTECODE_OP_OPEN_POSITIVE_LOOKAHEAD_GROUP;
                } else if (c == '!') {
                    op = FJSRE_BYTECODE_OP_OPEN_NEGATIVE_LOOKAHEAD_GROUP;
                } else {
                    self->fErrorCode = FJSRE_COMPILE_ERROR_UNRECOGNIZED_CHARACTER_AFTER_OPEN_GROUP;
                    goto compile_error_exit;
                }

            } else {
                op = FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_ONCE;
            }
            if (!FJSRECompileState_PutOpenGroup(self, op)) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
                goto compile_error_exit;
            }
            break;
        /* Handle closing parenthesis (group) */
        case ')':
            if (!FJSRECompileState_IsGroupClosable(self)) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_UNMATCHED_CLOSE_GROUP;
                goto compile_error_exit;
            }
            if (!FJSRECompileState_PutCloseGroup(self)) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
                goto compile_error_exit;
            }
            break;
        /* Handle vertical line (branch) */
        case '|':
            if (!FJSRECompileState_PutBranch(self)) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
                goto compile_error_exit;
            }
            break;
        /* Handle question mark, asterisk or plus sign (quantifier) */
        case '?':
        case '*':
        case '+':
            if (!FJSRECompileState_IsQuantifiable(self)) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_NOTHING_TO_QUANTIFY;
                goto compile_error_exit;
            }
            quantifier_greedy = sii_true;
            if (s < self->fTailPattern) {
                cc = FJSRE_WCHAR_GET(s);
                if (cc == '?') {
                    quantifier_greedy = sii_false;
                    FJSRE_WCHAR_FORWARD(s);
                }
            }
            if (c == '?') {
                quantifier_min = 0;
                quantifier_max = 1;
            } else if (c == '*') {
                quantifier_min = 0;
                quantifier_max = -1;
            } else {
                quantifier_min = 1;
                quantifier_max = -1;
            }
            if (!FJSRECompileState_PutQuantifier(self, quantifier_min, quantifier_max, quantifier_greedy)) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
                goto compile_error_exit;
            }
            break;
        /* Handle left curly bracket (quantifier) */
        case '{':
            if (!FJSRECompileState_GetDigitsQuantifier(self, &s, &quantifier_min, &quantifier_max)) {
                goto compile_literal_character;
            }
            if (!FJSRECompileState_IsQuantifiable(self)) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_NOTHING_TO_QUANTIFY;
                goto compile_error_exit;
            }
            if (quantifier_max >= 0 && quantifier_min > quantifier_max) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_NUMBER_OUT_OF_ORDER_IN_DIGITS_QUANTIFIER;
                goto compile_error_exit;
            }
            if (quantifier_min > FJSRE_BYTECODE_QUANTIFIER_LIMIT || quantifier_max > FJSRE_BYTECODE_QUANTIFIER_LIMIT) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_NUMBER_TOO_BIG_IN_DIGITS_QUANTIFIER;
                goto compile_error_exit;
            }
            quantifier_greedy = sii_true;
            if (s < self->fTailPattern) {
                cc = FJSRE_WCHAR_GET(s);
                if (cc == '?') {
                    quantifier_greedy = sii_false;
                    FJSRE_WCHAR_FORWARD(s);
                }
            }
            if (!FJSRECompileState_PutQuantifier(self, quantifier_min, quantifier_max, quantifier_greedy)) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
                goto compile_error_exit;
            }
            break;
        /* Handle reverse solidus (escape) */
        case '\\':
            if (s >= self->fTailPattern) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_ESCAPE_AT_END_OF_PATTERN;
                goto compile_error_exit;
            }
            c = FJSRECompileState_GetEscapeValue(self, &s, sii_false);
            if (c >= 0) {
                goto compile_literal_character;
            }
            c = -c;
            if (c > FJSRECompileState_ESCAPE_BACK_REFERENCE_BIAS) {
                capture_index = c - FJSRECompileState_ESCAPE_BACK_REFERENCE_BIAS;
                if (!FJSRECompileState_PutBackReference(self, capture_index)) {
                    self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
                    goto compile_error_exit;
                }
            } else {
                switch (c) {
                case FJSRECompileState_ESCAPE_b:
                    op = FJSRE_BYTECODE_OP_WORD_BOUNDARY;
                    quantifiable = sii_false;
                    goto compile_one_bytecode;
                case FJSRECompileState_ESCAPE_B:
                    op = FJSRE_BYTECODE_OP_NOT_WORD_BOUNDARY;
                    quantifiable = sii_false;
                    goto compile_one_bytecode;
                case FJSRECompileState_ESCAPE_d:
                    op = FJSRE_BYTECODE_OP_DIGIT_CHAR;
                    quantifiable = sii_true;
                    goto compile_one_bytecode;
                case FJSRECompileState_ESCAPE_D:
                    op = FJSRE_BYTECODE_OP_NOT_DIGIT_CHAR;
                    quantifiable = sii_true;
                    goto compile_one_bytecode;
                case FJSRECompileState_ESCAPE_s:
                    op = FJSRE_BYTECODE_OP_WHITESPACE_CHAR;
                    quantifiable = sii_true;
                    goto compile_one_bytecode;
                case FJSRECompileState_ESCAPE_S:
                    op = FJSRE_BYTECODE_OP_NOT_WHITESPACE_CHAR;
                    quantifiable = sii_true;
                    goto compile_one_bytecode;
                case FJSRECompileState_ESCAPE_w:
                    op = FJSRE_BYTECODE_OP_WORD_CHAR;
                    quantifiable = sii_true;
                    goto compile_one_bytecode;
                case FJSRECompileState_ESCAPE_W:
                    op = FJSRE_BYTECODE_OP_NOT_WORD_CHAR;
                    quantifiable = sii_true;
                    goto compile_one_bytecode;
                default:
                    FJSRE_NEVER_REACH_HERE;
                    op = 0; /* Just to avoid compiler's warning */
                    quantifiable = sii_false; /* Just to avoid compiler's warning */
                    break;
                }
            }
            break;
        /* Handle circumflex (assertion) */
        case '^':
            op = FJSRE_BYTECODE_OP_STARTING_POSITION;
            quantifiable = sii_false;
            goto compile_one_bytecode;
        /* Handle dolloar sign (assertion) */
        case '$':
            op = FJSRE_BYTECODE_OP_ENDING_POSITION;
            quantifiable = sii_false;
            goto compile_one_bytecode;
        /* Handle full stop (any character) */
        case '.':
            op = FJSRE_BYTECODE_OP_ANY_CHAR;
            quantifiable = sii_true;
            goto compile_one_bytecode;
compile_one_bytecode:
            if (!FJSRECompileState_PutOneByteCode(self, op, quantifiable)) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
                goto compile_error_exit;
            }
            break;
        /* Handle left square bracket (character class) */
        case '[':
            sii_memset(class_bitmap, 0, 16);
            class_flag = FJSRECompileState_CLASS_FLAG_NONE;
            /* Check whether it's a negate class */
            c = -1;
            if (s < self->fTailPattern) {
                c = FJSRE_WCHAR_GET_FORWARD(s);
                if (c == '^') {
                    class_flag |= FJSRECompileState_CLASS_FLAG_NEGATE;
                    c = -1;
                    if (s < self->fTailPattern) {
                        c = FJSRE_WCHAR_GET_FORWARD(s);
                    }
                }
            }
            while (c != -1 && c != ']') {
                /* Check whether it's a escap */
                if (c == '\\') {
                    if (s >= self->fTailPattern) {
                        self->fErrorCode = FJSRE_COMPILE_ERROR_ESCAPE_AT_END_OF_PATTERN;
                        goto compile_error_exit;
                    }
                    c = FJSRECompileState_GetEscapeValue(self, &s, sii_true);
                    /* Check whether it's a character class escape */
                    if (c < 0) {
                        c = -c;
                        goto compile_character_escape_class_in_class;
                    }
                }
                /* Check whether it's a character range */
                t = s;
                cc = -1;
                if (t < self->fTailPattern) {
                    cc = FJSRE_WCHAR_GET_FORWARD(t);
                }
                if (cc != '-') {
                    goto compile_literal_character_in_class;
                }
                /* Check whether a character following '-' is an end of pattern or a right square bracket */
                cc = -1;
                if (t < self->fTailPattern) {
                    cc = FJSRE_WCHAR_GET_FORWARD(t);
                }
                if (cc == -1 || cc == ']') {
                    goto compile_literal_character_in_class;
                }
                /* Check whether a character following '-' is a character class escape */
                if (cc == '\\') {
                    if (s >= self->fTailPattern) {
                        self->fErrorCode = FJSRE_COMPILE_ERROR_ESCAPE_AT_END_OF_PATTERN;
                        goto compile_error_exit;
                    }
                    cc = FJSRECompileState_GetEscapeValue(self, &t, sii_true);
                    if (cc < 0) {
                        goto compile_literal_character_in_class;
                    }
                }
                /* Check whether a character following '-' is a same character */
                if (c == cc) {
                    s = t;
                    goto compile_literal_character_in_class;
                }
                /* Handle character range */
                if (c > cc) {
                    self->fErrorCode = FJSRE_COMPILE_ERROR_RANGE_OUT_OF_ORDER_IN_CHARACTER_CLASS;
                    goto compile_error_exit;
                }
                if (c < 0x80) {
                    ccc = SII_MIN(cc, 0x80 - 1);
                    for (i = c; i <= ccc; i++) {
                        FJSRE_BITMAP_SET_BIT(class_bitmap, i);
                        if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
                            c = cFJSRE_ASCIIFlipCaseTable[i];
                            FJSRE_BITMAP_SET_BIT(class_bitmap, c);
                        }
                    }
                    c = 0x80;
                }
                if (cc >= 0x80) {
                    class_flag |= FJSRECompileState_CLASS_FLAG_XCLASS;
                    if (cc == 0x80) {
                        if (!FJSRECompileState_PutXClassDataSingle(self, cc)) {
                            self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
                            goto compile_error_exit;
                        }
                    } else {
                        if (!FJSRECompileState_PutXClassDataRange(self, c, cc)) {
                            self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
                            goto compile_error_exit;
                        }
                    }
                }
                s = t;
                goto compile_next_character_in_class;
                /* Handle literal character in class */
compile_literal_character_in_class:
                if (c < 0x80) {
                    FJSRE_BITMAP_SET_BIT(class_bitmap, c);
                    if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
                        c = cFJSRE_ASCIIFlipCaseTable[c];
                        FJSRE_BITMAP_SET_BIT(class_bitmap, c);
                    }
                } else {
                    class_flag |= FJSRECompileState_CLASS_FLAG_XCLASS;
                    if (!FJSRECompileState_PutXClassDataSingle(self, c)) {
                        self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
                        goto compile_error_exit;
                    }
                }
                goto compile_next_character_in_class;
                /* Handle character escape class in class*/
compile_character_escape_class_in_class:
                switch (c) {
                case FJSRECompileState_ESCAPE_d:
                    class_flag |= FJSRECompileState_CLASS_FLAG_DIGIT;
                    escape_class_bitmap = cFJSRE_DigitCharBitmap;
                    break;
                case FJSRECompileState_ESCAPE_D:
                    class_flag |= FJSRECompileState_CLASS_FLAG_NOT_DIGIT;
                    escape_class_bitmap = cFJSRE_NotDigitCharBitmap;
                    break;
                case FJSRECompileState_ESCAPE_s:
                    class_flag |= FJSRECompileState_CLASS_FLAG_WHITESPACE;
                    escape_class_bitmap = cFJSRE_WhitespaceCharBitmap;
                    break;
                case FJSRECompileState_ESCAPE_S:
                    class_flag |= FJSRECompileState_CLASS_FLAG_NOT_WHITESPACE;
                    escape_class_bitmap = cFJSRE_NotWhitespaceCharBitmap;
                    break;
                case FJSRECompileState_ESCAPE_w:
                    class_flag |= FJSRECompileState_CLASS_FLAG_WORD;
                    escape_class_bitmap = cFJSRE_WordCharBitmap;
                    break;
                case FJSRECompileState_ESCAPE_W:
                    class_flag |= FJSRECompileState_CLASS_FLAG_NOT_WORD;
                    escape_class_bitmap = cFJSRE_NotWordCharBitmap;
                    break;
                default:
                    FJSRE_NEVER_REACH_HERE;
                    escape_class_bitmap = sii_nil; /* Just to avoid compiler warning */
                    break;
                }
                for (i = 0; i < 16; i++) {
                    class_bitmap[i] = sii_reint_cast(sii_byte, class_bitmap[i] | escape_class_bitmap[i]);
                }
compile_next_character_in_class:
                c = -1;
                if (s < self->fTailPattern) {
                    c = FJSRE_WCHAR_GET_FORWARD(s);
                }
            }
            if (c != ']') {
                self->fErrorCode = FJSRE_COMPILE_ERROR_MISSING_TERMINATING_FOR_CHARACTER_CLASS;
                goto compile_error_exit;
            }
            if (class_flag & FJSRECompileState_CLASS_FLAG_NEGATE) {
                for (i = 0; i < 16; i++) {
                    class_bitmap[i] = sii_reint_cast(sii_byte, ~class_bitmap[i]);
                }
            }
            if (!FJSRECompileState_PutClass(self, cFJSRECompileState_ClassByteCodeOPTable[class_flag], class_bitmap)) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
                goto compile_error_exit;
            }
            break;
        /* Handle literal character */
compile_literal_character:
        default:
            if (!FJSRECompileState_PutChar(self, c)) {
                self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
                goto compile_error_exit;
            }
            break;
        }
        if (!FJSRECompileState_CheckByteCodeLength(self)) {
            self->fErrorCode = FJSRE_COMPILE_ERROR_REGULAR_EXPRESSION_TOO_BIG;
            goto compile_error_exit;
        }
    }

    if (FJSRECompileState_IsGroupClosable(self)) {
        self->fErrorCode = FJSRE_COMPILE_ERROR_MISSING_CLOSE_GROUP;
        goto compile_error_exit;
    }
    if (!FJSRECompileState_Close(self)) {
        self->fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
        goto compile_error_exit;
    }

    FJSRECompileState_SetAutoAnchoredIfPossible(self);
    FJSRECompileState_SetStepStoneIfPossible(self);
    return sii_true;

compile_error_exit:
    if (self->fContextBuffer) {
        FBag_DeleteItem(self->fBag, self->fContextBuffer);
    }
    if (self->fXClassDataBuffer) {
        FBag_DeleteItem(self->fBag, self->fXClassDataBuffer);
    }
    if (self->fByteCodeBuffer) {
        FBag_DeleteItem(self->fBag, self->fByteCodeBuffer);
    }
    if (self->fCaptureStateBuffer) {
        FBag_DeleteItem(self->fBag, self->fCaptureStateBuffer);
    }
    self->fErrorOffset = s - self->fHeadPattern;
    return sii_false;
}

FJSRE *
FJSRE_New(FBag *in_bag, sii_wchar *in_pattern, sii_int in_chars, sii_int in_options, sii_int *out_error_code, sii_int *out_error_offset)
{
    FJSREVM *vm_re;
    FJSRECompileState state;
    sii_int sz;

#ifdef SII_CONFIG_DEBUG
    if (FJSRE_BYTECODE_OPs > 0x100) {
        SII_ASSERT_MSG(sii_false, "Because FJSRE_BYTECODE_ASCII_STRING_MAX_LENGTH is too big, please lower it.");
        return sii_nil;
    }
#endif

    if ((in_options & ~FJSRE_COMPILE_OPTIONS) != 0) {
        state.fErrorCode = FJSRE_COMPILE_ERROR_UNKNOWN_OPTION;
        state.fErrorOffset = 0;
        goto new_error_exit0;
    }
    state.fBag = in_bag;
    state.fHeadPattern = in_pattern;
    state.fTailPattern = in_pattern + in_chars;
    state.fOptions = in_options;

    if (!FJSRECompileState_Compile(&state)) {
        goto new_error_exit0;
    }
#ifdef SII_CONFIG_DEBUG
#if 0
    SII_DP(("----------------------- jsre.compile --------------------------"));
    SII_DPW(("/%.*w/", in_chars, in_pattern));
    if (in_options & FJSRE_OPTION_FLAG_CASELESS) {
        SII_DPW(("i"));
    }
    if (in_options & FJSRE_OPTION_FLAG_MULTILINE) {
        SII_DPW(("m"));
    }
    if (in_options & FJSRE_OPTION_FLAG_ANCHORED) {
        SII_DPW(("y"));
    }
    if (state.fStepStoneNumber > 0) {
        SII_DPW((" (has 1st step-stone)"));
    }
    if (state.fStepStoneNumber > 1) {
        SII_DPW((" (has 2nd step-stone)"));
    }
    if (!(in_options & FJSRE_OPTION_FLAG_ANCHORED) && (state.fOptions & FJSRE_OPTION_FLAG_ANCHORED)) {
        SII_DPW((" (auto anchored)"));
    }
    SII_DP((""));
    FJSREVM_DebugDumpByteCode(state.fByteCodeBuffer);
#endif
#endif

    /* Create object for virtual machine's execution */
    if (state.fStepStoneNumber == 0) {
        sz = SII_OFFSETOF(FJSREVM, fFirstStepStoneBitmap);
    } else if (state.fStepStoneNumber == 1) {
        sz = SII_OFFSETOF(FJSREVM, fSecondStepStoneBitmap);
    } else {
        SII_ASSERT(state.fStepStoneNumber == 2);
        sz = sii_sizeof(FJSREVM);
    }
    vm_re = FBag_NewItem(in_bag, sz);
    if (!vm_re) {
        state.fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
        state.fErrorOffset = in_chars;
        goto new_error_exit1;
    }
    vm_re->fBase.fVTable = &cFJSREVM_VTable;
    vm_re->fBase.fBag = in_bag;
    vm_re->fByteCodeBuffer = state.fByteCodeBuffer;
    vm_re->fOptions = in_options;
    vm_re->fCaptureGroupNumber = state.fCaptureGroupNumber;
    vm_re->fExecResult = FJSRE_EXEC_NOT_MATCHED;
    vm_re->fCaptureStateBuffer = state.fCaptureStateBuffer;
    if (state.fGroupNumber > 0 || state.fQuantifierCount > 0) {
        sz = sii_sizeof(FJSREVMMatchContext);
        vm_re->fMatchContextBuffer = FBag_NewItem(in_bag, sz);
        if (!vm_re->fMatchContextBuffer) {
            state.fErrorCode = FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY;
            state.fErrorOffset = in_chars;
            goto new_error_exit2;
        }
        vm_re->fMatchContextBufferSize = 1;
    } else {
        vm_re->fMatchContextBuffer = sii_nil;
        vm_re->fMatchContextBufferSize = 0;
    }
    vm_re->fStepStoneNumber = state.fStepStoneNumber;
    if (vm_re->fStepStoneNumber > 0) {
        sii_memcpy(vm_re->fFirstStepStoneBitmap, state.fFirstStepStoneBitmap, 16);
    }
    if (vm_re->fStepStoneNumber > 1) {
        sii_memcpy(vm_re->fSecondStepStoneBitmap, state.fSecondStepStoneBitmap, 16);
    }
    return &vm_re->fBase;

new_error_exit2:
    FBag_DeleteItem(in_bag, vm_re);
new_error_exit1:
    FBag_DeleteItem(in_bag, state.fByteCodeBuffer);
    FBag_DeleteItem(in_bag, state.fCaptureStateBuffer);
new_error_exit0:
    if (out_error_code) {
        *out_error_code = state.fErrorCode;
    }
    if (out_error_offset) {
        *out_error_offset = state.fErrorOffset;
    }
    return sii_nil;
}


/*                                     */
/* Execution's wapper stuffs for debug */
/*                                     */

#ifdef SII_CONFIG_DEBUG
void
FJSRE_Delete(FJSRE *self)
{
    FJSRE_Delete_(self);
}

sii_int
FJSRE_Exec(FJSRE *self, sii_wchar *in_subject, sii_int in_chars, sii_int in_offset)
{
    return FJSRE_Exec_(self, in_subject, in_chars, in_offset);
}

sii_int
FJSRE_MaxOffsets(FJSRE *self)
{
    return FJSRE_MaxOffsets_(self);
}

sii_bool
FJSRE_MatchedOffset(FJSRE *self, sii_int in_index, sii_int *out_head, sii_int *out_tail)
{
    return FJSRE_MatchedOffset_(self, in_index, out_head, out_tail);
}
#endif


/*                                    */
/* Virtual Machine's execution stuffs */
/*                                    */

#define FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_RELUCTANT    0x01
#define FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_REPEAT       0x02
#define FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_ONCE         0x04
#define FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_CAPTURE      0x08

#define FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_NONE        0x00
#define FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_ZERO        0x01
#define FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_REPEAT      0x02
#define FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_MORE        0x04
#define FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_CAPTURE     0x08

struct FJSREVMMatchState_ {
    FBag *fBag;
    sii_byte *fByteCodeBuffer;
    sii_int fOptions;
    sii_wchar *fHeadSubject;
    sii_wchar *fTailSubject;
    sii_int fCaptureGroupNumber;
    FJSREVMCaptureState *fCaptureStateBuffer;
    FJSREVMMatchContext *fContextBuffer;
    sii_int fContextBufferSize;
    sii_int fCurrentContextIndex;
    FJSREVMMatchContext *fContext; /* Just to access quickly */
    sii_int fMatchCallingCount;
};
typedef struct FJSREVMMatchState_ FJSREVMMatchState;

static sii_bool
FJSREVMMatchState_MatchClassNonASCII(FJSREVMMatchState *self, sii_byte *in_bytecode, sii_int in_c)
{
    SII_ASSERT(in_c >= 0x80);
    switch (*in_bytecode) {
    case FJSRE_BYTECODE_OP_DIGIT_CHAR:
    case FJSRE_BYTECODE_OP_WORD_CHAR:
    case FJSRE_BYTECODE_OP_CLASS: /* e.g. [\d] --> Non-ASCII never match. */
        return sii_false;
    case FJSRE_BYTECODE_OP_NOT_DIGIT_CHAR:
    case FJSRE_BYTECODE_OP_NOT_WORD_CHAR:
    case FJSRE_BYTECODE_OP_CLASS_NON_ASCII: /* e.g. [\D] --> Non-ASCII always match. */
        return sii_true;
    case FJSRE_BYTECODE_OP_WHITESPACE_CHAR:
    case FJSRE_BYTECODE_OP_CLASS_WHITESPACE: /* e.g. [\s] */
        return FJSRE_IsNonASCIIWhitespace(in_c);
    case FJSRE_BYTECODE_OP_NOT_WHITESPACE_CHAR:
    case FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE: /* e.g. [\S] */
        return !FJSRE_IsNonASCIIWhitespace(in_c);
    default:
        FJSRE_NEVER_REACH_HERE;
        return sii_false; /* Just to avoid compiler's warning */
    }
}

static sii_bool
FJSREVMMatchState_MatchXClassDataNonASCII(FJSREVMMatchState *self, sii_byte *in_bytecode, sii_int in_c)
{
    sii_int head, tail, op, c;

    SII_ASSERT(in_c >= 0x80);
    in_bytecode += (1 + 16 + FJSRE_BYTECODE_XCLASS_DATA_LENGTH_SIZE);
    op = *in_bytecode;
    if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
        c = FJSRE_GetNonASCIIUpperCase(in_c);
        do {
            if (op == FJSRE_BYTECODE_XCLASS_DATA_OP_SINGLE) {
                head = FJSRE_BYTECODE_GET_XCLASS_DATA_CHAR(in_bytecode + 1);
                if (in_c == head || c == head) {
                    return sii_true;
                }
                in_bytecode += (1 + FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE);
            } else {
                SII_ASSERT(op == FJSRE_BYTECODE_XCLASS_DATA_OP_RANGE);
                head = FJSRE_BYTECODE_GET_XCLASS_DATA_CHAR(in_bytecode + 1);
                tail = FJSRE_BYTECODE_GET_XCLASS_DATA_CHAR(in_bytecode + 1 + FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE);
                if ((head <= in_c && in_c <= tail) || (head <= c && c <= tail)) {
                    return sii_true;
                }
                in_bytecode += (1 + FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE * 2);
            }
        } while ((op = *in_bytecode) != FJSRE_BYTECODE_XCLASS_DATA_OP_END);
    } else {
        do {
            if (op == FJSRE_BYTECODE_XCLASS_DATA_OP_SINGLE) {
                head = FJSRE_BYTECODE_GET_XCLASS_DATA_CHAR(in_bytecode + 1);
                if (in_c == head) {
                    return sii_true;
                }
                in_bytecode += (1 + FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE);
            } else {
                SII_ASSERT(op == FJSRE_BYTECODE_XCLASS_DATA_OP_RANGE);
                head = FJSRE_BYTECODE_GET_XCLASS_DATA_CHAR(in_bytecode + 1);
                tail = FJSRE_BYTECODE_GET_XCLASS_DATA_CHAR(in_bytecode + 1 + FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE);
                if (head <= in_c && in_c <= tail) {
                    return sii_true;
                }
                in_bytecode += (1 + FJSRE_BYTECODE_XCLASS_DATA_CHAR_SIZE * 2);
            }
        } while ((op = *in_bytecode) != FJSRE_BYTECODE_XCLASS_DATA_OP_END);
    }
    return sii_false;
}

static sii_bool
FJSREVMMatchState_MatchXClassNonASCII(FJSREVMMatchState *self, sii_byte *in_bytecode, sii_int in_c)
{
    SII_ASSERT(in_c >= 0x80);
    switch (*in_bytecode) {
    case FJSRE_BYTECODE_OP_XCLASS: /* e.g. [\d\u3042] --> \d || \u3042 */
        return FJSREVMMatchState_MatchXClassDataNonASCII(self, in_bytecode, in_c);
    case FJSRE_BYTECODE_OP_NEGATE_XCLASS: /* e.g. [^\D\u3042] --> \d && !\u3042 --> Non-ASCII never match. */
        return sii_false;
    case FJSRE_BYTECODE_OP_XCLASS_NON_ASCII: /* e.g. [\D\u3042] --> \D || \u3042 --> Non-ASCII always match. */
        return sii_true;
    case FJSRE_BYTECODE_OP_NEGATE_XCLASS_NON_ASCII: /* e.g. [^\d\u3042] --> \D && !\u3042 */
        return !FJSREVMMatchState_MatchXClassDataNonASCII(self, in_bytecode, in_c);
    case FJSRE_BYTECODE_OP_XCLASS_WHITESPACE: /* e.g. [\s\u3042] --> \s || \u3042 */
        return FJSRE_IsNonASCIIWhitespace(in_c) || FJSREVMMatchState_MatchXClassDataNonASCII(self, in_bytecode, in_c);
    case FJSRE_BYTECODE_OP_NEGATE_XCLASS_WHITESPACE: /* e.g. [^\S\u3042] --> \s && !\u3042 */
        return FJSRE_IsNonASCIIWhitespace(in_c) && !FJSREVMMatchState_MatchXClassDataNonASCII(self, in_bytecode, in_c);
    case FJSRE_BYTECODE_OP_XCLASS_NOT_WHITESPACE: /* e.g. [\S\u3042] --> \S || \u3042 */
        return !FJSRE_IsNonASCIIWhitespace(in_c) || FJSREVMMatchState_MatchXClassDataNonASCII(self, in_bytecode, in_c);
    case FJSRE_BYTECODE_OP_NEGATE_XCLASS_NOT_WHITESPACE: /* e.g. [^\s\u3042] --> \S && !\u3042 */
        return !FJSRE_IsNonASCIIWhitespace(in_c) && !FJSREVMMatchState_MatchXClassDataNonASCII(self, in_bytecode, in_c);
    default:
        FJSRE_NEVER_REACH_HERE;
        return sii_false; /* Just to avoid compiler's warning */
    }
}

static sii_int
FJSREVMMatchState_GetReferenceState(FJSREVMMatchState *self, sii_byte *in_reference_bytecode, sii_wchar **out_reference_subject)
{
    sii_int index, head_offset, tail_offset;

    index = FJSRE_BYTECODE_GET_REFERENCE_INDEX(in_reference_bytecode);
    head_offset = self->fCaptureStateBuffer[index].fMatchedHeadOffset;
    if (head_offset != -1) {
        tail_offset = self->fCaptureStateBuffer[index].fMatchedTailOffset;
        *out_reference_subject = self->fHeadSubject + head_offset;
        return tail_offset - head_offset;
    }
    *out_reference_subject = sii_nil;
    return 0;
}

static sii_bool
FJSREVMMatchState_MatchReference(FJSREVMMatchState *self, sii_wchar *in_subject, sii_wchar *in_reference_subject, sii_int in_length)
{
    sii_wchar *s, *t;
    sii_int c, cc;

    SII_ASSERT(in_length > 0);
    SII_ASSERT(self->fHeadSubject <= in_subject && in_subject <= self->fTailSubject);
    SII_ASSERT(self->fHeadSubject <= in_reference_subject && in_reference_subject <= self->fTailSubject);
    s = in_subject;
    if (in_length > self->fTailSubject - s) {
        return sii_false;
    }
    t = in_reference_subject;
    if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
        while (--in_length >= 0) {
            c = FJSRE_WCHAR_GET_FORWARD(s);
            cc = FJSRE_WCHAR_GET_FORWARD(t);
            if (c != cc) {
                if (c < 0x80) {
                    if (cc >= 0x80 || c != cFJSRE_ASCIIFlipCaseTable[cc]) {
                        return sii_false;
                    }
                } else {
                    if (cc < 0x80 || FJSRE_GetNonASCIIUpperCase(c) != FJSRE_GetNonASCIIUpperCase(cc)) {
                        return sii_false;
                    }
                }
            }
        }
    } else {
        while (--in_length >= 0) {
            c = FJSRE_WCHAR_GET_FORWARD(s);
            cc = FJSRE_WCHAR_GET_FORWARD(t);
            if (c != cc) {
                return sii_false;
            }
        }
    }
    return sii_true;
}

enum {
    FJSREVMMatchState_WHERE_OPEN_GROUP,
    FJSREVMMatchState_WHERE_OPEN_GROUP_RELUCTANT,
    FJSREVMMatchState_WHERE_CLOSE_GROUP,
    FJSREVMMatchState_WHERE_POSITIVE_LOOKAHEAD_GROUP,
    FJSREVMMatchState_WHERE_NEGATIVE_LOOKAHEAD_GROUP,
    FJSREVMMatchState_WHERE_QUANTIFIER_CHAR,
    FJSREVMMatchState_WHERE_QUANTIFIER_ANY_CHAR,
    FJSREVMMatchState_WHERE_QUANTIFIER_CLASS,
    FJSREVMMatchState_WHERE_QUANTIFIER_XCLASS,
    FJSREVMMatchState_WHERE_QUANTIFIER_BACK_REFERENCE,
    FJSREVMMatchState_WHERE_QUANTIFIER_BACKTRACKING_CHAR,
    FJSREVMMatchState_WHERE_QUANTIFIER_BACKTRACKING_REFERENCE,

    FJSREVMMatchState_WHEREs
};

#define FJSREVMMatchState_CALL(self, where_call) \
{ \
    /*SII_DP(("CALL from "#where" depth=%d", self->fCurrentContextIndex + 1));*/ \
    (self)->fContext->fWhereCall = (where_call); \
    goto match_prologue_of_call; \
L_##where_call:; \
}

#define FJSREVMMatchState_RETURN(self, return_result) \
{ \
    /*SII_DP(("RETURN with %d depth=%d", return_result, self->fCurrentContextIndex));*/ \
    match_result = (return_result); \
    goto match_epilogue_of_return; \
}

static sii_int
FJSREVMMatchState_Match(FJSREVMMatchState *self, sii_byte *in_bytecode, sii_wchar *in_subject)
{
    sii_int match_result;
    sii_byte *bytecode, *open_group_bytecode, *class_bytecode, *bitmap;
    sii_wchar *subject, *reference_subject;
    sii_int op, c, cc, i;
    sii_int head_capture_index, tail_capture_index, group_type_flag;
    sii_int min, max, reference_length;
    sii_bool b, bb, greedy;
    FJSREVMMatchContext *ctx;

    bytecode = in_bytecode;
    subject = in_subject;

match_continuance:
    op = *bytecode; /*SII_DP(("%s", FJSREVM_DebugDumpGetByteCodeName(op)));*/
    /* Handle ASCII string */
    if (op <= FJSRE_BYTECODE_OP_ASCII_STRING_MAX_LENGTH) {
        SII_ASSERT(op >= FJSRE_BYTECODE_OP_ASCII_STRING_ONE);
        if (self->fTailSubject - subject < op) {
            FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
        }
        if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
            while (--op >= 0) {
                c = FJSRE_WCHAR_GET_FORWARD(subject);
                bytecode += 1;
                cc = *bytecode; SII_ASSERT(cc < 0x80);
                if (c != cc && c != cFJSRE_ASCIIFlipCaseTable[cc]) {
                    FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
                }
            }
        } else {
            while (--op >= 0) {
                c = FJSRE_WCHAR_GET_FORWARD(subject);
                bytecode += 1;
                cc = *bytecode; SII_ASSERT(cc < 0x80);
                if (c != cc) {
                    FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
                }
            }
        }
        bytecode += 1;
        goto match_continuance;
    }
    switch (op) {
    /* Handle end */
    case FJSRE_BYTECODE_OP_END:
        self->fCaptureStateBuffer[0].fMatchedTailOffset = subject - self->fHeadSubject;
        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_MATCHED);
    /* Handle branch */
    case FJSRE_BYTECODE_OP_BRANCH:
        do {
            bytecode += FJSRE_BYTECODE_GET_BRANCH_RELATIVE(bytecode);
        } while (*bytecode == FJSRE_BYTECODE_OP_BRANCH);
        goto match_continuance;
    /* Handle assertion */
    case FJSRE_BYTECODE_OP_STARTING_POSITION:
        if (subject == self->fHeadSubject) {
            bytecode += 1;
            goto match_continuance;
        }
        if ((self->fOptions & FJSRE_OPTION_FLAG_MULTILINE) && subject != self->fTailSubject && FJSRE_WasNewline(subject)) {
            bytecode += 1;
            goto match_continuance;
        }
        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
    case FJSRE_BYTECODE_OP_ENDING_POSITION:
        if (subject == self->fTailSubject) {
            bytecode += 1;
            goto match_continuance;
        }
        if ((self->fOptions & FJSRE_OPTION_FLAG_MULTILINE) && FJSRE_IsNewline(subject)) {
            bytecode += 1;
            goto match_continuance;
        }
        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
    case FJSRE_BYTECODE_OP_WORD_BOUNDARY:
        if (subject > self->fHeadSubject) {
            c = FJSRE_WCHAR_BACKWARD_GET_FORWARD(subject);
            b = c < 0x80 && FJSRE_BITMAP_HIT_BIT(cFJSRE_WordCharBitmap, c);
        } else {
            b = sii_false;
        }
        if (subject < self->fTailSubject) {
            c = FJSRE_WCHAR_GET(subject);
            bb = c < 0x80 && FJSRE_BITMAP_HIT_BIT(cFJSRE_WordCharBitmap, c);
        } else {
            bb = sii_false;
        }
        if ((b && !bb) || (!b && bb)) {
            bytecode += 1;
            goto match_continuance;
        }
        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
    case FJSRE_BYTECODE_OP_NOT_WORD_BOUNDARY:
        if (subject > self->fHeadSubject) {
            c = FJSRE_WCHAR_BACKWARD_GET_FORWARD(subject);
            b = c < 0x80 && FJSRE_BITMAP_HIT_BIT(cFJSRE_WordCharBitmap, c);
        } else {
            b = sii_false;
        }
        if (subject < self->fTailSubject) {
            c = FJSRE_WCHAR_GET(subject);
            bb = c < 0x80 && FJSRE_BITMAP_HIT_BIT(cFJSRE_WordCharBitmap, c);
        } else {
            bb = sii_false;
        }
        if ((b && bb) || (!b && !bb)) {
            bytecode += 1;
            goto match_continuance;
        }
        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
    /* Handle character */
    case FJSRE_BYTECODE_OP_CHAR:
        if (subject < self->fTailSubject) {
            c = FJSRE_WCHAR_GET_FORWARD(subject);
            cc = FJSRE_BYTECODE_GET_CHAR(bytecode);
            if (c == cc) {
                bytecode += (1 + FJSRE_BYTECODE_CHAR_SIZE);
                goto match_continuance;
            }
            if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
                c = c < 0x80 ? cFJSRE_ASCIIUpperCaseTable[c] : FJSRE_GetNonASCIIUpperCase(c);
                if (c == cc) {
                    bytecode += (1 + FJSRE_BYTECODE_CHAR_SIZE);
                    goto match_continuance;
                }
            }
        }
        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
    /* Handle any character */
    case FJSRE_BYTECODE_OP_ANY_CHAR:
        if (subject < self->fTailSubject && !FJSRE_IsNewline(subject)) {
            FJSRE_WCHAR_FORWARD(subject);
            bytecode += 1;
            goto match_continuance;
        }
        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
    /* Handle character escape class */
    case FJSRE_BYTECODE_OP_DIGIT_CHAR:
        class_bytecode = bytecode;
        bitmap = sii_const_cast(sii_byte *, cFJSRE_DigitCharBitmap);
        bytecode += 1;
        goto match_character_class;
    case FJSRE_BYTECODE_OP_NOT_DIGIT_CHAR:
        class_bytecode = bytecode;
        bitmap = sii_const_cast(sii_byte *, cFJSRE_NotDigitCharBitmap);
        bytecode += 1;
        goto match_character_class;
    case FJSRE_BYTECODE_OP_WHITESPACE_CHAR:
        class_bytecode = bytecode;
        bitmap = sii_const_cast(sii_byte *, cFJSRE_WhitespaceCharBitmap);
        bytecode += 1;
        goto match_character_class;
    case FJSRE_BYTECODE_OP_NOT_WHITESPACE_CHAR:
        class_bytecode = bytecode;
        bitmap = sii_const_cast(sii_byte *, cFJSRE_NotWhitespaceCharBitmap);
        bytecode += 1;
        goto match_character_class;
    case FJSRE_BYTECODE_OP_WORD_CHAR:
        class_bytecode = bytecode;
        bitmap = sii_const_cast(sii_byte *, cFJSRE_WordCharBitmap);
        bytecode += 1;
        goto match_character_class;
    case FJSRE_BYTECODE_OP_NOT_WORD_CHAR:
        class_bytecode = bytecode;
        bitmap = sii_const_cast(sii_byte *, cFJSRE_NotWordCharBitmap);
        bytecode += 1;
        goto match_character_class;
    /* Handle character class */
    case FJSRE_BYTECODE_OP_CLASS:
    case FJSRE_BYTECODE_OP_CLASS_NON_ASCII:
    case FJSRE_BYTECODE_OP_CLASS_WHITESPACE:
    case FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE:
        class_bytecode = bytecode;
        bitmap = bytecode + 1;
        bytecode += (1 + 16);
        goto match_character_class;
match_character_class:
        if (subject < self->fTailSubject) {
            c = FJSRE_WCHAR_GET_FORWARD(subject);
            if (c < 0x80 ? FJSRE_BITMAP_HIT_BIT(bitmap, c) : FJSREVMMatchState_MatchClassNonASCII(self, class_bytecode, c)) {
                goto match_continuance;
            }
        }
        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
    /* Handle character xclass */
    case FJSRE_BYTECODE_OP_XCLASS:
    case FJSRE_BYTECODE_OP_XCLASS_NON_ASCII:
    case FJSRE_BYTECODE_OP_XCLASS_WHITESPACE:
    case FJSRE_BYTECODE_OP_XCLASS_NOT_WHITESPACE:
    case FJSRE_BYTECODE_OP_NEGATE_XCLASS:
    case FJSRE_BYTECODE_OP_NEGATE_XCLASS_NON_ASCII:
    case FJSRE_BYTECODE_OP_NEGATE_XCLASS_WHITESPACE:
    case FJSRE_BYTECODE_OP_NEGATE_XCLASS_NOT_WHITESPACE:
        class_bytecode = bytecode;
        bitmap = bytecode + 1;
        bytecode += (1 + 16 + FJSRE_BYTECODE_GET_XCLASS_DATA_LENGTH(bytecode + 1 + 16));
        if (subject < self->fTailSubject) {
            c = FJSRE_WCHAR_GET_FORWARD(subject);
            if (c < 0x80 ? FJSRE_BITMAP_HIT_BIT(bitmap, c) : FJSREVMMatchState_MatchXClassNonASCII(self, class_bytecode, c)) {
                goto match_continuance;
            }
        }
        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
    /* Handle back reference */
    case FJSRE_BYTECODE_OP_BACK_REFERENCE:
        reference_length = FJSREVMMatchState_GetReferenceState(self, bytecode, &reference_subject);
        if (reference_length == 0 || FJSREVMMatchState_MatchReference(self, subject, reference_subject, reference_length)) {
            subject += reference_length;
            bytecode += (1 + FJSRE_BYTECODE_CAPTURE_INDEX_SIZE);
            goto match_continuance;
        }
        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
    /* Handle group */
    case FJSRE_BYTECODE_OP_OPEN_GROUP_ONCE:
        group_type_flag = (FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_ONCE);
        goto match_open_group;
    case FJSRE_BYTECODE_OP_OPEN_GROUP_EXPANDED_ONCE:
        group_type_flag = (FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_REPEAT | FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_ONCE);
        goto match_open_group;
    case FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_ONCE:
    case FJSRE_BYTECODE_OP_OPEN_GROUP_GREEDY_ZERO_OR_MORE:
        group_type_flag = (FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_REPEAT);
        goto match_open_group;
    case FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_ONCE:
    case FJSRE_BYTECODE_OP_OPEN_GROUP_RELUCTANT_ZERO_OR_MORE:
        group_type_flag = (FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_RELUCTANT | FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_REPEAT);
        goto match_open_group;
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_ONCE:
        group_type_flag = (FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_ONCE | FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_CAPTURE);
        goto match_open_group;
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_EXPANDED_ONCE:
        group_type_flag = (FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_REPEAT | FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_ONCE | FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_CAPTURE);
        goto match_open_group;
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE:
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE:
        group_type_flag = (FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_REPEAT | FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_CAPTURE);
        goto match_open_group;
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE:
    case FJSRE_BYTECODE_OP_OPEN_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE:
        group_type_flag = (FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_RELUCTANT | FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_REPEAT | FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_CAPTURE);
        goto match_open_group;
match_open_group:
        SII_ASSERT(self->fContext);
        self->fContext->fByteCode = bytecode;
        self->fContext->fOpenGroupByteCode = bytecode;
        self->fContext->fSubject = subject;
        self->fContext->u.Group.fTypeFlag = group_type_flag;
        if (group_type_flag & FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_RELUCTANT) {
            do {
                bytecode += FJSRE_BYTECODE_GET_BRANCH_RELATIVE(bytecode);
            } while (*bytecode == FJSRE_BYTECODE_OP_BRANCH);
            bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
            FJSREVMMatchState_CALL(self, FJSREVMMatchState_WHERE_OPEN_GROUP_RELUCTANT);
            if (match_result != FJSRE_EXEC_NOT_MATCHED) {
                FJSREVMMatchState_RETURN(self, match_result);
            }
            bytecode = self->fContext->fByteCode;
            subject = self->fContext->fSubject;
            group_type_flag = self->fContext->u.Group.fTypeFlag;
        }
        if (group_type_flag & FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_CAPTURE) {
            head_capture_index = FJSRE_BYTECODE_GET_HEAD_CAPTURE_INDEX(bytecode);
            self->fContext->u.Group.fMatchedHeadOffset = self->fCaptureStateBuffer[head_capture_index].fMatchedHeadOffset;
            self->fContext->u.Group.fMatchedTailOffset = self->fCaptureStateBuffer[head_capture_index].fMatchedTailOffset;
            self->fContext->u.Group.fSubjectOffsetAtOpend = self->fCaptureStateBuffer[head_capture_index].fSubjectOffsetAtOpend;
            self->fContext->u.Group.fMetaStable = self->fCaptureStateBuffer[head_capture_index].fMetaStable;
            self->fCaptureStateBuffer[head_capture_index].fSubjectOffsetAtOpend = subject - self->fHeadSubject;
        }
        /* ECMA-262 3rd 15.10.2.5 Term RepeatMatcher step4 */
        if (group_type_flag & FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_REPEAT) {
            head_capture_index = FJSRE_BYTECODE_GET_HEAD_CAPTURE_INDEX(bytecode);
            tail_capture_index = FJSRE_BYTECODE_GET_TAIL_CAPTURE_INDEX(bytecode);
            for (i = head_capture_index + 1; i <= tail_capture_index; i++) {
                self->fCaptureStateBuffer[i].fMetaStable = sii_true;
            }
        }
        bytecode += (FJSRE_BYTECODE_CAPTURE_INDEX_SIZE * 2);
        do {
            bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
            FJSREVMMatchState_CALL(self, FJSREVMMatchState_WHERE_OPEN_GROUP);
            if (match_result != FJSRE_EXEC_NOT_MATCHED) {
                FJSREVMMatchState_RETURN(self, match_result);
            }
            self->fContext->fByteCode += FJSRE_BYTECODE_GET_BRANCH_RELATIVE(self->fContext->fByteCode);
            bytecode = self->fContext->fByteCode;
            subject = self->fContext->fSubject;
        } while (*bytecode == FJSRE_BYTECODE_OP_BRANCH);
        group_type_flag = self->fContext->u.Group.fTypeFlag;
        if (group_type_flag & FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_CAPTURE) {
            open_group_bytecode = bytecode - FJSRE_BYTECODE_GET_BRANCH_RELATIVE(bytecode);
            head_capture_index = FJSRE_BYTECODE_GET_HEAD_CAPTURE_INDEX(open_group_bytecode);
            self->fCaptureStateBuffer[head_capture_index].fMatchedHeadOffset = self->fContext->u.Group.fMatchedHeadOffset;
            self->fCaptureStateBuffer[head_capture_index].fMatchedTailOffset = self->fContext->u.Group.fMatchedTailOffset;
            self->fCaptureStateBuffer[head_capture_index].fSubjectOffsetAtOpend = self->fContext->u.Group.fSubjectOffsetAtOpend;
            self->fCaptureStateBuffer[head_capture_index].fMetaStable = self->fContext->u.Group.fMetaStable;
        }
        if (group_type_flag & FJSREVMMatchState_OPEN_GROUP_TYPE_FLAG_ONCE) {
            FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
        }
        bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
        goto match_continuance;
    case FJSRE_BYTECODE_OP_CLOSE_GROUP_ONCE:
        group_type_flag = (FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_NONE);
        goto match_close_group;
    case FJSRE_BYTECODE_OP_CLOSE_GROUP_EXPANDED_ONCE:
        group_type_flag = (FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_REPEAT);
        goto match_close_group;
    case FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_ONCE:
    case FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_ONCE:
        group_type_flag = (FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_ZERO | FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_REPEAT);
        goto match_close_group;
    case FJSRE_BYTECODE_OP_CLOSE_GROUP_GREEDY_ZERO_OR_MORE:
    case FJSRE_BYTECODE_OP_CLOSE_GROUP_RELUCTANT_ZERO_OR_MORE:
        group_type_flag = (FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_ZERO | FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_REPEAT | FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_MORE);
        goto match_close_group;
    case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_ONCE:
        group_type_flag = (FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_CAPTURE);
        goto match_close_group;
    case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_EXPANDED_ONCE:
        group_type_flag = (FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_REPEAT | FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_CAPTURE);
        goto match_close_group;
    case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_ONCE:
    case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_ONCE:
        group_type_flag = (FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_ZERO | FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_REPEAT | FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_CAPTURE);
        goto match_close_group;
    case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_GREEDY_ZERO_OR_MORE:
    case FJSRE_BYTECODE_OP_CLOSE_CAPTURE_GROUP_RELUCTANT_ZERO_OR_MORE:
        group_type_flag = (FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_ZERO | FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_REPEAT | FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_MORE | FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_CAPTURE);
        goto match_close_group;
match_close_group:
        SII_ASSERT(self->fContext);
        open_group_bytecode = bytecode - FJSRE_BYTECODE_GET_BRANCH_RELATIVE(bytecode);
        /* ECMA-262 3rd 15.10.2.5 Term RepeatMatcher step2-1 */
        if (group_type_flag & FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_ZERO) {
            ctx = self->fContext;
            do {
                ctx--; SII_ASSERT(ctx >= self->fContextBuffer);
            } while (ctx->fOpenGroupByteCode != open_group_bytecode);
            if (ctx->fSubject == subject) {
                FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
            }
        }
        if (group_type_flag & FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_CAPTURE) {
            head_capture_index = FJSRE_BYTECODE_GET_HEAD_CAPTURE_INDEX(open_group_bytecode);
            self->fCaptureStateBuffer[head_capture_index].fMatchedHeadOffset = self->fCaptureStateBuffer[head_capture_index].fSubjectOffsetAtOpend;
            self->fCaptureStateBuffer[head_capture_index].fMatchedTailOffset = subject - self->fHeadSubject;
            self->fCaptureStateBuffer[head_capture_index].fMetaStable = sii_false;
        }
        /* ECMA-262 3rd 15.10.2.5 Term RepeatMatcher step4 */
        if (group_type_flag & FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_REPEAT) {
            head_capture_index = FJSRE_BYTECODE_GET_HEAD_CAPTURE_INDEX(open_group_bytecode);
            tail_capture_index = FJSRE_BYTECODE_GET_TAIL_CAPTURE_INDEX(open_group_bytecode);
            for (i = head_capture_index + 1; i <= tail_capture_index; i++) {
                if (self->fCaptureStateBuffer[i].fMetaStable) {
                    self->fCaptureStateBuffer[i].fMatchedHeadOffset = -1;
                }
            }
        }
        if (group_type_flag & FJSREVMMatchState_CLOSE_GROUP_TYPE_FLAG_MORE) {
            self->fContext->fByteCode = bytecode;
            self->fContext->fOpenGroupByteCode = sii_nil;
            self->fContext->fSubject = subject;
            bytecode = open_group_bytecode;
            FJSREVMMatchState_CALL(self, FJSREVMMatchState_WHERE_CLOSE_GROUP);
            if (match_result != FJSRE_EXEC_NOT_MATCHED) {
                FJSREVMMatchState_RETURN(self, match_result);
            }
            bytecode = self->fContext->fByteCode;
            subject = self->fContext->fSubject;
        }
        bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
        goto match_continuance;
    /* Handle lookahead group */
    case FJSRE_BYTECODE_OP_OPEN_POSITIVE_LOOKAHEAD_GROUP:
        SII_ASSERT(self->fContext);
        self->fContext->fByteCode = bytecode;
        self->fContext->fOpenGroupByteCode = bytecode;
        self->fContext->fSubject = subject;
        bytecode += (FJSRE_BYTECODE_CAPTURE_INDEX_SIZE * 2);
        do {
            bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
            FJSREVMMatchState_CALL(self, FJSREVMMatchState_WHERE_POSITIVE_LOOKAHEAD_GROUP);
            if (match_result == FJSRE_EXEC_MATCHED) {
                subject = self->fContext->fSubject;
                goto match_continuance;
            } else if (match_result != FJSRE_EXEC_NOT_MATCHED) {
                FJSREVMMatchState_RETURN(self, match_result);
            }
            self->fContext->fByteCode += FJSRE_BYTECODE_GET_BRANCH_RELATIVE(self->fContext->fByteCode);
            bytecode = self->fContext->fByteCode;
            subject = self->fContext->fSubject;
        } while (*bytecode == FJSRE_BYTECODE_OP_BRANCH);
        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
    case FJSRE_BYTECODE_OP_OPEN_NEGATIVE_LOOKAHEAD_GROUP:
        SII_ASSERT(self->fContext);
        self->fContext->fByteCode = bytecode;
        self->fContext->fOpenGroupByteCode = bytecode;
        self->fContext->fSubject = subject;
        bytecode += (FJSRE_BYTECODE_CAPTURE_INDEX_SIZE * 2);
        do {
            bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
            FJSREVMMatchState_CALL(self, FJSREVMMatchState_WHERE_NEGATIVE_LOOKAHEAD_GROUP);
            if (match_result == FJSRE_EXEC_MATCHED) {
                FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
            } else if (match_result != FJSRE_EXEC_NOT_MATCHED) {
                FJSREVMMatchState_RETURN(self, match_result);
            }
            self->fContext->fByteCode += FJSRE_BYTECODE_GET_BRANCH_RELATIVE(self->fContext->fByteCode);
            bytecode = self->fContext->fByteCode;
            subject = self->fContext->fSubject;
        } while (*bytecode == FJSRE_BYTECODE_OP_BRANCH);
        /* ECMA-262 3rd 15.10.2.8 Atom Informative comments (?! Disjunction) */
        open_group_bytecode = self->fContext->fOpenGroupByteCode;
        head_capture_index = FJSRE_BYTECODE_GET_HEAD_CAPTURE_INDEX(open_group_bytecode);
        tail_capture_index = FJSRE_BYTECODE_GET_TAIL_CAPTURE_INDEX(open_group_bytecode);
        for (i = head_capture_index + 1; i <= tail_capture_index; i++) {
            self->fCaptureStateBuffer[i].fMatchedHeadOffset = -1;
        }
        bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
        goto match_continuance;
    case FJSRE_BYTECODE_OP_CLOSE_POSITIVE_LOOKAHEAD_GROUP:
    case FJSRE_BYTECODE_OP_CLOSE_NEGATIVE_LOOKAHEAD_GROUP:
        bytecode += (1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE);
        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_MATCHED);
    /* Handle quantifier */
    case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ZERO_OR_ONCE:
        min = 0;
        max = 1;
        greedy = sii_true;
        bytecode += 1;
        goto match_quantifier;
    case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ZERO_OR_ONCE:
        min = 0;
        max = 1;
        greedy = sii_false;
        bytecode += 1;
        goto match_quantifier;
    case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ZERO_OR_MORE:
        min = 0;
        max = SII_INT_MAX;
        greedy = sii_true;
        bytecode += 1;
        goto match_quantifier;
    case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ZERO_OR_MORE:
        min = 0;
        max = SII_INT_MAX;
        greedy = sii_false;
        bytecode += 1;
        goto match_quantifier;
    case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_ONCE_OR_MORE:
        min = 1;
        max = SII_INT_MAX;
        greedy = sii_true;
        bytecode += 1;
        goto match_quantifier;
    case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_ONCE_OR_MORE:
        min = 1;
        max = SII_INT_MAX;
        greedy = sii_false;
        bytecode += 1;
        goto match_quantifier;
    case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_EXACT_OR_MORE:
        min = FJSRE_BYTECODE_GET_QUANTIFIER_MIN(bytecode);
        max = SII_INT_MAX;
        greedy = sii_true;
        bytecode += 1 + FJSRE_BYTECODE_QUANTIFIER_SIZE;
        goto match_quantifier;
    case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_EXACT_OR_MORE:
        min = FJSRE_BYTECODE_GET_QUANTIFIER_MIN(bytecode);
        max = SII_INT_MAX;
        greedy = sii_false;
        bytecode += 1 + FJSRE_BYTECODE_QUANTIFIER_SIZE;
        goto match_quantifier;
    case FJSRE_BYTECODE_OP_QUANTIFIER_GREEDY_RANGE:
        min = FJSRE_BYTECODE_GET_QUANTIFIER_MIN(bytecode);
        max = FJSRE_BYTECODE_GET_QUANTIFIER_MAX(bytecode);
        greedy = sii_true;
        bytecode += 1 + FJSRE_BYTECODE_QUANTIFIER_SIZE * 2;
        goto match_quantifier;
    case FJSRE_BYTECODE_OP_QUANTIFIER_RELUCTANT_RANGE:
        min = FJSRE_BYTECODE_GET_QUANTIFIER_MIN(bytecode);
        max = FJSRE_BYTECODE_GET_QUANTIFIER_MAX(bytecode);
        greedy = sii_false;
        bytecode += 1 + FJSRE_BYTECODE_QUANTIFIER_SIZE * 2;
        goto match_quantifier;
    case FJSRE_BYTECODE_OP_QUANTIFIER_EXACT:
        min = FJSRE_BYTECODE_GET_QUANTIFIER_MIN(bytecode);
        max = min;
        greedy = sii_false; /* Just to avoid compiler's warning */
        bytecode += 1 + FJSRE_BYTECODE_QUANTIFIER_SIZE;
        goto match_quantifier;
match_quantifier:
        SII_ASSERT(self->fContext);
        if (min > self->fTailSubject - subject) {
            FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
        }
        op = *bytecode; /*SII_DP(("  %s", FJSREVM_DebugDumpGetByteCodeName(op)));*/
        switch (op) {
        /* Handle character at quantifier */
        case FJSRE_BYTECODE_OP_CHAR:
            cc = FJSRE_BYTECODE_GET_CHAR(bytecode);
            bytecode += (1 + FJSRE_BYTECODE_CHAR_SIZE);
            for (i = 1; i <= min; i++) {
                c = FJSRE_WCHAR_GET_FORWARD(subject);
                if (c == cc) {
                    continue;
                }
                if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
                    c = c < 0x80 ? cFJSRE_ASCIIUpperCaseTable[c] : FJSRE_GetNonASCIIUpperCase(c);
                    if (c == cc) {
                        continue;
                    }
                }
                FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
            }
            if (min == max) {
                goto match_continuance;
            }
            if (greedy) {
                self->fContext->u.Quantifier.fSentinelSubject = subject;
                for (i = min; i < max; i++) {
                    if (subject >= self->fTailSubject) {
                        break;
                    }
                    c = FJSRE_WCHAR_GET_FORWARD(subject);
                    if (c == cc) {
                        continue;
                    }
                    if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
                        c = c < 0x80 ? cFJSRE_ASCIIUpperCaseTable[c] : FJSRE_GetNonASCIIUpperCase(c);
                        if (c == cc) {
                            continue;
                        }
                    }
                    FJSRE_WCHAR_BACKWARD(subject);
                    break;
                }
                goto match_backtracking_char;
            } else {
                self->fContext->fByteCode = bytecode;
                self->fContext->fOpenGroupByteCode = sii_nil;
                self->fContext->u.Quantifier.fMax = max;
                self->fContext->u.Quantifier.fOpaque0 = sii_reint_cast(sii_opaque, cc);
                for (i = min; ; i++) {
                    self->fContext->fSubject = subject;
                    self->fContext->u.Quantifier.fCount = i;
                    FJSREVMMatchState_CALL(self, FJSREVMMatchState_WHERE_QUANTIFIER_CHAR);
                    if (match_result != FJSRE_EXEC_NOT_MATCHED) {
                        FJSREVMMatchState_RETURN(self, match_result);
                    }
                    bytecode = self->fContext->fByteCode;
                    subject = self->fContext->fSubject;
                    max = self->fContext->u.Quantifier.fMax;
                    i = self->fContext->u.Quantifier.fCount;
                    cc = sii_reint_cast(sii_int, self->fContext->u.Quantifier.fOpaque0);
                    if (i >= max || subject >= self->fTailSubject) {
                        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
                    }
                    c = FJSRE_WCHAR_GET_FORWARD(subject);
                    if (c == cc) {
                        continue;
                    }
                    if (self->fOptions & FJSRE_OPTION_FLAG_CASELESS) {
                        c = c < 0x80 ? cFJSRE_ASCIIUpperCaseTable[c] : FJSRE_GetNonASCIIUpperCase(c);
                        if (c == cc) {
                            continue;
                        }
                    }
                    FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
                }
                FJSRE_NEVER_REACH_HERE;
            }
            FJSRE_NEVER_REACH_HERE;
        /* Handle any character at quantifier */
        case FJSRE_BYTECODE_OP_ANY_CHAR:
            bytecode += 1;
            for (i = 1; i <= min; i++) {
                if (!FJSRE_IsNewline(subject)) {
                    FJSRE_WCHAR_FORWARD(subject);
                    continue;
                }
                FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
            }
            if (min == max) {
                goto match_continuance;
            }
            if (greedy) {
                self->fContext->u.Quantifier.fSentinelSubject = subject;
                for (i = min; i < max; i++) {
                    if (subject >= self->fTailSubject) {
                        break;
                    }
                    if (!FJSRE_IsNewline(subject)) {
                        FJSRE_WCHAR_FORWARD(subject);
                        continue;
                    }
                    break;
                }
                goto match_backtracking_char;
            } else {
                self->fContext->fByteCode = bytecode;
                self->fContext->fOpenGroupByteCode = sii_nil;
                self->fContext->u.Quantifier.fMax = max;
                for (i = min; ; i++) {
                    self->fContext->fSubject = subject;
                    self->fContext->u.Quantifier.fCount = i;
                    FJSREVMMatchState_CALL(self, FJSREVMMatchState_WHERE_QUANTIFIER_ANY_CHAR);
                    if (match_result != FJSRE_EXEC_NOT_MATCHED) {
                        FJSREVMMatchState_RETURN(self, match_result);
                    }
                    bytecode = self->fContext->fByteCode;
                    subject = self->fContext->fSubject;
                    max = self->fContext->u.Quantifier.fMax;
                    i = self->fContext->u.Quantifier.fCount;
                    if (i >= max || subject >= self->fTailSubject) {
                        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
                    }
                    if (!FJSRE_IsNewline(subject)) {
                        FJSRE_WCHAR_FORWARD(subject);
                        continue;
                    }
                    FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
                }
                FJSRE_NEVER_REACH_HERE;
            }
            FJSRE_NEVER_REACH_HERE;
        /* Handle character escape class at quantifier */
        case FJSRE_BYTECODE_OP_DIGIT_CHAR:
            class_bytecode = bytecode;
            bitmap = sii_const_cast(sii_byte *, cFJSRE_DigitCharBitmap);
            bytecode += 1;
            goto match_quantifier_character_class;
        case FJSRE_BYTECODE_OP_NOT_DIGIT_CHAR:
            class_bytecode = bytecode;
            bitmap = sii_const_cast(sii_byte *, cFJSRE_NotDigitCharBitmap);
            bytecode += 1;
            goto match_quantifier_character_class;
        case FJSRE_BYTECODE_OP_WHITESPACE_CHAR:
            class_bytecode = bytecode;
            bitmap = sii_const_cast(sii_byte *, cFJSRE_WhitespaceCharBitmap);
            bytecode += 1;
            goto match_quantifier_character_class;
        case FJSRE_BYTECODE_OP_NOT_WHITESPACE_CHAR:
            class_bytecode = bytecode;
            bitmap = sii_const_cast(sii_byte *, cFJSRE_NotWhitespaceCharBitmap);
            bytecode += 1;
            goto match_quantifier_character_class;
        case FJSRE_BYTECODE_OP_WORD_CHAR:
            class_bytecode = bytecode;
            bitmap = sii_const_cast(sii_byte *, cFJSRE_WordCharBitmap);
            bytecode += 1;
            goto match_quantifier_character_class;
        case FJSRE_BYTECODE_OP_NOT_WORD_CHAR:
            class_bytecode = bytecode;
            bitmap = sii_const_cast(sii_byte *, cFJSRE_NotWordCharBitmap);
            bytecode += 1;
            goto match_quantifier_character_class;
        /* Handle character class at quantifier */
        case FJSRE_BYTECODE_OP_CLASS:
        case FJSRE_BYTECODE_OP_CLASS_NON_ASCII:
        case FJSRE_BYTECODE_OP_CLASS_WHITESPACE:
        case FJSRE_BYTECODE_OP_CLASS_NOT_WHITESPACE:
            class_bytecode = bytecode;
            bitmap = bytecode + 1;
            bytecode += (1 + 16);
            goto match_quantifier_character_class;
match_quantifier_character_class:
            for (i = 1; i <= min; i++) {
                c = FJSRE_WCHAR_GET_FORWARD(subject);
                if (c < 0x80 ? FJSRE_BITMAP_HIT_BIT(bitmap, c) : FJSREVMMatchState_MatchClassNonASCII(self, class_bytecode, c)) {
                    continue;
                }
                FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
            }
            if (min == max) {
                goto match_continuance;
            }
            if (greedy) {
                self->fContext->u.Quantifier.fSentinelSubject = subject;
                for (i = min; i < max; i++) {
                    if (subject >= self->fTailSubject) {
                        break;
                    }
                    c = FJSRE_WCHAR_GET_FORWARD(subject);
                    if (c < 0x80 ? FJSRE_BITMAP_HIT_BIT(bitmap, c) : FJSREVMMatchState_MatchClassNonASCII(self, class_bytecode, c)) {
                        continue;
                    }
                    FJSRE_WCHAR_BACKWARD(subject);
                    break;
                }
                goto match_backtracking_char;
            } else {
                self->fContext->fByteCode = bytecode;
                self->fContext->fOpenGroupByteCode = sii_nil;
                self->fContext->u.Quantifier.fMax = max;
                self->fContext->u.Quantifier.fOpaque0 = sii_reint_cast(sii_opaque, class_bytecode);
                self->fContext->u.Quantifier.fOpaque1 = sii_reint_cast(sii_opaque, bitmap);
                for (i = min; ; i++) {
                    self->fContext->fSubject = subject;
                    self->fContext->u.Quantifier.fCount = i;
                    FJSREVMMatchState_CALL(self, FJSREVMMatchState_WHERE_QUANTIFIER_CLASS);
                    if (match_result != FJSRE_EXEC_NOT_MATCHED) {
                        FJSREVMMatchState_RETURN(self, match_result);
                    }
                    bytecode = self->fContext->fByteCode;
                    subject = self->fContext->fSubject;
                    max = self->fContext->u.Quantifier.fMax;
                    i = self->fContext->u.Quantifier.fCount;
                    class_bytecode = sii_reint_cast(sii_byte *, self->fContext->u.Quantifier.fOpaque0);
                    bitmap = sii_reint_cast(sii_byte *, self->fContext->u.Quantifier.fOpaque1);
                    if (i >= max || subject >= self->fTailSubject) {
                        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
                    }
                    c = FJSRE_WCHAR_GET_FORWARD(subject);
                    if (c < 0x80 ? FJSRE_BITMAP_HIT_BIT(bitmap, c) : FJSREVMMatchState_MatchClassNonASCII(self, class_bytecode, c)) {
                        continue;
                    }
                    FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
                }
                FJSRE_NEVER_REACH_HERE;
            }
            FJSRE_NEVER_REACH_HERE;
        case FJSRE_BYTECODE_OP_XCLASS:
        case FJSRE_BYTECODE_OP_XCLASS_NON_ASCII:
        case FJSRE_BYTECODE_OP_XCLASS_WHITESPACE:
        case FJSRE_BYTECODE_OP_XCLASS_NOT_WHITESPACE:
        case FJSRE_BYTECODE_OP_NEGATE_XCLASS:
        case FJSRE_BYTECODE_OP_NEGATE_XCLASS_NON_ASCII:
        case FJSRE_BYTECODE_OP_NEGATE_XCLASS_WHITESPACE:
        case FJSRE_BYTECODE_OP_NEGATE_XCLASS_NOT_WHITESPACE:
            class_bytecode = bytecode;
            bitmap = bytecode + 1;
            bytecode += (1 + 16 + FJSRE_BYTECODE_GET_XCLASS_DATA_LENGTH(bytecode + 1 + 16));
            for (i = 1; i <= min; i++) {
                c = FJSRE_WCHAR_GET_FORWARD(subject);
                if (c < 0x80 ? FJSRE_BITMAP_HIT_BIT(bitmap, c) : FJSREVMMatchState_MatchXClassNonASCII(self, class_bytecode, c)) {
                    continue;
                }
                FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
            }
            if (min == max) {
                goto match_continuance;
            }
            if (greedy) {
                self->fContext->u.Quantifier.fSentinelSubject = subject;
                for (i = min; i < max; i++) {
                    if (subject >= self->fTailSubject) {
                        break;
                    }
                    c = FJSRE_WCHAR_GET_FORWARD(subject);
                    if (c < 0x80 ? FJSRE_BITMAP_HIT_BIT(bitmap, c) : FJSREVMMatchState_MatchXClassNonASCII(self, class_bytecode, c)) {
                        continue;
                    }
                    FJSRE_WCHAR_BACKWARD(subject);
                    break;
                }
                goto match_backtracking_char;
            } else {
                self->fContext->fByteCode = bytecode;
                self->fContext->fOpenGroupByteCode = sii_nil;
                self->fContext->u.Quantifier.fMax = max;
                self->fContext->u.Quantifier.fOpaque0 = sii_reint_cast(sii_opaque, class_bytecode);
                self->fContext->u.Quantifier.fOpaque1 = sii_reint_cast(sii_opaque, bitmap);
                for (i = min; ; i++) {
                    self->fContext->fSubject = subject;
                    self->fContext->u.Quantifier.fCount = i;
                    FJSREVMMatchState_CALL(self, FJSREVMMatchState_WHERE_QUANTIFIER_XCLASS);
                    if (match_result != FJSRE_EXEC_NOT_MATCHED) {
                        FJSREVMMatchState_RETURN(self, match_result);
                    }
                    bytecode = self->fContext->fByteCode;
                    subject = self->fContext->fSubject;
                    max = self->fContext->u.Quantifier.fMax;
                    i = self->fContext->u.Quantifier.fCount;
                    class_bytecode = sii_reint_cast(sii_byte *, self->fContext->u.Quantifier.fOpaque0);
                    bitmap = sii_reint_cast(sii_byte *, self->fContext->u.Quantifier.fOpaque1);
                    if (i >= max || subject >= self->fTailSubject) {
                        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
                    }
                    c = FJSRE_WCHAR_GET_FORWARD(subject);
                    if (c < 0x80 ? FJSRE_BITMAP_HIT_BIT(bitmap, c) : FJSREVMMatchState_MatchXClassNonASCII(self, class_bytecode, c)) {
                        continue;
                    }
                    FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
                }
                FJSRE_NEVER_REACH_HERE;
            }
            FJSRE_NEVER_REACH_HERE;
        /* Handle back reference at quantifier */
        case FJSRE_BYTECODE_OP_BACK_REFERENCE:
            reference_length = FJSREVMMatchState_GetReferenceState(self, bytecode, &reference_subject);
            bytecode += (1 + FJSRE_BYTECODE_CAPTURE_INDEX_SIZE);
            if (reference_length == 0) {
                /* Note; ECMA-262 3rd 15.10.2.5 Term RepeatMatcher step2-1 says if min is 0 it dose not match.
                However, for example /(\1?)/ never match if we obey this. */
                goto match_continuance;
            }
            for (i = 1; i <= min; i++) {
                if (FJSREVMMatchState_MatchReference(self, subject, reference_subject, reference_length)) {
                    subject += reference_length;
                    continue;
                }
                FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
            }
            if (min == max) {
                goto match_continuance;
            }
            if (greedy) {
                self->fContext->u.Quantifier.fSentinelSubject = subject;
                for (i = min; i < max; i++) {
                    if (!FJSREVMMatchState_MatchReference(self, subject, reference_subject, reference_length)) {
                        break;
                    }
                    subject += reference_length;
                }
                goto match_backtracking_reference;
            } else {
                self->fContext->fByteCode = bytecode;
                self->fContext->fOpenGroupByteCode = sii_nil;
                self->fContext->u.Quantifier.fMax = max;
                self->fContext->u.Quantifier.fOpaque0 = sii_reint_cast(sii_opaque, reference_subject);
                self->fContext->u.Quantifier.fOpaque1 = sii_reint_cast(sii_opaque, reference_length);
                for (i = min; ; i++) {
                    self->fContext->fSubject = subject;
                    self->fContext->u.Quantifier.fCount = i;
                    FJSREVMMatchState_CALL(self, FJSREVMMatchState_WHERE_QUANTIFIER_BACK_REFERENCE);
                    if (match_result != FJSRE_EXEC_NOT_MATCHED) {
                        FJSREVMMatchState_RETURN(self, match_result);
                    }
                    bytecode = self->fContext->fByteCode;
                    subject = self->fContext->fSubject;
                    max = self->fContext->u.Quantifier.fMax;
                    i = self->fContext->u.Quantifier.fCount;
                    reference_subject = sii_reint_cast(sii_wchar *, self->fContext->u.Quantifier.fOpaque0);
                    reference_length = sii_reint_cast(sii_int, self->fContext->u.Quantifier.fOpaque1);
                    if (i >= max || !FJSREVMMatchState_MatchReference(self, subject, reference_subject, reference_length)) {
                        FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
                    }
                    subject += reference_length;
                }
                FJSRE_NEVER_REACH_HERE;
            }
            FJSRE_NEVER_REACH_HERE;
        /* Handle unknown bytecode at quantifier */
        default:
            FJSRE_NEVER_REACH_HERE;
            break;
        }
        FJSRE_NEVER_REACH_HERE;
match_backtracking_char:
        self->fContext->fByteCode = bytecode;
        self->fContext->fOpenGroupByteCode = sii_nil;
        for (;;) {
            self->fContext->fSubject = subject;
            FJSREVMMatchState_CALL(self, FJSREVMMatchState_WHERE_QUANTIFIER_BACKTRACKING_CHAR);
            if (match_result != FJSRE_EXEC_NOT_MATCHED) {
                FJSREVMMatchState_RETURN(self, match_result);
            }
            bytecode = self->fContext->fByteCode;
            subject = self->fContext->fSubject;
            if (subject == self->fContext->u.Quantifier.fSentinelSubject) {
                FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
            }
            FJSRE_WCHAR_BACKWARD(subject);
        }
        FJSRE_NEVER_REACH_HERE;
match_backtracking_reference:
        self->fContext->fByteCode = bytecode;
        self->fContext->fOpenGroupByteCode = sii_nil;
        self->fContext->u.Quantifier.fOpaque1 = sii_reint_cast(sii_opaque, reference_length);
        for (;;) {
            self->fContext->fSubject = subject;
            FJSREVMMatchState_CALL(self, FJSREVMMatchState_WHERE_QUANTIFIER_BACKTRACKING_REFERENCE);
            if (match_result != FJSRE_EXEC_NOT_MATCHED) {
                FJSREVMMatchState_RETURN(self, match_result);
            }
            bytecode = self->fContext->fByteCode;
            subject = self->fContext->fSubject;
            reference_length = sii_reint_cast(sii_int, self->fContext->u.Quantifier.fOpaque1);
            if (subject == self->fContext->u.Quantifier.fSentinelSubject) {
                FJSREVMMatchState_RETURN(self, FJSRE_EXEC_NOT_MATCHED);
            }
            subject -= reference_length;
        }
        FJSRE_NEVER_REACH_HERE;
    /* Handle unknown bytecode */
    default:
        FJSRE_NEVER_REACH_HERE;
        break;
    }
    FJSRE_NEVER_REACH_HERE;

match_prologue_of_call:
    if (++self->fMatchCallingCount > FJSREVMMatchState_LIMIT_OF_CALLING_MATCH) {
        return FJSRE_EXEC_ERROR_LIMIT_OF_CALLING_MATCH;
    }
    if (++self->fCurrentContextIndex == self->fContextBufferSize) {

        sii_int sz;

        if (self->fCurrentContextIndex > FJSREVMMatchState_LIMIT_OF_CALLING_DEPTH) {
            return FJSRE_EXEC_ERROR_LIMIT_OF_CALLING_DEPTH;
        }
        sz = self->fContextBufferSize * sii_sizeof(FJSREVMMatchContext);
        ctx = FBag_ResizeItem(self->fBag, self->fContextBuffer, sz, sz + sii_sizeof(FJSREVMMatchContext));
        if (!ctx) {
            return FJSRE_EXEC_ERROR_TO_GET_MEMORY;
        }
        self->fContextBuffer = ctx;
        self->fContextBufferSize += 1;
        self->fContext = &ctx[self->fCurrentContextIndex];
    } else {
        ++self->fContext;
    }
    goto match_continuance;

match_epilogue_of_return:
    if (self->fCurrentContextIndex == 0) {
        return match_result;
    }
    --self->fCurrentContextIndex;
    --self->fContext;
    switch (self->fContext->fWhereCall) {
    case FJSREVMMatchState_WHERE_OPEN_GROUP:
        goto L_FJSREVMMatchState_WHERE_OPEN_GROUP;
    case FJSREVMMatchState_WHERE_OPEN_GROUP_RELUCTANT:
        goto L_FJSREVMMatchState_WHERE_OPEN_GROUP_RELUCTANT;
    case FJSREVMMatchState_WHERE_CLOSE_GROUP:
        goto L_FJSREVMMatchState_WHERE_CLOSE_GROUP;
    case FJSREVMMatchState_WHERE_POSITIVE_LOOKAHEAD_GROUP:
        goto L_FJSREVMMatchState_WHERE_POSITIVE_LOOKAHEAD_GROUP;
    case FJSREVMMatchState_WHERE_NEGATIVE_LOOKAHEAD_GROUP:
        goto L_FJSREVMMatchState_WHERE_NEGATIVE_LOOKAHEAD_GROUP;
    case FJSREVMMatchState_WHERE_QUANTIFIER_CHAR:
        goto L_FJSREVMMatchState_WHERE_QUANTIFIER_CHAR;
    case FJSREVMMatchState_WHERE_QUANTIFIER_ANY_CHAR:
        goto L_FJSREVMMatchState_WHERE_QUANTIFIER_ANY_CHAR;
    case FJSREVMMatchState_WHERE_QUANTIFIER_CLASS:
        goto L_FJSREVMMatchState_WHERE_QUANTIFIER_CLASS;
    case FJSREVMMatchState_WHERE_QUANTIFIER_XCLASS:
        goto L_FJSREVMMatchState_WHERE_QUANTIFIER_XCLASS;
    case FJSREVMMatchState_WHERE_QUANTIFIER_BACK_REFERENCE:
        goto L_FJSREVMMatchState_WHERE_QUANTIFIER_BACK_REFERENCE;
    case FJSREVMMatchState_WHERE_QUANTIFIER_BACKTRACKING_CHAR:
        goto L_FJSREVMMatchState_WHERE_QUANTIFIER_BACKTRACKING_CHAR;
    case FJSREVMMatchState_WHERE_QUANTIFIER_BACKTRACKING_REFERENCE:
        goto L_FJSREVMMatchState_WHERE_QUANTIFIER_BACKTRACKING_REFERENCE;
    default:
        FJSRE_NEVER_REACH_HERE;
        return FJSRE_EXEC_NOT_MATCHED; /* Just to avoid compiler's warning */
    }
}

static sii_int
FJSREVMMatchState_MatchRoot(FJSREVMMatchState *self, sii_wchar *in_subject)
{
    sii_byte *bytecode;
    sii_int match_result, i;

    self->fMatchCallingCount = 0;
    for (i = 1; i <= self->fCaptureGroupNumber; i++) {
        self->fCaptureStateBuffer[i].fMatchedHeadOffset = -1;
    }
    bytecode = self->fByteCodeBuffer; SII_ASSERT(*bytecode == FJSRE_BYTECODE_OP_BRANCH);
    do {
        match_result = FJSREVMMatchState_Match(self, bytecode + 1 + FJSRE_BYTECODE_BRANCH_RELATIVE_SIZE, in_subject);
        /* Do not mind that even if match_result is something except FJSRE_EXEC_NOT_MATCHED, because it is some kind of errors. */
        if (match_result != FJSRE_EXEC_NOT_MATCHED) {
            self->fCaptureStateBuffer[0].fMatchedHeadOffset = in_subject - self->fHeadSubject;
            return match_result;
        }
        bytecode += FJSRE_BYTECODE_GET_BRANCH_RELATIVE(bytecode);
    } while (*bytecode == FJSRE_BYTECODE_OP_BRANCH);
    SII_ASSERT(*bytecode == FJSRE_BYTECODE_OP_END);
    return FJSRE_EXEC_NOT_MATCHED;
}

static sii_int
FJSREVM_Exec(FJSRE *self_, sii_wchar *in_subject, sii_int in_chars, sii_int in_offset)
{
    FJSREVM *self = sii_down_cast(FJSREVM *, self_);
    FJSREVMMatchState state;
    sii_int exec_result, c;
    sii_wchar *s, *t;

    exec_result = FJSRE_EXEC_NOT_MATCHED;
    /* The if's condition must be "in_offset > in_chars" for a pattern that match the empty string. */
    if (in_offset < 0 || in_offset > in_chars) {
        goto exec_exit;
    }
    self->fCaptureStateBuffer[0].fMatchedHeadOffset = -1; /* Note; See FJSRECompileState_PutBackReference() */
    state.fBag = self->fBase.fBag;
    state.fByteCodeBuffer = self->fByteCodeBuffer;
    state.fOptions = self->fOptions;
    state.fHeadSubject = in_subject;
    state.fTailSubject = in_subject + in_chars;
    state.fCaptureGroupNumber = self->fCaptureGroupNumber;
    state.fCaptureStateBuffer = self->fCaptureStateBuffer;
    state.fContextBuffer = self->fMatchContextBuffer;
    state.fContextBufferSize = self->fMatchContextBufferSize;
    state.fCurrentContextIndex = 0;
    state.fContext = &self->fMatchContextBuffer[0];

    s = state.fHeadSubject + in_offset;
    if (self->fOptions & FJSRE_OPTION_FLAG_ANCHORED) {
        SII_ASSERT(!(self->fOptions & FJSRE_OPTION_FLAG_MULTILINE) && self->fStepStoneNumber == 0);
        if (in_offset == 0) {
            exec_result = FJSREVMMatchState_MatchRoot(&state, s);
        }
    } else {
        if (self->fStepStoneNumber == 2) {
            while (s < state.fTailSubject - 1) {
                t = s;
                c = FJSRE_WCHAR_GET_FORWARD(t);
                if (c < 0x80 && FJSRE_BITMAP_HIT_BIT(self->fFirstStepStoneBitmap, c)) {
                    c = FJSRE_WCHAR_GET(t);
                    if (c < 0x80 && FJSRE_BITMAP_HIT_BIT(self->fSecondStepStoneBitmap, c)) {
                        exec_result = FJSREVMMatchState_MatchRoot(&state, s);
                        if (exec_result != FJSRE_EXEC_NOT_MATCHED) {
                            break;
                        }
                    }
                }
                FJSRE_WCHAR_FORWARD(s);
            }
        } else if (self->fStepStoneNumber == 1) {
            while (s < state.fTailSubject) {
                t = s;
                c = FJSRE_WCHAR_GET(t);
                if (c < 0x80 && FJSRE_BITMAP_HIT_BIT(self->fFirstStepStoneBitmap, c)) {
                    exec_result = FJSREVMMatchState_MatchRoot(&state, s);
                    if (exec_result != FJSRE_EXEC_NOT_MATCHED) {
                        break;
                    }
                }
                FJSRE_WCHAR_FORWARD(s);
            }
        } else {
            SII_ASSERT(self->fStepStoneNumber == 0);
            do {
                exec_result = FJSREVMMatchState_MatchRoot(&state, s);
                if (exec_result != FJSRE_EXEC_NOT_MATCHED) {
                    break;
                }
                FJSRE_WCHAR_FORWARD(s);
            } while (s <= state.fTailSubject);
            /* The while's condition must be "s <= state.fTailSubject" for a pattern that match the empty string. */
        }
    }

    self->fMatchContextBuffer = state.fContextBuffer;
    self->fMatchContextBufferSize = state.fContextBufferSize;
exec_exit:
    self->fExecResult = exec_result;
    return exec_result;
}

static void
FJSREVM_Delete(FJSRE *self_)
{
    FJSREVM *self = sii_down_cast(FJSREVM *, self_);

    FBag_DeleteItem(self->fBase.fBag, self->fByteCodeBuffer);
    FBag_DeleteItem(self->fBase.fBag, self->fCaptureStateBuffer);
    if (self->fMatchContextBuffer) {
        FBag_DeleteItem(self->fBase.fBag, self->fMatchContextBuffer);
    }
    FBag_DeleteItem(self->fBase.fBag, self);
}

static sii_bool
FJSREVM_MatchedOffset(FJSRE *self_, sii_int in_index, sii_int *out_head, sii_int *out_tail)
{
    FJSREVM *self = sii_down_cast(FJSREVM *, self_);
    sii_int head_offset;

    SII_ASSERT(in_index >= 0);
    if (self->fExecResult == FJSRE_EXEC_MATCHED && in_index <= self->fCaptureGroupNumber) {
        head_offset = self->fCaptureStateBuffer[in_index].fMatchedHeadOffset;
        if (head_offset != -1) {
            *out_head = head_offset;
            *out_tail = self->fCaptureStateBuffer[in_index].fMatchedTailOffset;
            return sii_true;
        }
    }
    return sii_false;
}

static sii_int
FJSREVM_MaxOffsets(FJSRE *self_)
{
    FJSREVM *self = sii_down_cast(FJSREVM *, self_);

    return self->fCaptureGroupNumber + 1;
}
