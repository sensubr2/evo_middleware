/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/*  sii_ktre.c
 *  Simple regular expression functions with K.Thompson's algorithm.
 *
 *  Essential computations are implemented in sii_ktre_internal.c.
 *  See the header comment in sii_ktre_internal.c for the detail.
 */

#include <sii/regexp.h>
#include "ktre_internal.h"
#include "regexp_internal.h"

/* Virtual functions table for FRegExp */
SII_PRIVATE SII_ROM FRegExpVTable cFKTRE_VTable = {
    FKTRE_Delete,
    FKTRE_Exec,
    FKTRE_MaxOffsets,
    FKTRE_MatchedOffset,
#ifdef SII_CONFIG_DEBUG
    FKTRE_DebugDumpCode
#endif
};

/* Compile a given regular expression and return the pointer
   to the compiled result, i.e., the regular expression object.
   Only NONE, CASELESS, and ANCHORED options are supported.
 */

/* Step stone trick for speed up. */
static void
set_step_stone(FKTRE *rgx, int nm_char, int nm_branch)
{
    sii_int cl_op; /* flag for caseless matching */

    cl_op = rgx->fOption & FRegExp_FLAG_CASELESS;
    if ((nm_char != 0) && (rgx->fNfaStart->fValue < 0x10000)) { /* Ugh!: cannot use OVER_UNICODEAREA since sii_wchar is unsigned 16bits */
        if (rgx->fNfaStart->fNext->fValue < 0x10000) { /* Ugh!: cannot use OVER_UNICODEAREA since sii_wchar is unsigned 16bits */
            /* use 2 stones */
            rgx->fStepStone[0] = sii_reint_cast(sii_wchar, rgx->fNfaStart->fValue);
            rgx->fStepStone[1] = sii_reint_cast(sii_wchar, rgx->fNfaStart->fNext->fValue);
            if ((nm_branch == 0) && (nm_char == 2)) {
                /* regex is just two letters like /ab/ */
                rgx->fIndexOfStepStone = TWO_LETTER_SP;
            } else {
                rgx->fIndexOfStepStone = cl_op ? TWO_CL_STONE : TWO_STONE;
            }
        } else {
            /* use 1 stone */
            rgx->fStepStone[0] = sii_reint_cast(sii_wchar, rgx->fNfaStart->fValue);
            if ((nm_branch == 0) && (nm_char == 1)) {
                /* regex is just a letter like /a/ */
                rgx->fIndexOfStepStone = ONE_LETTER_SP;
            } else {
                rgx->fIndexOfStepStone = cl_op ? ONE_CL_STONE : ONE_STONE;
            }
        }
    } else {
        rgx->fIndexOfStepStone = NO_STONE;
    }
}

