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


/* This module contains FPCRE_Exec(), the externally visible function that does
pattern matching using an NFA algorithm, trying to mimic Perl as closely as
possible. There are also some static supporting functions. */

#include <sii/regexp.h>
#include "regexp_internal.h"
#include "pcre_config.h"
#include "pcre_internal.h"

/* Non-error returns from the pcre_match() function. Error returns are externally
defined FRegExp_ERR_E_xxx codes, which are all negative. */

#define FPCRE_MATCH_MATCH        1
#define FPCRE_MATCH_NOMATCH      0

/* Min and max values for the common repeats; for the maxima, 0 => infinity */

SII_PRIVATE SII_ROM sii_byte cFPCRE_TableRepMin[] = { 0, 0, 1, 1, 0, 0 };
SII_PRIVATE SII_ROM sii_byte cFPCRE_TableRepMax[] = { 0, 0, 0, 0, 1, 1 };


/*************************************************
*       Match character against an XCLASS        *
*************************************************/

/* This function is called to match a character against an extended class that
might contain values of non-ASCII.

Arguments:
  in_c           the character
  in_data        points to the flag byte of the XCLASS data
  in_caseless    sii_true if caseless

Returns:         sii_true if character matches, else sii_false
*/

static sii_bool
pcre_match_xclass(sii_int in_c, sii_byte *in_data, sii_bool in_caseless)
{
    sii_int t, x, y, uppercase;
    sii_bool negated = (sii_bool)(*in_data & FPCRE_XCL_FLAG_NOT);

    t = *in_data++;

    /* Character values < 128 are matched against a bitmap, if one is present. */

    if (in_c < 128) {
        if ((t & FPCRE_XCL_FLAG_MAP) && FRegExp_HIT_BITMAP(in_data, in_c)) {
            return (sii_bool)!negated;   /* char matched */
        }
        return negated;   /* char did not match */
    }

    /* First skip the bit map if present. Then match against large chars or
    ranges that end with a large char. */

    if (t & FPCRE_XCL_FLAG_MAP) {
        in_data += 16;
    }
    if (in_caseless) {
        uppercase = regexp_non_ascii_upper(in_c);
        while ((t = *in_data++) != FPCRE_XCL_TYPE_END) {
            if (t == FPCRE_XCL_TYPE_SINGLE) {
                FPCRE_BCHAR_GET_FORWARD(x, in_data);
                if (in_c == x || uppercase == x) {
                    return (sii_bool)!negated;
                }
            } else if (t == FPCRE_XCL_TYPE_RANGE) {
                FPCRE_BCHAR_GET_FORWARD(x, in_data);
                FPCRE_BCHAR_GET_FORWARD(y, in_data);
                if ((in_c >= x && in_c <= y) || (uppercase >= x && uppercase <= y)) {
                    return (sii_bool)!negated;
                }
            }
        }
    } else {
        while ((t = *in_data++) != FPCRE_XCL_TYPE_END) {
            if (t == FPCRE_XCL_TYPE_SINGLE) {
                FPCRE_BCHAR_GET_FORWARD(x, in_data);
                if (in_c == x) {
                    return (sii_bool)!negated;
                }
            } else if (t == FPCRE_XCL_TYPE_RANGE) {
                FPCRE_BCHAR_GET_FORWARD(x, in_data);
                FPCRE_BCHAR_GET_FORWARD(y, in_data);
                if (in_c >= x && in_c <= y) {
                    return (sii_bool)!negated;
                }
            }
        }
    }
    return negated;   /* char did not match */
}


/*************************************************
*          Match a back-reference                *
*************************************************/

/* If a back reference hasn't been set, the length that is passed is greater
than the number of characters left in the string, so the match fails.

Arguments:
  in_offset      index into the offset vector
  in_eptr        points into the subject
  in_length      length to be matched
  in_md          points to match data block

Returns:         sii_true if matched
*/

static sii_bool
pcre_match_ref(sii_int in_offset, sii_wchar *in_eptr, sii_int in_length, FPCREMatchData *in_md)
{
    sii_int c, dc;
    sii_wchar *p = in_md->fStartSubject + in_md->fOffsetVector[in_offset];

    /* Always fail if not enough characters left */

    if (in_length > in_md->fEndSubject - in_eptr) {
        return sii_false;
    }

    /* Separate the caselesss case for speed */

    if (FPCRE_IS_CASELESS(in_md)) {
        while (in_length-- > 0) {
            FRegExp_WCHAR_GET_FORWARD(c, p);
            FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
            if (c != dc) {
                if (c < 128) {
                    if (dc >= 128 || cFRegExp_ASCIITableUpper[c] != cFRegExp_ASCIITableUpper[dc]) {
                        return sii_false;
                    }
                } else {
                    if (dc < 128 || regexp_non_ascii_upper(c) != regexp_non_ascii_upper(dc)) {
                        return sii_false;
                    }
                }
            }
        }
    } else {
        while (in_length-- > 0) {
            FRegExp_WCHAR_GET_FORWARD(c, p);
            FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
            if (c != dc) {
                return sii_false;
            }
        }
    }
    return sii_true;
}


/*****************************************
*       Reset captured states            *
*****************************************/

/* Reset captured state of included capturing brackets.

Arguments:
  in_ecode       pointer to bracket in compiled code
  in_md          pointer to match data block
*/

static void
pcre_reset_captured_states(sii_byte *in_ecode, FPCREMatchData *in_md)
{
    sii_int m, n;

    m = (FPCRE_GET2(in_ecode, 1 + FPCRE_LINK_SIZE) + 1) * FPCRE_VECTOR_ITEMS;
    n = FPCRE_GET2(in_ecode, 3 + FPCRE_LINK_SIZE) * FPCRE_VECTOR_ITEMS;
    while (m <= n) {
        in_md->fOffsetVector[m + 3] = 0;
        m += FPCRE_VECTOR_ITEMS;
    }
}


/*****************************************
*       Check captured states            *
*****************************************/

/* If captured state of included capturing brackets is not captured,
unset the offset vector.

Arguments:
  in_ecode       pointer to bracket in compiled code
  in_md          pointer to match data block
*/

static void
pcre_check_captured_states(sii_byte *in_ecode, FPCREMatchData *in_md)
{
    sii_int m, n;

    m = (FPCRE_GET2(in_ecode, 1 + FPCRE_LINK_SIZE) + 1) * FPCRE_VECTOR_ITEMS;
    n = FPCRE_GET2(in_ecode, 3 + FPCRE_LINK_SIZE) * FPCRE_VECTOR_ITEMS;
    while (m <= n) {
        if (in_md->fOffsetVector[m + 3] == 0) {
            in_md->fOffsetVector[m + 0] = -1;
        }
        m += FPCRE_VECTOR_ITEMS;
    }
}


/*****************************************
*       Unset offset vectors             *
*****************************************/

/* Unset offset vector of included capturing brackets.

Arguments:
  in_ecode       pointer to bracket in compiled code
  in_md          pointer to match data block
*/

static void
pcre_unset_offset_vectors(sii_byte *in_ecode, FPCREMatchData *in_md)
{
    sii_int m, n;

    m = (FPCRE_GET2(in_ecode, 1 + FPCRE_LINK_SIZE) + 1) * FPCRE_VECTOR_ITEMS;
    n = FPCRE_GET2(in_ecode, 3 + FPCRE_LINK_SIZE) * FPCRE_VECTOR_ITEMS;
    while (m <= n) {
        in_md->fOffsetVector[m + 0] = -1;
        m += FPCRE_VECTOR_ITEMS;
    }
}


/***************************************************************************
****************************************************************************
                   RECURSION IN THE pcre_match() FUNCTION

The pcre_match() function is highly recursive, though not every recursive call
increases the recursive depth. Nevertheless, some regular expressions can cause
it to recurse to a great depth. I was writing for Unix, so I just let it call
itself recursively. This uses the stack for saving everything that has to be
saved for a recursive call. On Unix, the stack can be large, and this works
fine.

It turns out that on some non-Unix-like systems there are problems with
programs that use a lot of stack. (This despite the fact that every last chip
has oodles of memory these days, and techniques for extending the stack have
been known for decades.) So....

There is a fudge. restricted by the value of MATCH_MAX_REAL_RECURSE. The
recursive call greater than this value uses the heap stack that obtained from
alloc() instead of the real stack. The following macros and functions
are used to achieve this so that the actual code doesn't look very different
to what it always used to.

The original heap-recursive code used longjmp(). However, it seems that this
can be very slow on some operating systems. Following a suggestion from Stan
Switzer, the use of longjmp() has been abolished, at the cost of having to
provide a unique number for each call to FPCRE_RMATCH. There is no way of generating
a sequence of numbers at compile time in C. I have given them names, to make
them stand out more clearly.

Crude tests on x86 Linux show a small speedup of around 5-8%. However, on
FreeBSD, avoiding longjmp() more than halves the time taken to run the standard
tests. Furthermore, not using longjmp() means that local dynamic variables
don't have indeterminate values; this has meant that the frame size can be
reduced because the result can be "passed back" by straight setting of the
variable instead of being passed in the frame.
****************************************************************************
***************************************************************************/

/* Numbers for FPCRE_RMATCH() calls. When this list is changed, the code at RJUMPBACK
below must be updated in sync.  */

enum {
    FPCRE_RM1=1,  FPCRE_RM2,  FPCRE_RM3,  FPCRE_RM4,  FPCRE_RM5,  FPCRE_RM6,  FPCRE_RM7,  FPCRE_RM8,  FPCRE_RM9, FPCRE_RM10,
    FPCRE_RM11,  FPCRE_RM12, FPCRE_RM13, FPCRE_RM14, FPCRE_RM15, FPCRE_RM16, FPCRE_RM17, FPCRE_RM18, FPCRE_RM19, FPCRE_RM20,
    FPCRE_RM21,  FPCRE_RM22, FPCRE_RM23, FPCRE_RM24, FPCRE_RM25, FPCRE_RM26
};


/* Number of FPCREHeapStackItem to acquire from alloc() at a time. It assumes that alloc(4096) is the smallest overhead. */

#define FPCRE_HEAP_STACK_PAGE_ITEMS ((4096 - sii_sizeof(FPCREHeapStackPage *)) / sii_sizeof(FPCREHeapStackItem))

/* Structures for related heap stack. */

