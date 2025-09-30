/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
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


/* This module contains the external function FPCRE_New(), along with
supporting internal functions that are not used by other modules. */

#include <sii/regexp.h>
#include "regexp_internal.h"
#include "pcre_config.h"
#include "pcre_internal.h"

/* Maximum length value to check against when making sure that the integer that
holds the compiled pattern length does not overflow. We make it a bit less than
SII_INT_MAX to allow for adding in group terminating bytes, so that we don't
have to check them every time. */

#define FPCRE_OFLOW_MAX (SII_INT_MAX - 20)


/*************************************************
*      Code parameters and static tables         *
*************************************************/

/* This value specifies the size of heap workspace that is used during the
first pre-compile phase that determines how much memory is required. The regex
is partly compiled into this space, but the compiled parts are discarded as
soon as they can be, so that hopefully there will never be an overrun. The code
does, however, check for an overrun. The largest amount I've seen used is 218,
so this number is very generous. */

#define FPCRE_COMPILE_WORK_SIZE (4096)
#define FPCRE_COMPILE_WORK_OFLOW (FPCRE_COMPILE_WORK_SIZE - 128)

/* Table for handling escaped characters in the range '0'-'z'. Positive returns
are simple data values; negative values are for special things like \d and so
on. Zero means further processing is needed (for things like \x), or the escape
is invalid. */

SII_PRIVATE SII_ROM sii_tiny cFPCRE_TableEscapes[] = {
     0,   0,            0,            0,            0,   0,            0,            0,   /* 0 - 7 */
     0,   0,          ':',          ';',          '<', '=',          '>',          '?',   /* 8 - ? */
   '@', 'A', -FPCRE_ESC_B,          'C', -FPCRE_ESC_D, 'E',          'F',          'G',   /* @ - G */
   'H', 'I',          'J',          'K',          'L', 'M',          'N',          'O',   /* H - O */
   'P', 'Q',          'R', -FPCRE_ESC_S,          'T', 'U',          'V', -FPCRE_ESC_W,   /* P - W */
   'X', 'Y',          'Z',          '[',         '\\', ']',          '^',          '_',   /* X - _ */
   '`', 'a', -FPCRE_ESC_b,            0, -FPCRE_ESC_d, 'e',  FPCRE_ESC_f,          'g',   /* ` - g */
   'h', 'i',          'j',          'k',          'l', 'm',  FPCRE_ESC_n,          'o',   /* h - o */
   'p', 'q',  FPCRE_ESC_r, -FPCRE_ESC_s,  FPCRE_ESC_t,   0,  FPCRE_ESC_v, -FPCRE_ESC_w,   /* p - w */
     0, 'y',          'z'                                                                 /* x - z */
};

/* Virtual functions table for FRegExp */

SII_PRIVATE SII_ROM FRegExpVTable cFPCRE_VTable = {
    FPCRE_Delete,
    FPCRE_Exec,
    FPCRE_MaxOffsets,
    FPCRE_MatchedOffset,
#ifdef SII_CONFIG_DEBUG
    FPCRE_DebugDumpCode
#endif
};

/*************************************************
*            Handle escapes                      *
*************************************************/

/* This function is called when a \ has been encountered. It either returns a
positive value for a simple escape such as \n, or a negative value which
encodes one of the more complicated things such as \d. A backreference to group
n is returned as -(FPCRE_ESC_REF + n); FPCRE_ESC_REF is the highest ESC_xxx macro.
On entry, ptr is pointing at the \. On exit, it is on the final character of the
escape sequence.

Arguments:
  inout_ptrptr      points to the pattern position pointer
  in_cd             pointer to compile data block.
  out_errorcodeptr  points to the errorcode variable
  in_isclass        sii_true if inside a character class

Returns:            zero or positive => a data character
                    negative => a special escape sequence
                    on error, errorcodeptr is set
*/

static sii_int
pcre_check_escape(sii_wchar **inout_ptrptr, FPCRECompileData *in_cd, sii_int *out_errorcodeptr, sii_bool in_isclass)
{
    sii_wchar *ptr, *oldptr;
    sii_int c, dc, i;

    ptr = *inout_ptrptr;
    FRegExp_WCHAR_FORWARD(ptr);
    if (ptr < in_cd->fEndPattern) {
        FRegExp_WCHAR_GET_FORWARD(c, ptr);
    } else {
        *out_errorcodeptr = FRegExp_ERR_C01; /* \ at end of pattern */
        c = -1;
        goto EXIT;
    }

    /* Non-alphanumerics are literals. For digits or letters, do an initial lookup
    in a table. A non-zero result is something that can be returned immediately.
    Otherwise further processing may be required. */

    if (c < '0' || c > 'z') {
        /* Not alphanumeric */
    } else if ((i = cFPCRE_TableEscapes[c - '0']) != 0) {
        if (in_isclass) {
            if (i == -FPCRE_ESC_B) {
                i = 'B';
            } else if (i == -FPCRE_ESC_b) {
                i = '\b';
            }
        }
        c = i;
    }

    /* Escapes that need further processing, or are illegal. */

    else {
        switch (c) {

        /* The handling of escape sequences consisting of a string of digits
        starting with one that is not zero is not straightforward. The specific of
        ECMA-262 3rd edition is as follows:
            Outside a character class, the digits are read as a decimal number. If the
            number is less than the total number of left capturing parentheses in the
            pattern, then it is a back reference. Otherwise, the pattern is syntax error.
        However, the implementation of the other browsers do not make it syntax error
        when they did not treat it for a back reference. */

        case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
            if (!in_isclass) {
                oldptr = ptr;
                i = c - '0';
                for (;;) {
                    if (ptr < in_cd->fEndPattern) {
                        FRegExp_WCHAR_GET_FORWARD(dc, ptr);
                        if (FRegExp_IS_DIGIT(dc)) {
                            dc -= '0';
                            if (i < (SII_INT_MAX - dc) / 10) { /* Check integer overflow. */
                                i = i * 10 + dc;
                                continue;
                            }
                        }
                        FRegExp_WCHAR_BACKWARD(ptr);
                    }
                    break;
                }
                if (i <= in_cd->fCaputeringParentheses) {
                    c = -(FPCRE_ESC_REF + i);
                    break;
                }
                ptr = oldptr;      /* Put the pointer back and fall through */
            }

            /* Handle an octal number following \. If the first digit is 8 or 9,
            We treat the digit as a literal. However, this implementation is different
            by each browser, */

            if (c >= '8') {
                break;
            }
            /* Fall through */

        /* \0 always starts an octal number, but we may drop through to here with a
        larger first octal digit. The original code used just to take the least
        significant 8 bits of octal numbers (I think this is what early Perls used
        to do). Nowadays we allow for larger numbers , but no more than 3 octal digits. */

        case '0':
            c -= '0';
            for (i = 0; i < 2; i++) {
                if (ptr < in_cd->fEndPattern) {
                    FRegExp_WCHAR_GET_FORWARD(dc, ptr);
                } else {
                    break;
                }
                if (dc < '0' || dc > '7') {
                    FRegExp_WCHAR_BACKWARD(ptr);
                    break;
                }
                c = c * 8 + dc - '0';
            }
            break;

        /* HexDigit escape sequence; Read just a single-byte hex-defined char */

        case 'x':
            oldptr = ptr;
            c = 0;
            for (i = 0; i < 2; i++) {
                if (ptr < in_cd->fEndPattern) {
                    FRegExp_WCHAR_GET_FORWARD(dc, ptr);
                    if (FRegExp_IS_XDIGIT(dc)) {
                        dc = cFRegExp_ASCIITableUpper[dc];
                        c = c * 16 + dc - ((dc < 'A') ? '0' : ('A' - 10));
                        continue;
                    }
                }
                c = 'x';
                ptr = oldptr;
                goto EXIT;
            }
            break;

        /* Unicode escape sequence; Read just a double-byte hex-defined char */

        case 'u':
            oldptr = ptr;
            c = 0;
            for (i = 0; i < 4; i++) {
                if (ptr < in_cd->fEndPattern) {
                    FRegExp_WCHAR_GET_FORWARD(dc, ptr);
                    if (FRegExp_IS_XDIGIT(dc)) {
                        dc = cFRegExp_ASCIITableUpper[dc];
                        c = c * 16 + dc - ((dc < 'A') ? '0' : ('A' - 10));
                        continue;
                    }
                }
                c = 'u';
                ptr = oldptr;
                goto EXIT;
            }
            break;

        /* For \c. The following letter must be [A-Za-z] in ECMA-262 3rd, but ECMA-262 3rd
         says nothing about the case of [^A-Za-z] and \c at end of pattern. So we implemented
         the followings. */

        case 'c':
            if (ptr < in_cd->fEndPattern) {
                FRegExp_WCHAR_GET_FORWARD(c, ptr);
                if (('A' <= c && c <= 'Z') || ('a' <= c && c <= 'z')) {
                    c %= 32;
                } else {
                    c = 'c';
                    FRegExp_WCHAR_BACKWARD(ptr);
                }
            } else {
                /* Do nothing. \c at end of pattern treats as 'c'.*/
            }
            break;

        default:
            /* Control never reaches here */
            break;
        }
    }
EXIT:
    FRegExp_WCHAR_BACKWARD(ptr);
    *inout_ptrptr = ptr;
    return c;
}


/*************************************************
*            Check for counted repeat            *
*************************************************/

/* This function is called when a '{' is encountered in a place where it might
start a quantifier. It looks ahead to see if it really is a quantifier or not.
It is only a quantifier if it is one of the forms {ddd} {ddd,} or {ddd,ddd}
where the ddds are digits.

Arguments:
  in_p         pointer to '{'
  in_endptr    points to end of the pattern

Returns:       sii_true or sii_false
*/

static sii_bool
pcre_is_counted_repeat(sii_wchar *in_p, sii_wchar *in_endptr)
{
    sii_int c;

    FRegExp_WCHAR_FORWARD(in_p);
    if (in_p >= in_endptr) {
        return sii_false;
    }
    FRegExp_WCHAR_GET_FORWARD(c, in_p);
    if (!FRegExp_IS_DIGIT(c)) {
        return sii_false;
    }
    do {
        if (in_p >= in_endptr) {
            return sii_false;
        }
        FRegExp_WCHAR_GET_FORWARD(c, in_p);
    } while (FRegExp_IS_DIGIT(c));
    if (c == '}') {
        return sii_true;
    }
    if (c != ',' || in_p >= in_endptr) {
        return sii_false;
    }
    FRegExp_WCHAR_GET_FORWARD(c, in_p);
    if (c == '}') {
        return sii_true;
    }
    if (!FRegExp_IS_DIGIT(c)) {
        return sii_false;
    }
    do {
        if (in_p >= in_endptr) {
            return sii_false;
        }
        FRegExp_WCHAR_GET_FORWARD(c, in_p);
    } while (FRegExp_IS_DIGIT(c));
    return (sii_bool)(c == '}');
}


/*************************************************
*         Read repeat counts                     *
*************************************************/

/* Read an item of the form {n,m} and return the values. This is called only
after pcre_is_counted_repeat() has confirmed that a repeat-count quantifier exists,
so the syntax is guaranteed to be correct, but we need to check the values.

Arguments:
  in_p               pointer to '{'
  out_minp           pointer to sii_int for min
  out_maxp           pointer to sii_int for max
                     returned as -1 if no max
  out_errorcodeptr   points to error code variable

Returns:             pointer to '}' on success;
                     current ptr on error, with errorcodeptr set non-zero
*/

static sii_wchar *
pcre_read_repeat_counts(sii_wchar *in_p, sii_int *out_minp, sii_int *out_maxp, sii_int *out_errorcodeptr)
{
    sii_int c;
    sii_int min = 0;
    sii_int max = -1;

    /* Read the minimum value and do a paranoid check: a negative value indicates
    an integer overflow. */

    FRegExp_WCHAR_FORWARD(in_p);
    FRegExp_WCHAR_GET_FORWARD(c, in_p);
    do {
        min = min * 10 + c - '0';
        FRegExp_WCHAR_GET_FORWARD(c, in_p);
    } while (FRegExp_IS_DIGIT(c));
    if (min < 0 || min > 65535) {
        *out_errorcodeptr = FRegExp_ERR_C05; /* number too big in {} quantifier */
        goto EXIT;
    }

    /* Read the maximum value if there is one, and again do a paranoid on its size.
    Also, max must not be less than min. */

    if (c == '}') {
        max = min;
    } else {
        FRegExp_WCHAR_GET_FORWARD(c, in_p);
        if (c != '}') {
            max = 0;
            do {
                max = max * 10 + c - '0';
                FRegExp_WCHAR_GET_FORWARD(c, in_p);
            } while (FRegExp_IS_DIGIT(c));
            if (max < 0 || max > 65535) {
                *out_errorcodeptr = FRegExp_ERR_C05; /* number too big in {} quantifier */
                goto EXIT;
            }
            if (max < min) {
                *out_errorcodeptr = FRegExp_ERR_C04; /* numbers out of order in {} quantifier */
                goto EXIT;
            }
        }
    }

    /* Fill in the required variables, and pass back the pointer to the terminating '}'. */

EXIT:
    *out_minp = min;
    *out_maxp = max;
    FRegExp_WCHAR_BACKWARD(in_p);
    return in_p;
}

/*************************************************
*      Find first significant op code            *
*************************************************/

/* This is called by several functions that scan a compiled expression looking
for a fixed first character, or an anchoring op code etc. It skips over things
that do not influence this.
For some calls, it makes sense to skip negative forward and all backward
assertions, and also the \b assertion; for others it does not.

Arguments:
  in_code         pointer to the start of the group
  in_skipassert   sii_true if certain assertions are to be skipped

Returns:          pointer to the first significant opcode
*/

static sii_byte *
pcre_first_significant_code(sii_byte *in_code, sii_bool in_skipassert)
{
    for (;;) {
        switch (*in_code) {
        case FPCRE_OP_ASSERT_NOT:
            if (!in_skipassert) {
                return in_code;
            }
            do {
                in_code += FPCRE_GET(in_code, 1);
            } while (*in_code == FPCRE_OP_ALT);
            in_code += cFPCRE_OPLengths[*in_code];
            break;

        case FPCRE_OP_WORD_BOUNDARY:
        case FPCRE_OP_NOT_WORD_BOUNDARY:
            if (!in_skipassert) {
                return in_code;
            }
            in_code += cFPCRE_OPLengths[*in_code];
            break;

        default:
            return in_code;
        }
    }
    /* Control never reaches here */
}


/*************************************************
*    Scan compiled branch for non-emptiness      *
*************************************************/

/* This function scans through a branch of a compiled pattern to see whether it
can match the empty string or not. It is called from pcre_compile_branch() when
checking for an unlimited repeat of a group that can match nothing.
Note that pcre_first_significant_code() skips over backward and negative forward
assertions when its final argument is sii_true. If we hit an unclosed bracket,
we return "empty" - this means we've struck an inner bracket whose current
branch will already have been scanned.

Arguments:
  in_code        points to start of search
  in_endcode     points to where to stop

Returns:         sii_true if what is matched could be empty
*/

