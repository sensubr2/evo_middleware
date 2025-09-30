/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/*
 * Implementation note:
 *
 *   SFRE treats only simple regular expression, and SFRE is used with PCRE
 *   by FRegExp. The regular expression that SFRE cannot treat is detected in
 *   a compile time, and it is compiled again by PCRE in FRegExp.
 *
 *   By the way, what does SFRE mean?
 *
 *      - Super Fast Regular Expression ........... Really?
 *      - Simple Feature Regular Expression ....... Exactly!
 *      - StraightForward Regular Expression ...... My favorite
 *      - Sunspider's Field Regular Expression .... Hmm...
 *
 *   The following is the regular expression's syntax of SFRE expressed by
 *   the notation of ECMA-262 3rd.
 *
 *     Pattern ::
 *         Disjunction
 *     Disjunction ::
 *         Alternative
 *         Alternative | Disjunction
 *     Alternative ::
 *         [empty]
 *         Alternative Term
 *     Term ::
 *         Assertion
 *         Atom
 *         Atom Quantifier
 *     Assertion ::
 *         ^
 *         $
 *         \ b
 *         \ B
 *     Quantifier ::
 *         QuantifierPrefix
 *         QuantifierPrefix ?
 *     QuantifierPrefix ::
 *         *
 *         +
 *         ?
 *         { DecimalDigits }
 *         { DecimalDigits , }
 *         { DecimalDigits , DecimalDigits }
 *     Atom ::
 *         PatternCharacter
 *         .
 *         \ AtomEscape
 *         CharacterClass
 *     PatternCharacter :: SourceCharacter but not any of:
 *         ^ $ \ . * + ? ( ) [ ] { } |
 *     AtomEscape ::
 *         DecimalEscape
 *         CharacterEscape
 *         CharacterClassEscape
 *     CharacterEscape ::
 *         ControlEscape
 *         c ControlLetter
 *         OctalEscapeSequence (only the range of ASCII)
 *         HexEscapeSequence (only the range of ASCII)
 *         UnicodeEscapeSequence (only the range of ASCII)
 *         IdentityEscape
 *     ControlEscape :: one of
 *         f n r t v
 *     ControlLetter :: one of
 *         a b c d e f g h i j k l m n o p q r s t u v w x y z
 *         A B C D E F G H I J K L M N O P Q R S T U V W X Y Z
 *     IdentityEscape ::
 *         SourceCharacter but not IdentifierPart
 *     DecimalEscape ::
 *         DecimalIntegerLiteral
 *     CharacterClassEscape :: one of
 *         d D s S w W
 *     CharacterClass ::
 *         [ ClassRanges ]
 *         [ ^ ClassRanges ]
 *     ClassRanges ::
 *         [empty]
 *         NonemptyClassRanges
 *     NonemptyClassRanges ::
 *         ClassAtom
 *         ClassAtom NonemptyClassRangesNoDash
 *         ClassAtom - ClassAtom ClassRanges
 *     NonemptyClassRangesNoDash ::
 *         ClassAtom
 *         ClassAtomNoDash NonemptyClassRangesNoDash
 *         ClassAtomNoDash - ClassAtom ClassRanges
 *     ClassAtom ::
 *         -
 *         ClassAtomNoDash
 *     ClassAtomNoDash ::
 *         SourceCharacter but not one of \ ] -
 *         \ ClassEscape
 *     ClassEscape ::
 *         DecimalEscape
 *         b
 *         CharacterEscape
 *         CharacterClassEscape
 *     SourceCharacter ::
 *         only ASCII characters (0x00-0x7f)
 */

#include <sii/regexp.h>
#include "regexp_internal.h"

/* The virtual functions table for FRegExp */
SII_PRIVATE SII_ROM FRegExpVTable cFSFRE_VTable = {
    FSFRE_Delete,
    FSFRE_Exec,
    FSFRE_MaxOffsets,
    FSFRE_MatchedOffset,
#ifdef SII_CONFIG_DEBUG
    FSFRE_DebugDumpCode
#endif
};

/*                      */
/* Configuration stuffs */
/*                      */

#define FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE       1 /* Must be either 1 or 2. */
#define FSFRE_BYTECODE_BUFFER_RESERVE_SIZE          32 /* Must be 0 and above. */
#define FSFRE_MATCH_ALTERNATIVE_CALL_LIMIT_COUNT 10000 /* Must be 0 and above. */

/*               */
/* Common stuffs */
/*               */

#define FSFRE_PSEUDO_RECURSION_STACK_ITEMS 9 /* Must synchronize it with HANDLE_PSUEDO_RECURSION() in FSFREMatchData_MatchAlternative() */

#if FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE == 1
#define FSFRE_BYTECODE_SET_ALTERNATIVE_HEADER(p, n) ((p)[0] = (sii_byte)(n))
#define FSFRE_BYTECODE_GET_ALTERNATIVE_HEADER(p)    ((p)[0])
#elif FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE == 2
#define FSFRE_BYTECODE_SET_ALTERNATIVE_HEADER(p, n) ((p)[0] = (sii_byte)((n) >> 8), (p)[1] = (sii_byte)((n) & 0xff))
#define FSFRE_BYTECODE_GET_ALTERNATIVE_HEADER(p)    (((p)[0] << 8) | (p)[1])
#else
#error FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE must be either 1 or 2
#endif

#define FSFRE_BYTECODE_SET_2BYTES_PARAM(p, n) ((p)[0] = (sii_byte)((n) >> 8), (p)[1] = (sii_byte)((n) & 0xff))
#define FSFRE_BYTECODE_GET_2BYTES_PARAM(p)    (((p)[0] << 8) | (p)[1])

/* ByteCode values */
enum {
    /* Note; 0x00-0x7f are treated as FSFRE_BYTECODE_OP_CHAR_CODE_XX and there are XX in the range of ASCII. */

    /* Alternative end marker : This bytecode means that the Alternative matched. */
    FSFRE_BYTECODE_OP_ALTERNATIVE_END = 0x80,
    /* Assertion */
    FSFRE_BYTECODE_OP_CIRCUMFLEX,        /* ^ */
    FSFRE_BYTECODE_OP_DOLLAR,            /* $ */
    FSFRE_BYTECODE_OP_NOT_WORD_BOUNDARY, /* \B */
    FSFRE_BYTECODE_OP_WORD_BOUNDARY,     /* \b */
    /* Atom::. */
    FSFRE_BYTECODE_OP_DOT, /* . */
    /* Atom::AtomEscape::CharacterClassEscape */
    FSFRE_BYTECODE_OP_NOT_DIGIT_CHAR,      /* \D */
    FSFRE_BYTECODE_OP_DIGIT_CHAR,          /* \d */
    FSFRE_BYTECODE_OP_NOT_WHITESPACE_CHAR, /* \S */
    FSFRE_BYTECODE_OP_WHITESPACE_CHAR,     /* \s */
    FSFRE_BYTECODE_OP_NOT_WORD_CHAR,       /* \W */
    FSFRE_BYTECODE_OP_WORD_CHAR,           /* \w */
    /* Atom::CharacterClass : See cFSFRE_TableClassByteCode */
    FSFRE_BYTECODE_OP_CLASS,
    FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII_WHITESPACE,
    FSFRE_BYTECODE_OP_CLASS_WITH_NOT_NON_ASCII_WHITESPACE,

    /* Quantifier : repeat prefix */
    FSFRE_BYTECODE_OP_REPEAT_PREFIX_QUESTION,     /* ?      */
    FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_QUESTION, /* ??     */
    FSFRE_BYTECODE_OP_REPEAT_PREFIX_ASTERISK,     /* *      */
    FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_ASTERISK, /* *?     */
    FSFRE_BYTECODE_OP_REPEAT_PREFIX_PLUS,         /* +      */
    FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_PLUS,     /* +?     */
    FSFRE_BYTECODE_OP_REPEAT_PREFIX_UPTO,         /* {m,}   */
    FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_UPTO,     /* {m,}?  */
    FSFRE_BYTECODE_OP_REPEAT_PREFIX_RANGE,        /* {m,n}  */
    FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_RANGE,    /* {m,n}? */
    FSFRE_BYTECODE_OP_REPEAT_PREFIX_EXACT,        /* {m}    */

    FSFRE_OPs
};

struct FSFRE_ {
    FRegExp fBase;
    sii_int fOptions;
    sii_byte *fByteCode;
    sii_opaque *fMatchAlternativeStack;
    sii_int fMatchedHeadOffset;
    sii_int fMatchedTailOffset;
    sii_int fStepStones;                 /* Either 0, 1 or 2 */
    sii_byte fFirstStepStoneBitmap[16];  /* There is not this if fStepStones is 0. */
    sii_byte fSecondStepStoneBitmap[16]; /* There is not this if fStepStones is either 0 or 1. */
};
typedef struct FSFRE_ FSFRE;

/*                 */
/* Compiler stuffs */
/*                 */

#define FSFRE_BYTECODE_MAX_SIZE ((1 << (FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE * 8)) - 1)

struct FSFRECompileData_ {
    FBag *fBag;
    sii_byte *fByteCodeBuffer;
    sii_int fByteCodeBufferSize;
    sii_int fLastByteCodeOffset; /* -1 means the last bytecode is not Atom. */
    sii_int fLastByteCodeSize;   /* When fLastByteCodeOffset is -1, this is invalid. */
    sii_int fByteCodeSize;
    sii_int fLastAlternativeHeaderOffset;
    sii_int fRepeatPrefixesInAlternative;
    sii_int fMaxRepeatPrefixesInAlternative;
};
typedef struct FSFRECompileData_ FSFRECompileData;

static sii_bool
FSFRECompileData_CheckCodeSize(FSFRECompileData *self)
{
     /* -1 is for final OP_ALTERNATIVE_END, -FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE is for the bytecode terminator. */
    return self->fByteCodeSize <= FSFRE_BYTECODE_MAX_SIZE - 1 - FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE;
}

static sii_bool
FSFRECompileData_IsEnoughMoreCapacity(FSFRECompileData *self, sii_int in_more_size)
{
    return self->fByteCodeBufferSize >= self->fByteCodeSize + in_more_size;
}

static sii_bool
FSFRECompileData_EnsureMoreCapacity(FSFRECompileData *self, sii_int in_more_size)
{
    sii_byte *p;
    sii_int sz;

    SII_ASSERT(!FSFRECompileData_IsEnoughMoreCapacity(self, in_more_size));
    sz = self->fByteCodeSize + in_more_size + FSFRE_BYTECODE_BUFFER_RESERVE_SIZE;
    p = FBag_ResizeItem(self->fBag, self->fByteCodeBuffer, self->fByteCodeSize, sz);
    if (!p) {
        return sii_false;
    }
    self->fByteCodeBuffer = p;
    self->fByteCodeBufferSize = sz;
    return sii_true;
}

static sii_bool
FSFRECompileData_IsRepeatableByteCode(FSFRECompileData *self)
{
    return self->fLastByteCodeOffset != -1;
}

static sii_bool
FSFRECompileData_Open(FSFRECompileData *self, FBag *in_bag)
{
    sii_byte *p;
    sii_int sz;

    sz = FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE + FSFRE_BYTECODE_BUFFER_RESERVE_SIZE;
    p = FBag_NewItem(in_bag, sz);
    if (!p) {
        return sii_false;
    }
    self->fBag = in_bag;
    self->fByteCodeBuffer = p;
    self->fByteCodeBufferSize = sz;
    self->fLastByteCodeOffset = -1;
    self->fLastByteCodeSize = 0;
    self->fByteCodeSize = FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE;
    self->fLastAlternativeHeaderOffset = 0;
    self->fRepeatPrefixesInAlternative = 0;
    self->fMaxRepeatPrefixesInAlternative = 0;
    return sii_true;
}

static sii_bool
FSFRECompileData_Close(FSFRECompileData *self)
{
    sii_byte *p;
    sii_int sz, n;

    /* +1 is for final OP_ALTERNATIVE_END, +FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE is for the bytecode terminator. */
    sz = self->fByteCodeSize + 1 + FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE;
    p = FBag_ResizeItem(self->fBag, self->fByteCodeBuffer, self->fByteCodeSize, sz);
    if (!p) {
        return sii_false;
    }
    self->fByteCodeBuffer = p;
    p = &self->fByteCodeBuffer[self->fLastAlternativeHeaderOffset];
    n = self->fByteCodeSize + 1 - self->fLastAlternativeHeaderOffset;
    FSFRE_BYTECODE_SET_ALTERNATIVE_HEADER(p, n);
    self->fByteCodeBuffer[self->fByteCodeSize] = FSFRE_BYTECODE_OP_ALTERNATIVE_END;
    p = &self->fByteCodeBuffer[self->fByteCodeSize + 1];
    FSFRE_BYTECODE_SET_ALTERNATIVE_HEADER(p, 0); /* As the bytecode terminator */
    self->fLastByteCodeOffset = -1;
    self->fLastByteCodeSize = 0;
    self->fByteCodeSize = sz;
    self->fLastAlternativeHeaderOffset = -1;
    if (self->fMaxRepeatPrefixesInAlternative < self->fRepeatPrefixesInAlternative) {
        self->fMaxRepeatPrefixesInAlternative = self->fRepeatPrefixesInAlternative;
    }
    self->fRepeatPrefixesInAlternative = 0;
    return sii_true;
}