typedef struct FPCREHeapStackItem_ FPCREHeapStackItem;
struct FPCREHeapStackItem_ {
    sii_int Xwhere;
    /* Function arguments that may change */
    sii_wchar *Xin_eptr;
    sii_byte *Xin_ecode;
    sii_int Xin_offset_top;
    FPCRESubjectPtrBlock *Xin_eptrb;
    sii_bool Xin_cbegroup;
    /* Function local variables */
    sii_int Xi;
    sii_int Xc;
    sii_byte *Xpc;
    sii_wchar *Xps;
    sii_int Xlength;
    sii_int Xmax;
    sii_int Xmin;
    sii_int Xoffset0;
    sii_int Xoffset1;
    sii_int Xoffset2;
    sii_int Xoffset3;
    FPCRESubjectPtrBlock Xnewptrb;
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

/* The "rw" argument of FPCRE_RMATCH isn't actually used at the time of real stack.
The "rd" argument of FPCRE_RMATCH isn't actually used at the time of heap stack. It's
the md argument of pcre_match(), which never changes. */

#define FPCRE_RMATCH(ra, rb, rc, rd, re, rf, rw) \
{\
    /* Check that we haven't called pcre_match() too many times. */\
    if (++in_md->fMatchCallCount > FPCRE_MATCH_LIMIT_COUNT) {\
        rrc = FRegExp_ERR_E_MATCHLIMIT;\
        goto rw##_L;\
    }\
    if (++in_md->fMatchCallDepth <= FPCRE_MATCH_MAX_REAL_RECURSE + 1) {\
        rrc = pcre_match((ra), (rb), (rc), (rd), (re), (rf));\
    } else {\
        FPCREHeapStackItem *item;\
        /* Check that we haven't exceeded the recursive call limit. */\
        if (in_md->fMatchCallDepth > FPCRE_MATCH_LIMIT_RECURSION + 1) {\
            in_md->fMatchCallDepth--;\
            rrc = FRegExp_ERR_E_RECURSIONLIMIT;\
            goto rw##_L;\
        }\
        FPCREHeapStack_ALLOC(&stack, in_md->fBag, item);\
        if (item == sii_nil) {\
            in_md->fMatchCallDepth--;\
            rrc = FRegExp_ERR_E_NOMEMORY;\
            goto rw##_L;\
        }\
        item->Xwhere = (rw);\
        /* Function arguments that may change */\
        item->Xin_eptr = in_eptr;\
        item->Xin_ecode = in_ecode;\
        item->Xin_offset_top = in_offset_top;\
        item->Xin_eptrb = in_eptrb;\
        item->Xin_cbegroup = in_cbegroup;\
        in_eptr = (ra);\
        in_ecode = (rb);\
        in_offset_top = (rc);\
        in_eptrb = (re);\
        in_cbegroup = (rf);\
        goto RECURSE_JUMP;\
    }\
rw##_L:;\
}

#define FPCRE_RRETURN(ra) \
{\
    in_md->fMatchCallDepth--;\
    if (stack.fCurItem == sii_nil) {\
        return (ra);\
    }\
    rrc = (ra);\
    goto RECURSE_BACK;\
}

#define  RJUMPBACK \
RECURSE_JUMP:\
{\
    FPCREHeapStackItem *item = stack.fCurItem;\
    /* Function local variables */\
    item->Xi = xi;\
    item->Xc = xc;\
    item->Xpc = xpc;\
    item->Xps = xps;\
    item->Xlength = xlength;\
    item->Xmax = xmax;\
    item->Xmin = xmin;\
    item->Xoffset0 = xoffset0;\
    item->Xoffset1 = xoffset1;\
    item->Xoffset2 = xoffset2;\
    item->Xoffset3 = xoffset3;\
    item->Xnewptrb.fPrev = xnewptrb.fPrev;\
    item->Xnewptrb.fSavedSubjectPtr = xnewptrb.fSavedSubjectPtr;\
    goto HEAP_RECURSE;\
}\
RECURSE_BACK:\
{\
    FPCREHeapStackItem *item = stack.fCurItem;\
    sii_int where = item->Xwhere;\
    /* Function arguments that may change */\
    in_eptr = item->Xin_eptr;\
    in_ecode = item->Xin_ecode;\
    in_offset_top = item->Xin_offset_top;\
    in_eptrb = item->Xin_eptrb;\
    in_cbegroup = item->Xin_cbegroup;\
    /* Function local variables */\
    xi = item->Xi;\
    xc = item->Xc;\
    xpc = item->Xpc;\
    xps = item->Xps;\
    xlength = item->Xlength;\
    xmax = item->Xmax;\
    xmin = item->Xmin;\
    xoffset0 = item->Xoffset0;\
    xoffset1 = item->Xoffset1;\
    xoffset2 = item->Xoffset2;\
    xoffset3 = item->Xoffset3;\
    xnewptrb.fPrev = item->Xnewptrb.fPrev;\
    xnewptrb.fSavedSubjectPtr = item->Xnewptrb.fSavedSubjectPtr;\
    FPCREHeapStack_DEALLOC(&stack, in_md->fBag);\
    switch (where) {\
    case  FPCRE_RM1: goto  FPCRE_RM1_L;\
    case  FPCRE_RM2: goto  FPCRE_RM2_L;\
    case  FPCRE_RM3: goto  FPCRE_RM3_L;\
    case  FPCRE_RM4: goto  FPCRE_RM4_L;\
    case  FPCRE_RM5: goto  FPCRE_RM5_L;\
    case  FPCRE_RM6: goto  FPCRE_RM6_L;\
    case  FPCRE_RM7: goto  FPCRE_RM7_L;\
    case  FPCRE_RM8: goto  FPCRE_RM8_L;\
    case  FPCRE_RM9: goto  FPCRE_RM9_L;\
    case FPCRE_RM10: goto FPCRE_RM10_L;\
    case FPCRE_RM11: goto FPCRE_RM11_L;\
    case FPCRE_RM12: goto FPCRE_RM12_L;\
    case FPCRE_RM13: goto FPCRE_RM13_L;\
    case FPCRE_RM14: goto FPCRE_RM14_L;\
    case FPCRE_RM15: goto FPCRE_RM15_L;\
    case FPCRE_RM16: goto FPCRE_RM16_L;\
    case FPCRE_RM17: goto FPCRE_RM17_L;\
    case FPCRE_RM18: goto FPCRE_RM18_L;\
    case FPCRE_RM19: goto FPCRE_RM19_L;\
    case FPCRE_RM20: goto FPCRE_RM20_L;\
    case FPCRE_RM21: goto FPCRE_RM21_L;\
    case FPCRE_RM22: goto FPCRE_RM22_L;\
    case FPCRE_RM23: goto FPCRE_RM23_L;\
    case FPCRE_RM24: goto FPCRE_RM24_L;\
    case FPCRE_RM25: goto FPCRE_RM25_L;\
    case FPCRE_RM26: goto FPCRE_RM26_L;\
    default:\
        FPCRE_DPRINTF(("jump error in pcre match: label %d non-existent\n", where));\
        return FRegExp_ERR_E_INTERNAL;\
    }\
}

/***************************************************************************
***************************************************************************/

/*************************************************
*         Match from current position            *
*************************************************/

/* This function is called recursively in many circumstances. Whenever it
returns a negative (error) response, the outer incarnation must also return the
same response.

Performance note: It might be tempting to extract commonly used fields from the
md structure (e.g. fEndSubject) into individual variables to improve
performance. Tests using gcc on a SPARC disproved this; in the first case, it
made performance worse.

Arguments:
   in_eptr        pointer to current character in subject
   in_ecode       pointer to current position in compiled code
   in_offset_top  current top pointer
   in_md          pointer to "static" info for the match
   in_eptrb       pointer to chain of blocks containing eptr at start of
                   brackets - for testing for empty matches
   in_cbegroup    this is the start of an unlimited repeat
                   group that can match an empty string

Returns:          FPCRE_MATCH_MATCH if matched            )  these values are >= 0
                  FPCRE_MATCH_NOMATCH if failed to match  )
                  a negative FRegExp_ERR_E_xxx value if aborted by an error condition
                  (e.g. stopped by repeated call or recursion limit)
*/

static sii_int
pcre_match(sii_wchar *in_eptr, sii_byte *in_ecode, sii_int in_offset_top, FPCREMatchData *in_md,
        FPCRESubjectPtrBlock *in_eptrb, sii_bool in_cbegroup)
{
    sii_int  rrc;                      /* Returns from recursive calls */

    FPCREHeapStack stack = {sii_nil, sii_nil}; /* Mark that a heap stack is not yet used for */

    /* Many of these variables are used only in small blocks of the code. My normal
    style of coding would have declared them within each of those blocks. However,
    in order to accommodate the version of this code that uses an external "stack"
    implemented on the heap, it is easier to declare them all here, so the declarations
    can be cut out in a block. The only declarations within blocks below are for
    variables that do not have to be preserved over a recursive call to FPCRE_RMATCH(). */

    sii_int xi;
    sii_int xc;
    sii_byte *xpc;
    sii_wchar *xps;
    sii_int xlength;
    sii_int xmax;
    sii_int xmin;
    sii_int xoffset0;
    sii_int xoffset1;
    sii_int xoffset2;
    sii_int xoffset3;
    FPCRESubjectPtrBlock xnewptrb;

#ifdef SII_CONFIG_DEBUG
    if (in_md->fMatchCallDepth > FPCRE_MATCH_MAX_REAL_RECURSE) {

        /* to please Run-Time Checker (detection of using uninitialized variables) */

        SII_ASSERT(in_md->fMatchCallDepth == FPCRE_MATCH_MAX_REAL_RECURSE + 1);
        xi = 0;
        xc = -1;
        xpc = sii_nil;
        xps = sii_nil;
        xlength = 0;
        xmax = 0;
        xmin = 0;
        xoffset0 = 0;
        xoffset1 = 0;
        xoffset2 = 0;
        xoffset3 = 0;
        xnewptrb.fPrev = sii_nil;
        xnewptrb.fSavedSubjectPtr = sii_nil;
    }
#endif

    /* This is where control jumps back to to effect "recursion" */

HEAP_RECURSE:

    /* This label is used for tail recursion, in order to reduce the amount of
    stack that is used. Thanks to Ian Taylor for noticing this possibility and
    sending the original patch. */

TAIL_RECURSE:

    /* OK, now we can get on with the real code of the function. Recursive calls
    are specified by the macro FPCRE_RMATCH and FPCRE_RRETURN is used to return. However,
    FPCRE_RMATCH isn't like a function call because it's quite a complicated macro.
    It has to be used in one particular way. */

    FPCRE_DPRINTF(("MATCH : count=%d, depth=%d\n", in_md->fMatchCallCount, in_md->fMatchCallDepth));

    /* At the start of a group with an unlimited repeat that may match an empty
    string, the in_cbegroup is set. When this is the case, add the current
    subject pointer to the chain of such remembered pointers, to be checked when we
    hit the closing ket, in order to break infinite loops that match no characters.
    When pcre_match() is called in other circumstances, don't add to the chain. The
    in_cbegroup must NOT be used with tail recursion, because the memory
    block that is used is on the stack, so a new one may be required for each
    pcre_match(). */

    if (in_cbegroup) {
        xnewptrb.fSavedSubjectPtr = in_eptr;
        xnewptrb.fPrev = in_eptrb;
        in_eptrb = &xnewptrb;
    }

    /* Now start processing the opcodes. */

    for (;;) {

        sii_int op, dc;
        sii_bool minimize, possessive; /* Quantifier options */
        sii_bool prev_is_word, cur_is_word;

        minimize = possessive = sii_false;
        op = *in_ecode;

        switch(op) {
        case FPCRE_OP_FAIL:
            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);

        /* Handle a capturing bracket. Save the current subject position in the working
        slot at the top of the vector. We mustn't change the current values of the data
        slot, because they may be set from a previous iteration of this group, and be
        referred to by a reference inside the group.

        If the bracket fails to match, we need to restore this value and also the
        values of the final offsets, in case they were set by a previous iteration
        of the same bracket. */

        case FPCRE_OP_RCBRA:
        case FPCRE_OP_RSCBRA:

            /* Reset captured state of included capturing brackets. This processing
            is necessary to satisfy ECMA-262 3rd 15.10.2.5 Term, RepeatMatcher step4. */

            pcre_reset_captured_states(in_ecode, in_md);
            goto CAPTURING_BRACKET;

        case FPCRE_OP_CBRA:
        case FPCRE_OP_SCBRA:

CAPTURING_BRACKET:
            xc = FPCRE_GET2(in_ecode, 1 + FPCRE_LINK_SIZE) * FPCRE_VECTOR_ITEMS;
            xoffset0 = in_md->fOffsetVector[xc + 0];
            xoffset1 = in_md->fOffsetVector[xc + 1];
            xoffset2 = in_md->fOffsetVector[xc + 2];
            xoffset3 = in_md->fOffsetVector[xc + 3];
            FPCRE_DPRINTF(("saving %d %d %d %d\n", xoffset0, xoffset1, xoffset2, xoffset3));
            in_md->fOffsetVector[xc + 2] = in_eptr - in_md->fStartSubject;
            in_cbegroup = (sii_bool)(op == FPCRE_OP_SCBRA || op == FPCRE_OP_RSCBRA);
            do {
                FPCRE_RMATCH(in_eptr, in_ecode + cFPCRE_OPLengths[*in_ecode], in_offset_top, in_md, in_eptrb, in_cbegroup, FPCRE_RM1);
                if (rrc != FPCRE_MATCH_NOMATCH) {
                    FPCRE_RRETURN(rrc);
                }
                in_ecode += FPCRE_GET(in_ecode, 1);
            } while (*in_ecode == FPCRE_OP_ALT);
            FPCRE_DPRINTF(("bracket %d failed\n", xc / FPCRE_VECTOR_ITEMS));
            in_md->fOffsetVector[xc + 0] = xoffset0;
            in_md->fOffsetVector[xc + 1] = xoffset1;
            in_md->fOffsetVector[xc + 2] = xoffset2;
            in_md->fOffsetVector[xc + 3] = xoffset3;
            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);

        /* Non-capturing bracket. Loop for all the alternatives. When we get to the
        final alternative within the brackets, we would return the result of a
        recursive call to pcre_match() whatever happened. We can reduce stack usage by
        turning this into a tail recursion, except in the case when in_cbegroup
        is set.*/

        case FPCRE_OP_RBRA:

            /* Reset captured state of included capturing brackets. This processing
            is necessary to satisfy ECMA-262 3rd 15.10.2.5 Term, RepeatMatcher step4. */

            pcre_reset_captured_states(in_ecode, in_md);

            /* fall through */

        case FPCRE_OP_BRA:
            FPCRE_DPRINTF(("start non-capturing bracket, not possibly empty group\n"));
            in_cbegroup = sii_false;
            for (;;) {
                xpc = in_ecode + FPCRE_GET(in_ecode, 1);

                /* Final alternative */

                if (*xpc != FPCRE_OP_ALT) {
                    in_ecode += cFPCRE_OPLengths[*in_ecode];
                    FPCRE_DPRINTF(("bracket 0 tail recursion\n"));
                    /* Check that we haven't called pcre_match() too many times. */
                    if (++in_md->fMatchCallCount > FPCRE_MATCH_LIMIT_COUNT) {
                        FPCRE_RRETURN(FRegExp_ERR_E_MATCHLIMIT);
                    }
                    goto TAIL_RECURSE;
                }

                /* For non-final alternatives, continue the loop for a NOMATCH result;
                otherwise return. */

                FPCRE_RMATCH(in_eptr, in_ecode + cFPCRE_OPLengths[*in_ecode], in_offset_top, in_md, in_eptrb, in_cbegroup, FPCRE_RM2);
                if (rrc != FPCRE_MATCH_NOMATCH) {
                    FPCRE_RRETURN(rrc);
                }
                in_ecode = xpc;
            }
            /* Control never reaches here. */

        case FPCRE_OP_RSBRA:

            /* Reset captured state of included capturing brackets. This processing
            is necessary to satisfy ECMA-262 3rd 15.10.2.5 Term, RepeatMatcher step4. */

            pcre_reset_captured_states(in_ecode, in_md);

            /* fall through */

        case FPCRE_OP_SBRA:
            FPCRE_DPRINTF(("start non-capturing bracket, possibly empty group\n"));
            in_cbegroup = sii_true;
            for (;;) {
                xpc = in_ecode + FPCRE_GET(in_ecode, 1);

                /* Final alternative */

                if (*xpc != FPCRE_OP_ALT) {
                    FPCRE_RMATCH(in_eptr, in_ecode + cFPCRE_OPLengths[*in_ecode], in_offset_top, in_md, in_eptrb, in_cbegroup, FPCRE_RM3);
                    FPCRE_RRETURN(rrc);
                }

                /* For non-final alternatives, continue the loop for a NOMATCH result;
                otherwise return. */

                FPCRE_RMATCH(in_eptr, in_ecode + cFPCRE_OPLengths[*in_ecode], in_offset_top, in_md, in_eptrb, in_cbegroup, FPCRE_RM4);
                if (rrc != FPCRE_MATCH_NOMATCH) {
                    FPCRE_RRETURN(rrc);
                }
                in_ecode = xpc;
            }
            /* Control never reaches here. */

        /* End of the pattern, either real or forced. */

        case FPCRE_OP_END:
            in_md->fEndMatchPtr = in_eptr;           /* Record where we ended */
            in_md->fEndOffsetTop = in_offset_top;    /* and how many extracts were taken */
            FPCRE_RRETURN(FPCRE_MATCH_MATCH);

        /* Assertion brackets. Check the alternative branches in turn - the
        matching won't pass the KET for an assertion. If any one branch matches,
        the assertion is true. */

        case FPCRE_OP_ASSERT:
            do {
                FPCRE_RMATCH(in_eptr, in_ecode + cFPCRE_OPLengths[*in_ecode], in_offset_top, in_md, sii_nil, sii_false, FPCRE_RM5);
                if (rrc == FPCRE_MATCH_MATCH) {
                    break;
                }
                if (rrc != FPCRE_MATCH_NOMATCH) {
                    FPCRE_RRETURN(rrc);
                }
                in_ecode += FPCRE_GET(in_ecode, 1);
            } while (*in_ecode == FPCRE_OP_ALT);
            if (*in_ecode == FPCRE_OP_KET || *in_ecode == FPCRE_OP_SKET) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }

            /* Continue from after the assertion, updating the offsets high water
            mark, since extracts may have been taken during the assertion. */

            do {
                in_ecode += FPCRE_GET(in_ecode, 1);
            } while (*in_ecode == FPCRE_OP_ALT);
            in_ecode += (1 + FPCRE_LINK_SIZE);
            in_offset_top = in_md->fEndOffsetTop;
            continue;

        /* Negative assertion: all branches must fail to match */

        case FPCRE_OP_ASSERT_NOT:

            /* When exit negative assertion group, unset offset vector of included capturing brackets.
            This processing is necessary to satisfy ECMA-262 3rd 15.10.2.8 Atom, Informative comments. */

            xpc = in_ecode;
            do {
                FPCRE_RMATCH(in_eptr, in_ecode + cFPCRE_OPLengths[*in_ecode], in_offset_top, in_md, sii_nil, sii_false, FPCRE_RM6);
                if (rrc == FPCRE_MATCH_MATCH) {
                    pcre_unset_offset_vectors(xpc, in_md);
                    FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                }
                if (rrc != FPCRE_MATCH_NOMATCH) {
                    pcre_unset_offset_vectors(xpc, in_md);
                    FPCRE_RRETURN(rrc);
                }
                in_ecode += FPCRE_GET(in_ecode, 1);
            } while (*in_ecode == FPCRE_OP_ALT);
            in_ecode += (1 + FPCRE_LINK_SIZE);
            pcre_unset_offset_vectors(xpc, in_md);
            continue;

        /* An alternation is the end of a branch; scan along to find the end of the
        bracketed group and go to there. */

        case FPCRE_OP_ALT:
            do {
                in_ecode += FPCRE_GET(in_ecode, 1);
            } while (*in_ecode == FPCRE_OP_ALT);
            break;

        /* BRAZERO and BRAMINZERO occur just before a bracket group, indicating
        that it may occur zero times. It may repeat infinitely, or not at all -
        i.e. it could be ()* or ()? in the pattern. Brackets with fixed upper
        repeat limits are compiled as a number of copies, with the optional ones
        preceded by BRAZERO or BRAMINZERO. */

        case FPCRE_OP_BRAZERO:
            xpc = in_ecode + 1;
            FPCRE_RMATCH(in_eptr, xpc, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM7);
            if (rrc != FPCRE_MATCH_NOMATCH) {
                FPCRE_RRETURN(rrc);
            }
            do {
                xpc += FPCRE_GET(xpc, 1);
            } while (*xpc == FPCRE_OP_ALT);
            in_ecode = xpc + (1 + FPCRE_LINK_SIZE);
            break;