static sii_bool
pcre_could_be_empty_branch(sii_byte *in_code, sii_byte *in_endcode)
{
    sii_int c, len;
    sii_byte *ccode;
    sii_bool empty_branch;

    for (in_code = pcre_first_significant_code(in_code + cFPCRE_OPLengths[*in_code], sii_true);
            in_code < in_endcode;
            in_code = pcre_first_significant_code(in_code + cFPCRE_OPLengths[c], sii_true)) {

        c = *in_code;

        /* Skip over forward assertions; the other assertions are skipped by
        pcre_first_significant_code() with a sii_true final argument. */

        if (c == FPCRE_OP_ASSERT) {
            do {
                in_code += FPCRE_GET(in_code, 1);
            } while (*in_code == FPCRE_OP_ALT);
            c = *in_code;
            continue;
        }

        /* Groups with zero repeats can of course be empty; skip them. */

        if (c == FPCRE_OP_BRAZERO || c == FPCRE_OP_BRAMINZERO) {
            in_code += cFPCRE_OPLengths[c];
            do {
                in_code += FPCRE_GET(in_code, 1);
            } while (*in_code == FPCRE_OP_ALT);
            c = *in_code;
            continue;
        }

        /* For other groups, scan the branches. */

        if (c == FPCRE_OP_BRA || c == FPCRE_OP_CBRA || c == FPCRE_OP_RBRA || c == FPCRE_OP_RCBRA) {
            if (FPCRE_GET(in_code, 1) == 0) {
                return sii_true;    /* Hit unclosed bracket */
            }

            /* Scan a closed bracket */

            empty_branch = sii_false;
            do {
                if (!empty_branch && pcre_could_be_empty_branch(in_code, in_endcode)) {
                    empty_branch = sii_true;
                }
                in_code += FPCRE_GET(in_code, 1);
            } while (*in_code == FPCRE_OP_ALT);
            if (!empty_branch) {
                return sii_false;   /* All branches are non-empty */
            }
            c = *in_code;
            continue;
        }

        /* Handle the other opcodes */

        switch (c) {

        /* Check for quantifiers after a class. XCLASS is used for classes that
        cannot be represented just by a bit map. This includes negated single
        high-valued characters. The length in cFPCRE_OPLengths[] is zero; the
        actual length is stored in the compiled code, so we must update "code"
        here. */

        case FPCRE_OP_XCLASS:
            ccode = in_code += FPCRE_GET(in_code, 1);
            goto CHECK_CLASS_REPEAT;

        case FPCRE_OP_CLASS:
        case FPCRE_OP_NCLASS:
            ccode = in_code + 16 + 1; /* 16 is classbitmap. */

CHECK_CLASS_REPEAT:
            switch (*ccode) {
            case FPCRE_OP_CRSTAR:       /* These could be empty; continue */
            case FPCRE_OP_CRMINSTAR:
            case FPCRE_OP_CRQUERY:
            case FPCRE_OP_CRMINQUERY:
                break;
            default:                   /* Non-repeat => class must match */
            case FPCRE_OP_CRPLUS:      /* These repeats aren't empty */
            case FPCRE_OP_CRMINPLUS:
                return sii_false;
            case FPCRE_OP_CRRANGE:
            case FPCRE_OP_CRMINRANGE:
                if (FPCRE_GET2(ccode, 1) > 0) {
                    return sii_false;  /* Minimum > 0 */
                }
                break;
            }
            break;

        /* Opcodes that must match a character */

        case FPCRE_OP_NOT_DIGIT:
        case FPCRE_OP_DIGIT:
        case FPCRE_OP_NOT_WHITESPACE:
        case FPCRE_OP_WHITESPACE:
        case FPCRE_OP_NOT_WORDCHAR:
        case FPCRE_OP_WORDCHAR:
        case FPCRE_OP_ANY:
        case FPCRE_OP_CHAR:
        case FPCRE_OP_CHARNC:
        case FPCRE_OP_NOT:
        case FPCRE_OP_PLUS:
        case FPCRE_OP_MINPLUS:
        case FPCRE_OP_POSPLUS:
        case FPCRE_OP_EXACT:
        case FPCRE_OP_NOTPLUS:
        case FPCRE_OP_NOTMINPLUS:
        case FPCRE_OP_NOTPOSPLUS:
        case FPCRE_OP_NOTEXACT:
        case FPCRE_OP_TYPEPLUS:
        case FPCRE_OP_TYPEMINPLUS:
        case FPCRE_OP_TYPEPOSPLUS:
        case FPCRE_OP_TYPEEXACT:
            return sii_false;

        /* End of branch */

        case FPCRE_OP_ALT:
        case FPCRE_OP_KET:
        case FPCRE_OP_KETRMAX:
        case FPCRE_OP_KETRMIN:
        case FPCRE_OP_SKET:
        case FPCRE_OP_SKETRMAX:
        case FPCRE_OP_SKETRMIN:
            return sii_true;

        /* STAR, MINSTAR, POSSTAR, QUERY, MINQUERY, POSQUERY, UPTO, MINUPTO, and POSUPTO
        may be followed by a character */

        case FPCRE_OP_STAR:
        case FPCRE_OP_MINSTAR:
        case FPCRE_OP_POSSTAR:
        case FPCRE_OP_QUERY:
        case FPCRE_OP_MINQUERY:
        case FPCRE_OP_POSQUERY:
        case FPCRE_OP_UPTO:
        case FPCRE_OP_MINUPTO:
        case FPCRE_OP_POSUPTO:
            /* Ugh!: cFPCRE_OPLengths is the minimum length, so the following code can check
            whether a character is surrogate-pair. But it's dirty. */
            in_code += cFPCRE_OPLengths[c];
            FPCRE_BCHAR_LEN(in_code - 2, len);
            in_code += len - 2;
            /* Ugh!: It's dirty. FPCRE_OP_END does not have a meaning. The op code that length
            is 1 is necessary only. */
            in_code--;
            c = FPCRE_OP_END;
            SII_ASSERT(cFPCRE_OPLengths[c] == 1);
            break;
        default:
            break;
        }
    }
    return sii_true;
}


/*************************************************
*           Get uppercase range                  *
*************************************************/

/* This function is passed the start and end of a class range. It searches up the characters,
looking for internal ranges of characters in the "upper" case. Each call returns the next one,
updating the start address.

Arguments:
  inout_cptr     points to starting non-ASCII character value; updated
  in_d           ending non-ASCII character value
  out_ocptr      where to put start of uppercase range
  out_odptr      where to put end of uppercase range

Returns:         sii_true when range returned; sii_false when no more
*/

static sii_bool
pcre_get_uppercase_range(sii_int *inout_cptr, sii_int in_d, sii_int *out_ocptr, sii_int *out_odptr)
{
    sii_int c, next;
    sii_int uppercase = 1; /* To please picky compiler */

    for (c = *inout_cptr; c <= in_d; c++) {
        uppercase = regexp_non_ascii_upper(c);
        if (c != uppercase) {
            break;
        }
    }

    if (c > in_d) {
        return sii_false;
    }

    *out_ocptr = uppercase;
    next = uppercase + 1;

    for (++c; c <= in_d; c++) {
        uppercase = regexp_non_ascii_upper(c);
        if (uppercase != next) {
            break;
        }
        next++;
    }

    *out_odptr = next - 1;
    *inout_cptr = c;
    return sii_true;
}


/*************************************************
*       Skip whitespace and comment              *
*************************************************/

/* This function skips whitespace and comment in pattern. It's called in extended mode.

Arguments:
  in_ptr        pointer to current character in pattern
  in_cd         pointer to compile data block.

Returns:        pointer to a character after having skipped through whitespace and comment
*/

static sii_wchar *
pcre_skip_whitespace_and_comment(sii_wchar *in_ptr, FPCRECompileData *in_cd)
{
    sii_int c;

    for (;;) {
        for (;;) {
            if (in_ptr < in_cd->fEndPattern) {
                FRegExp_WCHAR_GET_FORWARD(c, in_ptr);
            } else {
                return in_ptr;
            }
            if (!FRegExp_IS_WHITESPACE(c)) {
                FRegExp_WCHAR_BACKWARD(in_ptr);
                break;
            }
        }
        if (c == '#') {
            FRegExp_WCHAR_FORWARD(in_ptr);
            for (;;) {
                if (in_ptr < in_cd->fEndPattern) {
                    c = regexp_is_newline(in_ptr, in_cd->fEndPattern);
                    if (c == 0) {
                        FRegExp_WCHAR_FORWARD(in_ptr);
                    } else {
                        in_ptr += c;
                        break;
                    }
                } else {
                    return in_ptr;
                }
            }
        } else {
            return in_ptr;
        }
    }
    /* Control does not reach here */
}


/*************************************************
*     Check if auto-possessifying is possible    *
*************************************************/

/* This function is called for unlimited repeats of certain items, to see
whether the next thing could possibly match the repeated item. If not, it makes
sense to automatically possessify the repeated item.

Arguments:
  in_opcode       the repeated op code
  in_item          data for this item, depends on the opcode
  in_ptr           pointer to current character in pattern
  in_cd            pointer to compile data block

Returns:           sii_true if possessifying is wanted
*/

static sii_bool
pcre_check_auto_possessive(sii_int in_opcode, sii_int in_item, sii_wchar *in_ptr, FPCRECompileData *in_cd)
{
    sii_int next, c, errorcode;

    FRegExp_WCHAR_FORWARD(in_ptr);

    /* Skip whitespace and comment in extended mode. */

    if (FPCRE_IS_EXTENDED(in_cd)) {
        in_ptr = pcre_skip_whitespace_and_comment(in_ptr, in_cd);
    }

    /* If the next item is one that we can handle, get its value. A non-negative
    value is a character, a negative value is an escape value. */

    if (in_ptr >= in_cd->fEndPattern) {
        return sii_false;
    }
    FRegExp_WCHAR_GET(c, in_ptr);
    if (c == '\\') {
        errorcode = FRegExp_ERR_C00;
        next = pcre_check_escape(&in_ptr, in_cd, &errorcode, sii_false);
        if (errorcode != FRegExp_ERR_C00) {
            return sii_false;
        }
    } else if (!FRegExp_IS_META(c)) {
        next = c;
    } else {
        return sii_false;
    }
    FRegExp_WCHAR_FORWARD(in_ptr);

    /* Skip whitespace and comment in extended mode. */

    if (FPCRE_IS_EXTENDED(in_cd)) {
        in_ptr = pcre_skip_whitespace_and_comment(in_ptr, in_cd);
    }

    /* If the next thing is itself optional, we have to give up. */

    if (in_ptr < in_cd->fEndPattern) {
        FRegExp_WCHAR_GET_FORWARD(c, in_ptr);
        if (c == '*' || c == '?') {
            return sii_false;
        }
        if (c == '{') {
            if (in_ptr < in_cd->fEndPattern) {
                FRegExp_WCHAR_GET_FORWARD(c, in_ptr);
                if (c == '0') {
                    if (in_ptr < in_cd->fEndPattern) {
                        FRegExp_WCHAR_GET(c, in_ptr);
                        if (c == ',') {
                            return sii_false;
                        }
                    }
                }
            }
        }
    }

    /* Now compare the next item with the previous opcode. If the previous is a
    positive single character match, "item" either contains the character. */

    if (next >= 0) {

        /* Handle cases when the next item is a character. */

        switch(in_opcode) {
        case FPCRE_OP_CHAR:
            return (sii_bool)(in_item != next);

        case FPCRE_OP_CHARNC: /* in_item is already uppercase. */
            return (sii_bool)(in_item != next && in_item != (next < 128 ? cFRegExp_ASCIITableUpper[next] : regexp_non_ascii_upper(next)));

        case FPCRE_OP_NOT: /* in_item is ASCII character, in_item is already uppercase if caseless. */
            if (FPCRE_IS_CASELESS(in_cd)) {
                return (sii_bool)(in_item == next || in_item == (next < 128 ? cFRegExp_ASCIITableUpper[next] : regexp_non_ascii_upper(next)));
            } else {
                return (sii_bool)(in_item == next);
            }

        case FPCRE_OP_DIGIT:
            return (sii_bool)(!FRegExp_IS_DIGIT(next));

        case FPCRE_OP_NOT_DIGIT:
            return FRegExp_IS_DIGIT(next);

        case FPCRE_OP_WORDCHAR:
            return (sii_bool)(!FRegExp_IS_WORD(next));

        case FPCRE_OP_NOT_WORDCHAR:
            return FRegExp_IS_WORD(next);

        case FPCRE_OP_WHITESPACE:
            return (sii_bool)(!FRegExp_IS_WHITESPACE(next));

        case FPCRE_OP_NOT_WHITESPACE:
            return FRegExp_IS_WHITESPACE(next);

        default:
            return sii_false;
        }

    } else {

        /* Handle the case when the next item is \d, \s, etc. */

        switch(in_opcode) {
        case FPCRE_OP_CHAR:
        case FPCRE_OP_CHARNC:
            switch(-next) {
            case FPCRE_ESC_d:
                return (sii_bool)(!FRegExp_IS_DIGIT(in_item));

            case FPCRE_ESC_D:
                return FRegExp_IS_DIGIT(in_item);

            case FPCRE_ESC_w:
                return (sii_bool)(!FRegExp_IS_WORD(in_item));

            case FPCRE_ESC_W:
                return FRegExp_IS_WORD(in_item);

            case FPCRE_ESC_s:
                return (sii_bool)(!FRegExp_IS_WHITESPACE(in_item));

            case FPCRE_ESC_S:
                return FRegExp_IS_WHITESPACE(in_item);

            default:
                return sii_false;
            }

        case FPCRE_OP_DIGIT:
            return (sii_bool)(next == -FPCRE_ESC_D || next == -FPCRE_ESC_s || next == -FPCRE_ESC_W);

        case FPCRE_OP_NOT_DIGIT:
            return (sii_bool)(next == -FPCRE_ESC_d);

        case FPCRE_OP_WHITESPACE:
            return (sii_bool)(next == -FPCRE_ESC_S || next == -FPCRE_ESC_d || next == -FPCRE_ESC_w);

        case FPCRE_OP_NOT_WHITESPACE:
            return (sii_bool)(next == -FPCRE_ESC_s);

        case FPCRE_OP_WORDCHAR:
            return (sii_bool)(next == -FPCRE_ESC_W || next == -FPCRE_ESC_s);

        case FPCRE_OP_NOT_WORDCHAR:
            return (sii_bool)(next == -FPCRE_ESC_w || next == -FPCRE_ESC_d);

        default:
            return sii_false;
        }
    }
    /* Control does not reach here */
}


/*************************************************
*       Count caputering parenthesis             *
*************************************************/

/* This function counts caputering parenthesis in pattern. In fact, this counts only left parenthesis.
This does not check according with right parenthesis because it is checked at compile time.

Arguments:
  in_ptr        pointer to pattern
  in_cd         pointer to compile data block

Returns:        total number of left capturing parenthesis in pattern
*/

static sii_int
pcre_count_caputering_parenthesis(sii_wchar *in_ptr, FPCRECompileData *in_cd)
{
    sii_int c, count;

    count = 0;
    while (in_ptr < in_cd->fEndPattern) {

        /* Skip whitespace and comment in extended mode. */

        if (FPCRE_IS_EXTENDED(in_cd)) {
            in_ptr = pcre_skip_whitespace_and_comment(in_ptr, in_cd);
            if (in_ptr >= in_cd->fEndPattern) {
                break;
            }
        }

        FRegExp_WCHAR_GET_FORWARD(c, in_ptr);
        switch (c) {
        case '(':
            if (in_ptr < in_cd->fEndPattern) {
                FRegExp_WCHAR_GET(c, in_ptr);

                /* Deal with the extended parentheses; all are introduced by '?', and the
                appearance of any of them means that this is not a capturing parenthesis. */

                if (c == '?') {
                    FRegExp_WCHAR_FORWARD(in_ptr);
                    continue;
                }
            }
            count++;
            break;

        case '\\':

            /* Skip any escape sequence; it is not necessary to handle an escape sequence strictly. */

            if (in_ptr < in_cd->fEndPattern) {
                FRegExp_WCHAR_FORWARD(in_ptr);
            }
            break;

        case '[':

            /* Inside a character class, a extened mode is not effective, a left parenthesis isn't
            a caputering parenthesis and there is not nest of class. Therefore, the pointer is
            advanced to next of unescaped ']'. */

            while (in_ptr < in_cd->fEndPattern) {
                FRegExp_WCHAR_GET_FORWARD(c, in_ptr);
                if (c == '\\') {
                    if (in_ptr < in_cd->fEndPattern) {
                        FRegExp_WCHAR_FORWARD(in_ptr);
                    }
                } else if (c == ']') {
                    break;
                }
            }
            break;

        default:
            break;
        }
    }
    return count;
}


/***************************************************************************
****************************************************************************
                   RECURSION IN THE pcre_compile_regex() FUNCTION

The compile_regex() function is highly recursive, though not every recursive call
increases the recursive depth. Nevertheless, some regular expressions can cause
it to recurse to a great depth. It depends on the nesting of caputering bracket.

There is a fudge. restricted by the value of FPCRE_COMPILE_MAX_REAL_RECURSE. The
recursive call greater than this value uses the heap stack that obtained from
alloc() instead of the real stack. The following macros and functions are used
to achieve this so that the actual code doesn't look very different to what it
always used to.

****************************************************************************
***************************************************************************/