/* generate the regular expression object from the pattern */
#define REGEXPKT_ERRINFOSET_EXIT(EC, OFST) errcode = (EC); errofst = (OFST); goto ERROR_EXIT
FRegExp *
FKTRE_New(FBag *in_bag, sii_wchar *in_rgx_pat, sii_int in_rgx_size, sii_int in_options,
        sii_int *out_errcode, sii_int *out_errofst)
{
    sii_int *pcexp;
    sii_int pcexp_size;
    sii_int nm_branch;
    sii_int nm_char;
    sii_int errcode;
    sii_int errofst;
    sii_int msize;
    sii_bool assert_op;
    FKTREState *nfafloor;
    FKTREState *nfastart;
    FKTRE *regexp;

    /* For proper setting the max size of regex pattern */
    if (in_rgx_size > SII_KT_MAX_REGEXPATTERN_SIZE) {
        REGEXPKT_ERRINFOSET_EXIT(FRegExp_ERR_C98, 0);
    }

    if ((in_options & ~(FRegExp_FLAG_NONE | FRegExp_FLAG_CASELESS | FRegExp_FLAG_ANCHORED))) {
        REGEXPKT_ERRINFOSET_EXIT(FRegExp_ERR_C98, 0);
    }

    /* memory alloc and precompile */
    SII_ASSERT_MSG(in_rgx_size >= 0, "in_rgx_size must be non-negative.");
    pcexp = FBag_NewItem(in_bag, sii_sizeof(sii_int) * (1 + in_rgx_size * 2));
    if (!pcexp) {
        REGEXPKT_ERRINFOSET_EXIT(FRegExp_ERR_C14, 0);
    }
    errcode = ktre_precompile(in_rgx_pat, in_rgx_size, pcexp, &pcexp_size, &errofst, &assert_op);
    if (errcode != FRegExp_ERR_C00) {
        FBag_DeleteItem(in_bag, pcexp);
        REGEXPKT_ERRINFOSET_EXIT(errcode, 0);
    }

    /* memory alloc and make nfa */
    if (pcexp_size == 0) {
        /* In the empty case, alloc a dummy state  */
        nfafloor = FBag_NewItem(in_bag, sii_sizeof(FKTREState));
        if (!nfafloor) {
            FBag_DeleteItem(in_bag, pcexp);
            REGEXPKT_ERRINFOSET_EXIT(FRegExp_ERR_C14, 0);
        }
        nm_branch = 0;
        nm_char = 0;
        nfastart = nfafloor;
        /* empty match is considered as "anchored" */
        in_options |= FRegExp_FLAG_ANCHORED;
    } else {
        nfafloor = FBag_NewItem(in_bag, sii_sizeof(FKTREState) * pcexp_size);
        if (!nfafloor) {
            FBag_DeleteItem(in_bag, pcexp);
            REGEXPKT_ERRINFOSET_EXIT(FRegExp_ERR_C14, 0);
        }
        if(!(ktre_weave_nfa(in_bag, pcexp, pcexp_size, in_options, nfafloor, &nm_branch, &nm_char, &nfastart))) {
            FBag_DeleteItem(in_bag, nfafloor);
            FBag_DeleteItem(in_bag, pcexp);
            REGEXPKT_ERRINFOSET_EXIT(FRegExp_ERR_C14, 0);
        }
    }
    FBag_DeleteItem(in_bag, pcexp);

    /* memory alloc and set members' data to the regex object */
    regexp = FBag_NewItem(in_bag, sii_sizeof(FKTRE));
    if (!regexp) {
        FBag_DeleteItem(in_bag, nfafloor);
        REGEXPKT_ERRINFOSET_EXIT(FRegExp_ERR_C14, 0);
    }
    regexp->fHeadOffset = 0;
    regexp->fLastOffset = 0;
    regexp->fNumChar = nm_char;
#ifdef REGEXPKT_DEBUG
    regexp->fNumBranch = nm_branch;
#endif
    if (assert_op) {
        in_options |=  FRegExp_FLAG_ANCHORED;
    }
    regexp->fOption = in_options;
    regexp->fIsMatch = sii_false;
    regexp->fNfaStart = nfastart;
    regexp->fNfaFloor = nfafloor;
    msize = (in_options & FRegExp_FLAG_ANCHORED) ? (nm_char + 2) * 3 : (nm_char + 2) * 4;
    regexp->fWorkingMemoryP = FBag_NewItem(in_bag, msize * sii_sizeof(FKTREState *));
    if (!(regexp->fWorkingMemoryP)) {
        FBag_DeleteItem(in_bag, nfafloor);
        FBag_DeleteItem(in_bag, regexp);
        REGEXPKT_ERRINFOSET_EXIT(FRegExp_ERR_C14, 0);
    }

    /* step stone trick setting */
    set_step_stone(regexp, nm_char, nm_branch);

#ifdef REGEXPKT_DEBUG
    dbg_print_regexpkt(regexp);
#endif

    /* vtable setting */
    regexp->fBase.fVTable = &cFKTRE_VTable;
    regexp->fBase.fBag = in_bag;
    return &(regexp->fBase);

ERROR_EXIT:
    if (out_errcode) {
        *out_errcode = errcode;
    }
    if (out_errofst) {
        *out_errofst = errofst;
    }
    return sii_nil;
}

/* Free the regular expression object */
void
FKTRE_Delete(FRegExp *self_)
{
    FKTRE *self = sii_down_cast(FKTRE *, self_);

    FBag_DeleteItem(self->fBase.fBag, self->fNfaFloor);
    FBag_DeleteItem(self->fBase.fBag, self->fWorkingMemoryP);
    FBag_DeleteItem(self->fBase.fBag, self);
}

/* Execution of pattern matching. Return if it gets a match or not.
 As the execution option, only NONE and ANCHORED are available. */