        case FPCRE_OP_BRAMINZERO:
            xpc = in_ecode + 1;
            do {
                xpc += FPCRE_GET(xpc, 1);
            } while (*xpc == FPCRE_OP_ALT);
            FPCRE_RMATCH(in_eptr, xpc + (1 + FPCRE_LINK_SIZE), in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM8);
            if (rrc != FPCRE_MATCH_NOMATCH) {
                FPCRE_RRETURN(rrc);
            }
            in_ecode++;
            break;

        /* End of a group, repeated or non-repeating. */

        case FPCRE_OP_KET:
        case FPCRE_OP_KETRMIN:
        case FPCRE_OP_KETRMAX:
        case FPCRE_OP_SKET:
        case FPCRE_OP_SKETRMIN:
        case FPCRE_OP_SKETRMAX:
            xpc = in_ecode - FPCRE_GET(in_ecode, 1);

            /* If this is R form, check captured state of included capturing brackets.
            This processing is necessary to satisfy ECMA-262 3rd 15.10.2.5 Term, RepeatMatcher step4. */

            if (*xpc >= FPCRE_OP_RBRA) {
                pcre_check_captured_states(xpc, in_md);
            }

            /* If this was a group that remembered the subject start, in order to break
            infinite repeats of empty string matches, retrieve the subject start from
            the chain. Otherwise, set it sii_nil. */

            if (*xpc == FPCRE_OP_SBRA || *xpc == FPCRE_OP_SCBRA || *xpc == FPCRE_OP_RSBRA || *xpc == FPCRE_OP_RSCBRA) {
                xps = in_eptrb->fSavedSubjectPtr;   /* Value at start of group */
                in_eptrb = in_eptrb->fPrev;        /* Backup to previous group */
            } else {
                xps = sii_nil;
            }

            /* If we are at the end of an assertion group, stop matching and return
            FPCRE_MATCH_MATCH, but record the current high water mark for use by positive
            assertions. */

            if (*xpc == FPCRE_OP_ASSERT || *xpc == FPCRE_OP_ASSERT_NOT) {
                in_md->fEndMatchPtr = in_eptr;
                in_md->fEndOffsetTop = in_offset_top;
                FPCRE_RRETURN(FPCRE_MATCH_MATCH);
            }

            /* For capturing groups we have to check the group number back at the start
            and if necessary complete handling an extraction by setting the offsets and
            bumping the high water mark. */

            if (*xpc == FPCRE_OP_CBRA || *xpc == FPCRE_OP_SCBRA || *xpc == FPCRE_OP_RCBRA || *xpc == FPCRE_OP_RSCBRA) {

                sii_int ov0, ov1;

                dc = FPCRE_GET2(xpc, 1 + FPCRE_LINK_SIZE) * FPCRE_VECTOR_ITEMS;
                ov0 = in_md->fOffsetVector[dc + 2];
                ov1 = in_eptr - in_md->fStartSubject;

                /* If ket is S form (as repeat min is 0) and captured string is empty,
                do not update this offset vector and unset the offset vector of included
                capturing brackets. This processing is necessary to satisfy ECMA-262 3rd
                15.10.2.5 Term, RepeatMatcher step2-1. */

                if (*in_ecode >= FPCRE_OP_SKET && ov0 == ov1) {
                    pcre_unset_offset_vectors(xpc, in_md);
                } else {
                    if (in_offset_top <= dc) {
                        in_offset_top = dc + FPCRE_VECTOR_ITEMS;
                    }
                    in_md->fOffsetVector[dc + 0] = ov0;
                    in_md->fOffsetVector[dc + 1] = ov1;
                    in_md->fOffsetVector[dc + 3] = 1; /* Set captured state */
                }
            }

            /* For a non-repeating ket, just continue at this level. This also
            happens for a repeating ket if no characters were matched in the group.
            This is the forcible breaking of infinite loops as implemented in Perl
            5.005. If there is an options reset, it will get obeyed in the normal
            course of events. */

            if (*in_ecode == FPCRE_OP_KET || *in_ecode == FPCRE_OP_SKET || in_eptr == xps) {
                in_ecode += (1 + FPCRE_LINK_SIZE);
                break;
            }

            /* The repeating kets try the rest of the pattern or restart from the
            preceding bracket, in the appropriate order. In the second case, we can use
            tail recursion to avoid using another stack frame, unless we have an
            unlimited repeat of a group that can match an empty string. */

            in_cbegroup = (sii_bool)(*xpc == FPCRE_OP_SBRA || *xpc == FPCRE_OP_SCBRA || *xpc == FPCRE_OP_RSBRA || *xpc == FPCRE_OP_RSCBRA);

            if (*in_ecode == FPCRE_OP_KETRMIN || *in_ecode == FPCRE_OP_SKETRMIN) {
                FPCRE_RMATCH(in_eptr, in_ecode + (1 + FPCRE_LINK_SIZE), in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM9);
                if (rrc != FPCRE_MATCH_NOMATCH) {
                    FPCRE_RRETURN(rrc);
                }
                if (in_cbegroup) {   /* Could match an empty string */
                    FPCRE_RMATCH(in_eptr, xpc, in_offset_top, in_md, in_eptrb, in_cbegroup, FPCRE_RM10);
                    FPCRE_RRETURN(rrc);
                }
                in_ecode = xpc;
            } else { /* FPCRE_OP_KETRMAX  || FPCRE_OP_SKETRMAX */
                FPCRE_RMATCH(in_eptr, xpc, in_offset_top, in_md, in_eptrb, in_cbegroup, FPCRE_RM11);
                if (rrc != FPCRE_MATCH_NOMATCH) {
                    FPCRE_RRETURN(rrc);
                }
                in_ecode += (1 + FPCRE_LINK_SIZE);
                in_cbegroup = sii_false;
            }
            /* Check that we haven't called pcre_match() too many times. */
            if (++in_md->fMatchCallCount > FPCRE_MATCH_LIMIT_COUNT) {
                FPCRE_RRETURN(FRegExp_ERR_E_MATCHLIMIT);
            }
            goto TAIL_RECURSE;
            /* Control never gets here */

        /* Start of subject, or after internal newline if multiline */

        case FPCRE_OP_CIRC:
            if (FPCRE_IS_MULTILINE(in_md)) {
                if (in_eptr != in_md->fStartSubject &&
                        (in_eptr == in_md->fEndSubject ||
                            regexp_was_newline(in_eptr, in_md->fStartSubject) == 0)) {
                    FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                }
                in_ecode++;
                break;
            }
            if (in_eptr != in_md->fStartSubject) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            in_ecode++;
            break;

        /* Assert before internal newline if multiline, or end of subject.
        Note that $ dose not match before a terminating newline in single line mode. It's unlike Perl. */

        case FPCRE_OP_DOLL:
            if (FPCRE_IS_MULTILINE(in_md)) {
                if (in_eptr < in_md->fEndSubject && regexp_is_newline(in_eptr, in_md->fEndSubject) == 0) {
                    FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                }
            } else {
                if (in_eptr != in_md->fEndSubject) {
                    FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                }
            }
            in_ecode++;
            break;

        /* Word boundary assertions. Find out if the previous and current characters are
        "word" characters. Non-ASCII characters are assumed to be "non-word". */

        case FPCRE_OP_NOT_WORD_BOUNDARY:
            if (in_eptr > in_md->fStartSubject) {
                FRegExp_WCHAR_BACKWARD_GET_FORWARD(dc, in_eptr);
                prev_is_word = FRegExp_IS_WORD(dc);
            } else {
                prev_is_word = sii_false;
            }
            if (in_eptr < in_md->fEndSubject) {
                FRegExp_WCHAR_GET(xc, in_eptr);
                cur_is_word = FRegExp_IS_WORD(xc);
            } else {
                cur_is_word = sii_false;
            }

            /* Now see if the situation is what we want */

            if ((prev_is_word && !cur_is_word) || (!prev_is_word && cur_is_word)) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            in_ecode++;
            break;

        case FPCRE_OP_WORD_BOUNDARY:
            if (in_eptr > in_md->fStartSubject) {
                FRegExp_WCHAR_BACKWARD_GET_FORWARD(dc, in_eptr);
                prev_is_word = FRegExp_IS_WORD(dc);
            } else {
                prev_is_word = sii_false;
            }
            if (in_eptr < in_md->fEndSubject) {
                FRegExp_WCHAR_GET(xc, in_eptr);
                cur_is_word = FRegExp_IS_WORD(xc);
            } else {
                cur_is_word = sii_false;
            }

            /* Now see if the situation is what we want */

            if ((prev_is_word && cur_is_word) || (!prev_is_word && !cur_is_word)) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            in_ecode++;
            break;

        /* Match a single character type; inline for speed */

        case FPCRE_OP_ANY:
            if (in_eptr >= in_md->fEndSubject ||
                    (!FPCRE_IS_DOTALL(in_md) && regexp_is_newline(in_eptr, in_md->fEndSubject) != 0)) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            FRegExp_WCHAR_FORWARD(in_eptr);
            in_ecode++;
            break;

        case FPCRE_OP_NOT_DIGIT:
            if (in_eptr >= in_md->fEndSubject) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
            if (FRegExp_IS_DIGIT(dc)) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            in_ecode++;
            break;

        case FPCRE_OP_DIGIT:
            if (in_eptr >= in_md->fEndSubject) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
            if (!FRegExp_IS_DIGIT(dc)) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            in_ecode++;
            break;

        case FPCRE_OP_NOT_WORDCHAR:
            if (in_eptr >= in_md->fEndSubject) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
            if (FRegExp_IS_WORD(dc)) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            in_ecode++;
            break;

        case FPCRE_OP_WORDCHAR:
            if (in_eptr >= in_md->fEndSubject) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
            if (!FRegExp_IS_WORD(dc)) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            in_ecode++;
            break;

        case FPCRE_OP_NOT_WHITESPACE:
            if (in_eptr >= in_md->fEndSubject) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
            if (FRegExp_IS_WHITESPACE(dc)) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            in_ecode++;
            break;

        case FPCRE_OP_WHITESPACE:
            if (in_eptr >= in_md->fEndSubject) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
            if (!FRegExp_IS_WHITESPACE(dc)) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            in_ecode++;
            break;

        /* Match a back reference, possibly repeatedly. Look past the end of the
        item to see if there is repeat information following. The code is similar
        to that for character classes, but repeated for efficiency. Then obey
        similar code to character type repeats - written out again for speed.
        However, if the referenced string is the empty string, always treat
        it as matched, any number of times (otherwise there could be infinite loops). */