/* Number of FPCREHeapStackItem to acquire from alloc() at a time. It assumes that alloc(4096) is the smallest overhead. */

#define FPCRE_HEAP_STACK_PAGE_ITEMS ((4096 - sii_sizeof(FPCREHeapStackPage *)) / sii_sizeof(FPCREHeapStackItem))

/* Structures for related heap stack. */

typedef struct FPCREHeapStackItem_ FPCREHeapStackItem;
struct FPCREHeapStackItem_ {
    /* Function arguments that may change */
    sii_byte **Xinout_codeptr;
    sii_wchar **Xinout_ptrptr;
    sii_int *Xout_lengthptr;
    /* Function local variables (real pcre_compile_regex()) */
    sii_wchar *Xptr;
    sii_byte *Xcode;
    sii_byte *Xlast_branch;
    sii_byte *Xstart_bracket;
    sii_int Xbralength;
    sii_int *Xbralengthptr;
    /* Function local variables (pseudo pcre_compile_branch()) */
    sii_byte *Xlast_code;
    sii_byte *Xorig_code;
    sii_int Xbravalue;
    sii_byte *Xprevious;
    sii_byte *Xtempcode;
    sii_int Xlength_prevgroup;
};

typedef struct FPCREHeapStackPage_ FPCREHeapStackPage;
struct FPCREHeapStackPage_ {
    FPCREHeapStackPage *fPrevPage;
    FPCREHeapStackItem fItems[FPCRE_HEAP_STACK_PAGE_ITEMS];
};

typedef struct FPCREHeapStack_  FPCREHeapStack;
struct FPCREHeapStack_ {
    FPCREHeapStackPage *fCurPage;
    FPCREHeapStackItem *fCurItem;
};

/*************************************************
*            Heap stack allocator                *
*************************************************/

#define FPCREHeapStack_ALLOC(self, bag, p)\
{\
    FPCREHeapStackPage *page;\
\
    if ((self)->fCurPage == sii_nil || (self)->fCurItem == &((self)->fCurPage->fItems[FPCRE_HEAP_STACK_PAGE_ITEMS - 1])) {\
        page = FBag_NewItem((bag), sii_sizeof(FPCREHeapStackPage));\
        if (page == sii_nil) {\
            (p) = sii_nil;\
        } else {\
            page->fPrevPage = (self)->fCurPage;\
            (self)->fCurPage = page;\
            (self)->fCurItem = page->fItems;\
            (p) = page->fItems;\
        }\
    } else {\
        (p) = ++((self)->fCurItem);\
    }\
}

/*************************************************
*            Heap stack de-allocator             *
*************************************************/

#define FPCREHeapStack_DEALLOC(self, bag)\
{\
    FPCREHeapStackPage *page;\
\
    if ((self)->fCurItem == (self)->fCurPage->fItems) {\
        page = (self)->fCurPage->fPrevPage;\
        FBag_DeleteItem((bag), (self)->fCurPage);\
        (self)->fCurPage = page;\
        if (page == sii_nil) {\
            (self)->fCurItem = sii_nil;\
        } else {\
            (self)->fCurItem = &(page->fItems[FPCRE_HEAP_STACK_PAGE_ITEMS - 1]);\
        }\
    } else {\
        ((self)->fCurItem)--;\
    }\
}


/* The "rc" and "rd" argument of FPCRE_RCOMPILE_REGEX aren't actually used at the time of
the heap stack. The "rc" is errorcodeptr argument, the "rd" is the cd argument,
which never changes. The "ra", "rb", and "re" arguments of FPCRE_RCOMPILE_REGEX
are the pass back pointer. Therefore we must pass the pointers on frame, not on real
stack at the time of the heap stack.*/

#define FPCRE_RCOMPILE_REGEX(ra, rb, rc, rd, re)\
{\
    if (in_cd->fCompileCallDepth <= FPCRE_COMPILE_MAX_REAL_RECURSE) {\
        pcre_compile_regex((ra), (rb), (rc), (rd), (re));\
    } else {\
        FPCREHeapStackItem *item;\
        FPCREHeapStack_ALLOC(&stack, in_cd->fBag, item);\
        if (item == sii_nil) {\
            *(rc) = FRegExp_ERR_C14; /* failed to get memory */\
            goto HEAP_RETURN;\
        }\
        /* Function arguments that may change */\
        item->Xinout_codeptr = inout_codeptr;\
        item->Xinout_ptrptr = inout_ptrptr;\
        item->Xout_lengthptr = out_lengthptr;\
        inout_codeptr = &(item->Xtempcode);\
        inout_ptrptr = &(item->Xptr);\
        out_lengthptr = (re) == sii_nil ? sii_nil : &(item->Xlength_prevgroup);\
        /* Function local variables (real pcre_compile_regex()) */\
        item->Xptr = ptr;\
        item->Xcode = code;\
        item->Xlast_branch = last_branch;\
        item->Xstart_bracket = start_bracket;\
        item->Xbralength = bralength;\
        item->Xbralengthptr = bralengthptr;\
        /* Function local variables (pseudo pcre_compile_branch()) */\
        item->Xlast_code = last_code;\
        item->Xorig_code = orig_code;\
        item->Xbravalue = bravalue;\
        item->Xprevious = previous;\
        item->Xtempcode = tempcode;\
        item->Xlength_prevgroup = length_prevgroup;\
        goto HEAP_RECURSE;\
    }\
HEAP_RETURN:;\
}

#define FPCRE_RRETURN \
{\
    FPCREHeapStackItem *item = stack.fCurItem;\
    in_cd->fCompileCallDepth--;\
    if (item == sii_nil) {\
        return;\
    }\
    /* Function arguments that may change */\
    inout_codeptr = item->Xinout_codeptr;\
    inout_ptrptr = item->Xinout_ptrptr;\
    out_lengthptr = item->Xout_lengthptr;\
    /* Function local variables (real pcre_compile_regex()) */\
    ptr = item->Xptr;\
    code = item->Xcode;\
    last_branch = item->Xlast_branch;\
    start_bracket = item->Xstart_bracket;\
    bralength = item->Xbralength;\
    bralengthptr = item->Xbralengthptr;\
    /* Function local variables (pseudo pcre_compile_branch()) */\
    last_code = item->Xlast_code;\
    orig_code = item->Xorig_code;\
    bravalue = item->Xbravalue;\
    previous = item->Xprevious;\
    tempcode = item->Xtempcode;\
    length_prevgroup = item->Xlength_prevgroup;\
    FPCREHeapStack_DEALLOC(&stack, in_cd->fBag);\
    goto HEAP_RETURN;\
}

/***************************************************************************
***************************************************************************/

/*************************************************
*     Compile sequence of alternatives           *
*************************************************/

/* On entry, ptr is pointing past the bracket character, but on return it
points to the closing bracket, or vertical bar, or end of string. The code
variable is pointing at the byte into which the BRA operator has been stored.

This function is used during the pre-compile phase when we are trying to find
out the amount of memory needed, as well as during the real compile phase. The
value of lengthptr distinguishes the two phases.

Arguments:
  inout_codeptr      -> the address of the current code pointer
  inout_ptrptr       -> the address of the current pattern pointer
  out_errorcodeptr   -> pointer to error code variable
  in_cd              points to the compile data block.
  out_lengthptr      sii_nil during the real compile phase
                     points to length accumulator during pre-compile phase
*/