static sii_bool
FSFRECompileData_PutAlternativeHeader(FSFRECompileData *self)
{
    sii_byte *p;
    sii_int sz, n;

    /* +1 is for previous OP_ALTERNATIVE_END. */
    if (!FSFRECompileData_IsEnoughMoreCapacity(self, FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE + 1)) {
        if (!FSFRECompileData_EnsureMoreCapacity(self, FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE + 1)) {
            return sii_false;
        }
    }
    sz = self->fByteCodeSize + 1;
    p = &self->fByteCodeBuffer[self->fLastAlternativeHeaderOffset];
    n = sz - self->fLastAlternativeHeaderOffset;
    FSFRE_BYTECODE_SET_ALTERNATIVE_HEADER(p, n);
    self->fByteCodeBuffer[self->fByteCodeSize] = FSFRE_BYTECODE_OP_ALTERNATIVE_END;
    self->fLastByteCodeOffset = -1;
    self->fLastByteCodeSize = 0;
    self->fByteCodeSize = sz + FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE;
    self->fLastAlternativeHeaderOffset = sz;
    if (self->fMaxRepeatPrefixesInAlternative < self->fRepeatPrefixesInAlternative) {
        self->fMaxRepeatPrefixesInAlternative = self->fRepeatPrefixesInAlternative;
    }
    self->fRepeatPrefixesInAlternative = 0;
    return sii_true;
}

static sii_bool
FSFRECompileData_PutAssertionByteCode(FSFRECompileData *self, sii_int in_c)
{
    if (!FSFRECompileData_IsEnoughMoreCapacity(self, 1)) {
        if (!FSFRECompileData_EnsureMoreCapacity(self, 1)) {
            return sii_false;
        }
    }
    self->fByteCodeBuffer[self->fByteCodeSize] = sii_reint_cast(sii_byte, in_c);
    self->fLastByteCodeOffset = -1;
    self->fLastByteCodeSize = 0;
    self->fByteCodeSize += 1;
    return sii_true;
}

static sii_bool
FSFRECompileData_PutAtomOneByteCode(FSFRECompileData *self, sii_int in_c)
{
    if (!FSFRECompileData_IsEnoughMoreCapacity(self, 1)) {
        if (!FSFRECompileData_EnsureMoreCapacity(self, 1)) {
            return sii_false;
        }
    }
    self->fByteCodeBuffer[self->fByteCodeSize] = sii_reint_cast(sii_byte, in_c);
    self->fLastByteCodeOffset = self->fByteCodeSize;
    self->fLastByteCodeSize = 1;
    self->fByteCodeSize += 1;
    return sii_true;
}

static sii_bool
FSFRECompileData_PutAtomClassByteCode(FSFRECompileData *self, sii_int in_c, sii_byte *in_bitmap)
{
    sii_byte *p;

    if (!FSFRECompileData_IsEnoughMoreCapacity(self, 1 + 16)) {
        if (!FSFRECompileData_EnsureMoreCapacity(self, 1 + 16)) {
            return sii_false;
        }
    }
    self->fByteCodeBuffer[self->fByteCodeSize] = sii_reint_cast(sii_byte, in_c);
    p = &self->fByteCodeBuffer[self->fByteCodeSize + 1];
    sii_memcpy(p, in_bitmap, 16);
    self->fLastByteCodeOffset = self->fByteCodeSize;
    self->fLastByteCodeSize = 1 + 16;
    self->fByteCodeSize += 1 + 16;
    return sii_true;
}

static sii_bool
FSFRECompileData_PutRepeatPrefix(FSFRECompileData *self, sii_int in_c, sii_int in_params, sii_int in_param0, sii_int in_param1)
{
    sii_byte *p, *q;
    sii_int sz;

    SII_ASSERT(0 <= in_params && in_params <= 2);
    sz = 1 + in_params * 2;
    if (!FSFRECompileData_IsEnoughMoreCapacity(self, sz)) {
        if (!FSFRECompileData_EnsureMoreCapacity(self, sz)) {
            return sii_false;
        }
    }
    p = &self->fByteCodeBuffer[self->fByteCodeSize - self->fLastByteCodeSize];
    q = p + sz;
    sii_memmove(q, p, self->fLastByteCodeSize);
    *p = sii_reint_cast(sii_byte, in_c);
    if (in_params >= 1) {
        p += 1;
        FSFRE_BYTECODE_SET_2BYTES_PARAM(p, in_param0);
        if (in_params == 2) {
            p += 2;
            FSFRE_BYTECODE_SET_2BYTES_PARAM(p, in_param1);
        }
    }
    self->fLastByteCodeOffset = -1;
    self->fLastByteCodeSize = 0;
    self->fByteCodeSize += sz;
    self->fRepeatPrefixesInAlternative++;
    return sii_true;
}

static sii_int
sfre_set_stepstone_bitmap(sii_byte *in_bytecode, sii_bool in_caseless, sii_byte *out_bitmap)
{
    sii_byte *bits;
    sii_int op, n, i;

    n = 0;
retry:
    op = *in_bytecode;
    if (op < 0x80) {
        FRegExp_SET_BITMAP(out_bitmap, op);
        if (in_caseless) {
            op = cFRegExp_ASCIITableFlip[op];
            FRegExp_SET_BITMAP(out_bitmap, op);
        }
        n += 1;
    } else {
        switch (op) {
        case FSFRE_BYTECODE_OP_DIGIT_CHAR:
            bits = sii_const_cast(sii_byte *, cFRegExp_ASCIITableDigitBits);
            n += 1;
            break;
        case FSFRE_BYTECODE_OP_WORD_CHAR:
            bits = sii_const_cast(sii_byte *, cFRegExp_ASCIITableWordBits);
            n += 1;
            break;
        case FSFRE_BYTECODE_OP_CLASS:
            bits = in_bytecode + 1;
            n += 1 + 16;
            break;
        case FSFRE_BYTECODE_OP_CIRCUMFLEX:
        case FSFRE_BYTECODE_OP_NOT_WORD_BOUNDARY:
        case FSFRE_BYTECODE_OP_WORD_BOUNDARY:
            n += 1;
            in_bytecode += 1;
            goto retry;
        default:
            return 0; /* Not usable as stepstone */
        }
        for (i = 0; i < 16; i++) {
            out_bitmap[i] |= bits[i];
        }
    }
    return n; /* The bytes of bytecode (with repeat prefix) */
}

static sii_int
FSFRECompileData_FindStepStones(FSFRECompileData *self, sii_bool in_caseless, sii_byte *out_first_bitmap, sii_byte *out_second_bitmap)
{
    sii_byte *alternative_head, *bytecode;
    sii_int alternative_size, n;
    sii_bool has_second_stepstone;

    sii_memset(out_first_bitmap, 0, 16);
    sii_memset(out_second_bitmap, 0, 16);
    has_second_stepstone = sii_true;
    alternative_head = self->fByteCodeBuffer;
    alternative_size = FSFRE_BYTECODE_GET_ALTERNATIVE_HEADER(alternative_head); SII_ASSERT(alternative_size != 0);
    do {
        bytecode = alternative_head + FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE;
        n = sfre_set_stepstone_bitmap(bytecode, in_caseless, out_first_bitmap);
        if (n == 0) {
            return 0; /* There is no stepstone. */
        }
        if (has_second_stepstone) {
            bytecode += n;
            n = sfre_set_stepstone_bitmap(bytecode, in_caseless, out_second_bitmap);
            if (n == 0) {
                has_second_stepstone = sii_false; /* There is not second stepstone. */
            }
        }
        alternative_head += alternative_size;
        alternative_size = FSFRE_BYTECODE_GET_ALTERNATIVE_HEADER(alternative_head);
    } while (alternative_size != 0);
    return has_second_stepstone ? 2 : 1; /* The number of stepstone */
}

/* ControlEscape */
#define FSFRE_ESC_f '\f'
#define FSFRE_ESC_n '\n'
#define FSFRE_ESC_r '\r'
#define FSFRE_ESC_t '\t'
#define FSFRE_ESC_v '\v'
/* CharacterClassEscape */
#define FSFRE_ESC_B (-'B')
#define FSFRE_ESC_b (-'b')
#define FSFRE_ESC_D (-'D')
#define FSFRE_ESC_d (-'d')
#define FSFRE_ESC_S (-'S')
#define FSFRE_ESC_s (-'s')
#define FSFRE_ESC_W (-'W')
#define FSFRE_ESC_w (-'w')
/* c ControlLetter, OctalEscapeSequence, HexEscapeSequence, UnicodeEscapeSequence */
#define FSFRE_ESC_X (-'X') /* It means that some kind of processing is necessary. */

/* Table for handling escaped characters */
SII_PRIVATE SII_ROM sii_tiny cFSFRE_TableEscape[0x80] = {
    0x00,        0x01,        0x02,        0x03,        0x04,        0x05,        0x06,        0x07,
    0x08,        0x09,        0x0a,        0x0b,        0x0c,        0x0d,        0x0e,        0x0f,
    0x10,        0x11,        0x12,        0x13,        0x14,        0x15,        0x16,        0x17,
    0x18,        0x19,        0x1a,        0x1b,        0x1c,        0x1d,        0x1e,        0x1f,
    ' ',         '!',         '"',         '#',         '$',         '%',         '&',         '\'',
    '(',         ')',         '*',         '+',         ',',         '-',         '.',         '/',
    FSFRE_ESC_X, FSFRE_ESC_X, FSFRE_ESC_X, FSFRE_ESC_X, FSFRE_ESC_X, FSFRE_ESC_X, FSFRE_ESC_X, FSFRE_ESC_X,
    '8',         '9',         ':',         ';',         '<',         '=',         '>',         '?',
    '@',         'A',         FSFRE_ESC_B, 'C',         FSFRE_ESC_D, 'E',         'F',         'G',
    'H',         'I',         'J',         'K',         'L',         'M',         'N',         'O',
    'P',         'Q',         'R',         FSFRE_ESC_S, 'T',         'U',         'V',         FSFRE_ESC_W,
    'X',         'Y',         'Z',         '[',         '\\',        ']',         '^',         '_',
    '`',         'a',         FSFRE_ESC_b, FSFRE_ESC_X, FSFRE_ESC_d, 'e',         FSFRE_ESC_f, 'g',
    'h',         'i',         'j',         'k',         'l',         'm',         FSFRE_ESC_n, 'o',
    'p',         'q',         FSFRE_ESC_r, FSFRE_ESC_s, FSFRE_ESC_t, FSFRE_ESC_X, FSFRE_ESC_v, FSFRE_ESC_w,
    FSFRE_ESC_X, 'y',         'z',         '{',         '|',         '}',         '~',         0x7f
};

static sii_int
sfre_get_escape_value(sii_wchar *in_s, sii_wchar *in_s_tail, sii_bool in_class, sii_wchar **out_s, sii_int *out_value)
{
    sii_wchar *s, *t;
    sii_int c, cc, i, err, esc;

    err = FRegExp_ERR_C00; /* no error */
    s = in_s;
    if (s >= in_s_tail) {
        err = FRegExp_ERR_C01; /* \ at end of pattern */
        c = 0; /* Just to avoid compiler warning */
        goto exit;
    }
    FRegExp_WCHAR_GET_FORWARD(c, s);
    if (c >= 0x80) {
        goto exit; /* Treat as a literal */
    }
    esc = cFSFRE_TableEscape[c];
    if (esc == FSFRE_ESC_X) {
        switch (c) {
        /* Handle an octal escape sequence */
        case '0': case '1': case '2': case '3': case '4': case '5': case '6': case '7':
            c -= '0';
            for (i = 0; i < 2; i++) {
                if (s < in_s_tail) {
                    FRegExp_WCHAR_GET_FORWARD(cc, s);
                } else {
                    break;
                }
                if (cc < '0' || cc > '7') {
                    FRegExp_WCHAR_BACKWARD(s);
                    break;
                }
                c = c * 8 + cc - '0';
            }
            break;
        /* Handle a hex digit escape sequence */
        case 'x':
            t = s;
            c = 0;
            for (i = 0; i < 2; i++) {
                if (s < in_s_tail) {
                    FRegExp_WCHAR_GET_FORWARD(cc, s);
                    if (FRegExp_IS_XDIGIT(cc)) {
                        cc = cFRegExp_ASCIITableUpper[cc];
                        c = c * 16 + cc - ((cc < 'A') ? '0' : ('A' - 10));
                        continue;
                    }
                }
                c = 'x'; /* Treat as a literal */
                s = t;
                goto exit;
            }
            break;
        /* Handle an unicode escape sequence */
        case 'u':
            t = s;
            c = 0;
            for (i = 0; i < 4; i++) {
                if (s < in_s_tail) {
                    FRegExp_WCHAR_GET_FORWARD(cc, s);
                    if (FRegExp_IS_XDIGIT(cc)) {
                        cc = cFRegExp_ASCIITableUpper[cc];
                        c = c * 16 + cc - ((cc < 'A') ? '0' : ('A' - 10));
                        continue;
                    }
                }
                c = 'u'; /* Treat as a literal */
                s = t;
                goto exit;
            }
            break;

        /* Handle \c. The following character must be [A-Za-z] in ECMA-262 3rd, but it says nothing
        about the case of [^A-Za-z] and \c at end of pattern. So we implemented the followings. */
        case 'c':
            if (s < in_s_tail) {
                FRegExp_WCHAR_GET_FORWARD(c, s);
                if (('A' <= c && c <= 'Z') || ('a' <= c && c <= 'z')) {
                    c %= 32;
                } else {
                    c = 'c'; /* Treat as a literal */
                    FRegExp_WCHAR_BACKWARD(s);
                }
            } else {
                /* Do nothing. \c at end of pattern treats as 'c'. */
            }
            break;
        default:
            SII_ASSERT(sii_false);
            break;
        }
    } else {
        c = esc;
    }
exit:
    *out_s = s;
    if (in_class) {
        if (c == FSFRE_ESC_b) {
            c = '\b';
        } else if (c == FSFRE_ESC_B) {
            c = 'B';
        }
    }
    *out_value = c;
    return err;
}