        case FPCRE_OP_REF:
            xc = FPCRE_GET2(in_ecode, 1) * FPCRE_VECTOR_ITEMS;
            in_ecode += 3;

            /* If the reference is unset, set the length to zero so that the back
            reference matches an empty string. This processing is necessary to satisfy
            ECMA-262 3rd 15.10.2.9 AtomEscape, Informative comments. */

            if (xc >= in_offset_top || in_md->fOffsetVector[xc + 0] < 0) {
                xlength = 0;
            } else {
                xlength = in_md->fOffsetVector[xc + 1] - in_md->fOffsetVector[xc + 0];
            }

            /* Set up for repetition, or handle the non-repeated case */

            switch (*in_ecode) {
            case FPCRE_OP_CRSTAR:
            case FPCRE_OP_CRMINSTAR:
            case FPCRE_OP_CRPLUS:
            case FPCRE_OP_CRMINPLUS:
            case FPCRE_OP_CRQUERY:
            case FPCRE_OP_CRMINQUERY:
                dc = *in_ecode++ - FPCRE_OP_CRSTAR;
                minimize = (sii_bool)(dc & 1);
                xmin = cFPCRE_TableRepMin[dc];                 /* Pick up values from tables; */
                xmax = cFPCRE_TableRepMax[dc];                 /* zero for max => infinity */
                if (xmax == 0) {
                    xmax = SII_INT_MAX;
                }
                break;

            case FPCRE_OP_CRRANGE:
            case FPCRE_OP_CRMINRANGE:
                minimize = (sii_bool)(*in_ecode == FPCRE_OP_CRMINRANGE);
                xmin = FPCRE_GET2(in_ecode, 1);
                xmax = FPCRE_GET2(in_ecode, 3);
                if (xmax == 0) {
                    xmax = SII_INT_MAX;
                }
                in_ecode += 5;
                break;

            default:               /* No repeat follows */
                if (!pcre_match_ref(xc, in_eptr, xlength, in_md)) {
                    FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                }
                in_eptr += xlength;
                continue;              /* With the main loop */
            }

            /* If the length of the reference is zero, just continue with the main loop. */

            if (xlength == 0) {
                continue;
            }

            /* Common code for all repeated back reference matches. We can give
            up quickly if there are fewer than the minimum number of characters left in
            the subject. */

            if (xmin * xlength > in_md->fEndSubject - in_eptr) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }

            /* First, ensure the minimum number of matches are present. */

            for (xi = 1; xi <= xmin; xi++) {
                if (!pcre_match_ref(xc, in_eptr, xlength, in_md)) {
                    FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                }
                in_eptr += xlength;
            }

            /* If min = max, continue at the same level without recursion.
            They are not both allowed to be zero. */

            if (xmin == xmax) {
                continue;
            }

            /* If minimizing, keep trying and advancing the pointer */

            if (minimize) {
                for (xi = xmin; ; xi++) {
                    FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM12);
                    if (rrc != FPCRE_MATCH_NOMATCH) {
                        FPCRE_RRETURN(rrc);
                    }
                    if (xi >= xmax || !pcre_match_ref(xc, in_eptr, xlength, in_md)) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                    in_eptr += xlength;
                }
                /* Control never gets here */
            }

            /* If maximizing, find the longest string and work backwards */

            else {
                xps = in_eptr;
                for (xi = xmin; xi < xmax; xi++) {
                    if (!pcre_match_ref(xc, in_eptr, xlength, in_md)) {
                        break;
                    }
                    in_eptr += xlength;
                }
                while (in_eptr >= xps) {
                    FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM13);
                    if (rrc != FPCRE_MATCH_NOMATCH) {
                        FPCRE_RRETURN(rrc);
                    }
                    in_eptr -= xlength;
                }
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            /* Control never gets here */

        /* Match a bit-mapped character class, possibly repeatedly. This op code is
        used when all the characters in the class are ASCII, and either the matching
        is caseful. The only difference between FPCRE_OP_CLASS and FPCRE_OP_NCLASS occurs when
        a data character outside the range is encountered.

        First, look past the end of the item to see if there is repeat information
        following. Then obey similar code to character type repeats - written out
        again for speed. */

        case FPCRE_OP_NCLASS:
        case FPCRE_OP_CLASS:
            xpc = in_ecode + 1;                /* Save for matching */
            in_ecode += 16 + 1;               /* Advance past the item */

            switch (*in_ecode) {
            case FPCRE_OP_CRSTAR:
            case FPCRE_OP_CRMINSTAR:
            case FPCRE_OP_CRPLUS:
            case FPCRE_OP_CRMINPLUS:
            case FPCRE_OP_CRQUERY:
            case FPCRE_OP_CRMINQUERY:
                dc = *in_ecode++ - FPCRE_OP_CRSTAR;
                minimize = (sii_bool)(dc & 1);
                xmin = cFPCRE_TableRepMin[dc];                 /* Pick up values from tables; */
                xmax = cFPCRE_TableRepMax[dc];                 /* zero for max => infinity */
                if (xmax == 0) {
                    xmax = SII_INT_MAX;
                }
                break;

            case FPCRE_OP_CRRANGE:
            case FPCRE_OP_CRMINRANGE:
                minimize = (sii_bool)(*in_ecode == FPCRE_OP_CRMINRANGE);
                xmin = FPCRE_GET2(in_ecode, 1);
                xmax = FPCRE_GET2(in_ecode, 3);
                if (xmax == 0) {
                    xmax = SII_INT_MAX;
                }
                in_ecode += 5;
                break;

            default:               /* No repeat follows */
                xmin = xmax = 1;
                break;
            }

            /* Common code for all repeated class matches. We can give
            up quickly if there are fewer than the minimum number of characters left in
            the subject. */

            if (xmin > in_md->fEndSubject - in_eptr) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }

            /* First, ensure the minimum number of matches are present. */

            if (op == FPCRE_OP_CLASS) {
                for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (in_eptr >= in_md->fEndSubject) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                    if (dc >= 128 || !FRegExp_HIT_BITMAP(xpc, dc)) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                }
            } else {
                for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (in_eptr >= in_md->fEndSubject) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                    if (dc < 128 && !FRegExp_HIT_BITMAP(xpc, dc)) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                }
            }

            /* If max == min we can continue with the main loop without the
            need to recurse. */

            if (xmin == xmax) {
                continue;
            }

            /* If minimizing, keep testing the rest of the expression and advancing
            the pointer while it matches the class. */

            if (minimize) {
                if (op == FPCRE_OP_CLASS) {
                    for (xi = xmin; ; xi++) {
                        FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM14);
                        if (rrc != FPCRE_MATCH_NOMATCH) {
                            FPCRE_RRETURN(rrc);
                        }
                        if (xi >= xmax || in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (dc >= 128 || !FRegExp_HIT_BITMAP(xpc, dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                    }
                } else {
                    for (xi = xmin; ; xi++) {
                        FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM15);
                        if (rrc != FPCRE_MATCH_NOMATCH) {
                            FPCRE_RRETURN(rrc);
                        }
                        if (xi >= xmax || in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (dc < 128 && !FRegExp_HIT_BITMAP(xpc, dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                    }
                }
                /* Control never gets here */
            }

            /* If maximizing, find the longest possible run, then work backwards. */

            else {
                xps = in_eptr;
                if (op == FPCRE_OP_CLASS) {
                    for (xi = xmin; xi < xmax; xi++) {
                        if (in_eptr >= in_md->fEndSubject) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (dc >= 128 || !FRegExp_HIT_BITMAP(xpc, dc)) {
                            FRegExp_WCHAR_BACKWARD(in_eptr);
                            break;
                        }
                    }
                } else {
                    for (xi = xmin; xi < xmax; xi++) {
                        if (in_eptr >= in_md->fEndSubject) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (dc < 128 && !FRegExp_HIT_BITMAP(xpc, dc)) {
                            FRegExp_WCHAR_BACKWARD(in_eptr);
                            break;
                        }
                    }
                }
                for (;;) {
                    FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM16);
                    if (rrc != FPCRE_MATCH_NOMATCH) {
                        FPCRE_RRETURN(rrc);
                    }
                    if (in_eptr == xps) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                    FRegExp_WCHAR_BACKWARD(in_eptr);
                }
                /* Control never gets here */
            }
            /* Control never gets here */

        /* Match an extended character class. */

        case FPCRE_OP_XCLASS:
            xpc = in_ecode + 1 + FPCRE_LINK_SIZE;                /* Save for matching */
            in_ecode += FPCRE_GET(in_ecode, 1);                 /* Advance past the item */

            switch (*in_ecode) {
            case FPCRE_OP_CRSTAR:
            case FPCRE_OP_CRMINSTAR:
            case FPCRE_OP_CRPLUS:
            case FPCRE_OP_CRMINPLUS:
            case FPCRE_OP_CRQUERY:
            case FPCRE_OP_CRMINQUERY:
                dc = *in_ecode++ - FPCRE_OP_CRSTAR;
                minimize = (sii_bool)(dc & 1);
                xmin = cFPCRE_TableRepMin[dc];                 /* Pick up values from tables; */
                xmax = cFPCRE_TableRepMax[dc];                 /* zero for max => infinity */
                if (xmax == 0) {
                    xmax = SII_INT_MAX;
                }
                break;

            case FPCRE_OP_CRRANGE:
            case FPCRE_OP_CRMINRANGE:
                minimize = (sii_bool)(*in_ecode == FPCRE_OP_CRMINRANGE);
                xmin = FPCRE_GET2(in_ecode, 1);
                xmax = FPCRE_GET2(in_ecode, 3);
                if (xmax == 0) {
                    xmax = SII_INT_MAX;
                }
                in_ecode += 5;
                break;

            default:               /* No repeat follows */
                xmin = xmax = 1;
                break;
            }

            /* Common code for all repeated xclass matches. We can give
            up quickly if there are fewer than the minimum number of characters left in
            the subject. */

            if (xmin > in_md->fEndSubject - in_eptr) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }

            /* First, ensure the minimum number of matches are present. */

            for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                if (in_eptr >= in_md->fEndSubject) {
                    FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                }
#endif
                FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                if (!pcre_match_xclass(dc, xpc, FPCRE_IS_CASELESS(in_md))) {
                    FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                }
            }

            /* If max == min we can continue with the main loop without the
            need to recurse. */

            if (xmin == xmax) {
                continue;
            }

            /* If minimizing, keep testing the rest of the expression and advancing
            the pointer while it matches the class. */

            if (minimize) {
                for (xi = xmin; ; xi++) {
                    FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM17);
                    if (rrc != FPCRE_MATCH_NOMATCH) {
                        FPCRE_RRETURN(rrc);
                    }
                    if (xi >= xmax || in_eptr >= in_md->fEndSubject) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                    FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                    if (!pcre_match_xclass(dc, xpc, FPCRE_IS_CASELESS(in_md))) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                }
                /* Control never gets here */
            }

            /* If maximizing, find the longest possible run, then work backwards. */

            else {
                xps = in_eptr;
                for (xi = xmin; xi < xmax; xi++) {
                    if (in_eptr >= in_md->fEndSubject) {
                        break;
                    }
                    FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                    if (!pcre_match_xclass(dc, xpc, FPCRE_IS_CASELESS(in_md))) {
                        FRegExp_WCHAR_BACKWARD(in_eptr);
                        break;
                    }
                }
                for(;;) {
                    FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM18);
                    if (rrc != FPCRE_MATCH_NOMATCH) {
                        FPCRE_RRETURN(rrc);
                    }
                    if (in_eptr == xps) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                    FRegExp_WCHAR_BACKWARD(in_eptr);
                }
                /* Control never gets here */
            }
            /* Control never gets here */

        /* Match a single character, casefully */

        case FPCRE_OP_CHAR:

            /* do{}while() loop is peephole optimization for simple string pattern.
            Note; Maybe it is optimized more if FPCRE_OP_STRING is introduced. */

            do {
                if (in_eptr < in_md->fEndSubject) {
                    FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                    in_ecode++;
                    FPCRE_BCHAR_GET_FORWARD(xc, in_ecode);
                    if (xc == dc) {
                        continue;
                    }
                }
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            } while (*in_ecode == FPCRE_OP_CHAR);
            break;

        /* Match a single character, caselessly */

        case FPCRE_OP_CHARNC:

            /* do{}while() loop is peephole optimization for simple string pattern.
            Note; Maybe it is optimized more if FPCRE_OP_STRINGNC is introduced. */

            do {
                if (in_eptr < in_md->fEndSubject) {
                    FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                    in_ecode++;
                    FPCRE_BCHAR_GET_FORWARD(xc, in_ecode);
                    if (xc == dc || xc == (dc < 128 ? cFRegExp_ASCIITableUpper[dc] : regexp_non_ascii_upper(dc))) {
                        continue;
                    }
                }
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            } while (*in_ecode == FPCRE_OP_CHARNC);
            break;

        /* Match a single character repeatedly. */

        case FPCRE_OP_EXACT:
            xmin = xmax = FPCRE_GET2(in_ecode, 1);
            in_ecode += 3;
            goto REPEATCHAR;

        case FPCRE_OP_POSUPTO:
            possessive = sii_true;
            /* Fall through */

        case FPCRE_OP_UPTO:
        case FPCRE_OP_MINUPTO:
            xmin = 0;
            xmax = FPCRE_GET2(in_ecode, 1);
            minimize = (sii_bool)(*in_ecode == FPCRE_OP_MINUPTO);
            in_ecode += 3;
            goto REPEATCHAR;

        case FPCRE_OP_POSSTAR:
            possessive = sii_true;
            xmin = 0;
            xmax = SII_INT_MAX;
            in_ecode++;
            goto REPEATCHAR;

        case FPCRE_OP_POSPLUS:
            possessive = sii_true;
            xmin = 1;
            xmax = SII_INT_MAX;
            in_ecode++;
            goto REPEATCHAR;

        case FPCRE_OP_POSQUERY:
            possessive = sii_true;
            xmin = 0;
            xmax = 1;
            in_ecode++;
            goto REPEATCHAR;

        case FPCRE_OP_STAR:
        case FPCRE_OP_MINSTAR:
        case FPCRE_OP_PLUS:
        case FPCRE_OP_MINPLUS:
        case FPCRE_OP_QUERY:
        case FPCRE_OP_MINQUERY:
            dc = *in_ecode++ - FPCRE_OP_STAR;
            minimize = (sii_bool)(dc & 1);
            xmin = cFPCRE_TableRepMin[dc];                 /* Pick up values from tables; */
            xmax = cFPCRE_TableRepMax[dc];                 /* zero for max => infinity */
            if (xmax == 0) {
                xmax = SII_INT_MAX;
            }

            /* Common code for all repeated single-character matches. We can give
            up quickly if there are fewer than the minimum number of characters left in
            the subject. */