static void
pcre_compile_regex(sii_byte **inout_codeptr, sii_wchar **inout_ptrptr, sii_int *out_errorcodeptr,
        FPCRECompileData *in_cd, sii_int *out_lengthptr)
{
    sii_int c, dc; /* values not kept over FPCRE_RCOMPILE_REGEX() calls */

    FPCREHeapStack stack = {sii_nil, sii_nil}; /* Mark that a heap stack is not yet used for */

    /* for real pcre_compile_regex() */

    sii_wchar *ptr;
    sii_byte *code;
    sii_byte *last_branch;
    sii_byte *start_bracket;
    sii_int bralength;
    sii_int *bralengthptr;

    /* for pseudo pcre_compile_branch() */

    sii_byte *last_code;
    sii_byte *orig_code;
    sii_int bravalue;
    sii_byte *previous;
    sii_byte *tempcode;
    sii_int length_prevgroup = 0; /* To please picky compiler */

    /* This is where control jumps back to to effect "recursion" */

HEAP_RECURSE:

    /* OK, now we can get on with the real code of the function. Recursive calls
    are specified by the macro FPCRE_RCOMPILE_REGEX and FPCRE_RRETURN is used to return.
    However, FPCRE_RCOMPILE_REGEX isn't like a function call because it's quite a
    complicated macro. It has to be used in one particular way. */

    /* Check that we haven't exceeded the recursive call limit. */

    c = in_cd->fCompileCallDepth++;
    SII_ASSERT(c >= 0);
    if (c >= FPCRE_COMPILE_LIMIT_RECURSION) {
        *out_errorcodeptr = FRegExp_ERR_C18; /* hit recursion limit */
        FPCRE_RRETURN;
    }
    FPCRE_DPRINTF(("COMPILE : depth=%d\n", in_cd->fCompileCallDepth));

    /* Initialize local variables. */

    ptr = *inout_ptrptr;
    code = *inout_codeptr;
    last_branch = code;
    start_bracket = code;

    /* Accumulate the length for use in the pre-compile phase. Start with the
    length of the BRA and KET and any extra bytes that are required at the
    beginning. We accumulate in a local variable to save frequent testing of
    lenthptr for sii_nil. We cannot do this by looking at the value of code
    at the start and end of each alternative, because compiled items are
    discarded during the pre-compile phase so that the work space is not exceeded. */

    bralength = (5 + FPCRE_LINK_SIZE) + (1 + FPCRE_LINK_SIZE); /* BRA + KET */

    /* WARNING: If the above line is changed for any reason, you must also change
    the code that abstracts option settings at the start of the pattern and makes
    them global. It tests the value of length for (5 + FPCRE_LINK_SIZE) + (1 + FPCRE_LINK_SIZE) in the
    pre-compile phase to find out whether anything has yet been compiled or not. */

    /* Offset is set zero to mark that this bracket is still open */

    FPCRE_PUT(code, 1, 0);
    FPCRE_PUT2(code, 1 + FPCRE_LINK_SIZE, in_cd->fBraCount);
    FPCRE_PUT2(code, 3 + FPCRE_LINK_SIZE, 0); /* still open */
    code += (5 + FPCRE_LINK_SIZE); /* BRA */

    /* Loop for each alternative branch */

    for (;;) {
        /* Now compile the branch; in the pre-compile phase its length gets added
        into the length. */

        bralengthptr = out_lengthptr == sii_nil ? sii_nil : &bralength;

/*===============================================================================*/

/* The followings were real function in original PCRE. However, we embeded this
in pcre_compile_regex() to change pcre_compile_regex() and pcre_compile_branch() for
pseudo recurrence possibility. */

/*************************************************
*           Compile one branch                   *
*************************************************/

/* Scan the pattern, compiling it into the a vector. This function is used
during the pre-compile phase when we are trying to find out the amount of
memory needed, as well as during the real compile phase. The value of bralengthptr
distinguishes the two phases.

Arguments:
  code              the pointer to the current code point
  ptr               the current pattern pointer
  errorcodeptr      points to error code variable
  cd                contains pointers to tables etc.
  bralengthptr      sii_nil during the real compile phase
                    points to length accumulator during pre-compile phase

Returns:            goto SUCCEED on success
                    goto FAILD, with *errorcodeptr set non-zero on error
*/

/* Start of pseudo pcre_compile_branch() */
{
    last_code = code;
    orig_code = code;
    bravalue = 0;
    previous = sii_nil;

    /* Switch on a character until the end of the branch */

    for (;;) {

        /* Skip whitespace and comment in extended mode. */

        if (FPCRE_IS_EXTENDED(in_cd)) {
            ptr = pcre_skip_whitespace_and_comment(ptr, in_cd);
        }

        /* Get a character in the pattern */

        if (ptr < in_cd->fEndPattern) {
            FRegExp_WCHAR_GET(c, ptr);
        } else {
            c = -1;
        }

        /* If we are in the pre-compile phase, accumulate the length used for the
        previous cycle of this loop. */

        if (bralengthptr != sii_nil) {
            FPCRE_DPRINTF(("Compile Workspace Length=%d\n", code - in_cd->fStartWorkspace));
            /* Check for overrun */
            if (code > in_cd->fStartWorkspace + FPCRE_COMPILE_WORK_OFLOW) {
                *out_errorcodeptr = FRegExp_ERR_C19; /* internal error: overran compiling workspace */
                goto FAILED;
            }

            /* There is at least one situation where code goes backwards: this is the
            case of a zero quantifier after a class (e.g. [ab]{0}). At compile time,
            the class is simply eliminated. However, it is created first, so we have to
            allow memory for it. Therefore, don't ever reduce the length at this point. */

            if (code < last_code) {
                code = last_code;
            }

            /* Paranoid check for integer overflow */

            if (FPCRE_OFLOW_MAX - *bralengthptr < code - last_code) {
                *out_errorcodeptr = FRegExp_ERR_C16; /* internal error: code overflow */
                goto FAILED;
            }

            *bralengthptr += code - last_code;
            FPCRE_DPRINTF(("length=%d added %d c=%c\n", *bralengthptr, code - last_code, c));

            /* If "previous" is set and it is not at the start of the work space, move
            it back to there, in order to avoid filling up the work space. Otherwise,
            if "previous" is sii_nil, reset the current code pointer to the start. */

            if (previous != sii_nil) {
                if (previous > orig_code) {
                    sii_memmove(orig_code, previous, code - previous);
                    code -= previous - orig_code;
                    previous = orig_code;
                }
            } else {
                code = orig_code;
            }

            /* Remember where this code item starts so we can pick up the length next time round. */

            last_code = code;
        }

        switch(c) {

        /* ===================================================================*/
        /* The branch terminates at string end or | or ). */

        case -1:
        case '|':
        case ')':
            if (bralengthptr != sii_nil) {
                if (FPCRE_OFLOW_MAX - *bralengthptr < code - last_code) {
                    *out_errorcodeptr = FRegExp_ERR_C16; /* internal error: code overflow */
                    goto FAILED;
                }
                *bralengthptr += code - last_code;
                FPCRE_DPRINTF((">> end branch\n"));
            }
            goto SUCCEED;

        /* ===================================================================*/
        /* Start of nested parenthesized sub-expression, or lookahead or all
        the other extended parenthesis forms.  */

        case '(':
            bravalue = FPCRE_OP_CBRA;

            /* Deal with the extended parentheses; all are introduced by '?', and the
            appearance of any of them means that this is not a capturing group. */

            FRegExp_WCHAR_FORWARD(ptr);
            if (ptr < in_cd->fEndPattern) {
                FRegExp_WCHAR_GET(c, ptr);
            } else {
                c = -1;
            }
            if (c == '?') {
                FRegExp_WCHAR_FORWARD(ptr);
                if (ptr < in_cd->fEndPattern) {
                    FRegExp_WCHAR_GET(c, ptr);
                } else {
                    c = -1;
                }
                switch (c) {
                case ':':                 /* Non-capturing bracket */
                    bravalue = FPCRE_OP_BRA;
                    FRegExp_WCHAR_FORWARD(ptr);
                    break;

                case '=':                 /* Positive lookahead */
                    bravalue = FPCRE_OP_ASSERT;
                    FRegExp_WCHAR_FORWARD(ptr);
                    break;

                case '!':                 /* Negative lookahead */
                    FRegExp_WCHAR_FORWARD(ptr);
                    if (ptr < in_cd->fEndPattern) {
                        FRegExp_WCHAR_GET(c, ptr);
                    } else {
                        c = -1;
                    }
                    if (c == ')') {          /* Optimize (?!) */
                        *code++ = FPCRE_OP_FAIL;
                        previous = sii_nil;
                        goto END_OF_BIG_LOOP;
                    }
                    bravalue = FPCRE_OP_ASSERT_NOT;
                    break;

                default:              /* Other characters */
                    *out_errorcodeptr = FRegExp_ERR_C10; /* unrecognized character after (? */
                    goto FAILED;
                }

            } /* End of (? handling */

            /* Opening parenthesis not followed by '?'. We have a capturing group. */

            else {
                in_cd->fBraCount += 1;
            }

            /* Process nested bracketed regex. */

            previous =code;
            *code = (sii_byte)bravalue;
            tempcode = code;
            length_prevgroup = 0;                /* Initialize for pre-compile phase */

            FPCRE_RCOMPILE_REGEX(&tempcode, &ptr, out_errorcodeptr, in_cd, (bralengthptr == sii_nil) ? sii_nil : &length_prevgroup);
            if (*out_errorcodeptr != FRegExp_ERR_C00) {
                goto FAILED;
            }

            /* At the end of compiling, code is still pointing to the start of the
            group, while tempcode has been updated to point past the end of the group
            and any option resetting that may follow it. The pattern pointer (ptr)
            is on the bracket. */

            /* Error if hit end of pattern */

            if (ptr < in_cd->fEndPattern) {
                FRegExp_WCHAR_GET(c, ptr);
            } else {
                c = -1;
            }
            if (c != ')') {
                *out_errorcodeptr = FRegExp_ERR_C11; /* missing ) */
                goto FAILED;
            }

            /* In the pre-compile phase, update the length by the length of the group,
            less the brackets at either end. Then reduce the compiled code to just a
            set of non-capturing brackets so that it doesn't use much memory if it is
            duplicated by a quantifier.*/

            if (bralengthptr != sii_nil) {
                if (FPCRE_OFLOW_MAX - *bralengthptr < length_prevgroup - ((5 + FPCRE_LINK_SIZE) + (1 + FPCRE_LINK_SIZE))) {
                    *out_errorcodeptr = FRegExp_ERR_C16; /* internal error: code overflow */
                    goto FAILED;
                }
                *bralengthptr += length_prevgroup - ((5 + FPCRE_LINK_SIZE) + (1 + FPCRE_LINK_SIZE));
                *code++ = FPCRE_OP_BRA;
                FPCRE_PUTINC(code, 0, 5 + FPCRE_LINK_SIZE);
                FPCRE_PUT2INC(code, 0, in_cd->fBraCount);
                FPCRE_PUT2INC(code, 0, 0); /* still open */
                *code++ = FPCRE_OP_KET;
                FPCRE_PUTINC(code, 0, 5 + FPCRE_LINK_SIZE);

                break;    /* No need to waste time with special character handling */
            }

            /* Otherwise update the main code pointer to the end of the group. */

            code = tempcode;

            break;     /* End of processing '(' */

        /* ===================================================================*/
        /* Handle single-character metacharacters. */

        case '^':
            previous = sii_nil;
            *code++ = FPCRE_OP_CIRC;
            break;

        case '$':
            previous = sii_nil;
            *code++ = FPCRE_OP_DOLL;
            break;

        case '.':
            previous = code;
            *code++ = FPCRE_OP_ANY;
            break;


        /* ===================================================================*/
        /* Character classes. If the included characters are all ASCII character,
        we build a 16-byte bitmap of the permitted characters, except in the special
        case where there is only one such character. For negated classes, we build the
        map as usual, then invert it at the end. However, we use a different opcode
        so that non-ASCII character can be handled correctly. If the class contains
        non-ASCII, a different opcode is compiled. It may optionally have a bit map
        for ASCII character, but those above are are explicitly listed afterwards.
        A flag byte tells whether the bitmap is present, and whether this is a negated
        class or not. */

        case '[':
        {
            sii_byte classbits[16];
            sii_bool class_extra;
            sii_byte *class_extradata;
            sii_byte *class_extradata_base;
            sii_bool negate_class;
            sii_bool should_flip_negation;
            sii_int class_charcount;
            sii_int class_lastchar;
            sii_int cc, occ, ocd, origd;
            sii_wchar *tmpptr;

            previous = code;

            /* If the first character is '^', set the negation flag and skip it. */

            negate_class = sii_false;
            FRegExp_WCHAR_FORWARD(ptr);
            if (ptr < in_cd->fEndPattern) {
                FRegExp_WCHAR_GET(c, ptr);
            } else {
                c = -1;
            }
            if (c == '^') {
                negate_class = sii_true;
                FRegExp_WCHAR_FORWARD(ptr);
                if (ptr < in_cd->fEndPattern) {
                    FRegExp_WCHAR_GET(c, ptr);
                } else {
                    c = -1;
                }
            }

            /* If a class contains a negative special such as \D, we need to flip the
            negation flag at the end, so that support for non-ASCII character works
            correctly (they are all included in the class). */

            should_flip_negation = sii_false;

            /* Keep a count of ASCII character so that we can optimize the case of
            just a single character. */

            class_charcount = 0;
            class_lastchar = -1;

            /* Initialize the 16-char bit map to all zeros. We build the map in a
            temporary bit of memory, in case the class contains only 1 ASCII character,
            because in that case the compiled code doesn't use the bit map. */

            sii_memset(classbits, 0, 16 * sii_sizeof(sii_byte));

            class_extra = sii_false;                       /* No non-ASCII character */
            class_extradata = code + FPCRE_LINK_SIZE + 2;    /* For extra items */
            class_extradata_base = class_extradata;    /* For resetting in pass 1 */

            /* Process characters until ] is reached. */

            /* Perl takes an initial ] as a data character. As a result, [] and [^]
            becomes the syntax error. Javascript takes it as a character class terminator.
            As a result, [] does not match all characters and [^] matches all characters. */

            while (c != -1 && c != ']') {

                /* In the pre-compile phase, accumulate the length of any extra
                data and reset the pointer. This is so that very large classes that
                contain a zillion characters no longer overwrite the work space. */

                if (bralengthptr != sii_nil) {
                    *bralengthptr += class_extradata - class_extradata_base;
                    class_extradata = class_extradata_base;
                }

                /* Backslash may introduce a single character, or it may introduce one
                of the specials, which just set a flag. The sequence \b is a special
                case. Inside a class (and only there) it is treated as backspace.
                Elsewhere it marks a word boundary. Other escapes have preset maps ready
                to 'or' into the one we are building. We assume they have more than one
                character in them, so set class_charcount bigger than one. */

                if (c == '\\') {
                    c = pcre_check_escape(&ptr, in_cd, out_errorcodeptr, sii_true);
                    if (*out_errorcodeptr != FRegExp_ERR_C00) {
                        goto FAILED;
                    }
                    if (c < 0) {
                        class_charcount += 2;     /* Greater than 1 is what matters */

                        /* Save time by not doing this in the pre-compile phase. */

                        if (bralengthptr == sii_nil) {
                            switch (-c) {
                            case FPCRE_ESC_d:
                                for (c = 0; c < 16; c++) {
                                    classbits[c] |= cFRegExp_ASCIITableDigitBits[c];
                                }
                                goto END_OF_LOOP_IN_CLASS;

                            case FPCRE_ESC_D:
                                should_flip_negation = sii_true;
                                for (c = 0; c < 16; c++) {
                                    classbits[c] |= (sii_byte)(~cFRegExp_ASCIITableDigitBits[c]);
                                }
                                goto END_OF_LOOP_IN_CLASS;

                            case FPCRE_ESC_w:
                                for (c = 0; c < 16; c++) {
                                    classbits[c] |= (sii_byte)(cFRegExp_ASCIITableWordBits[c]);
                                }
                                goto END_OF_LOOP_IN_CLASS;

                            case FPCRE_ESC_W:
                                should_flip_negation = sii_true;
                                for (c = 0; c < 16; c++) {
                                    classbits[c] |= (sii_byte)(~cFRegExp_ASCIITableWordBits[c]);
                                }
                                goto END_OF_LOOP_IN_CLASS;

                            default:    /* Not recognized; fall through */
                                break;  /* Need "default" setting to stop compiler warning. */
                            }
                        }

                        /* In the pre-compile phase, just do the recognition. */

                        else if (c == -FPCRE_ESC_d || c == -FPCRE_ESC_D || c == -FPCRE_ESC_w || c == -FPCRE_ESC_W) {
                            goto END_OF_LOOP_IN_CLASS;
                        }

                        /* We need to deal with \S and \s in both phases because they use extra memory. */

                        if (-c == FPCRE_ESC_s) {
                            class_extra = sii_true;
                            if (bralengthptr == sii_nil) { /* Save time in the pre-compile phase */

                                /* NOTE; Must synchronize with regexp_is_non_ascii_whitespace(). */

                                for (c = 0; c < 16; c++) {
                                    classbits[c] |= cFRegExp_ASCIITableWhitespaceBits[c];
                                }
                                *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x00a0, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x1680, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x180e, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x2000, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x200b, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x2028, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x2029, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x202f, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x205f, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x3000, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0xfeff, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0xfffe, class_extradata);
                            } else {
                                class_extradata += 34;
                            }
                            goto END_OF_LOOP_IN_CLASS;
                        }

                        if (-c == FPCRE_ESC_S) {
                            class_extra = sii_true;
                            if (bralengthptr == sii_nil) { /* Save time in the pre-compile phase */

                                /* NOTE; Must synchronize with regexp_is_non_ascii_whitespace(). */

                                for (c = 0; c < 16; c++) {
                                    classbits[c] |= (sii_byte)(~cFRegExp_ASCIITableWhitespaceBits[c]);
                                }
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x0080, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x009f, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x00a1, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x167f, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x1681, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x180d, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x180f, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x1fff, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x200c, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x2027, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x202a, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x202e, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x2030, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x205e, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x2060, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x2fff, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0x3001, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0xfefe, class_extradata);
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0xff00, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0xfffd, class_extradata);
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                                *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0xffff, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0xdbff, class_extradata);
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0xdfff, class_extradata);
#else
                                *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                                FPCRE_BCHAR_CONST_PUT_FORWARD(0xffff, class_extradata);
#endif
                            } else {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                                class_extradata += 57;
#else
                                class_extradata += 53;
#endif
                            }
                            goto END_OF_LOOP_IN_CLASS;
                        }

                        /* Unrecognized escapes are treated as literals for compatibility with Perl. */

                        class_charcount -= 2;  /* Undo the default count from above */
                        FRegExp_WCHAR_GET(c, ptr);     /* Get the final character and fall through */
                    }
                    /* Fall through if we have a single character (c >= 0). This may be greater than 128. */
                }   /* End of backslash handling */

                /* Check for range */

                tmpptr = ptr;
                FRegExp_WCHAR_FORWARD(tmpptr);
                if (tmpptr < in_cd->fEndPattern) {
                    FRegExp_WCHAR_GET(dc, tmpptr);
                } else {
                    dc = -1;
                }
                if (dc == '-') {
                    FRegExp_WCHAR_FORWARD(tmpptr);
                    if (tmpptr < in_cd->fEndPattern) {
                        FRegExp_WCHAR_GET(dc, tmpptr);
                    } else {
                        dc = -1;
                    }

                    /* Perl does not permit ']' to be the end of the range. A '-' character
                    at the end is treated as a literal. */

                    if (dc == -1 || dc == ']') {
                        goto LONE_SINGLE_CHARACTER;
                    }

                    /* The second part of a range can be a single-character escape, but
                    not any of the other escapes. Perl 5.6 treats a hyphen as a literal
                    in such circumstances. */

                    if (dc == '\\') {
                        dc = pcre_check_escape(&tmpptr, in_cd, out_errorcodeptr, sii_true);
                        if (*out_errorcodeptr != FRegExp_ERR_C00) {
                            goto FAILED;
                        }
                        if (dc < 0) {
                            goto LONE_SINGLE_CHARACTER;
                        }
                    }

                    /* Check that the two values are in the correct order. Optimize
                    one-character ranges */

                    if (dc < c) {
                        *out_errorcodeptr = FRegExp_ERR_C07; /* range out of order in character class */
                        goto FAILED;
                    }
                    if (dc == c) {
                        ptr = tmpptr;
                        goto LONE_SINGLE_CHARACTER;  /* A few lines below */
                    }

                    /* Handle the range of ASCII characters. */

                    if (c < 128) {
                        cc = dc < 128 ? dc : (128 - 1);
                        class_charcount += cc - c + 1;
                        if (bralengthptr == sii_nil) { /* Save time in the pre-compile phase */
                            if (FPCRE_IS_CASELESS(in_cd)) {
                                for (; c <= dc && c < 128; c++) {
                                    FRegExp_SET_BITMAP(classbits, c);
                                    cc = cFRegExp_ASCIITableFlip[c];
                                    FRegExp_SET_BITMAP(classbits, cc);
                                }
                            } else {
                                for (; c <= dc && c < 128; c++) {
                                    FRegExp_SET_BITMAP(classbits, c);
                                }
                            }
                        } else {
                            c = cc + 1;
                        }
                        class_lastchar = c - 1; /* c advanced one from lastchar. */
                    }

                    /* Handle the range of non-ASCII characters. */

                    if (dc >= 128) {
                        class_extra = sii_true;

                        /* we can find the uppercase equivalents of the relevant characters.
                        There may be several ranges. Optimize how they fit with the basic range. */

                        if (FPCRE_IS_CASELESS(in_cd)) {
                            origd = dc;
                            cc = c;
                            while (pcre_get_uppercase_range(&cc, origd, &occ, &ocd)) {
                                if (occ >= c && ocd <= dc) {
                                    continue; /* Skip embedded ranges */
                                }

                                /* Extend the basic range if there is overlap, noting that
                                if occ < c we can't have ocd > d  because a subrange is always
                                shorter than the basic range. */

                                if (occ < c  && ocd >= c - 1) {
                                    c = occ;
                                    continue;
                                }
                                if (ocd > dc && occ <= dc + 1) {
                                    dc = ocd;
                                    continue;
                                }

                                if (occ == ocd) {
                                    *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                                } else {
                                    *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                                    FPCRE_BCHAR_PUT_FORWARD(occ, class_extradata);
                                }
                                FPCRE_BCHAR_PUT_FORWARD(ocd, class_extradata);

                                /* Check for overrun in the pre-compile phase */
                                if (bralengthptr != sii_nil) {
                                    if (class_extradata > in_cd->fStartWorkspace + FPCRE_COMPILE_WORK_OFLOW) {
                                        *out_errorcodeptr = FRegExp_ERR_C19;
                                            /* internal error: overran compiling workspace */
                                        goto FAILED;
                                    }
                                }
                            }
                        }

                        /* Now record the original range, possibly modified for caseless
                        overlapping ranges. */

                        if (c == dc) {
                            *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                            FPCRE_BCHAR_PUT_FORWARD(c, class_extradata);
                        } else {
                            *class_extradata++ = FPCRE_XCL_TYPE_RANGE;
                            FPCRE_BCHAR_PUT_FORWARD(c, class_extradata);
                            FPCRE_BCHAR_PUT_FORWARD(dc, class_extradata);
                        }
                    }
                    ptr = tmpptr;
                    goto END_OF_LOOP_IN_CLASS;
                }

                /* Handle a lone single character - we can get here for a normal
                non-escape char, or after \ that introduces a single character or for an
                apparent range that isn't. */

LONE_SINGLE_CHARACTER:
                if (c >= 128) {

                  /* Handle a character that cannot go in the bit map */

                    class_extra = sii_true;
                    *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                    FPCRE_BCHAR_PUT_FORWARD(c, class_extradata);
                    if (FPCRE_IS_CASELESS(in_cd)) {
                        dc = regexp_non_ascii_upper(c);
                        if (c != dc) {
                            *class_extradata++ = FPCRE_XCL_TYPE_SINGLE;
                            FPCRE_BCHAR_PUT_FORWARD(dc, class_extradata);
                        }
                    }
                } else {

                  /* Handle a character that can go in the bit map */

                    FRegExp_SET_BITMAP(classbits, c);
                    if (FPCRE_IS_CASELESS(in_cd)) {
                        c = cFRegExp_ASCIITableFlip[c];
                        FRegExp_SET_BITMAP(classbits, c);
                    }
                    class_charcount++;
                    class_lastchar = c;
                }
END_OF_LOOP_IN_CLASS:
                FRegExp_WCHAR_FORWARD(ptr);
                if (ptr < in_cd->fEndPattern) {
                    FRegExp_WCHAR_GET(c, ptr);
                } else {
                    c = -1;
                }
            }

            if (c == -1) {
                *out_errorcodeptr = FRegExp_ERR_C06; /* missing terminating ] for character class */
                goto FAILED;
            }

            /* If class_charcount is 1, no use of any XCLASS features, we can optimize.
            The optimization throws away the bit map. We turn the item into a 1-character
            FPCRE_OP_CHAR[NC] if it's positive, or FPCRE_OP_NOT if it's negative. Note that FPCRE_OP_NOT
            does not support non-ASCII characters. */

            if (class_charcount == 1 && !class_extra) {

                c = class_lastchar;

                /* The FPCRE_OP_NOT opcode works on ASCII only. */

                if (negate_class) {
                    *code++ = FPCRE_OP_NOT;
                    *code++ = (sii_byte)(FPCRE_IS_CASELESS(in_cd) ? cFRegExp_ASCIITableUpper[c] : c);
                    break;          /* End of class handling */
                }

                /* For a single, positive character, we can handle this with the normal
                one-character code. */

                goto ONE_CHAR;

            }       /* End of 1-char optimization */

            /* If there are non-ASCII characters, we have to compile an extended class,
            with its own opcode, unless there was a negated special such as \D in the
            class, because in that case all non-ASCII character are in the class,
            so any that were explicitly given as well can be ignored. If (when there
            are explicit non-ASCII characters that must be listed) there are no
            ASCII character, we can omit the bitmap in the actual compiled code. */

            if (class_extra && !should_flip_negation) {
                *class_extradata++ = FPCRE_XCL_TYPE_END;    /* Marks the end of extra data */
                *code++ = FPCRE_OP_XCLASS;
                code += FPCRE_LINK_SIZE;
                *code = (sii_byte)(negate_class ? FPCRE_XCL_FLAG_NOT : 0);

                /* If the map is required, move up the extra data to make room for it;
                otherwise just move the code pointer to the end of the extra data. */

                if (class_charcount > 0) {
                    *code++ |= FPCRE_XCL_FLAG_MAP;
                    if (bralengthptr == sii_nil) { /* Save time in the pre-compile phase */
                        sii_memmove(code + 16, code, class_extradata - code);
                        sii_memcpy(code, classbits, 16);
                    }
                    code = class_extradata + 16;
                } else {
                    code = class_extradata;
                }

                /* Now fill in the complete length of the item */

                FPCRE_PUT(previous, 1, code - previous);
                break;   /* End of class handling */
            }

            /* If there are no non-ASCII character, set the opcode to FPCRE_OP_CLASS or
            FPCRE_OP_NCLASS, depending on whether the whole class was negated and whether
            there were negative specials such as \D in the class. Then copy the 16-byte
            map into the code vector, negating it if necessary. */

            *code++ = (sii_byte)((negate_class == should_flip_negation) ? FPCRE_OP_CLASS : FPCRE_OP_NCLASS);
            if (bralengthptr == sii_nil) {   /* Save time in the pre-compile phase */
                if (negate_class) {
                    for (c = 0; c < 16; c++) {
                        code[c] = (sii_byte)(~classbits[c]);
                    }
                } else {
                    sii_memcpy(code, classbits, 16);
                }
            }
            code += 16;
            break;
        }

        /* ===================================================================*/
        /* Various kinds of repeat; '{' is not necessarily a quantifier, but this
        has been tested above. */

        case '{': case '*': case '+': case '?':
        {
            sii_int repeat_type, op_type;
            sii_int repeat_min, repeat_max;
            sii_int prev_opcode;
            sii_bool possessive_quantifier;

            if (c == '{') {
                if (!pcre_is_counted_repeat(ptr, in_cd->fEndPattern)) {
                    goto ONE_CHAR;
                }
                ptr = pcre_read_repeat_counts(ptr, &repeat_min, &repeat_max, out_errorcodeptr);
                if (*out_errorcodeptr != FRegExp_ERR_C00) {
                    goto FAILED;
                }
            } else if (c == '*') {
                repeat_min = 0;
                repeat_max = -1;
            } else if (c == '+') {
                repeat_min = 1;
                repeat_max = -1;
            } else {
                repeat_min = 0;
                repeat_max = 1;
            }

            if (previous == sii_nil) {
                *out_errorcodeptr = FRegExp_ERR_C08; /* nothing to repeat */
                goto FAILED;
            }

            op_type = 0;                        /* Default single-char op codes */
            possessive_quantifier = sii_false;  /* Default not possessive quantifier */

            /* Save start of previous item for the additional '+' extension. */

            tempcode = previous;

            /* If the next character is '?' this is a minimizing repeat. */

            FRegExp_WCHAR_FORWARD(ptr);
            if (ptr < in_cd->fEndPattern) {
                FRegExp_WCHAR_GET(c, ptr);
            } else {
                c = -1;
            }
            if (c == '?') {
                repeat_type = 1;
            } else {
                repeat_type = 0;
                FRegExp_WCHAR_BACKWARD(ptr);
            }

            /* Save previous opcode. */

            prev_opcode = *previous;

            /* If previous was a character match, abolish the item and generate a
            repeat item instead. */

            if (prev_opcode == FPCRE_OP_CHAR || prev_opcode == FPCRE_OP_CHARNC) {

                BCHAR_BACKWARD_GET_FORWARD(c, code);

                /* If the repetition is unlimited, it pays to see if the next thing on
                the line is something that cannot possibly match this character. If so,
                automatically possessifying this item gains some performance in the case
                where the match fails. */

                if (repeat_max < 0 && pcre_check_auto_possessive(prev_opcode, c, ptr, in_cd)) {
                    repeat_type = 0;    /* Force greedy */
                    possessive_quantifier = sii_true;
                }

                goto OUTPUT_SINGLE_REPEAT;   /* Code shared with single character types */
            }

            /* If previous was a single negated character ([^a] or similar), we use
            one of the special opcodes, replacing it. The code is shared with single-
            character repeats by setting opt_type to add a suitable offset into
            repeat_type. We can also test for auto-possessification. FPCRE_OP_NOT is
            currently used only for ASCII chars. */

            else if (prev_opcode == FPCRE_OP_NOT) {
                op_type = FPCRE_OP_NOTSTAR - FPCRE_OP_STAR;  /* Use "not" opcodes */
                c = previous[1];
                if (repeat_max < 0 && pcre_check_auto_possessive(prev_opcode, c, ptr, in_cd)) {
                    repeat_type = 0;    /* Force greedy */
                    possessive_quantifier = sii_true;
                }
                goto OUTPUT_SINGLE_REPEAT;
            }

            /* If previous was a character type match (\d or similar), abolish it and
            create a suitable repeat item. The code is shared with single-character
            repeats by setting op_type to add a suitable offset into repeat_type. */

            else if (prev_opcode < FPCRE_OP_CIRC) {

                sii_byte *oldcode;

                op_type = FPCRE_OP_TYPESTAR - FPCRE_OP_STAR;  /* Use type opcodes */
                c = prev_opcode;

                if (repeat_max < 0 && pcre_check_auto_possessive(prev_opcode, 0, ptr, in_cd)) {
                    repeat_type = 0;    /* Force greedy */
                    possessive_quantifier = sii_true;
                }

OUTPUT_SINGLE_REPEAT:
                oldcode = code;
                code = previous;                  /* Usually overwrite previous item */

                /* If the maximum is zero then the minimum must also be zero; Perl allows
                this case, so we do too - by simply omitting the item altogether. */

                if (repeat_max == 0) {
                    goto END_REPEAT;
                }

                /* Combine the op_type with the repeat_type */

                repeat_type += op_type;

                /* A minimum of zero is handled either as the special case * or ?, or as
                an UPTO, with the maximum given. */

                if (repeat_min == 0) {
                    if (repeat_max == -1) {
                        *code++ = (sii_byte)(FPCRE_OP_STAR + repeat_type);
                    } else if (repeat_max == 1) {
                        *code++ = (sii_byte)(FPCRE_OP_QUERY + repeat_type);
                    } else {
                        *code++ = (sii_byte)(FPCRE_OP_UPTO + repeat_type);
                        FPCRE_PUT2INC(code, 0, repeat_max);
                    }
                }

                /* A repeat minimum of 1 is optimized into some special cases. If the
                maximum is unlimited, we use FPCRE_OP_PLUS. Otherwise, the original item is
                left in place and, if the maximum is greater than 1, we use FPCRE_OP_UPTO with
                one less than the maximum. */

                else if (repeat_min == 1) {
                    if (repeat_max == -1) {
                        *code++ = (sii_byte)(FPCRE_OP_PLUS + repeat_type);
                    }else {
                        code = oldcode;                 /* leave previous item in place */
                        if (repeat_max == 1) {
                            goto END_REPEAT;
                        }
                        *code++ = (sii_byte)(FPCRE_OP_UPTO + repeat_type);
                        FPCRE_PUT2INC(code, 0, repeat_max - 1);
                    }
                }

                /* The case {n,n} is just an EXACT, while the general case {n,m} is
                handled as an EXACT followed by an UPTO. */

                else {
                    *code++ = (sii_byte)(FPCRE_OP_EXACT + op_type);  /* NB EXACT doesn't have repeat_type */
                    FPCRE_PUT2INC(code, 0, repeat_min);

                    /* If the maximum is unlimited, insert an FPCRE_OP_STAR. Before doing so,
                    we have to insert the character for the previous code. */

                    if (repeat_max < 0) {
                        if (prev_opcode == FPCRE_OP_CHAR || prev_opcode == FPCRE_OP_CHARNC) {
                            FPCRE_BCHAR_PUT_FORWARD(c, code);
                        } else {
                            *code++ = (sii_byte)c;
                        }
                        *code++ = (sii_byte)(FPCRE_OP_STAR + repeat_type);
                    }

                    /* Else insert an UPTO if the max is greater than the min, again
                    preceded by the character, for the previously inserted code. If the
                    UPTO is just for 1 instance, we can use QUERY instead. */

                    else if (repeat_max != repeat_min) {
                        if (prev_opcode == FPCRE_OP_CHAR || prev_opcode == FPCRE_OP_CHARNC) {
                            FPCRE_BCHAR_PUT_FORWARD(c, code);
                        } else {
                            *code++ = (sii_byte)c;
                        }

                        repeat_max -= repeat_min;

                        if (repeat_max == 1) {
                            *code++ = (sii_byte)(FPCRE_OP_QUERY + repeat_type);
                        } else {
                            *code++ = (sii_byte)(FPCRE_OP_UPTO + repeat_type);
                            FPCRE_PUT2INC(code, 0, repeat_max);
                        }
                    }
                }

                /* The character or character type itself comes last in all cases. */

                if (prev_opcode == FPCRE_OP_CHAR || prev_opcode == FPCRE_OP_CHARNC) {
                    FPCRE_BCHAR_PUT_FORWARD(c, code);
                } else {
                    *code++ = (sii_byte)c;
                }
            }

            /* If previous was a character class or a back reference, we put the repeat
            stuff after it, but just skip the item if the repeat was {0,0}. */

            else if (prev_opcode == FPCRE_OP_CLASS || prev_opcode == FPCRE_OP_NCLASS ||
                    prev_opcode == FPCRE_OP_XCLASS || prev_opcode == FPCRE_OP_REF) {
                if (repeat_max == 0) {
                    code = previous;
                    goto END_REPEAT;
                }

                if (repeat_min == 0 && repeat_max == -1) {
                    *code++ = (sii_byte)(FPCRE_OP_CRSTAR + repeat_type);
                } else if (repeat_min == 1 && repeat_max == -1) {
                    *code++ = (sii_byte)(FPCRE_OP_CRPLUS + repeat_type);
                } else if (repeat_min == 0 && repeat_max == 1) {
                    *code++ = (sii_byte)(FPCRE_OP_CRQUERY + repeat_type);
                } else {
                    *code++ = (sii_byte)(FPCRE_OP_CRRANGE + repeat_type);
                    FPCRE_PUT2INC(code, 0, repeat_min);
                    if (repeat_max == -1) {
                        repeat_max = 0;  /* 2-byte encoding for max */
                    }
                    FPCRE_PUT2INC(code, 0, repeat_max);
                }

                goto END_REPEAT; /* Never possessive_quantifier */
            }

            /* If previous was a bracket group, we may have to replicate it in certain
            cases. */

            else if (prev_opcode == FPCRE_OP_BRA || prev_opcode == FPCRE_OP_CBRA) {

                sii_int i, prev_bracount;
                sii_int ketoffset = 0;
                sii_int len = code - previous;
                sii_byte *bralink = sii_nil;
                sii_bool replicated = sii_false;

                /* Get number of previous's current capturing bracket */

                prev_bracount = FPCRE_GET2(previous, 1 + FPCRE_LINK_SIZE);
                if (prev_opcode == FPCRE_OP_CBRA) {
                    prev_bracount--;
                }

                /* If the maximum is greater than 1 and unlimited, convert the initial
                operator to the R form (e.g. FPCRE_OP_BRA -> FPCRE_OP_RBRA) */

                if (repeat_max > 1 || repeat_max == -1) {
                    *previous += (sii_byte)(FPCRE_OP_RBRA - FPCRE_OP_BRA);
                }

                /* If the maximum repeat count is unlimited, find the end of the bracket
                by scanning through from the start, and compute the offset back to it
                from the current code pointer. */

                if (repeat_max == -1) {

                    sii_byte *ket = previous;

                    do {
                        ket += FPCRE_GET(ket, 1);
                    } while (*ket != FPCRE_OP_KET);
                    ketoffset = code - ket;
                }

                /* The case of a zero minimum is special because of the need to stick
                FPCRE_OP_BRAZERO in front of it, and because the group appears once in the
                data, whereas in other cases it appears the minimum number of times. For
                this reason, it is simplest to treat this case separately, as otherwise
                the code gets far too messy. There are several special subcases when the
                minimum is zero. */

                if (repeat_min == 0) {

                    sii_byte *ket = previous;

                    /* If the maximum is also zero, we just omit the group from the output
                    altogether. */

                    if (repeat_max == 0) {
                        code = previous;
                        goto END_REPEAT;
                    }

                    /* Convert the initial ket operator to the S form. */

                    do {
                        ket += FPCRE_GET(ket, 1);
                    } while (*ket != FPCRE_OP_KET);
                    *ket = FPCRE_OP_SKET;

                    /* If the maximum is 1 or unlimited, we just have to stick in the
                    BRAZERO and do no more at this point. */

                    if (repeat_max <= 1) {
                        *code = FPCRE_OP_END;
                        sii_memmove(previous + 1, previous, len);
                        code++;
                        *previous++ = (sii_byte)(FPCRE_OP_BRAZERO + repeat_type);
                    }

                    /* If the maximum is greater than 1 and limited, we have to replicate
                    in a nested fashion, sticking FPCRE_OP_BRAZERO before each set of brackets.
                    The first one has to be handled carefully because it's the original
                    copy, which has to be moved up. The remainder can be handled by code
                    that is common with the non-zero minimum case below. We have to
                    adjust the value or repeat_max, since one less copy is required. */

                    else {

                        sii_int offset;

                        *code = FPCRE_OP_END;
                        sii_memmove(previous + 1 + (5 + FPCRE_LINK_SIZE), previous, len);
                        code += 1 + (5 + FPCRE_LINK_SIZE);
                        *previous++ = (sii_byte)(FPCRE_OP_BRAZERO + repeat_type);
                        *previous++ = FPCRE_OP_BRA;

                        /* We chain together the bracket offset fields that have to be
                        filled in later when the ends of the brackets are reached. */

                        offset = (bralink == sii_nil) ? 0 : previous - bralink;
                        bralink = previous;
                        FPCRE_PUTINC(previous, 0, offset);
                        FPCRE_PUT2INC(previous, 0, prev_bracount);
                        FPCRE_PUT2INC(previous, 0, 0); /* still open */
                    }

                    repeat_max--;
                }

                /* If the minimum is greater than zero, replicate the group as many
                times as necessary, and adjust the maximum to the number of subsequent
                copies that we need. If we set a first char from the group, and didn't
                set a required char, copy the latter from the former. If there are any
                forward reference subroutine calls in the group, there will be entries on
                the workspace list; replicate these with an appropriate increment. */

                else {
                    if (repeat_min > 1) {

                        /* In the pre-compile phase, we don't actually do the replication. We
                        just adjust the length as if we had. Do some paranoid checks for
                        potential integer overflow. */

                        if (bralengthptr != sii_nil) {

                            sii_int delta;

                            if (SII_INT_MAX / length_prevgroup <= repeat_min - 1) {
                                *out_errorcodeptr = FRegExp_ERR_C16; /* internal error: code overflow */
                                goto FAILED;
                            }
                            delta = (repeat_min - 1) * length_prevgroup;
                            if (FPCRE_OFLOW_MAX - *bralengthptr < delta) {
                                *out_errorcodeptr = FRegExp_ERR_C16; /* internal error: code overflow */
                                goto FAILED;
                            }
                            *bralengthptr += delta;
                        }

                        /* This is compiling for real */

                        else {
                            for (i = 1; i < repeat_min; i++) {
                                sii_memcpy(code, previous, len);
                                code += len;
                                replicated = sii_true;
                            }
                        }
                    }

                    if (repeat_max > 0) {
                        repeat_max -= repeat_min;
                    }
                }

                /* This code is common to both the zero and non-zero minimum cases. If
                the maximum is limited, it replicates the group in a nested fashion,
                remembering the bracket starts on a stack. In the case of a zero minimum,
                the first one was set up above. In all cases the repeat_max now specifies
                the number of additional copies needed. Again, we must remember to
                replicate entries on the forward reference list. */

                if (repeat_max >= 0) {

                    /* In the pre-compile phase, we don't actually do the replication. We
                    just adjust the length as if we had. For each repetition we must add 1
                    to the length for BRAZERO and for all but the last repetition we must
                    add (5 + FPCRE_LINK_SIZE) + (1 + FPCRE_LINK_SIZE) to allow for the nesting that occurs. Do some
                    paranoid checks to avoid integer overflow. */

                    if (bralengthptr != sii_nil && repeat_max > 0) {

                        sii_int delta;

                        if (SII_INT_MAX / (length_prevgroup + 1 + ((5 + FPCRE_LINK_SIZE) + (1 + FPCRE_LINK_SIZE))) <= repeat_max) {
                            *out_errorcodeptr = FRegExp_ERR_C16; /* internal error: code overflow */
                            goto FAILED;
                        }
                        delta = repeat_max * (length_prevgroup + 1 + ((5 + FPCRE_LINK_SIZE) + (1 + FPCRE_LINK_SIZE))) -
                                ((5 + FPCRE_LINK_SIZE) + (1 + FPCRE_LINK_SIZE));   /* Last one doesn't nest */
                        if (FPCRE_OFLOW_MAX - *bralengthptr < delta) {
                            *out_errorcodeptr = FRegExp_ERR_C16; /* internal error: code overflow */
                            goto FAILED;
                        }
                        *bralengthptr += delta;
                    }

                    /* This is compiling for real */

                    else {
                        for (i = repeat_max - 1; i >= 0; i--) {
                            *code++ = (sii_byte)(FPCRE_OP_BRAZERO + repeat_type);

                            /* All but the final copy start a new nesting, maintaining the
                            chain of brackets outstanding. */

                            if (i != 0) {

                                sii_int offset;

                                *code++ = FPCRE_OP_BRA;
                                offset = (bralink == sii_nil) ? 0 : code - bralink;
                                bralink = code;
                                FPCRE_PUTINC(code, 0, offset);
                                FPCRE_PUT2INC(code, 0, prev_bracount);
                                FPCRE_PUT2INC(code, 0, 0); /* still open */
                            }

                            sii_memcpy(code, previous, len);
                            code += len;
                            replicated = sii_true;
                        }
                    }

                    /* Now chain through the pending brackets, and fill in their length
                    fields (which are holding the chain links pro tem). */

                    while (bralink != sii_nil) {

                        sii_int oldlinkoffset;
                        sii_int offset = code - bralink + 1;
                        sii_byte *bra = code - offset;

                        oldlinkoffset = FPCRE_GET(bra, 1);
                        bralink = (oldlinkoffset == 0) ? sii_nil : bralink - oldlinkoffset;
                        *code++ = FPCRE_OP_KET;
                        FPCRE_PUTINC(code, 0, offset);
                        FPCRE_PUT(bra, 1, offset);
                        FPCRE_PUT2(bra, 3 + FPCRE_LINK_SIZE, in_cd->fBraCount);

                        /* Check for overrun  in the pre-compile phase */
                        if (bralengthptr != sii_nil) {
                            if (code > in_cd->fStartWorkspace + FPCRE_COMPILE_WORK_OFLOW) {
                                *out_errorcodeptr = FRegExp_ERR_C19;
                                    /* internal error: overran compiling workspace */
                                goto FAILED;
                            }
                        }
                    }
                }

                /* If the maximum is unlimited, set a repeater in the final copy.
                The correct offset was computed above.

                Then, when we are doing the actual compile phase, check to see whether
                this group is a non-atomic one that could match an empty string. If so,
                convert the initial operator to the S form (e.g. FPCRE_OP_BRA -> FPCRE_OP_SBRA) so
                that runtime checking can be done. [This check is also applied to
                atomic groups at runtime, but in a different way.] */

                else {

                    sii_byte *ketcode = code - ketoffset;
                    sii_byte *bracode = ketcode - FPCRE_GET(ketcode, 1);

                    *ketcode = (sii_byte)(*ketcode + FPCRE_OP_KETRMAX - FPCRE_OP_KET + repeat_type);

                    if (bralengthptr == sii_nil) {

                        sii_byte *scode = bracode;

                        do {
                            if (pcre_could_be_empty_branch(scode, ketcode)) {
                                *bracode += (sii_byte)(FPCRE_OP_SBRA - FPCRE_OP_BRA);
                                break;
                            }
                            scode += FPCRE_GET(scode, 1);
                        } while (*scode == FPCRE_OP_ALT);
                    }
                }

                /* If replicated is sii_true, a first bracket group dose not need the R form.
                So put back for optimization. */

                if (replicated && *previous >= FPCRE_OP_RBRA) {
                    *previous -= (sii_byte)(FPCRE_OP_RBRA - FPCRE_OP_BRA);
                }

                goto END_REPEAT; /* Never possessive_quantifier */
            }

            /* If previous was a assertion group, we treat the repeat count as 0 or 1.
            Because the subject's current position is not advanced before matching the sequel.
            This behavior is same as Firefox, but ECMA-262 3rd dose not say it clearly. */

            else if (prev_opcode == FPCRE_OP_ASSERT || prev_opcode == FPCRE_OP_ASSERT_NOT) {

                /* If the minimum is zero, we just omit the group from the output altogether.
                Othewise we just ignore the repeat count. */

                if (repeat_min == 0) {
                    code = previous;
                }

                goto END_REPEAT; /* Never possessive_quantifier */
            }

            /* Else there's some kind of shambles */

            else {
                *out_errorcodeptr = FRegExp_ERR_C09; /* internal error: unexpected repeat */
                goto FAILED;
            }

            /* If certain optimization tests above succeeded, possessive_quantifier is
            sii_true. There is an special alternative opcode for this. The repeated item
            starts at tempcode, not at previous, which might be the first part of a string
            whose (former) last char we repeated.

            Possessifying an 'exact' quantifier has no effect, so we can ignore it. But
            an 'upto' may follow. We skip over an 'exact' item, and then test the
            length of what remains before proceeding. */

            if (possessive_quantifier) {

                sii_int len;

                if (*tempcode == FPCRE_OP_EXACT || *tempcode == FPCRE_OP_TYPEEXACT || *tempcode == FPCRE_OP_NOTEXACT) {
                    tempcode += cFPCRE_OPLengths[*tempcode];
                }
                len = code - tempcode;
                if (len > 0) {
                    switch (*tempcode) {
                    case FPCRE_OP_STAR:  *tempcode = FPCRE_OP_POSSTAR; break;
                    case FPCRE_OP_PLUS:  *tempcode = FPCRE_OP_POSPLUS; break;
                    case FPCRE_OP_QUERY: *tempcode = FPCRE_OP_POSQUERY; break;
                    case FPCRE_OP_UPTO:  *tempcode = FPCRE_OP_POSUPTO; break;

                    case FPCRE_OP_TYPESTAR:  *tempcode = FPCRE_OP_TYPEPOSSTAR; break;
                    case FPCRE_OP_TYPEPLUS:  *tempcode = FPCRE_OP_TYPEPOSPLUS; break;
                    case FPCRE_OP_TYPEQUERY: *tempcode = FPCRE_OP_TYPEPOSQUERY; break;
                    case FPCRE_OP_TYPEUPTO:  *tempcode = FPCRE_OP_TYPEPOSUPTO; break;

                    case FPCRE_OP_NOTSTAR:  *tempcode = FPCRE_OP_NOTPOSSTAR; break;
                    case FPCRE_OP_NOTPLUS:  *tempcode = FPCRE_OP_NOTPOSPLUS; break;
                    case FPCRE_OP_NOTQUERY: *tempcode = FPCRE_OP_NOTPOSQUERY; break;
                    case FPCRE_OP_NOTUPTO:  *tempcode = FPCRE_OP_NOTPOSUPTO; break;

                    default:
                        *out_errorcodeptr = FRegExp_ERR_C09; /* internal error: unexpected repeat */
                        goto FAILED;
                    }
                }
            }

            /* In all case we no longer have a previous item. */

END_REPEAT:
            previous = sii_nil;
            break;
        }

        /* ===================================================================*/
        /* Handle metasequences introduced by \. For ones like \d, the ESC_ values
        are arranged to be the negation of the corresponding OP_values. For the
        back references, the values are FPCRE_ESC_REF plus the reference number. Only
        back references and those types that consume a character may be repeated.
        We can test for values between FPCRE_ESC_b and FPCRE_ESC_dum1 for the latter; this may
        have to change if any new ones are ever created. */

        case '\\':
            c = pcre_check_escape(&ptr, in_cd, out_errorcodeptr, sii_false);
            if (*out_errorcodeptr != FRegExp_ERR_C00) {
                goto FAILED;
            }

            if (c < 0) {

                /* Back references are handled specially; must disable firstbyte if
                not set to cope with cases like (?=(\w+))\1: which would otherwise set
                ':' later. */

                if (-c >= FPCRE_ESC_REF) {
                    c = -c - FPCRE_ESC_REF;

                    previous = code;
                    *code++ = FPCRE_OP_REF;
                    FPCRE_PUT2INC(code, 0, c);
                    in_cd->fBackRefMap |= (c < 32) ? (1 << c) : 1;
                    if (c > in_cd->fTopBackref) {
                        in_cd->fTopBackref = c;
                    }
                }

                /* For the rest, we can obtain the OP value by negating the escape value. */

                else {
                    previous = (-c > FPCRE_ESC_b && -c < FPCRE_ESC_dum1) ? code : sii_nil;
                    *code++ = (sii_byte)(-c);
                }
                goto END_OF_BIG_LOOP;
            }

            /* We have a data character whose value is in c. We handle it as a data character. */

            goto ONE_CHAR;

        /* ===================================================================*/
        /* Handle a literal character. */

        default:
ONE_CHAR:
            previous = code;
            if (FPCRE_IS_CASELESS(in_cd)) {
                c = (c < 128 ? cFRegExp_ASCIITableUpper[c] : regexp_non_ascii_upper(c));
                *code++ = FPCRE_OP_CHARNC;
            } else {
                *code++ = FPCRE_OP_CHAR;
            }
            FPCRE_BCHAR_PUT_FORWARD(c, code);

            break; /* End of literal character handling */

        } /* End of big switch-case */

END_OF_BIG_LOOP:
        FRegExp_WCHAR_FORWARD(ptr);
    } /* End of big loop */

    /* Control never reaches here by falling through. */

}
/* End of pseudo pcre_compile_branch() */
FAILED:
SUCCEED:

/*===============================================================================*/

        if (*out_errorcodeptr != FRegExp_ERR_C00) {
            *inout_ptrptr = ptr;
            FPCRE_RRETURN;
        }

        /* Reached end of expression, either ')' or end of pattern. In the real
        compile phase, go back through the alternative branches and reverse the chain
        of offsets, with the field in the BRA item now becoming an offset to the
        first alternative. If there are no alternatives, it points to the end of the
        group. The length in the terminating ket is always the length of the whole
        bracketed item. Return leaving the pointer at the terminating char. */

        if (ptr < in_cd->fEndPattern) {
            FRegExp_WCHAR_GET(c, ptr);
        } else {
            c = -1;
        }
        if (c != '|') {
            if (out_lengthptr == sii_nil) {

                sii_int branch_length = code - last_branch;

                do {

                    sii_int prev_length = FPCRE_GET(last_branch, 1);

                    FPCRE_PUT(last_branch, 1, branch_length);
                    branch_length = prev_length;
                    last_branch -= branch_length;
                } while (branch_length > 0);
            }

            /* Fill in the ket */

            *code = FPCRE_OP_KET;
            FPCRE_PUT(code, 1, code - start_bracket);
            code += (1 + FPCRE_LINK_SIZE);

            /* Fill number of last included capturing braket */

            FPCRE_PUT2(start_bracket, 3 + FPCRE_LINK_SIZE, in_cd->fBraCount);

            /* Set values to pass back */

            *inout_codeptr = code;
            *inout_ptrptr = ptr;
            if (out_lengthptr != sii_nil) {
                if (FPCRE_OFLOW_MAX - *out_lengthptr < bralength) {
                    *out_errorcodeptr = FRegExp_ERR_C16; /* internal error: code overflow */
                    FPCRE_RRETURN;
                }
                *out_lengthptr += bralength;
            }
            FPCRE_RRETURN;
        }

        /* Another branch follows. In the pre-compile phase, we can move the code
        pointer back to where it was for the start of the first branch. (That is,
        pretend that each branch is the only one.)

        In the real compile phase, insert an ALT node. Its length field points back
        to the previous branch while the bracket remains open. At the end the chain
        is reversed. It's done like this so that the start of the bracket has a
        zero offset until it is closed, making it possible to detect recursion. */

        if (out_lengthptr != sii_nil) {
            code = *inout_codeptr + 1 + FPCRE_LINK_SIZE;
            bralength += 1 + FPCRE_LINK_SIZE;
        } else {
            *code = FPCRE_OP_ALT;
            FPCRE_PUT(code, 1, code - last_branch);
            last_branch = code;
            code += 1 + FPCRE_LINK_SIZE;
        }

        FRegExp_WCHAR_FORWARD(ptr);
    }
    /* Control never reaches here */
}