static sii_wchar *
sfre_skip_whitespace_and_comment(sii_wchar *in_s, sii_wchar *in_s_tail)
{
    sii_wchar *s;
    sii_int c, n;

    s = in_s;
    for (;;) {
        /* Skip whitespace */
        for (;;) {
            if (s < in_s_tail) {
                FRegExp_WCHAR_GET_FORWARD(c, s);
            } else {
                return s;
            }
            if (!FRegExp_IS_WHITESPACE(c)) {
                FRegExp_WCHAR_BACKWARD(s);
                break;
            }
        }
        /* Skip comment */
        if (c == '#') {
            FRegExp_WCHAR_FORWARD(s);
            for (;;) {
                if (s < in_s_tail) {
                    n = regexp_is_newline(s, in_s_tail);
                    if (n == 0) {
                        FRegExp_WCHAR_FORWARD(s);
                    } else {
                        s += n;
                        break;
                    }
                } else {
                    return s;
                }
            }
        } else {
            return s;
        }
    }
}

static sii_bool
sfre_is_counted_repeat(sii_wchar *in_s, sii_wchar *in_s_tail)
{
    sii_int c;

    if (in_s >= in_s_tail) {
        return sii_false;
    }
    FRegExp_WCHAR_GET_FORWARD(c, in_s);
    if (!FRegExp_IS_DIGIT(c)) {
        return sii_false;
    }
    do {
        if (in_s >= in_s_tail) {
            return sii_false;
        }
        FRegExp_WCHAR_GET_FORWARD(c, in_s);
    } while (FRegExp_IS_DIGIT(c));
    if (c == '}') {
        return sii_true; /* {m} */
    }
    if (c != ',') {
        return sii_false;
    }
    if (in_s >= in_s_tail) {
        return sii_false;
    }
    FRegExp_WCHAR_GET_FORWARD(c, in_s);
    if (c == '}') {
        return sii_true; /* {m,} */
    }
    if (!FRegExp_IS_DIGIT(c)) {
        return sii_false;
    }
    do {
        if (in_s >= in_s_tail) {
            return sii_false;
        }
        FRegExp_WCHAR_GET_FORWARD(c, in_s);
    } while (FRegExp_IS_DIGIT(c));
    if (c == '}') {
        return sii_true; /* {m,n} */
    }
    return sii_false;
}

static sii_int
sfre_get_counted_repeat_values(sii_wchar *in_s, sii_wchar **out_s, sii_int *out_min, sii_int *out_max)
{
    sii_int c, err, min, max;
    sii_wchar *s;

    s = in_s;
    err = FRegExp_ERR_C00; /* no error */;
    min = 0;
    max = -1;

    FRegExp_WCHAR_GET_FORWARD(c, s); SII_ASSERT(FRegExp_IS_DIGIT(c));
    do {
        min = min * 10 + c - '0';
        if (min > 65535) {
            err = FRegExp_ERR_C05; /* number too big in {} quantifier */
            goto exit;
        }
        FRegExp_WCHAR_GET_FORWARD(c, s);
    } while (FRegExp_IS_DIGIT(c));
    if (c == '}') {
        max = min;
    } else {
        SII_ASSERT(c == ',');
        FRegExp_WCHAR_GET_FORWARD(c, s);
        if (c != '}') {
            SII_ASSERT(FRegExp_IS_DIGIT(c));
            max = 0;
            do {
                max = max * 10 + c - '0';
                if (min > 65535) {
                    err = FRegExp_ERR_C05; /* number too big in {} quantifier */
                    goto exit;
                }
                FRegExp_WCHAR_GET_FORWARD(c, s);
            } while (FRegExp_IS_DIGIT(c));
            SII_ASSERT(c == '}');
            if (max < min) {
                err = FRegExp_ERR_C04; /* numbers out of order in {} quantifier */
                goto exit;
            }
        }
    }
exit:
    *out_s = s;
    *out_min = min; /* {m} : m , {m,} : m  , {m,n} : m */
    *out_max = max; /* {m} : m , {m,} : -1 , {m,n} : n */
    return err;
}


#define FSFRE_COMPILE_OPTIONS (FRegExp_FLAG_CASELESS|FRegExp_FLAG_ANCHORED|FRegExp_FLAG_EXTENDED|FRegExp_FLAG_MULTILINE|FRegExp_FLAG_DOTALL)
#define FSFRE_SIZEOF_NO_STEPSTONE_OBJECT SII_OFFSETOF(FSFRE, fFirstStepStoneBitmap)
#define FSFRE_SIZEOF_ONE_STEPSTONE_OBJECT SII_OFFSETOF(FSFRE, fSecondStepStoneBitmap)
#define FSFRE_SIZEOF_TWO_STEPSTONES_OBJECT sii_sizeof(FSFRE)

#define FSFRE_ATOM_CLASS_FLAG_NONE           0x00
#define FSFRE_ATOM_CLASS_FLAG_NOT_WHITESPACE 0x01
#define FSFRE_ATOM_CLASS_FLAG_WHITESPACE     0x02
#define FSFRE_ATOM_CLASS_FLAG_NOT_WORD       0x04
#define FSFRE_ATOM_CLASS_FLAG_WORD           0x08
#define FSFRE_ATOM_CLASS_FLAG_NOT_DIGIT      0x10
#define FSFRE_ATOM_CLASS_FLAG_DIGIT          0x20
#define FSFRE_ATOM_CLASS_FLAG_NEGATE         0x40

SII_PRIVATE SII_ROM sii_byte cFSFRE_TableClassByteCode[128] = {
    /* []               */  FSFRE_BYTECODE_OP_CLASS,
    /* [\S]             */  FSFRE_BYTECODE_OP_CLASS_WITH_NOT_NON_ASCII_WHITESPACE,
    /* [\s]             */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII_WHITESPACE,
    /* [\s\S]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\W]             */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\W\S]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\W\s]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\W\s\S]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\w]             */  FSFRE_BYTECODE_OP_CLASS,
    /* [\w\S]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NOT_NON_ASCII_WHITESPACE,
    /* [\w\s]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII_WHITESPACE,
    /* [\w\s\S]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\w\W]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\w\W\S]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\w\W\s]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\w\W\s\S]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\D]             */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\D\S]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\D\s]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\D\s\S]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\D\W]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\D\W\S]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\D\W\s]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\D\W\s\S]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\D\w]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\D\w\S]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\D\w\s]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\D\w\s\S]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\D\w\W]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\D\w\W\S]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\D\w\W\s]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\D\w\W\s\S]     */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d]             */  FSFRE_BYTECODE_OP_CLASS,
    /* [\d\S]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NOT_NON_ASCII_WHITESPACE,
    /* [\d\s]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII_WHITESPACE,
    /* [\d\s\S]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\W]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\d\W\S]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\d\W\s]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [\d\W\s\S]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\w]           */  FSFRE_BYTECODE_OP_CLASS,
    /* [\d\w\S]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NOT_NON_ASCII_WHITESPACE,
    /* [\d\w\s]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII_WHITESPACE,
    /* [\d\w\s\S]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\w\W]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\w\W\S]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\w\W\s]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\w\W\s\S]     */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D]           */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\S]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\s]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\s\S]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\W]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\W\S]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\W\s]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\W\s\S]     */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\w]         */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\w\S]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\w\s]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\w\s\S]     */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\w\W]       */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\w\W\S]     */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\w\W\s]     */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [\d\D\w\W\s\S]   */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,                  /* Note; Always match */
    /* [^]              */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [^\S]            */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII_WHITESPACE,
    /* [^\s]            */  FSFRE_BYTECODE_OP_CLASS_WITH_NOT_NON_ASCII_WHITESPACE,
    /* [^\s\S]          */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\W]            */  FSFRE_BYTECODE_OP_CLASS,
    /* [^\W\S]          */  FSFRE_BYTECODE_OP_CLASS,
    /* [^\W\s]          */  FSFRE_BYTECODE_OP_CLASS,
    /* [^\W\s\S]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\w]            */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [^\w\S]          */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII_WHITESPACE,
    /* [^\w\s]          */  FSFRE_BYTECODE_OP_CLASS_WITH_NOT_NON_ASCII_WHITESPACE,
    /* [^\w\s\S]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\w\W]          */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\w\W\S]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\w\W\s]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\w\W\s\S]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\D]            */  FSFRE_BYTECODE_OP_CLASS,
    /* [^\D\S]          */  FSFRE_BYTECODE_OP_CLASS,
    /* [^\D\s]          */  FSFRE_BYTECODE_OP_CLASS,
    /* [^\D\s\S]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\D\W]          */  FSFRE_BYTECODE_OP_CLASS,
    /* [^\D\W\S]        */  FSFRE_BYTECODE_OP_CLASS,
    /* [^\D\W\s]        */  FSFRE_BYTECODE_OP_CLASS,
    /* [^\D\W\s\S]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\D\w]          */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\D\w\S]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\D\w\s]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\D\w\s\S]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\D\w\W]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\D\w\W\S]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\D\w\W\s]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\D\w\W\s\S]    */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d]            */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [^\d\S]          */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII_WHITESPACE,
    /* [^\d\s]          */  FSFRE_BYTECODE_OP_CLASS_WITH_NOT_NON_ASCII_WHITESPACE,
    /* [^\d\s\S]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\W]          */  FSFRE_BYTECODE_OP_CLASS,
    /* [^\d\W\S]        */  FSFRE_BYTECODE_OP_CLASS,
    /* [^\d\W\s]        */  FSFRE_BYTECODE_OP_CLASS,
    /* [^\d\W\s\S]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\w]          */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII,
    /* [^\d\w\S]        */  FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII_WHITESPACE,
    /* [^\d\w\s]        */  FSFRE_BYTECODE_OP_CLASS_WITH_NOT_NON_ASCII_WHITESPACE,
    /* [^\d\w\s\S]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\w\W]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\w\W\S]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\w\W\s]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\w\W\s\S]    */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D]          */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\S]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\s]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\s\S]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\W]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\W\S]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\W\s]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\W\s\S]    */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\w]        */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\w\S]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\w\s]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\w\s\S]    */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\w\W]      */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\w\W\S]    */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\w\W\s]    */  FSFRE_BYTECODE_OP_CLASS,                                 /* Note; Never match */
    /* [^\d\D\w\W\s\S]  */  FSFRE_BYTECODE_OP_CLASS                                  /* Note; Never match */
};