REPEATCHAR:
            FPCRE_BCHAR_GET_FORWARD(xc, in_ecode);

#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
            if (xmin * (xc < 0x10000 ? 1 : 2) > in_md->fEndSubject - in_eptr) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
#else
            if (xmin > in_md->fEndSubject - in_eptr) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
#endif


            /* First, ensure the minimum number of matches are present. If min =
            max, continue at the same level without recursing. Otherwise, if
            minimizing, keep trying the rest of the expression and advancing one
            matching character if failing, up to the maximum. Alternatively, if
            maximizing, find the maximum number of characters and work backwards. */

            if (FPCRE_IS_CASELESS(in_md)) {
                for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (in_eptr >= in_md->fEndSubject) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                    if (xc != dc && xc != (dc < 128 ? cFRegExp_ASCIITableUpper[dc] : regexp_non_ascii_upper(dc))) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                }
            } else {
                for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (in_eptr >= in_md->fEndSubject) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                    if (xc != dc) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                }
            }
            if (xmin == xmax) {
                continue;
            }
            if (minimize) {
                if (FPCRE_IS_CASELESS(in_md)) {
                    for (xi = xmin; ; xi++) {
                        FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM19);
                        if (rrc != FPCRE_MATCH_NOMATCH) {
                            FPCRE_RRETURN(rrc);
                        }
                        if (xi >= xmax || in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (xc != dc && xc != (dc < 128 ? cFRegExp_ASCIITableUpper[dc] : regexp_non_ascii_upper(dc))) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                    }
                } else {
                    for (xi = xmin; ; xi++) {
                        FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM20);
                        if (rrc != FPCRE_MATCH_NOMATCH) {
                            FPCRE_RRETURN(rrc);
                        }
                        if (xi >= xmax || in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (xc != dc) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                    }
                }
                /* Control never gets here */
            } else { /* Maximize */
                xps = in_eptr;
                if (FPCRE_IS_CASELESS(in_md)) {
                    for (xi = xmin; xi < xmax; xi++) {
                        if (in_eptr >= in_md->fEndSubject) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (xc != dc && xc != (dc < 128 ? cFRegExp_ASCIITableUpper[dc] : regexp_non_ascii_upper(dc))) {
                            FRegExp_WCHAR_BACKWARD(in_eptr);
                            break;
                        }
                    }
                } else {
                    for (xi = xmin; xi < xmax; xi++) {
                        if (in_eptr >= in_md->fEndSubject) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (xc != dc) {
                            FRegExp_WCHAR_BACKWARD(in_eptr);
                            break;
                        }
                    }
                }
                if (possessive) {
                    continue;
                }
                for(;;) {
                    FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM21);
                    if (rrc != FPCRE_MATCH_NOMATCH) {
                        FPCRE_RRETURN(rrc);
                    }
                    if (in_eptr == xps) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                    FRegExp_WCHAR_BACKWARD(in_eptr);
                }
                /* Control never gets here */
            }
            /* Control never gets here */

        /* Match a negated ASCII character. */

        case FPCRE_OP_NOT:
            if (in_eptr >= in_md->fEndSubject) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
            in_ecode++;
            if (dc < 128) {
                xc = *in_ecode;
                if (FPCRE_IS_CASELESS(in_md)) {
                    dc = cFRegExp_ASCIITableUpper[dc];
                }
                if (xc == dc) {
                    FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                }
            }
            in_ecode++;
            break;

        /* Match a negated ASCII character repeatedly. This is almost a
        repeat of the code for a repeated single character, but I haven't found a
        nice way of commoning these up that doesn't require a test of the
        positive/negative option for each character match. Maybe that wouldn't add
        very much to the time taken, but character matching *is* what this is all
        about... */

        case FPCRE_OP_NOTEXACT:
            xmin = xmax = FPCRE_GET2(in_ecode, 1);
            in_ecode += 3;
            goto REPEATNOTCHAR;

        case FPCRE_OP_NOTUPTO:
        case FPCRE_OP_NOTMINUPTO:
            xmin = 0;
            xmax = FPCRE_GET2(in_ecode, 1);
            minimize = (sii_bool)(*in_ecode == FPCRE_OP_NOTMINUPTO);
            in_ecode += 3;
            goto REPEATNOTCHAR;

        case FPCRE_OP_NOTPOSSTAR:
            possessive = sii_true;
            xmin = 0;
            xmax = SII_INT_MAX;
            in_ecode++;
            goto REPEATNOTCHAR;

        case FPCRE_OP_NOTPOSPLUS:
            possessive = sii_true;
            xmin = 1;
            xmax = SII_INT_MAX;
            in_ecode++;
            goto REPEATNOTCHAR;

        case FPCRE_OP_NOTPOSQUERY:
            possessive = sii_true;
            xmin = 0;
            xmax = 1;
            in_ecode++;
            goto REPEATNOTCHAR;

        case FPCRE_OP_NOTPOSUPTO:
            possessive = sii_true;
            xmin = 0;
            xmax = FPCRE_GET2(in_ecode, 1);
            in_ecode += 3;
            goto REPEATNOTCHAR;

        case FPCRE_OP_NOTSTAR:
        case FPCRE_OP_NOTMINSTAR:
        case FPCRE_OP_NOTPLUS:
        case FPCRE_OP_NOTMINPLUS:
        case FPCRE_OP_NOTQUERY:
        case FPCRE_OP_NOTMINQUERY:
            dc = *in_ecode++ - FPCRE_OP_NOTSTAR;
            minimize = (sii_bool)(dc & 1);
            xmin = cFPCRE_TableRepMin[dc];                 /* Pick up values from tables; */
            xmax = cFPCRE_TableRepMax[dc];                 /* zero for max => infinity */
            if (xmax == 0) {
                xmax = SII_INT_MAX;
            }

            /* Common code for all repeated single-character matches. We can give up quickly
            if there are fewer than the minimum number of characters left in the
            subject. */