/*************************************************
*          Check for anchored expression         *
*************************************************/

/* Try to find out if this is an anchored regular expression. Consider each
alternative branch. If they all start with FPCRE_OP_CIRC, or with a bracket
all of whose alternatives start with FPCRE_OP_CIRC (recurse ad lib), then
it's anchored.

A branch is also implicitly anchored if it starts with .* and DOTALL is set,
because that will try the rest of the pattern at all possible matching points,
so there is no point trying again.... er ....

.... except when the .* appears inside capturing parentheses, and there is a
subsequent back reference to those parentheses. We haven't enough information
to catch that case precisely.

At first, the best we could do was to detect when .* was in capturing brackets
and the highest back reference was greater than or equal to that level.
However, by keeping a bitmap of the first 31 back references, we can catch some
of the more common cases more precisely.

Arguments:
  in_code          points to start of expression (the bracket)
  in_bracketmap    a bitmap of which brackets we are inside while testing; this
                   handles up to substring 31; after that we just have to take
                   the less precise approach
  in_cd            points to the compile data block.

Returns:           sii_true or sii_false
*/

static sii_bool
pcre_is_anchored(sii_byte *in_code, sii_word in_bracketmap, FPCRECompileData *in_cd)
{
    do {

        sii_byte *scode = pcre_first_significant_code(in_code + cFPCRE_OPLengths[*in_code], sii_false);
        sii_int op = *scode;

        /* Non-capturing brackets */

        if (op == FPCRE_OP_BRA || op == FPCRE_OP_RBRA) {
            if (!pcre_is_anchored(scode, in_bracketmap, in_cd)) {
                return sii_false;
            }
        }

        /* Capturing brackets */

        else if (op == FPCRE_OP_CBRA || op == FPCRE_OP_RCBRA) {

            sii_int n = FPCRE_GET2(scode, 1 + FPCRE_LINK_SIZE);
            sii_word new_map = in_bracketmap | ((n < 32) ? (1 << n) : 1);

            if (!pcre_is_anchored(scode, new_map, in_cd)) {
                return sii_false;
            }
        }

        /* Other brackets */

        else if (op == FPCRE_OP_ASSERT) {
            if (!pcre_is_anchored(scode, in_bracketmap, in_cd)) {
                return sii_false;
            }
        }

        /* .* is not anchored unless DOTALL is set and it isn't in brackets that
        are or may be referenced. */

        else if (FPCRE_IS_DOTALL(in_cd) && (op == FPCRE_OP_TYPESTAR || op == FPCRE_OP_TYPEMINSTAR || op == FPCRE_OP_TYPEPOSSTAR)) {
            if (scode[1] != FPCRE_OP_ANY || (in_bracketmap & in_cd->fBackRefMap) != 0) {
                return sii_false;
            }
        }

        /* Check for explicit anchoring */

        else if (FPCRE_IS_MULTILINE(in_cd) || op != FPCRE_OP_CIRC) {
            return sii_false;
        }

        in_code += FPCRE_GET(in_code, 1);
    } while (*in_code == FPCRE_OP_ALT);   /* Loop for each alternative */
    return sii_true;
}