FRegExp *
FSFRE_New(FBag *in_bag, sii_wchar *in_pattern, sii_int in_chars, sii_int in_options, sii_int *out_errorcode, sii_int *out_erroroffset)
{
    FSFRE *re;
    sii_wchar *s, *s_tail, *t;
    sii_int c, cc, error_code, i, stepstones, sz;
    FSFRECompileData cd;
    sii_byte first_bitmap[16], second_bitmap[16];
    sii_int class_flags;
    sii_bool reverse_bits;
    SII_ROM sii_byte *bits;
    sii_bool repeat_minimize;
    sii_int repeat_min, repeat_max, repeat_params;

    s = in_pattern;
    if (in_options & ~FSFRE_COMPILE_OPTIONS) {
        error_code = FRegExp_ERR_C20; /* unknown option bit(s) set */
        goto error_exit0;
    }
    if (!FSFRECompileData_Open(&cd, in_bag)) {
        error_code = FRegExp_ERR_C14; /* failed to get memory */
        goto error_exit0;
    }
    s_tail = s + in_chars;
    while (s < s_tail) {
        if (in_options & FRegExp_FLAG_EXTENDED) {
            s = sfre_skip_whitespace_and_comment(s, s_tail);
            if (s >= s_tail) {
                break;
            }
        }
        FRegExp_WCHAR_GET_FORWARD(c, s);
        switch (c) {
        /*==== Note; The following metacharacters are not supported forever. ====*/
        case '(': case ')':
            error_code = FRegExp_ERR_C98; /* out of scope (gave up compiling) */
            goto error_exit1;
        /*==== Handle question, asterisk or plus ====*/
        case '?': case '*': case '+':
            if (!FSFRECompileData_IsRepeatableByteCode(&cd)) {
                error_code = FRegExp_ERR_C08; /* nothing to repeat */
                goto error_exit1;
            }
            repeat_minimize = sii_false;
            if (s < s_tail) {
                FRegExp_WCHAR_GET(cc, s);
                if (cc == '?') {
                    repeat_minimize = sii_true;
                    FRegExp_WCHAR_FORWARD(s);
                }
            }
            if (c == '?') {
                c = repeat_minimize ? FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_QUESTION : FSFRE_BYTECODE_OP_REPEAT_PREFIX_QUESTION;
            } else if (c == '*') {
                c = repeat_minimize ? FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_ASTERISK : FSFRE_BYTECODE_OP_REPEAT_PREFIX_ASTERISK;
            } else {
                c = repeat_minimize ? FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_PLUS : FSFRE_BYTECODE_OP_REPEAT_PREFIX_PLUS;
            }
            if (!FSFRECompileData_PutRepeatPrefix(&cd, c, 0, 0, 0)) {
                error_code = FRegExp_ERR_C14; /* failed to get memory */
                goto error_exit1;
            }
            break;
        /*==== Handle left curly bracket ====*/
        case '{':
            if (!sfre_is_counted_repeat(s, s_tail)) {
                goto handle_literal_character;
            }
            if (!FSFRECompileData_IsRepeatableByteCode(&cd)) {
                error_code = FRegExp_ERR_C08; /* nothing to repeat */
                goto error_exit1;
            }
            error_code = sfre_get_counted_repeat_values(s, &s, &repeat_min, &repeat_max);
            if (error_code != FRegExp_ERR_C00) {
                goto error_exit1;
            }
            repeat_minimize = sii_false;
            if (s < s_tail) {
                FRegExp_WCHAR_GET(cc, s);
                if (cc == '?') {
                    repeat_minimize = sii_true;
                    FRegExp_WCHAR_FORWARD(s);
                }
            }
            if (repeat_min == repeat_max) {
                repeat_params = 1;
                c = FSFRE_BYTECODE_OP_REPEAT_PREFIX_EXACT;
            } else if (repeat_max == -1) {
                repeat_params = 1;
                c = repeat_minimize ? FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_UPTO : FSFRE_BYTECODE_OP_REPEAT_PREFIX_UPTO;
            } else {
                repeat_params = 2;
                c = repeat_minimize ? FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_RANGE : FSFRE_BYTECODE_OP_REPEAT_PREFIX_RANGE;
            }
            if (!FSFRECompileData_PutRepeatPrefix(&cd, c, repeat_params, repeat_min, repeat_max)) {
                error_code = FRegExp_ERR_C14; /* failed to get memory */
                goto error_exit1;
            }
            break;
        /*==== Handle vertical bar ====*/
        case '|':
            if (!FSFRECompileData_PutAlternativeHeader(&cd)) {
                error_code = FRegExp_ERR_C14; /* failed to get memory */
                goto error_exit1;
            }
            break;
        /*==== Handle circumflex ====*/
        case '^':
            if (!FSFRECompileData_PutAssertionByteCode(&cd, FSFRE_BYTECODE_OP_CIRCUMFLEX)) {
                error_code = FRegExp_ERR_C14; /* failed to get memory */
                goto error_exit1;
            }
            break;
        /*==== Handle dolloar ====*/
        case '$':
            if (!FSFRECompileData_PutAssertionByteCode(&cd, FSFRE_BYTECODE_OP_DOLLAR)) {
                error_code = FRegExp_ERR_C14; /* failed to get memory */
                goto error_exit1;
            }
            break;
        /*==== Handle dot ====*/
        case '.':
            if (!FSFRECompileData_PutAtomOneByteCode(&cd, FSFRE_BYTECODE_OP_DOT)) {
                error_code = FRegExp_ERR_C14; /* failed to get memory */
                goto error_exit1;
            }
            break;
        /*==== Handle escape ====*/
        case '\\':
            error_code = sfre_get_escape_value(s, s_tail, sii_false, &s, &c);
            if (error_code != FRegExp_ERR_C00) {
                goto error_exit1;
            }
            /*== Check whether it's literal character ==*/
            if (c >= 0) {
                goto handle_literal_character;
            }
            /*== Handle metacharacter ==*/
            switch (c) {
            case FSFRE_ESC_B: c = FSFRE_BYTECODE_OP_NOT_WORD_BOUNDARY;   break;
            case FSFRE_ESC_b: c = FSFRE_BYTECODE_OP_WORD_BOUNDARY;       break;
            case FSFRE_ESC_D: c = FSFRE_BYTECODE_OP_NOT_DIGIT_CHAR;      break;
            case FSFRE_ESC_d: c = FSFRE_BYTECODE_OP_DIGIT_CHAR;          break;
            case FSFRE_ESC_S: c = FSFRE_BYTECODE_OP_NOT_WHITESPACE_CHAR; break;
            case FSFRE_ESC_s: c = FSFRE_BYTECODE_OP_WHITESPACE_CHAR;     break;
            case FSFRE_ESC_W: c = FSFRE_BYTECODE_OP_NOT_WORD_CHAR;       break;
            case FSFRE_ESC_w: c = FSFRE_BYTECODE_OP_WORD_CHAR;           break;
            default: SII_ASSERT(sii_false); break;
            }
            if (!FSFRECompileData_PutAtomOneByteCode(&cd, c)) {
                error_code = FRegExp_ERR_C14; /* failed to get memory */
                goto error_exit1;
            }
            break;
        /*==== Handle class ====*/
        case '[':
            sii_memset(first_bitmap, 0, 16);
            class_flags = FSFRE_ATOM_CLASS_FLAG_NONE;
            /* Check whether it's a negate class */
            c = -1;
            if (s < s_tail) {
                FRegExp_WCHAR_GET_FORWARD(c, s);
                if (c == '^') {
                    class_flags |= FSFRE_ATOM_CLASS_FLAG_NEGATE;
                    c = -1;
                    if (s < s_tail) {
                        FRegExp_WCHAR_GET_FORWARD(c, s);
                    }
                }
            }
            while (c != -1 && c != ']') {
                /*== Check whether it's a escap ==*/
                if (c == '\\') {
                    error_code = sfre_get_escape_value(s, s_tail, sii_true, &s, &c);
                    if (error_code != FRegExp_ERR_C00) {
                        goto error_exit1;
                    }
                }
                /*== Check whether it's a character class escape ==*/
                if (c < 0) {
                    goto handle_character_class_escape_in_class;
                }
                /*== Check whether it's a character range ==*/
                t = s;
                cc = -1;
                if (t < s_tail) {
                    FRegExp_WCHAR_GET_FORWARD(cc, t);
                }
                if (cc != '-') {
                    goto handle_literal_character_in_class;
                }
                /*== Check whether a class atom following '-' is a character class escape ==*/
                cc = -1;
                if (t < s_tail) {
                    FRegExp_WCHAR_GET_FORWARD(cc, t);
                }
                if (cc == '\\') {
                    error_code = sfre_get_escape_value(t, s_tail, sii_true, &t, &cc);
                    if (error_code != FRegExp_ERR_C00) {
                        goto error_exit1;
                    }
                }
                if (cc < 0) {
                    goto handle_literal_character_in_class;
                }
                /*== Handle character range ==*/
                if (c >= 0x80 || cc >= 0x80) {
                    error_code = FRegExp_ERR_C98; /* out of scope (gave up compiling) */
                    goto error_exit1;
                }
                if (c > cc) {
                    error_code = FRegExp_ERR_C07; /* range out of order in character class */
                    goto error_exit1;
                }
                for (i = c; i <= cc; i++) {
                    FRegExp_SET_BITMAP(first_bitmap, i);
                    if (in_options & FRegExp_FLAG_CASELESS) {
                        c = cFRegExp_ASCIITableFlip[i];
                        FRegExp_SET_BITMAP(first_bitmap, c);
                    }
                }
                s = t;
                goto next_character_in_class;
                /*== Handle literal character ==*/
handle_literal_character_in_class:
                if (c < 0x80) {
                    FRegExp_SET_BITMAP(first_bitmap, c);
                    if (in_options & FRegExp_FLAG_CASELESS) {
                        c = cFRegExp_ASCIITableFlip[c];
                        FRegExp_SET_BITMAP(first_bitmap, c);
                    }
                } else {
                    error_code = FRegExp_ERR_C98; /* out of scope (gave up compiling) */
                    goto error_exit1;
                }
                goto next_character_in_class;
                /*== Handle character class escape ==*/
handle_character_class_escape_in_class:
                switch (c) {
                case FSFRE_ESC_D: class_flags |= FSFRE_ATOM_CLASS_FLAG_NOT_DIGIT;      bits = cFRegExp_ASCIITableDigitBits;      reverse_bits = sii_true;  break;
                case FSFRE_ESC_d: class_flags |= FSFRE_ATOM_CLASS_FLAG_DIGIT;          bits = cFRegExp_ASCIITableDigitBits;      reverse_bits = sii_false; break;
                case FSFRE_ESC_S: class_flags |= FSFRE_ATOM_CLASS_FLAG_NOT_WHITESPACE; bits = cFRegExp_ASCIITableWhitespaceBits; reverse_bits = sii_true;  break;
                case FSFRE_ESC_s: class_flags |= FSFRE_ATOM_CLASS_FLAG_WHITESPACE;     bits = cFRegExp_ASCIITableWhitespaceBits; reverse_bits = sii_false; break;
                case FSFRE_ESC_W: class_flags |= FSFRE_ATOM_CLASS_FLAG_NOT_WORD;       bits = cFRegExp_ASCIITableWordBits;       reverse_bits = sii_true;  break;
                case FSFRE_ESC_w: class_flags |= FSFRE_ATOM_CLASS_FLAG_WORD;           bits = cFRegExp_ASCIITableWordBits;       reverse_bits = sii_false; break;
                default: SII_ASSERT(sii_false); bits = sii_nil; reverse_bits = sii_false; break; /* Just to avoid compiler warning */
                }
                for (i = 0; i < 16; i++) {
                    first_bitmap[i] |= sii_reint_cast(sii_byte, reverse_bits ? ~bits[i] : bits[i]);
                }
next_character_in_class:
                c = -1;
                if (s < s_tail) {
                    FRegExp_WCHAR_GET_FORWARD(c, s);
                }
            }
            if (c != ']') {
                error_code = FRegExp_ERR_C06; /* missing terminating ] for character class */
                goto error_exit1;
            }
            if (class_flags & FSFRE_ATOM_CLASS_FLAG_NEGATE) {
                for (i = 0; i < 16; i++) {
                    first_bitmap[i] = sii_reint_cast(sii_byte, ~first_bitmap[i]);
                }
            }
            if (!FSFRECompileData_PutAtomClassByteCode(&cd, cFSFRE_TableClassByteCode[class_flags], first_bitmap)) {
                error_code = FRegExp_ERR_C14; /* failed to get memory */
                goto error_exit1;
            }
            break;
        /*==== Handle literal character ====*/
handle_literal_character:
        default:
            if (c < 0x80) {
                if (!FSFRECompileData_PutAtomOneByteCode(&cd, c)) {
                    error_code = FRegExp_ERR_C14; /* failed to get memory */
                    goto error_exit1;
                }
            } else {
                error_code = FRegExp_ERR_C98; /* out of scope (gave up compiling) */
                goto error_exit1;
            }
            break;
        }
        if (!FSFRECompileData_CheckCodeSize(&cd)) {
            error_code = FRegExp_ERR_C13; /* regular expression is too large */
            goto error_exit1;
        }
    }
    if (!FSFRECompileData_Close(&cd)) {
        error_code = FRegExp_ERR_C14; /* failed to get memory */
        goto error_exit1;
    }
    stepstones = FSFRECompileData_FindStepStones(&cd, in_options & FRegExp_FLAG_CASELESS, first_bitmap, second_bitmap);
    if (stepstones == 0) {
        sz = FSFRE_SIZEOF_NO_STEPSTONE_OBJECT;
    } else if (stepstones == 1) {
        sz = FSFRE_SIZEOF_ONE_STEPSTONE_OBJECT;
    } else {
        SII_ASSERT(stepstones == 2);
        sz = FSFRE_SIZEOF_TWO_STEPSTONES_OBJECT;
    }
    re = FBag_NewItem(in_bag, sz);
    if (!re) {
        error_code = FRegExp_ERR_C14; /* failed to get memory */
        goto error_exit1;
    }
    re->fBase.fVTable = &cFSFRE_VTable;
    re->fBase.fBag = in_bag;
    re->fOptions = in_options;
    re->fByteCode = cd.fByteCodeBuffer;
    re->fMatchedHeadOffset = -1;
    re->fStepStones = stepstones;
    if (re->fStepStones >= 1) {
        sii_memcpy(re->fFirstStepStoneBitmap, first_bitmap, 16);
    }
    if (re->fStepStones >= 2) {
        sii_memcpy(re->fSecondStepStoneBitmap, second_bitmap, 16);
    }
    if (cd.fMaxRepeatPrefixesInAlternative != 0) {
        sz = cd.fMaxRepeatPrefixesInAlternative * FSFRE_PSEUDO_RECURSION_STACK_ITEMS * sii_sizeof(sii_opaque);
        re->fMatchAlternativeStack = FBag_NewItem(in_bag, sz);
        if (!re->fMatchAlternativeStack) {
            error_code = FRegExp_ERR_C14; /* failed to get memory */
            goto error_exit2;
        }
    } else {
        re->fMatchAlternativeStack = sii_nil;
    }

#ifdef SII_CONFIG_DEBUG
#if 0
    SII_DP(("----------------------- sfre.compile --------------------------"));
    SII_DPW(("/%.*w/", in_chars, in_pattern));
    if (re->fOptions & FRegExp_FLAG_CASELESS) SII_DPW(("i"));
    if (re->fStepStones >= 1) SII_DPW((" (has 1st stepstone)"));
    if (re->fStepStones >= 2) SII_DPW((" (has 2nd stepstone)"));
    SII_DP((" ByteCode %dbytes , RecursionDepth %d", cd.fByteCodeSize, cd.fMaxRepeatPrefixesInAlternative));
    FSFRE_DebugDumpCode(&re->fBase);
#endif
#endif
    return &re->fBase;

error_exit2:
    FBag_DeleteItem(in_bag, re);
error_exit1:
    FBag_DeleteItem(in_bag, cd.fByteCodeBuffer);
error_exit0:
    if (out_errorcode) {
        *out_errorcode = error_code;
    }
    if (out_erroroffset) {
        *out_erroroffset = s - in_pattern;
    }
    return sii_nil;
}