REPEATNOTCHAR:
            if (xmin > in_md->fEndSubject - in_eptr) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            xc = *in_ecode++;

            /* First, ensure the minimum number of matches are present. If min = max,
            continue at the same level without recursing. Otherwise, if minimizing,
            keep trying the rest of the expression and advancing one matching character
            if failing, up to the maximum. Alternatively, if maximizing, find the maximum
            number of characters and work backwards. */

            if (FPCRE_IS_CASELESS(in_md)) {
                for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (in_eptr >= in_md->fEndSubject) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                    if (dc < 128 && (xc == dc || xc == cFRegExp_ASCIITableUpper[dc])) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                }
            } else {
                for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                    if (in_eptr >= in_md->fEndSubject) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
#endif
                    FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                    if (xc == dc) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                }
            }
            if (xmin == xmax) {
                continue;
            }
            if (minimize) {
                if (FPCRE_IS_CASELESS(in_md)) {
                    for (xi = xmin; ; xi++) {
                        FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM22);
                        if (rrc != FPCRE_MATCH_NOMATCH) {
                            FPCRE_RRETURN(rrc);
                        }
                        if (xi >= xmax || in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (dc < 128 && (xc == dc || xc == cFRegExp_ASCIITableUpper[dc])) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                    }
                } else {
                    for (xi = xmin; ; xi++) {
                        FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM23);
                        if (rrc != FPCRE_MATCH_NOMATCH) {
                            FPCRE_RRETURN(rrc);
                        }
                        if (xi >= xmax || in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (xc == dc) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                    }
                }
                /* Control never gets here */
            } else { /* Maximize case */
                xps = in_eptr;
                if (FPCRE_IS_CASELESS(in_md)) {
                    for (xi = xmin; xi < xmax; xi++) {
                        if (in_eptr >= in_md->fEndSubject) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (dc < 128 && (xc == dc || xc == cFRegExp_ASCIITableUpper[dc])) {
                            FRegExp_WCHAR_BACKWARD(in_eptr);
                            break;
                        }
                    }
                } else {
                    for (xi = xmin; xi < xmax; xi++) {
                        if (in_eptr >= in_md->fEndSubject) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (xc == dc) {
                            FRegExp_WCHAR_BACKWARD(in_eptr);
                            break;
                        }
                    }
                }
                if (possessive) {
                    continue;
                }
                for(;;) {
                    FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM24);
                    if (rrc != FPCRE_MATCH_NOMATCH) {
                        FPCRE_RRETURN(rrc);
                    }
                    if (in_eptr == xps) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                    FRegExp_WCHAR_BACKWARD(in_eptr);
                }
                /* Control never gets here */
            }
            /* Control never gets here */

        /* Match a single character type repeatedly; several different opcodes
        share code. This is very similar to the code for single characters, but we
        repeat it in the interests of efficiency. */

        case FPCRE_OP_TYPEEXACT:
            xmin = xmax = FPCRE_GET2(in_ecode, 1);
            minimize = sii_true;
            in_ecode += 3;
            goto REPEATTYPE;

        case FPCRE_OP_TYPEUPTO:
        case FPCRE_OP_TYPEMINUPTO:
            xmin = 0;
            xmax = FPCRE_GET2(in_ecode, 1);
            minimize = (sii_bool)(*in_ecode == FPCRE_OP_TYPEMINUPTO);
            in_ecode += 3;
            goto REPEATTYPE;

        case FPCRE_OP_TYPEPOSSTAR:
            possessive = sii_true;
            xmin = 0;
            xmax = SII_INT_MAX;
            in_ecode++;
            goto REPEATTYPE;

        case FPCRE_OP_TYPEPOSPLUS:
            possessive = sii_true;
            xmin = 1;
            xmax = SII_INT_MAX;
            in_ecode++;
            goto REPEATTYPE;

        case FPCRE_OP_TYPEPOSQUERY:
            possessive = sii_true;
            xmin = 0;
            xmax = 1;
            in_ecode++;
            goto REPEATTYPE;

        case FPCRE_OP_TYPEPOSUPTO:
            possessive = sii_true;
            xmin = 0;
            xmax = FPCRE_GET2(in_ecode, 1);
            in_ecode += 3;
            goto REPEATTYPE;

        case FPCRE_OP_TYPESTAR:
        case FPCRE_OP_TYPEMINSTAR:
        case FPCRE_OP_TYPEPLUS:
        case FPCRE_OP_TYPEMINPLUS:
        case FPCRE_OP_TYPEQUERY:
        case FPCRE_OP_TYPEMINQUERY:
            dc = *in_ecode++ - FPCRE_OP_TYPESTAR;
            minimize = (sii_bool)(dc & 1);
            xmin = cFPCRE_TableRepMin[dc];                 /* Pick up values from tables; */
            xmax = cFPCRE_TableRepMax[dc];                 /* zero for max => infinity */
            if (xmax == 0) {
                xmax = SII_INT_MAX;
            }

            /* Common code for all repeated single character type matches. Note that
            '.' matches a character of any length, but for the other
            character types, the valid characters are all one-character long. */