/*****************************
*       Find step stone      *
*****************************/

/* If we can limit the top letter(s) of the pattern to match, we may skip the several
letter(s) of the subject without using the matching engine. We named it "STEP STONE".

Arguments:
  in_code       points to start of expression (the bracket)
  in_bitmap     points to the step stone bitmap (sii_byte * 16)
  in_caseless   sii_true if caseless

Returns:        sii_true or sii_false
*/

static sii_bool
pcre_find_step_stone(sii_byte *in_code, sii_byte *in_bitmap, sii_bool in_caseless)
{
    sii_byte *scode;
    sii_int i, c;

    for (i = 0; i < 16; i++) {
        in_bitmap[i] = 0;
    }

    do {
        scode = in_code + cFPCRE_OPLengths[*in_code];
        switch (*scode) {
        case FPCRE_OP_DIGIT:
            for (i = 0; i < 16; i++) {
                in_bitmap[i] |= cFRegExp_ASCIITableDigitBits[i];
            }
            break;
        case FPCRE_OP_WORDCHAR:
            for (i = 0; i < 16; i++) {
                in_bitmap[i] |= cFRegExp_ASCIITableWordBits[i];
            }
            break;

        case FPCRE_OP_EXACT:
            scode += 2;
            /* Fall through */
        case FPCRE_OP_CHAR:
        case FPCRE_OP_CHARNC:
        case FPCRE_OP_PLUS:
        case FPCRE_OP_MINPLUS:
        case FPCRE_OP_POSPLUS:
            FPCRE_BCHAR_GET(c, scode + 1);
            if (c >= 128) {
                return sii_false;
            }
            FRegExp_SET_BITMAP(in_bitmap, c);
            if (in_caseless) {
                c = cFRegExp_ASCIITableFlip[c];
                FRegExp_SET_BITMAP(in_bitmap, c);
            }
            break;

        case FPCRE_OP_TYPEEXACT:
            scode += 2;
            /* Fall through */
        case FPCRE_OP_TYPEPLUS:
        case FPCRE_OP_TYPEMINPLUS:
        case FPCRE_OP_TYPEPOSPLUS:
            switch (*(scode + 1)) {
            case FPCRE_OP_DIGIT:
                for (i = 0; i < 16; i++) {
                    in_bitmap[i] |= cFRegExp_ASCIITableDigitBits[i];
                }
                break;
            case FPCRE_OP_WORDCHAR:
                for (i = 0; i < 16; i++) {
                    in_bitmap[i] |= cFRegExp_ASCIITableWordBits[i];
                }
                break;
            default:
                return sii_false;
            }
            break;

        case FPCRE_OP_CLASS:
            switch (*(scode + 1 + 16)) {
            case FPCRE_OP_CRSTAR:
            case FPCRE_OP_CRMINSTAR:
            case FPCRE_OP_CRQUERY:
            case FPCRE_OP_CRMINQUERY:
            case FPCRE_OP_CRRANGE:
            case FPCRE_OP_CRMINRANGE:
                return sii_false;
            case FPCRE_OP_CRPLUS:
            case FPCRE_OP_CRMINPLUS:
            default:
                for (i = 0; i < 16; i++) {
                    in_bitmap[i] |= (scode + 1)[i];
                }
                break;
            }
            break;

        default:
            return sii_false;
        }
        in_code = in_code + FPCRE_GET(in_code, 1);
    } while (*in_code == FPCRE_OP_ALT);
    return sii_true;
}


/*************************************************
*        Compile a Regular Expression            *
*************************************************/

/* This function takes a string and returns a pointer to a block of store
holding a compiled version of the expression.

Arguments:
  in_pattern        the regular expression
  in_chars          number of pattern string character
  in_options        various option bits
  out_errorcode     pointer to error code variable
                    can be sii_nil if you don't want a code value
  out_erroroffset   pointer to ptr offset in pattern where error was detected
                    can be sii_nil if you don't want a offset value

Returns:            pointer to the regular expression object, or sii_nil on error,
                    with out_errorcode and erroroffset set

Note:
    A pcre object is *NOT* thread-safe because it includes vector array.
*/

FRegExp *
FPCRE_New(FBag *in_bag, sii_wchar *in_pattern, sii_int in_chars, sii_int in_options, sii_int *out_errorcode, sii_int *out_erroroffset)
{
    FPCRE *re;
    sii_int length = 1;  /* For final END opcode */
    sii_int errorcode = FRegExp_ERR_C00;
    sii_int code_start_offset;
    sii_byte *code;
    sii_byte *codestart;
    sii_wchar *ptr;
    FPCRECompileData compile_block;
    FPCRECompileData *cd = &compile_block;

    /* Set this early so that early errors get offset 0. */

    ptr = in_pattern;

    if (out_errorcode != sii_nil) {
        *out_errorcode = FRegExp_ERR_C00;
    }
    if (out_erroroffset != sii_nil) {
        *out_erroroffset = 0;
    }

    if (in_options & ~FPCRE_PUBLIC_COMPILE_OPTIONS) {
        errorcode = FRegExp_ERR_C20; /* unknown option bit(s) set */
        goto EARLY_ERROR_RETURN;
    }

    cd->fBag = in_bag;

    /* Maximum back reference and backref bitmap. The bitmap records up to 31 back
    references to help in deciding whether (.*) can be treated as anchored or not. */

    cd->fTopBackref = 0;
    cd->fBackRefMap = 0;

    cd->fBraCount = 0;
    cd->fEndPattern = in_pattern + in_chars;
    cd->fOptions = in_options;
    cd->fCompileCallDepth = 0;

    /* Count caputering parenthesis and check that we haven't too many.
    This value is used for recognition of the backreference in pcre_check_escape(). */

    cd->fCaputeringParentheses = pcre_count_caputering_parenthesis(ptr, cd);
    if (cd->fCaputeringParentheses >= FPCRE_COMPILE_LIMIT_BRACKETS) {
        errorcode = FRegExp_ERR_C17; /* hit bracket limit */
        goto EARLY_ERROR_RETURN;
    }

    /* This space is used for "compiling" into during the first phase, when we are
    computing the amount of memory that is needed. Compiled items are thrown away
    as soon as possible, so that a fairly large buffer should be sufficient for
    this purpose. */

    cd->fStartWorkspace = FBag_NewItem(in_bag, FPCRE_COMPILE_WORK_SIZE);
    if (cd->fStartWorkspace == sii_nil) {
        errorcode = FRegExp_ERR_C14; /* failed to get memory */
        goto EARLY_ERROR_RETURN;
    }

    /* Now do the pre-compile. On error, errorcode will be set non-zero, so we
    don't need to look at the result of the function here. */

    code = cd->fStartWorkspace;
    *code = FPCRE_OP_BRA;
    pcre_compile_regex(&code, &ptr, &errorcode, cd, &length);
    FBag_DeleteItem(in_bag, cd->fStartWorkspace);
    if (errorcode != FRegExp_ERR_C00) {
        goto EARLY_ERROR_RETURN;
    }
    FPCRE_DPRINTF(("end pre-compile: length=%d\n", length));

    if (length > FPCRE_MAX_PATTERN_SIZE) {
        errorcode = FRegExp_ERR_C13; /* regular expression is too large */
        goto EARLY_ERROR_RETURN;
    }

    /* Compute the size of data block needed and get it. */

    code_start_offset = sii_sizeof(FPCRE) + cd->fBraCount * sii_sizeof(sii_int) * FPCRE_VECTOR_ITEMS;
    re = FBag_NewItem(in_bag, length + code_start_offset);
    if (!re) {
        errorcode = FRegExp_ERR_C14; /* failed to get memory */
        goto EARLY_ERROR_RETURN;
    }

    /* The end pattern and initial options are already set from the pre-compile phase. */

    cd->fBraCount = 0;

    /* Set up a starting, non-extracting bracket, then compile the expression. On
    error, errorcode will be set non-zero, so we don't need to look at the result
    of the function here. */

    ptr = in_pattern;
    codestart = (sii_byte *)re + code_start_offset;
    code = codestart;
    *code = FPCRE_OP_BRA;
    pcre_compile_regex(&code, &ptr, &errorcode, cd, sii_nil);
    re->fTopBracket = cd->fBraCount;
    re->fTopBackref = cd->fTopBackref;
    re->fOptions = in_options;
    re->fPrivateFlags = 0;
    re->fMatchedLastIndex = -1;
    re->fCodeStartOffset = code_start_offset;

    /* If not reached end of pattern on success, there's an excess bracket. */

    if (errorcode == FRegExp_ERR_C00 && ptr != cd->fEndPattern) {
        errorcode = FRegExp_ERR_C15; /* unmatched parentheses */
    }

    /* Fill in the terminating state and check for disastrous overflow. */

    *code++ = FPCRE_OP_END;

    if (errorcode == FRegExp_ERR_C00 && code - codestart > length) {
        errorcode = FRegExp_ERR_C16; /* internal error: code overflow */
    }

    /* Check for consistency of  backreference and capturing parentheses. */

    if (errorcode == FRegExp_ERR_C00 && re->fTopBackref > re->fTopBracket &&
            cd->fCaputeringParentheses != re->fTopBracket) {
        errorcode = FRegExp_ERR_C12; /* internal error: miscounted caputering parentheses */
    }

    /* Failed to compile, or error while post-processing */

    if (errorcode != FRegExp_ERR_C00) {
        FBag_DeleteItem(in_bag, re);
EARLY_ERROR_RETURN:
        if (out_erroroffset != sii_nil) {
            *out_erroroffset = ptr - in_pattern;
        }
        if (out_errorcode != sii_nil) {
            *out_errorcode = errorcode;
        }
        return sii_nil;
    }

    /* If the anchored option was not passed, set the anchored flag if we can
    determine that the pattern is anchored by virtue of ^ characters or anything
    else (such as starting with .* when DOTALL is set). */

    if (!FPCRE_IS_ANCHORED(re) && pcre_is_anchored(codestart, 0, cd)) {
        re->fOptions |= FRegExp_FLAG_ANCHORED;
    }

    /* Check for using step stone trick, and set the flag if possible. */

    if (pcre_find_step_stone(codestart, re->fStepStoneBitmap, FPCRE_IS_CASELESS(re))) {
        re->fPrivateFlags |= FPCRE_PRIVATE_FLAG_HASSTEPSTONE;
    }

    /* If the root group does not include alternative, can remove the top BRA
    and the end KET for optimization slightly. */

    code = codestart + FPCRE_GET(codestart, 1);
    if (*code != FPCRE_OP_ALT) {
        SII_ASSERT(*codestart == FPCRE_OP_BRA && *code == FPCRE_OP_KET && *(code + (1 + FPCRE_LINK_SIZE)) == FPCRE_OP_END);
        re->fCodeStartOffset += (5 + FPCRE_LINK_SIZE);
        *code = FPCRE_OP_END;
    }

#ifdef SII_CONFIG_DEBUG
#if 0
    SII_DP(("----------------------- pcre.compile --------------------------"));
    SII_DPW(("/%.*w/", in_chars, in_pattern));
    if (FPCRE_IS_CASELESS(re)) SII_DPW(("i"));
    if (FPCRE_IS_MULTILINE(re)) SII_DPW(("m"));
    if (FPCRE_IS_DOTALL(re)) SII_DPW(("s"));
    if (FPCRE_IS_EXTENDED(re)) SII_DPW(("x"));
    if (FPCRE_IS_ANCHORED(re)) SII_DPW(("y"));
    if (re->fPrivateFlags & FPCRE_PRIVATE_FLAG_HASSTEPSTONE) SII_DPW(("  (has step-stone)"));
    SII_DP((""));
    FPCRE_DebugDumpCode(&re->fBase);
#endif
#endif

    re->fBase.fVTable = &cFPCRE_VTable;
    re->fBase.fBag = in_bag;
    return &(re->fBase);
}


/*************************************************
*          Get the number of max offsets         *
*************************************************/

/* This function returns the number of max offsets.

Arguments:
  self_       pointer to the pcre object

Returns:      the number of max offsets
*/

sii_int
FPCRE_MaxOffsets(FRegExp *self_)
{
    FPCRE *re = sii_down_cast(FPCRE *, self_);

    return re->fTopBracket + 1;
}


/*************************************************
*        Free the pcre object                    *
*************************************************/

/* This function free the pcre object allocated by pcre_compile().

Arguments:
  self_       pointer to the pcre object
*/

void
FPCRE_Delete(FRegExp *self_)
{
    FPCRE *re = sii_down_cast(FPCRE *, self_);

    FBag_DeleteItem(re->fBase.fBag, re);
}

#ifdef SII_CONFIG_DEBUG

/*************************************************************************
* Print out the internal form of a compiled regular expression for debug *
*************************************************************************/

static void
pcre_debug_dump_char(sii_int in_c)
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
pcre_debug_dump_class_char(sii_int in_c)
{
    if (in_c == '-') {
        SII_DPW(("\\-"));
    } else if (in_c == ']') {
        SII_DPW(("\\]"));
    } else {
        pcre_debug_dump_char(in_c);
    }
}

static sii_bool
pcre_debug_dump_type(sii_int in_type)
{
    switch (in_type) {
    case FPCRE_OP_NOT_WORD_BOUNDARY:  SII_DPW(("\\B")); break;
    case FPCRE_OP_WORD_BOUNDARY:      SII_DPW(("\\b")); break;
    case FPCRE_OP_NOT_DIGIT:          SII_DPW(("\\D")); break;
    case FPCRE_OP_DIGIT:              SII_DPW(("\\d")); break;
    case FPCRE_OP_NOT_WHITESPACE:     SII_DPW(("\\S")); break;
    case FPCRE_OP_WHITESPACE:         SII_DPW(("\\s")); break;
    case FPCRE_OP_NOT_WORDCHAR:       SII_DPW(("\\W")); break;
    case FPCRE_OP_WORDCHAR:           SII_DPW(("\\w")); break;
    case FPCRE_OP_ANY:                SII_DPW(("Any")); break;
    default:
        SII_DP(("Error! Found unknown type (%d).", in_type));
        return sii_false;
    }
    return sii_true;
}