/*                  */
/* Execution stuffs */
/*                  */

/* Non-error returns from FFSREMatchData_MatchXXX() function. Error returns are externally
defined FRegExp_ERR_E_xxx codes, which are all negative. */
#define FSFRE_MATCH_MATCHED      1
#define FSFRE_MATCH_NOT_MATCHED  FRegExp_ERR_E_NOMATCH

struct FSFREMatchData_ {
    sii_byte *fByteCode;
    sii_wchar *fSubjectHead;
    sii_wchar *fSubjectTail;
    sii_int fOptions;
    sii_wchar *fMatchedTail;
    sii_int fMatchAlternativeCallCount;
    sii_opaque *fMatchAlternativeStack;
    sii_int fMatchAlternativeStackDepth;
};
typedef struct FSFREMatchData_ FSFREMatchData;

enum {
    WHERE_MATCH_ALTERNATIVE_00, WHERE_MATCH_ALTERNATIVE_01, WHERE_MATCH_ALTERNATIVE_02, WHERE_MATCH_ALTERNATIVE_03, WHERE_MATCH_ALTERNATIVE_04,
    WHERE_MATCH_ALTERNATIVE_05, WHERE_MATCH_ALTERNATIVE_06, WHERE_MATCH_ALTERNATIVE_07, WHERE_MATCH_ALTERNATIVE_08, WHERE_MATCH_ALTERNATIVE_09,
    WHERE_MATCH_ALTERNATIVE_10, WHERE_MATCH_ALTERNATIVE_11,
    WHERE_MATCH_ALTERNATIVE_BACKTRACK
};

#define CALL_MATCH_ALTERNATIVE(where) \
{ \
    x_where = (where); \
    goto PROLOGUE_PSEUDO_RECURSION_LABEL; \
where##_LABEL:; \
}

#define RETURN_MATCH_ALTERNATIVE(returncode) \
{ \
    s_returncode = (returncode); \
    goto EPILOGUE_PSEUDO_RECURSION_LABEL; \
}

/* Note; Must synchronize the following with FSFRE_PSEUDO_RECURSION_STACK_ITEMS */
/* Ugh!: "foo[boo++]" becomes worse efficiency than "foo[boo], boo++" on gcc -O2 (version 4.3.3). It's very mysterious... */
#define HANDLE_PSUEDO_RECURSION() \
PROLOGUE_PSEUDO_RECURSION_LABEL: \
{ \
    if (++self->fMatchAlternativeCallCount > FSFRE_MATCH_ALTERNATIVE_CALL_LIMIT_COUNT) { \
        SII_DP(("FSFREMatchData_MatchAlternative : Hit CALL LIMIT")); \
        return FRegExp_ERR_E_MATCHLIMIT; \
    } \
    /*01*/ self->fMatchAlternativeStack[self->fMatchAlternativeStackDepth] = sii_reint_cast(sii_opaque, x_where);            self->fMatchAlternativeStackDepth++; \
    /*02*/ self->fMatchAlternativeStack[self->fMatchAlternativeStackDepth] = sii_reint_cast(sii_opaque, x_bytecode);         self->fMatchAlternativeStackDepth++; \
    /*03*/ self->fMatchAlternativeStack[self->fMatchAlternativeStackDepth] = sii_reint_cast(sii_opaque, x_subject);          self->fMatchAlternativeStackDepth++; \
    /*04*/ self->fMatchAlternativeStack[self->fMatchAlternativeStackDepth] = sii_reint_cast(sii_opaque, x_op);               self->fMatchAlternativeStackDepth++; \
    /*05*/ self->fMatchAlternativeStack[self->fMatchAlternativeStackDepth] = sii_reint_cast(sii_opaque, x_i);                self->fMatchAlternativeStackDepth++; \
    /*06*/ self->fMatchAlternativeStack[self->fMatchAlternativeStackDepth] = sii_reint_cast(sii_opaque, x_subject_sentinel); self->fMatchAlternativeStackDepth++; \
    /*07*/ self->fMatchAlternativeStack[self->fMatchAlternativeStackDepth] = sii_reint_cast(sii_opaque, x_bitmap);           self->fMatchAlternativeStackDepth++; \
    /*08*/ self->fMatchAlternativeStack[self->fMatchAlternativeStackDepth] = sii_reint_cast(sii_opaque, x_repeat_min);       self->fMatchAlternativeStackDepth++; \
    /*09*/ self->fMatchAlternativeStack[self->fMatchAlternativeStackDepth] = sii_reint_cast(sii_opaque, x_repeat_max);       self->fMatchAlternativeStackDepth++; \
    goto PSUEDO_RECURSION_HEAD; \
} \
EPILOGUE_PSEUDO_RECURSION_LABEL: \
{ \
    if (self->fMatchAlternativeStackDepth == 0) { \
        return s_returncode; \
    } \
    /*09*/ x_repeat_max       = sii_reint_cast(sii_int, self->fMatchAlternativeStack[--self->fMatchAlternativeStackDepth]); \
    /*08*/ x_repeat_min       = sii_reint_cast(sii_int, self->fMatchAlternativeStack[--self->fMatchAlternativeStackDepth]); \
    /*07*/ x_bitmap           = sii_reint_cast(sii_byte *, self->fMatchAlternativeStack[--self->fMatchAlternativeStackDepth]); \
    /*06*/ x_subject_sentinel = sii_reint_cast(sii_wchar *, self->fMatchAlternativeStack[--self->fMatchAlternativeStackDepth]); \
    /*05*/ x_i                = sii_reint_cast(sii_int, self->fMatchAlternativeStack[--self->fMatchAlternativeStackDepth]); \
    /*04*/ x_op               = sii_reint_cast(sii_int, self->fMatchAlternativeStack[--self->fMatchAlternativeStackDepth]); \
    /*03*/ x_subject          = sii_reint_cast(sii_wchar *, self->fMatchAlternativeStack[--self->fMatchAlternativeStackDepth]); \
    /*02*/ x_bytecode         = sii_reint_cast(sii_byte *, self->fMatchAlternativeStack[--self->fMatchAlternativeStackDepth]); \
    /*01*/ switch (sii_reint_cast(sii_int, self->fMatchAlternativeStack[--self->fMatchAlternativeStackDepth])) { \
    case  WHERE_MATCH_ALTERNATIVE_00:        goto  WHERE_MATCH_ALTERNATIVE_00_LABEL; \
    case  WHERE_MATCH_ALTERNATIVE_01:        goto  WHERE_MATCH_ALTERNATIVE_01_LABEL; \
    case  WHERE_MATCH_ALTERNATIVE_02:        goto  WHERE_MATCH_ALTERNATIVE_02_LABEL; \
    case  WHERE_MATCH_ALTERNATIVE_03:        goto  WHERE_MATCH_ALTERNATIVE_03_LABEL; \
    case  WHERE_MATCH_ALTERNATIVE_04:        goto  WHERE_MATCH_ALTERNATIVE_04_LABEL; \
    case  WHERE_MATCH_ALTERNATIVE_05:        goto  WHERE_MATCH_ALTERNATIVE_05_LABEL; \
    case  WHERE_MATCH_ALTERNATIVE_06:        goto  WHERE_MATCH_ALTERNATIVE_06_LABEL; \
    case  WHERE_MATCH_ALTERNATIVE_07:        goto  WHERE_MATCH_ALTERNATIVE_07_LABEL; \
    case  WHERE_MATCH_ALTERNATIVE_08:        goto  WHERE_MATCH_ALTERNATIVE_08_LABEL; \
    case  WHERE_MATCH_ALTERNATIVE_09:        goto  WHERE_MATCH_ALTERNATIVE_09_LABEL; \
    case  WHERE_MATCH_ALTERNATIVE_10:        goto  WHERE_MATCH_ALTERNATIVE_10_LABEL; \
    case  WHERE_MATCH_ALTERNATIVE_11:        goto  WHERE_MATCH_ALTERNATIVE_11_LABEL; \
    case  WHERE_MATCH_ALTERNATIVE_BACKTRACK: goto  WHERE_MATCH_ALTERNATIVE_BACKTRACK_LABEL; \
    default: SII_ASSERT(sii_false); return FRegExp_ERR_E_INTERNAL; \
    } \
}