REPEATTYPE:
            xc = *in_ecode++;      /* Code for the character type */

            /* First, ensure the minimum number of matches are present. Use inline
            code for maximizing the speed, and do the type test once at the start
            (i.e. keep it out of the loop). Also we can test that there are at least
            the minimum number of characters before we start. */

            if (xmin > in_md->fEndSubject - in_eptr) {
                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
            }
            if (xmin > 0) {
                switch(xc) {
                case FPCRE_OP_ANY:
                    for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                        if (in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
#endif
                        if (!FPCRE_IS_DOTALL(in_md) && regexp_is_newline(in_eptr, in_md->fEndSubject) != 0) {
                                FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        FRegExp_WCHAR_FORWARD(in_eptr);
                    }
                    break;

                case FPCRE_OP_NOT_DIGIT:
                    for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                        if (in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
#endif
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (FRegExp_IS_DIGIT(dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                    }
                    break;

                case FPCRE_OP_DIGIT:
                    for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                        if (in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
#endif
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (!FRegExp_IS_DIGIT(dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                    }
                    break;

                case FPCRE_OP_NOT_WORDCHAR:
                    for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                        if (in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
#endif
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (FRegExp_IS_WORD(dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                    }
                    break;

                case FPCRE_OP_WORDCHAR:
                    for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                        if (in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
#endif
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (!FRegExp_IS_WORD(dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                    }
                    break;

                case FPCRE_OP_NOT_WHITESPACE:
                    for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                        if (in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
#endif
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (FRegExp_IS_WHITESPACE(dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                    }
                    break;

                case FPCRE_OP_WHITESPACE:
                    for (xi = 1; xi <= xmin; xi++) {
#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
                        if (in_eptr >= in_md->fEndSubject) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
#endif
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (!FRegExp_IS_WHITESPACE(dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                    }
                    break;

                default:
                    FPCRE_RRETURN(FRegExp_ERR_E_INTERNAL);
                }  /* End switch(xc) */
            }

            /* If min = max, continue at the same level without recursing */

            if (xmin == xmax) {
                continue;
            }

            /* If minimizing, we have to test the rest of the pattern before each
            subsequent match. */

            if (minimize) {
                for (xi = xmin; ; xi++) {
                    FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM25);
                    if (rrc != FPCRE_MATCH_NOMATCH) {
                        FPCRE_RRETURN(rrc);
                    }
                    if (xi >= xmax || in_eptr >= in_md->fEndSubject ||
                            (xc == FPCRE_OP_ANY && !FPCRE_IS_DOTALL(in_md) &&
                                regexp_is_newline(in_eptr, in_md->fEndSubject) != 0)) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                    FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                    switch(xc) {
                    case FPCRE_OP_ANY:        /* This is the DOTALL case */
                        break;

                    case FPCRE_OP_NOT_DIGIT:
                        if (FRegExp_IS_DIGIT(dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        break;

                    case FPCRE_OP_DIGIT:
                        if (!FRegExp_IS_DIGIT(dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        break;

                    case FPCRE_OP_NOT_WORDCHAR:
                        if (FRegExp_IS_WORD(dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        break;

                    case FPCRE_OP_WORDCHAR:
                        if (!FRegExp_IS_WORD(dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        break;

                    case FPCRE_OP_NOT_WHITESPACE:
                        if (FRegExp_IS_WHITESPACE(dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        break;

                    case FPCRE_OP_WHITESPACE:
                        if (!FRegExp_IS_WHITESPACE(dc)) {
                            FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                        }
                        break;

                    default:
                        FPCRE_RRETURN(FRegExp_ERR_E_INTERNAL);
                    }
                }
                /* Control never gets here */
            }

            /* If maximizing, it is worth using inline code for speed, doing the type
            test once at the start (i.e. keep it out of the loop). */

            else {
                xps = in_eptr;  /* Remember where we started */
                switch(xc) {
                case FPCRE_OP_ANY:
                    if (xmax < SII_INT_MAX) {
                        if (!FPCRE_IS_DOTALL(in_md)) {
                            for (xi = xmin; xi < xmax; xi++) {
                                if (in_eptr >= in_md->fEndSubject ||
                                        regexp_is_newline(in_eptr, in_md->fEndSubject) != 0) {
                                    break;
                                }
                                FRegExp_WCHAR_FORWARD(in_eptr);
                            }
                        } else {
                            for (xi = xmin; xi < xmax; xi++) {
                                if (in_eptr >= in_md->fEndSubject) {
                                    break;
                                }
                                FRegExp_WCHAR_FORWARD(in_eptr);
                            }
                        }
                    }

                    /* Handle unlimited repeat */

                    else {
                        if (!FPCRE_IS_DOTALL(in_md)) {
                            for (xi = xmin; xi < xmax; xi++) {
                                if (in_eptr >= in_md->fEndSubject ||
                                        regexp_is_newline(in_eptr, in_md->fEndSubject) != 0) {
                                    break;
                                }
                                FRegExp_WCHAR_FORWARD(in_eptr);
                            }
                        } else {
                            in_eptr = in_md->fEndSubject;
                        }
                    }
                    break;

                case FPCRE_OP_NOT_DIGIT:
                    for (xi = xmin; xi < xmax; xi++) {
                        if (in_eptr >= in_md->fEndSubject) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (FRegExp_IS_DIGIT(dc)) {
                            FRegExp_WCHAR_BACKWARD(in_eptr);
                            break;
                        }
                    }
                    break;

                case FPCRE_OP_DIGIT:
                    for (xi = xmin; xi < xmax; xi++) {
                        if (in_eptr >= in_md->fEndSubject) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (!FRegExp_IS_DIGIT(dc)) {
                            FRegExp_WCHAR_BACKWARD(in_eptr);
                            break;
                        }
                    }
                    break;

                case FPCRE_OP_NOT_WORDCHAR:
                    for (xi = xmin; xi < xmax; xi++) {
                        if (in_eptr >= in_md->fEndSubject) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (FRegExp_IS_WORD(dc)) {
                            FRegExp_WCHAR_BACKWARD(in_eptr);
                            break;
                        }
                    }
                    break;

                case FPCRE_OP_WORDCHAR:
                    for (xi = xmin; xi < xmax; xi++) {
                        if (in_eptr >= in_md->fEndSubject) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (!FRegExp_IS_WORD(dc)) {
                            FRegExp_WCHAR_BACKWARD(in_eptr);
                            break;
                        }
                    }
                    break;

                case FPCRE_OP_NOT_WHITESPACE:
                    for (xi = xmin; xi < xmax; xi++) {
                        if (in_eptr >= in_md->fEndSubject) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (FRegExp_IS_WHITESPACE(dc)) {
                            FRegExp_WCHAR_BACKWARD(in_eptr);
                            break;
                        }
                    }
                    break;

                case FPCRE_OP_WHITESPACE:
                    for (xi = xmin; xi < xmax; xi++) {
                        if (in_eptr >= in_md->fEndSubject) {
                            break;
                        }
                        FRegExp_WCHAR_GET_FORWARD(dc, in_eptr);
                        if (!FRegExp_IS_WHITESPACE(dc)) {
                            FRegExp_WCHAR_BACKWARD(in_eptr);
                            break;
                        }
                    }
                    break;

                default:
                    FPCRE_RRETURN(FRegExp_ERR_E_INTERNAL);
                }

                /* eptr is now past the end of the maximum run */

                if (possessive) {
                    continue;
                }
                for(;;) {
                    FPCRE_RMATCH(in_eptr, in_ecode, in_offset_top, in_md, in_eptrb, sii_false, FPCRE_RM26);
                    if (rrc != FPCRE_MATCH_NOMATCH) {
                        FPCRE_RRETURN(rrc);
                    }
                    if (in_eptr == xps) {
                        FPCRE_RRETURN(FPCRE_MATCH_NOMATCH);
                    }
                    FRegExp_WCHAR_BACKWARD(in_eptr);
                }
                /* Control never gets here */
            }
            /* Control never gets here */

        /* There's been some horrible disaster. Arrival here can only mean there is
        something seriously wrong in the code above or the FPCRE_OP_xxx definitions. */

        default:
            FPCRE_DPRINTF(("Unknown opcode %d\n", *in_ecode));
            FPCRE_RRETURN(FRegExp_ERR_E_UNKNOWN_OPCODE);
        }

        /* Do not stick any code in here without much thought; it is assumed
        that "continue" in the code above comes out to here to repeat the main
        loop. */

    }             /* End of main loop */
    /* Control never reaches here */

    /* The FPCRE_RRETURN() macro jumps here at the time of heap stack. */

    RJUMPBACK;
}


/*************************************************
*         Execute a Regular Expression           *
*************************************************/

/* This function applies a compiled re to a subject string and picks out
portions of the string if it matches. Two elements in the vector are set for
each substring: the offsets to the start and end of the substring.

Arguments:
  self_              points to the pcre object
  in_subject         points to the subject string
  in_chars           number of subject string character (may contain binary zeros)
  in_start_offset    where to start in the subject string
  in_options         various option bits

Returns:          >  0 => success; value is the number of elements filled in
                  =  0 => failed to match
                 <= -1 => some kind of unexpected problem
*/

sii_int
FPCRE_Exec(FRegExp *self_, sii_wchar *in_subject, sii_int in_chars, sii_int in_start_offset, sii_int in_options)
{
    FPCRE *re = sii_down_cast(FPCRE *, self_);
    sii_int rc, c;
    sii_bool anchored;
    sii_bool stepstone;
    FPCREMatchData match_block;
    FPCREMatchData *md = &match_block;
    sii_wchar *start_match = in_subject + in_start_offset;
    sii_wchar *end_subject = in_subject + in_chars;
    sii_int *offset_vector_end, *offset_vector;

    /* Set this early to return by early errors or NOMATCH. */

    re->fMatchedLastIndex = -1;

    /* Now test for public options. */
    SII_ASSERT((in_options & ~FPCRE_PUBLIC_EXEC_OPTIONS) == 0);

    /* Now test for start offset.
       Note that a condition is not "in_start_offset >= in_chars" intentionally
       to let a empty character pattern match the end of subject. */

    if (in_start_offset < 0 || in_start_offset > in_chars) {
        return FRegExp_ERR_E_NOMATCH;
    }

    /* Set up other data */

    anchored = (sii_bool)(FPCRE_IS_ANCHORED(re) || (in_options & FRegExp_FLAG_ANCHORED));
    stepstone = (sii_bool)(!anchored && re->fPrivateFlags & FPCRE_PRIVATE_FLAG_HASSTEPSTONE);

    md->fStartSubject = in_subject;
    md->fEndSubject = end_subject;

    md->fBag = re->fBase.fBag;
    md->fOptions = re->fOptions;

    md->fOffsetVector = re->fVectorArray;
    offset_vector_end = re->fVectorArray + (re->fTopBracket + 1) * FPCRE_VECTOR_ITEMS;

#ifdef SII_CONFIG_DEBUG
    /* Reset the working variable associated with each extraction. These should
    never be used unless previously set, but they get saved and restored, and so we
    initialize them to avoid reading uninitialized locations. */

    offset_vector = md->fOffsetVector + FPCRE_VECTOR_ITEMS;
    while (offset_vector < offset_vector_end) {
        offset_vector[1] = -1;
        offset_vector[2] = -1;
        offset_vector[3] = 0;
        offset_vector += FPCRE_VECTOR_ITEMS;
    }
#endif

    /* The code starts after the vector array of pcre object. */

    md->fStartCode = (sii_byte *)re + re->fCodeStartOffset;

    /* ==========================================================================*/

    /* Loop for handling unanchored repeated matching attempts; for anchored regexs
    the loop runs just once. */

    for(;;) {

        /* Reset the maximum number of extractions. */

        offset_vector = md->fOffsetVector + FPCRE_VECTOR_ITEMS + 0;
        while (offset_vector < offset_vector_end) {
            *offset_vector = -1;
            offset_vector += FPCRE_VECTOR_ITEMS;
        }

        /* Now test for step stone */

        if (stepstone) {
            while (start_match < end_subject) {
                FRegExp_WCHAR_GET_FORWARD(c, start_match);
                if (c < 128 && FRegExp_HIT_BITMAP(re->fStepStoneBitmap, c)) {
                    FRegExp_WCHAR_BACKWARD(start_match);
                    break;
                }
            }
        }

        /* OK, we can now run the match. */

        md->fStartMatchPtr = start_match;
        md->fMatchCallCount = 1;
        md->fMatchCallDepth = 1;
        rc = pcre_match(start_match, md->fStartCode, FPCRE_VECTOR_ITEMS, md, sii_nil, sii_false);
        SII_ASSERT(md->fMatchCallDepth == 0);

        /* Break the loop if return is not NOMATCH. Maybe some kind of error or matched. */

        if (rc != FPCRE_MATCH_NOMATCH) {
            break;
        }

        /* Advance by one character. */

        FRegExp_WCHAR_FORWARD(start_match);

        /* Break the loop if the pattern is anchored or if we have passed the end of the subject. */

        if (start_match > end_subject || anchored) {
            break;
        }

    }   /* End of for(;;) "bumpalong" loop */

    /* ==========================================================================*/

    /* We reach here when rc is not FPCRE_MATCH_NOMATCH, or if one of the stopping
    conditions is true:
        (1) The pattern is anchored;
        (2) We are past the end of the subject;
    */

    if (rc == FPCRE_MATCH_MATCH) {

        /* Set up the whole thing as substring 0. */

        md->fOffsetVector[0] = md->fStartMatchPtr - md->fStartSubject;
        md->fOffsetVector[1] = md->fEndMatchPtr - md->fStartSubject;

        /* Set the return code to the number of captured strings and the matched last index. */

        SII_ASSERT(md->fEndOffsetTop >= FPCRE_VECTOR_ITEMS && (md->fEndOffsetTop % FPCRE_VECTOR_ITEMS) == 0);
        rc = md->fEndOffsetTop / FPCRE_VECTOR_ITEMS;
        re->fMatchedLastIndex = rc - 1;

#ifdef SII_CONFIG_DEBUG
#if 0
        {
            sii_int i;

            SII_DP(("------------------------ re.exec ----------------------------"));
            SII_DP(("\"%.*w\" offset=%d", in_chars, in_subject, in_start_offset));
            SII_DPW(("    rc=%d [", rc));
            for (i = 0; i <= re->fTopBracket; i++) {
                if (md->fOffsetVector[i * FPCRE_VECTOR_ITEMS] >= 0) {
                    SII_DPW((" (%d,%d)", md->fOffsetVector[i * FPCRE_VECTOR_ITEMS], md->fOffsetVector[i * FPCRE_VECTOR_ITEMS + 1]));
                } else {
                    SII_DPW((" (undefined)"));
                }
            }
            SII_DP((" ]"));
        }
#endif
#endif

        FPCRE_DPRINTF((">>>> returning %d\n", rc));
        return rc;
    }

    /* Control gets here if there has been an error, or if the overall match
    attempt has failed at all permitted starting positions. */

    if (rc != FPCRE_MATCH_NOMATCH) {
        FPCRE_DPRINTF((">>>> error: returning %d\n", rc));
        return rc;
    } else {
        FPCRE_DPRINTF((">>>> returning FRegExp_ERR_E_NOMATCH\n"));
        return FRegExp_ERR_E_NOMATCH;
    }
}

/*************************************************
* Get the matched start and end offset           *
*************************************************/

/* This function returns the the matched start and end offset by passed index.

Arguments:
  self_       pointer to the pcre object
  in_index    index of offset
  out_start   pointer to start offset
  out_end     pointer to end offset

Returns:      sii_true if it's matched offset, otherewize sii_false
*/

sii_bool
FPCRE_MatchedOffset(FRegExp *self_, sii_int in_index, sii_int *out_start, sii_int *out_end)
{
    FPCRE *re = sii_down_cast(FPCRE *, self_);
    sii_int i, offset;

    SII_ASSERT(in_index >= 0);
    if (in_index <= re->fMatchedLastIndex) {
        offset = in_index * FPCRE_VECTOR_ITEMS;
        i = re->fVectorArray[offset + 0];
        if (i >= 0) {
            *out_start = i;
            *out_end = re->fVectorArray[offset + 1]; SII_ASSERT(*out_end >= i);
            return sii_true;
        }
    }
    return sii_false;
}