sii_int
FKTRE_Exec(FRegExp *self_, sii_wchar *in_subj, sii_int in_subj_size,
        sii_int in_start_ofst, sii_int in_options)
{
    FKTRE *self = sii_down_cast(FKTRE *, self_);
    sii_int i;
    sii_int cl_op;
    sii_int anc_op;
    sii_int c;
    sii_int s1;
    sii_int s2;

    /* For setting the maximum of subject size.*/
    if (in_subj_size > SII_KT_MAX_SUBJECT_SIZE) {
        return FRegExp_ERR_E_MATCHLIMIT;
    }

    if((in_start_ofst < 0) || (in_subj_size < in_start_ofst)) {
        REGEXPKT_NO_MATCH_RETURN;
    }

    SII_ASSERT_MSG(!(in_options & ~(FRegExp_FLAG_NONE | FRegExp_FLAG_ANCHORED)), "Only NONE and ANCHORED flag in exec session.");
    cl_op = (self->fOption) & FRegExp_FLAG_CASELESS;
    anc_op = (self->fOption | in_options) & FRegExp_FLAG_ANCHORED;

    if (anc_op) {
        if (self->fNumChar == 0) { /* for empty match at start offset */
            REGEXPKT_MATCH_RETURN(in_start_ofst, in_start_ofst);
        }
        return ktre_anc_does_match(self, in_subj, in_subj_size, in_start_ofst, cl_op);
    }

    /* Step Stone trick:
    If the match occurs only after a fixed letter (or fixed two letters),
    we can skip the complex procedure untill we find the letter(s). */
    switch (self->fIndexOfStepStone) {
    case NO_STONE:
        return ktre_does_match(self, in_subj, in_subj_size, in_start_ofst, cl_op);
    case ONE_STONE:
        s1 = self->fStepStone[0];
        for (i = in_start_ofst; i < in_subj_size; i++) {
            if (in_subj[i] == s1) {
                break;
            }
        }
        return ktre_does_match(self, in_subj, in_subj_size, i, 0);
    case ONE_CL_STONE:
        s1 = self->fStepStone[0];
        for (i = in_start_ofst; i < in_subj_size; i++) {
            c = in_subj[i];
            c = REGEXPKT_CASELESS_CHAR(c);
            if (c == s1) {
                break;
            }
        }
        return ktre_does_match(self, in_subj, in_subj_size, i, FRegExp_FLAG_CASELESS);
     /* we can quickly answer when regex is just a letter like /a/ */
     case ONE_LETTER_SP:
        s1 = self->fStepStone[0];
        for (i = in_start_ofst; i < in_subj_size; i++) {
            c = in_subj[i];
            if (cl_op) {
                c = REGEXPKT_CASELESS_CHAR(c);
            }
            if (c == s1) {
                REGEXPKT_MATCH_RETURN(i, i + 1);
            }
        }
        REGEXPKT_NO_MATCH_RETURN;
     case TWO_STONE:
        if (in_subj_size < 2) {
            REGEXPKT_NO_MATCH_RETURN;
        }
        s1 = self->fStepStone[0];
        s2 = self->fStepStone[1];
        for (i = in_start_ofst; i < in_subj_size - 1; i++) {
            if ((in_subj[i] == s1) && (in_subj[i+1] == s2)) {
                break;
            }
        }
        return ktre_does_match(self, in_subj, in_subj_size, i, 0);
     case TWO_CL_STONE:
        if (in_subj_size < 2) {
            REGEXPKT_NO_MATCH_RETURN;
        }
        s1 = self->fStepStone[0];
        s2 = self->fStepStone[1];
        for (i = in_start_ofst; i < in_subj_size - 1; i++) {
            c = in_subj[i];
            c = REGEXPKT_CASELESS_CHAR(c);
            if (c == s1) {
                c = in_subj[i+1];
                c = REGEXPKT_CASELESS_CHAR(c);
                if (c == s2) {
                    break;
                }
            }
        }
        return ktre_does_match(self, in_subj, in_subj_size, i, FRegExp_FLAG_CASELESS);
     /* We can quickly answer when regex is just two letters like /ab/ */
     case TWO_LETTER_SP:
        if (in_subj_size < 2) {
            REGEXPKT_NO_MATCH_RETURN;
        }
        s1 = self->fStepStone[0];
        s2 = self->fStepStone[1];
        for (i = in_start_ofst; i < in_subj_size - 1; i++) {
            c = in_subj[i];
            if (cl_op) {
                c = REGEXPKT_CASELESS_CHAR(c);
            }
            if (c == s1) {
                c = in_subj[i+1];
                if (cl_op) {
                    c = REGEXPKT_CASELESS_CHAR(c);
                }
                if (c == s2) { REGEXPKT_MATCH_RETURN(i, i + 2); }
            }
        }
        REGEXPKT_NO_MATCH_RETURN;
    default:
        return ktre_does_match(self, in_subj, in_subj_size, in_start_ofst, cl_op);
    }
}

/* Return the matched start and end offset.
 regexpkt does NOT support submatching, so always returns
 only the start offset and the end offset of the matching string.
 (So, in_index shoud be allways 0.) */
sii_bool
FKTRE_MatchedOffset(FRegExp *self_, sii_int in_index, sii_int *out_start, sii_int *out_end)
{
    FKTRE *self = sii_down_cast(FKTRE *, self_);

    if ((self->fIsMatch) && (in_index == 0)) {
        *out_start = self->fHeadOffset;
        *out_end   = self->fLastOffset;
        return sii_true;
    } else {
        return sii_false;
    }
}

/* Return the number of the max offset. regexpkt does NOT support
  submatching, so return 1 always */
sii_int
FKTRE_MaxOffsets(FRegExp *self_)
{
    /* FKTRE *self = sii_down_cast(FKTRE *, self_); */

    return 1;
}

#ifdef SII_CONFIG_DEBUG
sii_bool
FKTRE_DebugDumpCode(FRegExp *self_)
{
    /* FKTRE *self = sii_down_cast(FKTRE *, self_); */

    return sii_false;
}
#endif