static void
pcre_debug_dump_class(sii_byte *in_data, sii_bool in_neg)
{
    sii_int i, head, tail;
    sii_bool hit;

    head = tail = -1;
    for (i = 0; i < 128; i++) {
        hit = FRegExp_HIT_BITMAP(in_data, i);
        if (in_neg ? !hit : hit) {
            if (head < 0) {
                head = tail = i;
            } else {
                tail = i;
            }
        } else {
            if (head >= 0) {
                if (head == tail) {
                    pcre_debug_dump_class_char(head);
                } else {
                    pcre_debug_dump_class_char(head);
                    if (tail - head > 1) {
                        SII_DPW(("-"));
                    }
                    pcre_debug_dump_class_char(tail);
                }
                head = tail = -1;
            }
        }
    }
    if (head >= 0) {
        if (head == tail) {
            pcre_debug_dump_class_char(head);
        } else {
            pcre_debug_dump_class_char(head);
            if (tail - head > 1) {
                SII_DPW(("-"));
            }
            pcre_debug_dump_class_char(tail);
        }
        head = tail = -1;
    }
}

static void
pcre_debug_dump_xclass(sii_byte *in_data)
{
    sii_int head, tail, type;

    if (*in_data++ & FPCRE_XCL_FLAG_MAP) {
        pcre_debug_dump_class(in_data, sii_false);
        in_data += 16;
    }

    while ((type = *in_data++) != FPCRE_XCL_TYPE_END) {
        if (type == FPCRE_XCL_TYPE_SINGLE) {
            FPCRE_BCHAR_GET_FORWARD(head, in_data);
            pcre_debug_dump_char(head);
        } else { /* FPCRE_XCL_TYPE_RANGE */
            FPCRE_BCHAR_GET_FORWARD(head, in_data);
            FPCRE_BCHAR_GET_FORWARD(tail, in_data);
            pcre_debug_dump_char(head);
            if (tail - head > 1) {
                SII_DPW(("-"));
            }
            pcre_debug_dump_char(tail);
        }
    }
}

/* This function print out the internal form of a compiled regular expression for debug.

Arguments:
  self_        pointer to the pcre object
*/

sii_bool
FPCRE_DebugDumpCode(FRegExp *self_)
{
    FPCRE *re = sii_down_cast(FPCRE *, self_);
    sii_byte *codestart, *code;
    sii_int op, c, min, max, type, ref, link, len, cur_cbra, last_cbra;

    codestart = (sii_byte *)re + re->fCodeStartOffset;
    code = codestart;

    for (;;) {

        SII_DPW(("% 4d: ", code - codestart));

        op = *code++;
        switch (op) {

        case FPCRE_OP_END:
            SII_DP(("     End"));
            return sii_true;

        case FPCRE_OP_NOT_WORD_BOUNDARY:
        case FPCRE_OP_WORD_BOUNDARY:
        case FPCRE_OP_NOT_DIGIT:
        case FPCRE_OP_DIGIT:
        case FPCRE_OP_NOT_WHITESPACE:
        case FPCRE_OP_WHITESPACE:
        case FPCRE_OP_NOT_WORDCHAR:
        case FPCRE_OP_WORDCHAR:
        case FPCRE_OP_ANY:
            SII_DPW(("     "));
            if (!pcre_debug_dump_type(op)) {
                return sii_false;
            }
            break;

        case FPCRE_OP_CIRC:
            SII_DPW(("     ^"));
            break;
        case FPCRE_OP_DOLL:
            SII_DPW(("     $"));
            break;

        case FPCRE_OP_CHAR:
            SII_DPW(("     "));
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            while (*code == FPCRE_OP_CHAR) {
                code++;
                FPCRE_BCHAR_GET_FORWARD(c, code);
                pcre_debug_dump_char(c);
            }
            break;
        case FPCRE_OP_CHARNC:
            SII_DPW(("  NC "));
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            while (*code == FPCRE_OP_CHARNC) {
                code++;
                FPCRE_BCHAR_GET_FORWARD(c, code);
                pcre_debug_dump_char(c);
            }
            break;
        case FPCRE_OP_NOT:
            SII_DPW(("     [^"));
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]"));
            break;

        case FPCRE_OP_STAR:
            SII_DPW(("     "));
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("*"));
            break;
        case FPCRE_OP_MINSTAR:
            SII_DPW(("     "));
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("*?"));
            break;
        case FPCRE_OP_PLUS:
            SII_DPW(("     "));
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("+"));
            break;
        case FPCRE_OP_MINPLUS:
            SII_DPW(("     "));
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("+?"));
            break;
        case FPCRE_OP_QUERY:
            SII_DPW(("     "));
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("?"));
            break;
        case FPCRE_OP_MINQUERY:
            SII_DPW(("     "));
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("??"));
            break;

        case FPCRE_OP_UPTO:
            SII_DPW(("     "));
            max = FPCRE_GET2(code, 0);
            code += 2;
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("{0,%d}", max));
            break;
        case FPCRE_OP_MINUPTO:
            SII_DPW(("     "));
            max = FPCRE_GET2(code, 0);
            code += 2;
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("{0,%d}?", max));
            break;
        case FPCRE_OP_EXACT:
            SII_DPW(("     "));
            max = FPCRE_GET2(code, 0);
            code += 2;
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("{%d}", max));
            break;

        case FPCRE_OP_POSSTAR:
            SII_DPW(("     "));
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("*+"));
            break;
        case FPCRE_OP_POSPLUS:
            SII_DPW(("     "));
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("++"));
            break;
        case FPCRE_OP_POSQUERY:
            SII_DPW(("     "));
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("?+"));
            break;
        case FPCRE_OP_POSUPTO:
            SII_DPW(("     "));
            max = FPCRE_GET2(code, 0);
            code += 2;
            FPCRE_BCHAR_GET_FORWARD(c, code);
            pcre_debug_dump_char(c);
            SII_DPW(("{0,%d}+", max));
            break;

        case FPCRE_OP_NOTSTAR:
            SII_DPW(("     [^"));
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]*"));
            break;
        case FPCRE_OP_NOTMINSTAR:
            SII_DPW(("     [^"));
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]*?"));
            break;
        case FPCRE_OP_NOTPLUS:
            SII_DPW(("     [^"));
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]+"));
            break;
        case FPCRE_OP_NOTMINPLUS:
            SII_DPW(("     [^"));
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]+?"));
            break;
        case FPCRE_OP_NOTQUERY:
            SII_DPW(("     [^"));
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]?"));
            break;
        case FPCRE_OP_NOTMINQUERY:
            SII_DPW(("     [^"));
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]??"));
            break;

        case FPCRE_OP_NOTUPTO:
            SII_DPW(("     [^"));
            max = FPCRE_GET2(code, 0);
            code += 2;
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]{0,%d}", max));
            break;
        case FPCRE_OP_NOTMINUPTO:
            SII_DPW(("     [^"));
            max = FPCRE_GET2(code, 0);
            code += 2;
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]{0,%d}?", max));
            break;
        case FPCRE_OP_NOTEXACT:
            SII_DPW(("     [^"));
            max = FPCRE_GET2(code, 0);
            code += 2;
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]{%d}", max));
            break;

        case FPCRE_OP_NOTPOSSTAR:
            SII_DPW(("     [^"));
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]*+"));
            break;
        case FPCRE_OP_NOTPOSPLUS:
            SII_DPW(("     [^"));
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]++"));
            break;
        case FPCRE_OP_NOTPOSQUERY:
            SII_DPW(("     [^"));
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]?+"));
            break;
        case FPCRE_OP_NOTPOSUPTO:
            SII_DPW(("     [^"));
            max = FPCRE_GET2(code, 0);
            code += 2;
            c = *code++;
            pcre_debug_dump_char(c);
            SII_DPW(("]{0,%d}+", max));
            break;

        case FPCRE_OP_TYPESTAR:
            SII_DPW(("     "));
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("*"));
            break;
        case FPCRE_OP_TYPEMINSTAR:
            SII_DPW(("     "));
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("*?"));
            break;
        case FPCRE_OP_TYPEPLUS:
            SII_DPW(("     "));
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("+"));
            break;
        case FPCRE_OP_TYPEMINPLUS:
            SII_DPW(("     "));
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("+?"));
            break;
        case FPCRE_OP_TYPEQUERY:
            SII_DPW(("     "));
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("?"));
            break;
        case FPCRE_OP_TYPEMINQUERY:
            SII_DPW(("     "));
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("??"));
            break;

        case FPCRE_OP_TYPEUPTO:
            SII_DPW(("     "));
            max = FPCRE_GET2(code, 0);
            code += 2;
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("{0,%d}", max));
            break;
        case FPCRE_OP_TYPEMINUPTO:
            SII_DPW(("     "));
            max = FPCRE_GET2(code, 0);
            code += 2;
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("{0,%d}?", max));
            break;
        case FPCRE_OP_TYPEEXACT:
            SII_DPW(("     "));
            max = FPCRE_GET2(code, 0);
            code += 2;
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("{%d}", max));
            break;

        case FPCRE_OP_TYPEPOSSTAR:
            SII_DPW(("     "));
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("*+"));
            break;
        case FPCRE_OP_TYPEPOSPLUS:
            SII_DPW(("     "));
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("++"));
            break;
        case FPCRE_OP_TYPEPOSQUERY:
            SII_DPW(("     "));
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("?+"));
            break;
        case FPCRE_OP_TYPEPOSUPTO:
            SII_DPW(("     "));
            max = FPCRE_GET2(code, 0);
            code += 2;
            type = *code++;
            if (!pcre_debug_dump_type(type)) {
                return sii_false;
            }
            SII_DPW(("{0,%d}+", max));
            break;

        case FPCRE_OP_CLASS:
            SII_DPW(("     ["));
            pcre_debug_dump_class(code, sii_false);
            SII_DPW(("]"));
            code += 16;
            goto CLASS_REF_REPEAT;
        case FPCRE_OP_NCLASS:
            SII_DPW((" NEG ["));
            pcre_debug_dump_class(code, sii_true);
            SII_DPW(("]"));
            code += 16;
            goto CLASS_REF_REPEAT;
        case FPCRE_OP_XCLASS:
            if (*(code + 2) & FPCRE_XCL_FLAG_NOT) {
                SII_DPW(("NEGX ["));
            } else {
                SII_DPW(("   X ["));
            }
            pcre_debug_dump_xclass(code + 2);
            SII_DPW(("]"));
            len = FPCRE_GET(code, 0);
            code += len - 1;
            goto CLASS_REF_REPEAT;
        case FPCRE_OP_REF:
            ref = FPCRE_GET2(code, 0);
            code += 2;
            SII_DPW(("     \\%d", ref));
            goto CLASS_REF_REPEAT;

CLASS_REF_REPEAT:
            switch (*code++) {
            case FPCRE_OP_CRSTAR:
                SII_DPW(("*"));
                break;
            case FPCRE_OP_CRMINSTAR:
                SII_DPW(("*?"));
                break;
            case FPCRE_OP_CRPLUS:
                SII_DPW(("+"));
                break;
            case FPCRE_OP_CRMINPLUS:
                SII_DPW(("+?"));
                break;
            case FPCRE_OP_CRQUERY:
                SII_DPW(("?"));
                break;
            case FPCRE_OP_CRMINQUERY:
                SII_DPW(("??"));
                break;
            case FPCRE_OP_CRRANGE:
                min = FPCRE_GET2(code, 0);
                code += 2;
                max = FPCRE_GET2(code, 0);
                code += 2;
                if (max == 0) {
                    SII_DPW(("{%d,}", min));
                } else {
                    SII_DPW(("{%d,%d}", min, max));
                }
                break;
            case FPCRE_OP_CRMINRANGE:
                min = FPCRE_GET2(code, 0);
                code += 2;
                max = FPCRE_GET2(code, 0);
                code += 2;
                if (max == 0) {
                    SII_DPW(("{%d,}?", min));
                } else {
                    SII_DPW(("{%d,%d}?", min, max));
                }
                break;
            default:
                code--; /* It's not class or ref repeat. So put the pointer back. */
                break;
            }
            break;

        case FPCRE_OP_ALT:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            SII_DPW(("% 4d Alt", link));
            break;

        case FPCRE_OP_KET:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            SII_DPW(("% 4d Ket", link));
            break;
        case FPCRE_OP_KETRMAX:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            SII_DPW(("% 4d KetRmax", link));
            break;
        case FPCRE_OP_KETRMIN:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            SII_DPW(("% 4d KetRmin", link));
            break;

        case FPCRE_OP_SKET:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            SII_DPW(("% 4d SKet", link));
            break;
        case FPCRE_OP_SKETRMAX:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            SII_DPW(("% 4d SKetRmax", link));
            break;
        case FPCRE_OP_SKETRMIN:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            SII_DPW(("% 4d SKetRmin", link));
            break;

        case FPCRE_OP_ASSERT:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            cur_cbra = FPCRE_GET2(code, 0);
            code += 2;
            last_cbra = FPCRE_GET2(code, 0);
            code += 2;
            SII_DPW(("% 4d Assert %d - %d", link, cur_cbra, last_cbra));
            break;
        case FPCRE_OP_ASSERT_NOT:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            cur_cbra = FPCRE_GET2(code, 0);
            code += 2;
            last_cbra = FPCRE_GET2(code, 0);
            code += 2;
            SII_DPW(("% 4d AssertNot %d - %d", link, cur_cbra, last_cbra));
            break;

        case FPCRE_OP_BRA:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            cur_cbra = FPCRE_GET2(code, 0);
            code += 2;
            last_cbra = FPCRE_GET2(code, 0);
            code += 2;
            SII_DPW(("% 4d Bra %d - %d", link, cur_cbra, last_cbra));
            break;
        case FPCRE_OP_CBRA:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            cur_cbra = FPCRE_GET2(code, 0);
            code += 2;
            last_cbra = FPCRE_GET2(code, 0);
            code += 2;
            SII_DPW(("% 4d CBra %d - %d", link, cur_cbra, last_cbra));
            break;

        case FPCRE_OP_SBRA:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            cur_cbra = FPCRE_GET2(code, 0);
            code += 2;
            last_cbra = FPCRE_GET2(code, 0);
            code += 2;
            SII_DPW(("% 4d SBra %d - %d", link, cur_cbra, last_cbra));
            break;
        case FPCRE_OP_SCBRA:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            cur_cbra = FPCRE_GET2(code, 0);
            code += 2;
            last_cbra = FPCRE_GET2(code, 0);
            code += 2;
            SII_DPW(("% 4d SCBra %d - %d", link, cur_cbra, last_cbra));
            break;

        case FPCRE_OP_RBRA:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            cur_cbra = FPCRE_GET2(code, 0);
            code += 2;
            last_cbra = FPCRE_GET2(code, 0);
            code += 2;
            SII_DPW(("% 4d RBra %d - %d", link, cur_cbra, last_cbra));
            break;
        case FPCRE_OP_RCBRA:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            cur_cbra = FPCRE_GET2(code, 0);
            code += 2;
            last_cbra = FPCRE_GET2(code, 0);
            code += 2;
            SII_DPW(("% 4d RCBra %d - %d", link, cur_cbra, last_cbra));
            break;
        case FPCRE_OP_RSBRA:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            cur_cbra = FPCRE_GET2(code, 0);
            code += 2;
            last_cbra = FPCRE_GET2(code, 0);
            code += 2;
            SII_DPW(("% 4d RSBra %d - %d", link, cur_cbra, last_cbra));
            break;
        case FPCRE_OP_RSCBRA:
            link = FPCRE_GET(code, 0);
            code += FPCRE_LINK_SIZE;
            cur_cbra = FPCRE_GET2(code, 0);
            code += 2;
            last_cbra = FPCRE_GET2(code, 0);
            code += 2;
            SII_DPW(("% 4d RSCBra %d - %d", link, cur_cbra, last_cbra));
            break;

        case FPCRE_OP_BRAZERO:
            SII_DPW(("     Brazero"));
            break;
        case FPCRE_OP_BRAMINZERO:
            SII_DPW(("     Braminzero"));
            break;

        case FPCRE_OP_FAIL:
            SII_DPW(("     Fail"));
            break;

        default:
            SII_DP(("Error! Found unknown code (%d).", op));
            return sii_false;

        } /* End of big switch */

        SII_DPW(("\n"));

    } /* End of big loop */

    /* Control never reaches here */
}

#endif /* End of SII_CONFIG_DEBUG */