static sii_int
FSFREMatchData_MatchAlternative(FSFREMatchData *self, sii_byte *in_bytecode, sii_wchar *in_subject)
{
    /* Static global variables in this function */
    sii_int s_returncode;
    /* Variables that is stored in stack by pseudo recursion */
    sii_byte *x_bytecode, *x_bitmap;
    sii_wchar *x_subject, *x_subject_sentinel;
    sii_int x_where, x_op, x_i, x_repeat_min, x_repeat_max;
    /* Variables that is not stored in stack by pseudo recursion */
    sii_int t_c, t_cc;
    sii_bool t_b, t_bb, t_repeat_minimize;

    x_bytecode = in_bytecode;
    x_subject = in_subject;
    x_bitmap = sii_nil; /* Just to avoid compiler warning */
    x_subject_sentinel = sii_nil; /* Just to avoid compiler warning */

PSUEDO_RECURSION_HEAD:

    for (;;) {
        x_op = *x_bytecode++;
        /*==== Handle literal character ====*/
        if (x_op < 0x80) {
            if (self->fOptions & FRegExp_FLAG_CASELESS) {
                do {
                    if (x_subject < self->fSubjectTail) {
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (t_c == x_op || t_c == cFRegExp_ASCIITableFlip[x_op]) {
                            continue;
                        }
                    }
                    RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                } while ((x_op = *x_bytecode++) < 0x80);
            } else {
                do {
                    if (x_subject < self->fSubjectTail) {
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (t_c == x_op) {
                            continue;
                        }
                    }
                    RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                } while ((x_op = *x_bytecode++) < 0x80);
            }
        }
        switch (x_op) {
        /*==== Handle alternative end as matched ====*/
        case FSFRE_BYTECODE_OP_ALTERNATIVE_END:
            self->fMatchedTail = x_subject;
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_MATCHED);
        /*==== Handle circumflex assertion ====*/
        case FSFRE_BYTECODE_OP_CIRCUMFLEX:
            if (self->fOptions & FRegExp_FLAG_MULTILINE) {
                if (x_subject == self->fSubjectHead || (x_subject != self->fSubjectTail && regexp_was_newline(x_subject, self->fSubjectHead) != 0)) {
                    break;
                }
            } else {
                if (x_subject == self->fSubjectHead) {
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle dollar assertion ====*/
        case FSFRE_BYTECODE_OP_DOLLAR:
            if (self->fOptions & FRegExp_FLAG_MULTILINE) {
                if (x_subject >= self->fSubjectTail || regexp_is_newline(x_subject, self->fSubjectTail) != 0) {
                    break;
                }
            } else {
                if (x_subject == self->fSubjectTail) {
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle not word boundary assertion ====*/
        case FSFRE_BYTECODE_OP_NOT_WORD_BOUNDARY:
            if (x_subject > self->fSubjectHead) {
                FRegExp_WCHAR_BACKWARD_GET_FORWARD(t_cc, x_subject);
                t_bb = FRegExp_IS_WORD(t_cc);
            } else {
                t_bb = sii_false;
            }
            if (x_subject < self->fSubjectTail) {
                FRegExp_WCHAR_GET(t_c, x_subject);
                t_b = FRegExp_IS_WORD(t_c);
            } else {
                t_b = sii_false;
            }
            if ((t_b && t_bb) || (!t_b && !t_bb)) {
                break;
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle word boundary assertion ====*/
        case FSFRE_BYTECODE_OP_WORD_BOUNDARY:
            if (x_subject > self->fSubjectHead) {
                FRegExp_WCHAR_BACKWARD_GET_FORWARD(t_cc, x_subject);
                t_bb = FRegExp_IS_WORD(t_cc);
            } else {
                t_bb = sii_false;
            }
            if (x_subject < self->fSubjectTail) {
                FRegExp_WCHAR_GET(t_c, x_subject);
                t_b = FRegExp_IS_WORD(t_c);
            } else {
                t_b = sii_false;
            }
            if ((t_b && !t_bb) || (!t_b && t_bb)) {
                break;
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle any character ====*/
        case FSFRE_BYTECODE_OP_DOT:
            if (x_subject < self->fSubjectTail) {
                if (self->fOptions & FRegExp_FLAG_DOTALL || regexp_is_newline(x_subject, self->fSubjectTail) == 0) {
                    FRegExp_WCHAR_FORWARD(x_subject);
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle not digit character ====*/
        case FSFRE_BYTECODE_OP_NOT_DIGIT_CHAR:
            if (x_subject < self->fSubjectTail) {
                FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                if (!FRegExp_IS_DIGIT(t_c)) {
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle digit character ====*/
        case FSFRE_BYTECODE_OP_DIGIT_CHAR:
            if (x_subject < self->fSubjectTail) {
                FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                if (FRegExp_IS_DIGIT(t_c)) {
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle not whitespace character ====*/
        case FSFRE_BYTECODE_OP_NOT_WHITESPACE_CHAR:
            if (x_subject < self->fSubjectTail) {
                FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                if (!FRegExp_IS_WHITESPACE(t_c)) {
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle whitespace character ====*/
        case FSFRE_BYTECODE_OP_WHITESPACE_CHAR:
            if (x_subject < self->fSubjectTail) {
                FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                if (FRegExp_IS_WHITESPACE(t_c)) {
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle not word character ====*/
        case FSFRE_BYTECODE_OP_NOT_WORD_CHAR:
            if (x_subject < self->fSubjectTail) {
                FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                if (!FRegExp_IS_WORD(t_c)) {
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle word character ====*/
        case FSFRE_BYTECODE_OP_WORD_CHAR:
            if (x_subject < self->fSubjectTail) {
                FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                if (FRegExp_IS_WORD(t_c)) {
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle class ====*/
        case FSFRE_BYTECODE_OP_CLASS:
            if (x_subject < self->fSubjectTail) {
                FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                if (t_c < 0x80 && FRegExp_HIT_BITMAP(x_bytecode, t_c)) {
                    x_bytecode += 16;
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle class with non-ascii ====*/
        case FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII:
            if (x_subject < self->fSubjectTail) {
                FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                if (t_c >= 0x80 || FRegExp_HIT_BITMAP(x_bytecode, t_c)) {
                    x_bytecode += 16;
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle class with non-ascii whitespace ====*/
        case FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII_WHITESPACE:
            if (x_subject < self->fSubjectTail) {
                FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                if (t_c < 0x80 ? FRegExp_HIT_BITMAP(x_bytecode, t_c) : regexp_is_non_ascii_whitespace(t_c)) {
                    x_bytecode += 16;
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle class with not non-ascii whitespace ====*/
        case FSFRE_BYTECODE_OP_CLASS_WITH_NOT_NON_ASCII_WHITESPACE:
            if (x_subject < self->fSubjectTail) {
                FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                if (t_c < 0x80 ? FRegExp_HIT_BITMAP(x_bytecode, t_c) : !regexp_is_non_ascii_whitespace(t_c)) {
                    x_bytecode += 16;
                    break;
                }
            }
            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
        /*==== Handle repeat prefix ====*/
        case FSFRE_BYTECODE_OP_REPEAT_PREFIX_QUESTION:
            x_repeat_min = 0;
            x_repeat_max = 1;
            t_repeat_minimize = sii_false;
            goto handle_repeat;
        case FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_QUESTION:
            x_repeat_min = 0;
            x_repeat_max = 1;
            t_repeat_minimize = sii_true;
            goto handle_repeat;
        case FSFRE_BYTECODE_OP_REPEAT_PREFIX_ASTERISK:
            x_repeat_min = 0;
            x_repeat_max = SII_INT_MAX;
            t_repeat_minimize = sii_false;
            goto handle_repeat;
        case FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_ASTERISK:
            x_repeat_min = 0;
            x_repeat_max = SII_INT_MAX;
            t_repeat_minimize = sii_true;
            goto handle_repeat;
        case FSFRE_BYTECODE_OP_REPEAT_PREFIX_PLUS:
            x_repeat_min = 1;
            x_repeat_max = SII_INT_MAX;
            t_repeat_minimize = sii_false;
            goto handle_repeat;
        case FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_PLUS:
            x_repeat_min = 1;
            x_repeat_max = SII_INT_MAX;
            t_repeat_minimize = sii_true;
            goto handle_repeat;
        case FSFRE_BYTECODE_OP_REPEAT_PREFIX_UPTO:
            x_repeat_min = FSFRE_BYTECODE_GET_2BYTES_PARAM(x_bytecode); x_bytecode += 2;
            x_repeat_max = SII_INT_MAX;
            t_repeat_minimize = sii_false;
            goto handle_repeat;
        case FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_UPTO:
            x_repeat_min = FSFRE_BYTECODE_GET_2BYTES_PARAM(x_bytecode); x_bytecode += 2;
            x_repeat_max = SII_INT_MAX;
            t_repeat_minimize = sii_true;
            goto handle_repeat;
        case FSFRE_BYTECODE_OP_REPEAT_PREFIX_RANGE:
            x_repeat_min = FSFRE_BYTECODE_GET_2BYTES_PARAM(x_bytecode); x_bytecode += 2;
            x_repeat_max = FSFRE_BYTECODE_GET_2BYTES_PARAM(x_bytecode); x_bytecode += 2;
            t_repeat_minimize = sii_false;
            goto handle_repeat;
        case FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_RANGE:
            x_repeat_min = FSFRE_BYTECODE_GET_2BYTES_PARAM(x_bytecode); x_bytecode += 2;
            x_repeat_max = FSFRE_BYTECODE_GET_2BYTES_PARAM(x_bytecode); x_bytecode += 2;
            t_repeat_minimize = sii_true;
            goto handle_repeat;
        case FSFRE_BYTECODE_OP_REPEAT_PREFIX_EXACT:
            x_repeat_min = FSFRE_BYTECODE_GET_2BYTES_PARAM(x_bytecode); x_bytecode += 2;
            x_repeat_max = x_repeat_min;
            t_repeat_minimize = sii_false;
handle_repeat:
            if (x_repeat_min > self->fSubjectTail - x_subject) {
                RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
            }
            x_op = *x_bytecode++;
            switch (x_op) {
            /*== Handle literal character ==*/
            default:
                SII_ASSERT(x_op < 0x80);
                for (x_i = 1; x_i <= x_repeat_min; x_i++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (x_subject >= self->fSubjectTail) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                    if (self->fOptions & FRegExp_FLAG_CASELESS) {
                        if (t_c != x_op && t_c != cFRegExp_ASCIITableFlip[x_op]) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                    } else {
                        if (t_c != x_op) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                    }
                }
                if (x_repeat_min == x_repeat_max) {
                    goto end_of_repeat_prefix;
                }
                if (t_repeat_minimize) {
                    for (x_i = x_repeat_min; ; x_i++) {
                        CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_00);
                        if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                            RETURN_MATCH_ALTERNATIVE(s_returncode);
                        }
                        if (x_i >= x_repeat_max || x_subject >= self->fSubjectTail) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (self->fOptions & FRegExp_FLAG_CASELESS) {
                            if (t_c != x_op && t_c != cFRegExp_ASCIITableFlip[x_op]) {
                                RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                            }
                        } else {
                            if (t_c != x_op) {
                                RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                            }
                        }
                    }
                    /* Never reach here */
                } else {
                    x_subject_sentinel = x_subject;
                    for (x_i = x_repeat_min; x_i < x_repeat_max; x_i++) {
                        if (x_subject >= self->fSubjectTail) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (self->fOptions & FRegExp_FLAG_CASELESS) {
                            if (t_c != x_op && t_c != cFRegExp_ASCIITableFlip[x_op]) {
                                FRegExp_WCHAR_BACKWARD(x_subject);
                                break;
                            }
                        } else {
                            if (t_c != x_op) {
                                FRegExp_WCHAR_BACKWARD(x_subject);
                                break;
                            }
                        }
                    }
                    goto backtrack_to_maximize;
                }
                /* Never reach here */
            /*== Handle any character ==*/
            case FSFRE_BYTECODE_OP_DOT:
                for (x_i = 1; x_i <= x_repeat_min; x_i++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (x_subject >= self->fSubjectTail) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
#endif
                    if (!(self->fOptions & FRegExp_FLAG_DOTALL) && regexp_is_newline(x_subject, self->fSubjectTail) != 0) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
                    FRegExp_WCHAR_FORWARD(x_subject);
                }
                if (x_repeat_min == x_repeat_max) {
                    goto end_of_repeat_prefix;
                }
                if (t_repeat_minimize) {
                    for (x_i = x_repeat_min; ; x_i++) {
                        CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_01);
                        if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                            RETURN_MATCH_ALTERNATIVE(s_returncode);
                        }
                        if (x_i >= x_repeat_max || x_subject >= self->fSubjectTail) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        if (!(self->fOptions & FRegExp_FLAG_DOTALL) && regexp_is_newline(x_subject, self->fSubjectTail) != 0) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        FRegExp_WCHAR_FORWARD(x_subject);
                    }
                    /* Never reach here */
                } else {
                    x_subject_sentinel = x_subject;
                    for (x_i = x_repeat_min; x_i < x_repeat_max; x_i++) {
                        if (x_subject >= self->fSubjectTail) {
                            break;
                        }
                        if (!(self->fOptions & FRegExp_FLAG_DOTALL) && regexp_is_newline(x_subject, self->fSubjectTail) != 0) {
                            break;
                        }
                        FRegExp_WCHAR_FORWARD(x_subject);
                    }
                    goto backtrack_to_maximize;
                }
                /* Never reach here */
            /*== Handle not digit character ==*/
            case FSFRE_BYTECODE_OP_NOT_DIGIT_CHAR:
                for (x_i = 1; x_i <= x_repeat_min; x_i++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (x_subject >= self->fSubjectTail) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                    if (FRegExp_IS_DIGIT(t_c)) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
                }
                if (x_repeat_min == x_repeat_max) {
                    goto end_of_repeat_prefix;
                }
                if (t_repeat_minimize) {
                    for (x_i = x_repeat_min; ; x_i++) {
                        CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_02);
                        if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                            RETURN_MATCH_ALTERNATIVE(s_returncode);
                        }
                        if (x_i >= x_repeat_max || x_subject >= self->fSubjectTail) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (FRegExp_IS_DIGIT(t_c)) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                    }
                    /* Never reach here */
                } else {
                    x_subject_sentinel = x_subject;
                    for (x_i = x_repeat_min; x_i < x_repeat_max; x_i++) {
                        if (x_subject >= self->fSubjectTail) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (FRegExp_IS_DIGIT(t_c)) {
                            FRegExp_WCHAR_BACKWARD(x_subject);
                            break;
                        }
                    }
                    goto backtrack_to_maximize;
                }
                /* Never reach here */
            /*== Handle not digit character ==*/
            case FSFRE_BYTECODE_OP_DIGIT_CHAR:
                for (x_i = 1; x_i <= x_repeat_min; x_i++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (x_subject >= self->fSubjectTail) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                    if (!FRegExp_IS_DIGIT(t_c)) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
                }
                if (x_repeat_min == x_repeat_max) {
                    goto end_of_repeat_prefix;
                }
                if (t_repeat_minimize) {
                    for (x_i = x_repeat_min; ; x_i++) {
                        CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_03);
                        if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                            RETURN_MATCH_ALTERNATIVE(s_returncode);
                        }
                        if (x_i >= x_repeat_max || x_subject >= self->fSubjectTail) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (!FRegExp_IS_DIGIT(t_c)) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                    }
                    /* Never reach here */
                } else {
                    x_subject_sentinel = x_subject;
                    for (x_i = x_repeat_min; x_i < x_repeat_max; x_i++) {
                        if (x_subject >= self->fSubjectTail) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (!FRegExp_IS_DIGIT(t_c)) {
                            FRegExp_WCHAR_BACKWARD(x_subject);
                            break;
                        }
                    }
                    goto backtrack_to_maximize;
                }
                /* Never reach here */
            /*== Handle not whitespace character ==*/
            case FSFRE_BYTECODE_OP_NOT_WHITESPACE_CHAR:
                for (x_i = 1; x_i <= x_repeat_min; x_i++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (x_subject >= self->fSubjectTail) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                    if (FRegExp_IS_WHITESPACE(t_c)) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
                }
                if (x_repeat_min == x_repeat_max) {
                    goto end_of_repeat_prefix;
                }
                if (t_repeat_minimize) {
                    for (x_i = x_repeat_min; ; x_i++) {
                        CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_04);
                        if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                            RETURN_MATCH_ALTERNATIVE(s_returncode);
                        }
                        if (x_i >= x_repeat_max || x_subject >= self->fSubjectTail) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (FRegExp_IS_WHITESPACE(t_c)) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                    }
                    /* Never reach here */
                } else {
                    x_subject_sentinel = x_subject;
                    for (x_i = x_repeat_min; x_i < x_repeat_max; x_i++) {
                        if (x_subject >= self->fSubjectTail) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (FRegExp_IS_WHITESPACE(t_c)) {
                            FRegExp_WCHAR_BACKWARD(x_subject);
                            break;
                        }
                    }
                    goto backtrack_to_maximize;
                }
                /* Never reach here */
            /*== Handle whitespace character ==*/
            case FSFRE_BYTECODE_OP_WHITESPACE_CHAR:
                for (x_i = 1; x_i <= x_repeat_min; x_i++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (x_subject >= self->fSubjectTail) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                    if (!FRegExp_IS_WHITESPACE(t_c)) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
                }
                if (x_repeat_min == x_repeat_max) {
                    goto end_of_repeat_prefix;
                }
                if (t_repeat_minimize) {
                    for (x_i = x_repeat_min; ; x_i++) {
                        CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_05);
                        if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                            RETURN_MATCH_ALTERNATIVE(s_returncode);
                        }
                        if (x_i >= x_repeat_max || x_subject >= self->fSubjectTail) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (!FRegExp_IS_WHITESPACE(t_c)) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                    }
                    /* Never reach here */
                } else {
                    x_subject_sentinel = x_subject;
                    for (x_i = x_repeat_min; x_i < x_repeat_max; x_i++) {
                        if (x_subject >= self->fSubjectTail) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (!FRegExp_IS_WHITESPACE(t_c)) {
                            FRegExp_WCHAR_BACKWARD(x_subject);
                            break;
                        }
                    }
                    goto backtrack_to_maximize;
                }
                /* Never reach here */
            /*== Handle not word character ==*/
            case FSFRE_BYTECODE_OP_NOT_WORD_CHAR:
                for (x_i = 1; x_i <= x_repeat_min; x_i++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (x_subject >= self->fSubjectTail) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                    if (FRegExp_IS_WORD(t_c)) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
                }
                if (x_repeat_min == x_repeat_max) {
                    goto end_of_repeat_prefix;
                }
                if (t_repeat_minimize) {
                    for (x_i = x_repeat_min; ; x_i++) {
                        CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_06);
                        if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                            RETURN_MATCH_ALTERNATIVE(s_returncode);
                        }
                        if (x_i >= x_repeat_max || x_subject >= self->fSubjectTail) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (FRegExp_IS_WORD(t_c)) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                    }
                    /* Never reach here */
                } else {
                    x_subject_sentinel = x_subject;
                    for (x_i = x_repeat_min; x_i < x_repeat_max; x_i++) {
                        if (x_subject >= self->fSubjectTail) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (FRegExp_IS_WORD(t_c)) {
                            FRegExp_WCHAR_BACKWARD(x_subject);
                            break;
                        }
                    }
                    goto backtrack_to_maximize;
                }
                /* Never reach here */
            /*== Handle word character ==*/
            case FSFRE_BYTECODE_OP_WORD_CHAR:
                for (x_i = 1; x_i <= x_repeat_min; x_i++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (x_subject >= self->fSubjectTail) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                    if (!FRegExp_IS_WORD(t_c)) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
                }
                if (x_repeat_min == x_repeat_max) {
                    goto end_of_repeat_prefix;
                }
                if (t_repeat_minimize) {
                    for (x_i = x_repeat_min; ; x_i++) {
                        CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_07);
                        if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                            RETURN_MATCH_ALTERNATIVE(s_returncode);
                        }
                        if (x_i >= x_repeat_max || x_subject >= self->fSubjectTail) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (!FRegExp_IS_WORD(t_c)) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                    }
                    /* Never reach here */
                } else {
                    x_subject_sentinel = x_subject;
                    for (x_i = x_repeat_min; x_i < x_repeat_max; x_i++) {
                        if (x_subject >= self->fSubjectTail) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (!FRegExp_IS_WORD(t_c)) {
                            FRegExp_WCHAR_BACKWARD(x_subject);
                            break;
                        }
                    }
                    goto backtrack_to_maximize;
                }
                /* Never reach here */
            /*== Handle class ==*/
            case FSFRE_BYTECODE_OP_CLASS:
                x_bitmap = x_bytecode;
                x_bytecode += 16;
                for (x_i = 1; x_i <= x_repeat_min; x_i++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (x_subject >= self->fSubjectTail) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                    if (t_c >= 0x80 || !FRegExp_HIT_BITMAP(x_bitmap, t_c)) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
                }
                if (x_repeat_min == x_repeat_max) {
                    goto end_of_repeat_prefix;
                }
                if (t_repeat_minimize) {
                    for (x_i = x_repeat_min; ; x_i++) {
                        CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_08);
                        if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                            RETURN_MATCH_ALTERNATIVE(s_returncode);
                        }
                        if (x_i >= x_repeat_max || x_subject >= self->fSubjectTail) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (t_c >= 0x80 || !FRegExp_HIT_BITMAP(x_bitmap, t_c)) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                    }
                    /* Never reach here */
                } else {
                    x_subject_sentinel = x_subject;
                    for (x_i = x_repeat_min; x_i < x_repeat_max; x_i++) {
                        if (x_subject >= self->fSubjectTail) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (t_c >= 0x80 || !FRegExp_HIT_BITMAP(x_bitmap, t_c)) {
                            FRegExp_WCHAR_BACKWARD(x_subject);
                            break;
                        }
                    }
                    goto backtrack_to_maximize;
                }
                /* Never reach here */
            /*== Handle class with non-ascii ==*/
            case FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII:
                x_bitmap = x_bytecode;
                x_bytecode += 16;
                for (x_i = 1; x_i <= x_repeat_min; x_i++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (x_subject >= self->fSubjectTail) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                    if (t_c < 0x80 && !FRegExp_HIT_BITMAP(x_bitmap, t_c)) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
                }
                if (x_repeat_min == x_repeat_max) {
                    goto end_of_repeat_prefix;
                }
                if (t_repeat_minimize) {
                    for (x_i = x_repeat_min; ; x_i++) {
                        CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_09);
                        if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                            RETURN_MATCH_ALTERNATIVE(s_returncode);
                        }
                        if (x_i >= x_repeat_max || x_subject >= self->fSubjectTail) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (t_c < 0x80 && !FRegExp_HIT_BITMAP(x_bitmap, t_c)) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                    }
                    /* Never reach here */
                } else {
                    x_subject_sentinel = x_subject;
                    for (x_i = x_repeat_min; x_i < x_repeat_max; x_i++) {
                        if (x_subject >= self->fSubjectTail) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (t_c < 0x80 && !FRegExp_HIT_BITMAP(x_bitmap, t_c)) {
                            FRegExp_WCHAR_BACKWARD(x_subject);
                            break;
                        }
                    }
                    goto backtrack_to_maximize;
                }
                /* Never reach here */
            /*== Handle class with non-ascii whitespace ====*/
            case FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII_WHITESPACE:
                x_bitmap = x_bytecode;
                x_bytecode += 16;
                for (x_i = 1; x_i <= x_repeat_min; x_i++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (x_subject >= self->fSubjectTail) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                    if (t_c < 0x80 ? !FRegExp_HIT_BITMAP(x_bitmap, t_c) : !regexp_is_non_ascii_whitespace(t_c)) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
                }
                if (x_repeat_min == x_repeat_max) {
                    goto end_of_repeat_prefix;
                }
                if (t_repeat_minimize) {
                    for (x_i = x_repeat_min; ; x_i++) {
                        CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_10);
                        if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                            RETURN_MATCH_ALTERNATIVE(s_returncode);
                        }
                        if (x_i >= x_repeat_max || x_subject >= self->fSubjectTail) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (t_c < 0x80 ? !FRegExp_HIT_BITMAP(x_bitmap, t_c) : !regexp_is_non_ascii_whitespace(t_c)) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                    }
                    /* Never reach here */
                } else {
                    x_subject_sentinel = x_subject;
                    for (x_i = x_repeat_min; x_i < x_repeat_max; x_i++) {
                        if (x_subject >= self->fSubjectTail) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (t_c < 0x80 ? !FRegExp_HIT_BITMAP(x_bitmap, t_c) : !regexp_is_non_ascii_whitespace(t_c)) {
                            FRegExp_WCHAR_BACKWARD(x_subject);
                            break;
                        }
                    }
                    goto backtrack_to_maximize;
                }
                /* Never reach here */
            /*== Handle class with not non-ascii whitespace ====*/
            case FSFRE_BYTECODE_OP_CLASS_WITH_NOT_NON_ASCII_WHITESPACE:
                x_bitmap = x_bytecode;
                x_bytecode += 16;
                for (x_i = 1; x_i <= x_repeat_min; x_i++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (x_subject >= self->fSubjectTail) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                    if (t_c < 0x80 ? !FRegExp_HIT_BITMAP(x_bitmap, t_c) : regexp_is_non_ascii_whitespace(t_c)) {
                        RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                    }
                }
                if (x_repeat_min == x_repeat_max) {
                    goto end_of_repeat_prefix;
                }
                if (t_repeat_minimize) {
                    for (x_i = x_repeat_min; ; x_i++) {
                        CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_11);
                        if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                            RETURN_MATCH_ALTERNATIVE(s_returncode);
                        }
                        if (x_i >= x_repeat_max || x_subject >= self->fSubjectTail) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (t_c < 0x80 ? !FRegExp_HIT_BITMAP(x_bitmap, t_c) : regexp_is_non_ascii_whitespace(t_c)) {
                            RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                        }
                    }
                    /* Never reach here */
                } else {
                    x_subject_sentinel = x_subject;
                    for (x_i = x_repeat_min; x_i < x_repeat_max; x_i++) {
                        if (x_subject >= self->fSubjectTail) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(t_c, x_subject);
                        if (t_c < 0x80 ? !FRegExp_HIT_BITMAP(x_bitmap, t_c) : regexp_is_non_ascii_whitespace(t_c)) {
                            FRegExp_WCHAR_BACKWARD(x_subject);
                            break;
                        }
                    }
                    goto backtrack_to_maximize;
                }
                /* Never reach here */
            }
            /* Never reach here */
backtrack_to_maximize:
            for (;;) {
                CALL_MATCH_ALTERNATIVE(WHERE_MATCH_ALTERNATIVE_BACKTRACK);
                if (s_returncode != FSFRE_MATCH_NOT_MATCHED) {
                    RETURN_MATCH_ALTERNATIVE(s_returncode);
                }
                if (x_subject == x_subject_sentinel) {
                    RETURN_MATCH_ALTERNATIVE(FSFRE_MATCH_NOT_MATCHED);
                }
                FRegExp_WCHAR_BACKWARD(x_subject);
            }
            /* Never reach here */
end_of_repeat_prefix:
            break;
        /*==== Never reach here. Just to avoid compiler warning ====*/
        default:
            SII_ASSERT(sii_false);
            RETURN_MATCH_ALTERNATIVE(FRegExp_ERR_E_UNKNOWN_OPCODE);
        }
    }

HANDLE_PSUEDO_RECURSION();
}

static sii_int
FSFREMatchData_MatchDisjunction(FSFREMatchData *self, sii_wchar *in_subject)
{
    sii_byte *alternative_head, *bytecode;
    sii_int alternative_size, rc;

    SII_ASSERT(self->fSubjectHead <= in_subject && in_subject <= self->fSubjectTail);
    alternative_head = self->fByteCode;
    alternative_size = FSFRE_BYTECODE_GET_ALTERNATIVE_HEADER(alternative_head); SII_ASSERT(alternative_size != 0);
    self->fMatchAlternativeCallCount = 0;
    do {
        bytecode = alternative_head + FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE;
        rc = FSFREMatchData_MatchAlternative(self, bytecode, in_subject);
        if (rc != FSFRE_MATCH_NOT_MATCHED) {
            return rc;
        }
        SII_ASSERT(self->fMatchAlternativeStackDepth == 0);
        alternative_head += alternative_size;
        alternative_size = FSFRE_BYTECODE_GET_ALTERNATIVE_HEADER(alternative_head);
    } while (alternative_size != 0);
    return FSFRE_MATCH_NOT_MATCHED;
}

#define FSFRE_EXEC_OPTIONS (FRegExp_FLAG_ANCHORED)

sii_int
FSFRE_Exec(FRegExp *self_, sii_wchar *in_subject, sii_int in_chars, sii_int in_start_offset, sii_int in_options)
{
    FSFRE *self = sii_down_cast(FSFRE *, self_);
    FSFREMatchData md;
    sii_wchar *s, *t;
    sii_int c, rc;

    SII_ASSERT((in_options & ~FSFRE_EXEC_OPTIONS) == 0);
    self->fMatchedHeadOffset = -1;
    if (in_start_offset < 0) {
        return FRegExp_ERR_E_NOMATCH;
    }
    md.fByteCode = self->fByteCode;
    md.fSubjectHead = in_subject;
    md.fSubjectTail = in_subject + in_chars;
    md.fOptions = self->fOptions | in_options;
    md.fMatchedTail = sii_nil;
    md.fMatchAlternativeCallCount = 0;
    md.fMatchAlternativeStack = self->fMatchAlternativeStack;
    md.fMatchAlternativeStackDepth = 0;

    rc = FRegExp_ERR_E_NOMATCH;
    s = in_subject + in_start_offset;
    if (md.fOptions & FRegExp_FLAG_ANCHORED) {
        rc = FSFREMatchData_MatchDisjunction(&md, s);
    } else if (self->fStepStones == 2) {
        while (s < md.fSubjectTail - 1) {
            t = s;
            FRegExp_WCHAR_GET_FORWARD(c, t);
            if (c < 0x80 && FRegExp_HIT_BITMAP(self->fFirstStepStoneBitmap, c)) {
                FRegExp_WCHAR_GET_FORWARD(c, t);
                if (c < 0x80 && FRegExp_HIT_BITMAP(self->fSecondStepStoneBitmap, c)) {
                    rc = FSFREMatchData_MatchDisjunction(&md, s);
                    if (rc == FSFRE_MATCH_NOT_MATCHED) {
                        FRegExp_WCHAR_FORWARD(s);
                        continue;
                    }
                    goto exit;
                }
            }
            FRegExp_WCHAR_FORWARD(s);
        }
    } else if (self->fStepStones == 1) {
        while (s < md.fSubjectTail) {
            t = s;
            FRegExp_WCHAR_GET_FORWARD(c, t);
            if (c < 0x80 && FRegExp_HIT_BITMAP(self->fFirstStepStoneBitmap, c)) {
                rc = FSFREMatchData_MatchDisjunction(&md, s);
                if (rc == FSFRE_MATCH_NOT_MATCHED) {
                    FRegExp_WCHAR_FORWARD(s);
                    continue;
                }
                goto exit;
            }
            FRegExp_WCHAR_FORWARD(s);
        }
    } else {
        SII_ASSERT(self->fStepStones == 0);
        /* The while's condition is not "s <= s_tail" intentionally to let the empty pattern match the end of subject. */
        while (s <= md.fSubjectTail) {
            rc = FSFREMatchData_MatchDisjunction(&md, s);
            if (rc == FSFRE_MATCH_NOT_MATCHED) {
                FRegExp_WCHAR_FORWARD(s);
                continue;
            }
            goto exit;
        }
    }
exit:
    if (rc == FSFRE_MATCH_MATCHED) {
        self->fMatchedHeadOffset = s - in_subject;
        self->fMatchedTailOffset = md.fMatchedTail - in_subject;
        return 1; /* A submatching is NOT supported, so return 1 always if matched. */
    } else {
        return rc;
    }
}

/*              */
/* Other stuffs */
/*              */

void
FSFRE_Delete(FRegExp *self_)
{
    FSFRE *self = sii_down_cast(FSFRE *, self_);

    FBag_DeleteItem(self->fBase.fBag, self->fByteCode);
    if (self->fMatchAlternativeStack) {
        FBag_DeleteItem(self->fBase.fBag, self->fMatchAlternativeStack);
    }
    FBag_DeleteItem(self->fBase.fBag, self);
}

sii_bool
FSFRE_MatchedOffset(FRegExp *self_, sii_int in_index, sii_int *out_start, sii_int *out_end)
{
    FSFRE *self = sii_down_cast(FSFRE *, self_);

    SII_ASSERT(in_index >= 0);
    if (self->fMatchedHeadOffset >= 0 && in_index == 0) {
        *out_start = self->fMatchedHeadOffset;
        *out_end = self->fMatchedTailOffset;
        return sii_true;
    } else {
        return sii_false;
    }
}

sii_int
FSFRE_MaxOffsets(FRegExp *self_)
{
    /* FSFRE *self = sii_down_cast(FSFRE *, self_); */

    return 1; /* A submatching is NOT supported, so return 1 always. */
}

/*                            */
/* Code dump stuffs for debug */
/*                            */

#ifdef SII_CONFIG_DEBUG
static void
sfre_debug_dump_char(sii_int in_c)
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
sfre_debug_dump_class_char(sii_int in_c)
{
    if (in_c == '-') {
        SII_DPW(("\\-"));
    } else if (in_c == ']') {
        SII_DPW(("\\]"));
    } else {
        sfre_debug_dump_char(in_c);
    }
}

static void
sfre_debug_dump_class(sii_byte *in_bitmap)
{
    sii_int i, head, tail;
    sii_bool hit;

    head = tail = -1;
    for (i = 0; i < 128; i++) {
        hit = FRegExp_HIT_BITMAP(in_bitmap, i);
        if (hit) {
            if (head < 0) {
                head = tail = i;
            } else {
                tail = i;
            }
        } else {
            if (head >= 0) {
                if (head == tail) {
                    sfre_debug_dump_class_char(head);
                } else {
                    sfre_debug_dump_class_char(head);
                    if (tail - head > 1) {
                        SII_DPW(("-"));
                    }
                    sfre_debug_dump_class_char(tail);
                }
                head = tail = -1;
            }
        }
    }
    if (head >= 0) {
        if (head == tail) {
            sfre_debug_dump_class_char(head);
        } else {
            sfre_debug_dump_class_char(head);
            if (tail - head > 1) {
                SII_DPW(("-"));
            }
            sfre_debug_dump_class_char(tail);
        }
    }
}

sii_bool
FSFRE_DebugDumpCode(FRegExp *self_)
{
    FSFRE *self = sii_down_cast(FSFRE *, self_);
    sii_byte *bytecode, *alternative_head;
    sii_int op, alternative_size, min, max;
    sii_bool repeated;

    alternative_head = self->fByteCode;
    alternative_size = FSFRE_BYTECODE_GET_ALTERNATIVE_HEADER(alternative_head); SII_ASSERT(alternative_size != 0);
    do {
        bytecode = alternative_head;
        SII_DPW(("%4d: ", bytecode - self->fByteCode));
        SII_DP(("ALTERNATIVE_HEADER (%d)", alternative_size));
        bytecode += FSFRE_BYTECODE_ALTERNATIVE_HEADER_SIZE;
        repeated = sii_false;
        for (;;) {
            op = *bytecode++;
            if (op < 0x80) {
                SII_DPW(("%4d: ",  bytecode - self->fByteCode - 1));
                SII_DPW(("    "));
                if (repeated) {
                    repeated = sii_false;
                    sfre_debug_dump_char(op);
                    SII_DP((""));
                    continue;
                } else {
                    do {
                        sfre_debug_dump_char(op);
                    } while ((op = *bytecode++) < 0x80);
                    SII_DP((""));
                }
            }
            SII_DPW(("%4d: ", bytecode - self->fByteCode - 1));
            switch (op) {
            case FSFRE_BYTECODE_OP_ALTERNATIVE_END:
                SII_DP(("ALTERNATIVE_END"));
                goto next_alternative;
            /* Assertion */
            case FSFRE_BYTECODE_OP_CIRCUMFLEX:
                SII_DP(("    ^(circumflex)"));
                break;
            case FSFRE_BYTECODE_OP_DOLLAR:
                SII_DP(("    $(dollar)"));
                break;
            case FSFRE_BYTECODE_OP_NOT_WORD_BOUNDARY:
                SII_DP(("    \\B(not_word_boundary)"));
                break;
            case FSFRE_BYTECODE_OP_WORD_BOUNDARY:
                SII_DP(("    \\b(word_boundary)"));
                break;
            /* Atom */
            case FSFRE_BYTECODE_OP_DOT:
                repeated = sii_false;
                SII_DP(("    .(dot)"));
                break;
            case FSFRE_BYTECODE_OP_NOT_DIGIT_CHAR:
                repeated = sii_false;
                SII_DP(("    \\D(not_digit_char)"));
                break;
            case FSFRE_BYTECODE_OP_DIGIT_CHAR:
                repeated = sii_false;
                SII_DP(("    \\d(digit_char)"));
                break;
            case FSFRE_BYTECODE_OP_NOT_WHITESPACE_CHAR:
                repeated = sii_false;
                SII_DP(("    \\S(not_whitespace_char)"));
                break;
            case FSFRE_BYTECODE_OP_WHITESPACE_CHAR:
                repeated = sii_false;
                SII_DP(("    \\s(whitespace_char)"));
                break;
            case FSFRE_BYTECODE_OP_NOT_WORD_CHAR:
                repeated = sii_false;
                SII_DP(("    \\W(not_word_char)"));
                break;
            case FSFRE_BYTECODE_OP_WORD_CHAR:
                repeated = sii_false;
                SII_DP(("    \\w(word_char)"));
                break;
            case FSFRE_BYTECODE_OP_CLASS:
                repeated = sii_false;
                SII_DPW(("    [")); sfre_debug_dump_class(bytecode); SII_DP(("](class)"));
                bytecode += 16;
                break;
            case FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII:
                repeated = sii_false;
                SII_DPW(("    [")); sfre_debug_dump_class(bytecode); SII_DP(("](class_with_non_ascii)"));
                bytecode += 16;
                break;
            case FSFRE_BYTECODE_OP_CLASS_WITH_NON_ASCII_WHITESPACE:
                repeated = sii_false;
                SII_DPW(("    [")); sfre_debug_dump_class(bytecode); SII_DP(("](class_with_non_ascii_whitespace)"));
                bytecode += 16;
                break;
            case FSFRE_BYTECODE_OP_CLASS_WITH_NOT_NON_ASCII_WHITESPACE:
                repeated = sii_false;
                SII_DPW(("    [")); sfre_debug_dump_class(bytecode); SII_DP(("](class_with_not_non_ascii_whitespace)"));
                bytecode += 16;
                break;
            /* repeat prefix */
            case FSFRE_BYTECODE_OP_REPEAT_PREFIX_QUESTION:
                repeated = sii_true;
                SII_DP(("  ?(repeat_prefix)"));
                break;
            case FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_QUESTION:
                repeated = sii_true;
                SII_DP(("  ?""?(repeat_prefix)"));
                break;
            case FSFRE_BYTECODE_OP_REPEAT_PREFIX_ASTERISK:
                repeated = sii_true;
                SII_DP(("  *(repeat_prefix)"));
                break;
            case FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_ASTERISK:
                repeated = sii_true;
                SII_DP(("  *?(repeat_prefix)"));
                break;
            case FSFRE_BYTECODE_OP_REPEAT_PREFIX_PLUS:
                repeated = sii_true;
                SII_DP(("  +(repeat_prefix)"));
                break;
            case FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_PLUS:
                repeated = sii_true;
                SII_DP(("  +?(repeat_prefix)"));
                break;
            case FSFRE_BYTECODE_OP_REPEAT_PREFIX_UPTO:
                repeated = sii_true;
                min = FSFRE_BYTECODE_GET_2BYTES_PARAM(bytecode);
                bytecode += 2;
                SII_DP(("  {%d,}(repeat_prefix)", min));
                break;
            case FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_UPTO:
                repeated = sii_true;
                min = FSFRE_BYTECODE_GET_2BYTES_PARAM(bytecode);
                bytecode += 2;
                SII_DP(("  {%d,}?(repeat_prefix)", min));
                break;
            case FSFRE_BYTECODE_OP_REPEAT_PREFIX_RANGE:
                repeated = sii_true;
                min = FSFRE_BYTECODE_GET_2BYTES_PARAM(bytecode);
                bytecode += 2;
                max = FSFRE_BYTECODE_GET_2BYTES_PARAM(bytecode);
                bytecode += 2;
                SII_DP(("  {%d,%d}(repeat_prefix)", min, max));
                break;
            case FSFRE_BYTECODE_OP_REPEAT_PREFIX_MIN_RANGE:
                repeated = sii_true;
                min = FSFRE_BYTECODE_GET_2BYTES_PARAM(bytecode);
                bytecode += 2;
                max = FSFRE_BYTECODE_GET_2BYTES_PARAM(bytecode);
                bytecode += 2;
                SII_DP(("  {%d,%d}?(repeat_prefix)", min, max));
                break;
            case FSFRE_BYTECODE_OP_REPEAT_PREFIX_EXACT:
                repeated = sii_true;
                min = FSFRE_BYTECODE_GET_2BYTES_PARAM(bytecode);
                bytecode += 2;
                SII_DP(("  {%d}(repeat_prefix)", min));
                break;
            /* unknow bytecode */
            default:
                SII_ASSERT(sii_false);
                return sii_false;
            }
        }
next_alternative:
        alternative_head += alternative_size; SII_ASSERT(alternative_head == bytecode);
        alternative_size = FSFRE_BYTECODE_GET_ALTERNATIVE_HEADER(alternative_head);
    } while (alternative_size != 0);
    SII_DP(("% 4d: BYTECODE_TERMINATOR", bytecode - self->fByteCode));
    return sii_true;
}
#endif
