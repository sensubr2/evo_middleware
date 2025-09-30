/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_KTRE_INTERNAL_H
#define SII_KTRE_INTERNAL_H

/* debug options */
#define REGEXPKT_DEBUG
#undef REGEXPKT_DEBUG

SII_BEGIN_C_LINKAGE

/* maximum of the sizes of regex pattern and subject text.*/
/* might be needed to set the proper value. */
#define SII_KT_MAX_REGEXPATTERN_SIZE SII_INT_MAX
#define SII_KT_MAX_SUBJECT_SIZE SII_INT_MAX

/* Numbers for tokens of operators and special states.
   Since UTF-16 does not use integers over 0x110000, they are safe. */
#define OVER_UNICODEAREA 0x110000

#define CAT_OP     0x200000
#define OR_OP      0x200001
#define STAR_OP    0x200002
#define PLUS_OP    0x200003
#define QUEST_OP   0x200004

#define MATCH_ST   0x200010
#define SPLIT_ST   0x200011
#define EMPTY_ST   0x200012
#define EPSILON_ST 0x200013


/* Index for step stone argorithm */
#define NO_STONE      0
#define ONE_STONE     1
#define ONE_CL_STONE  2
#define ONE_LETTER_SP 3
#define TWO_STONE     4
#define TWO_CL_STONE  5
#define TWO_LETTER_SP 6

/* useful macro function */
#define REGEXPKT_CASELESS_CHAR(c) (((c) < 128)? cFRegExp_ASCIITableUpper[c]:regexp_non_ascii_upper(c))

#define REGEXPKT_MATCH_RETURN(HO, LO) self->fHeadOffset=(HO); self->fLastOffset=(LO); self->fIsMatch=sii_true; return 1

#define REGEXPKT_NO_MATCH_RETURN self->fIsMatch=sii_false; return FRegExp_ERR_E_NOMATCH

/*
 *  Data structures
 */

/* The state of NFA */
typedef struct FKTREState_ FKTREState;
struct FKTREState_ {
    sii_int fValue;
    FKTREState *fNext;
    FKTREState *fNext2;
};

/* A set of NFA states, i.e., a state of DFA */
typedef struct FKTREStateSet_ FKTREStateSet;
struct FKTREStateSet_
{
    FKTREState **fStateP;
    sii_int fNumOfStates;  /* number of the members */
};

/* The regular expression object */
typedef struct FKTRE_ FKTRE;
struct FKTRE_ {
    FRegExp fBase;
    FKTREState *fNfaStart;  /* address of Starting state of NFA */
    FKTREState *fNfaFloor;  /* starting address of NFA data block */
    FKTREState **fWorkingMemoryP; /* working memory for exec session */
    sii_int fNumChar; /* number of characters in NFA */
#ifdef REGEXPKT_DEBUG
    sii_int fNumBranch; /* number of states (only for debug for the present)*/
#endif
    sii_int fHeadOffset; /* for matching offsets of a given subject */
    sii_int fLastOffset;
    sii_bool fIsMatch;
    sii_int fOption;
    sii_int fIndexOfStepStone; /* For step stone trick */
    sii_wchar fStepStone[2];
};

/* structure for a fragment of NFA */
typedef struct FKTREFragment_ FKTREFragment;
typedef union FKTREOpenArrows_ FKTREOpenArrows;
struct FKTREFragment_ {
    FKTREState *fStart;
    FKTREOpenArrows *fOut;
};
union FKTREOpenArrows_ {
    FKTREOpenArrows *fNext;
    FKTREState *fState;
};


/* Essential functions */
sii_int ktre_precompile(sii_wchar *in_regex_pat, sii_int in_regex_arrysize, sii_int *out_pcexp,
        sii_int *out_pcexp_arrysize_pt, sii_int *out_erroroffset, sii_bool *out_assert_op);

sii_bool ktre_weave_nfa(FBag *in_bag, sii_int *in_pcexp, sii_int in_pcexp_size, sii_int in_options,
        FKTREState *in_nfafloor, sii_int *out_nm_branch, sii_int *out_nm_char, FKTREState **nfastart);

sii_int ktre_does_match(FKTRE *regexp, sii_wchar *in_subj, sii_int in_subj_size, sii_int in_start_offset,
        sii_int in_cl_option);

sii_int ktre_anc_does_match(FKTRE *regexp, sii_wchar *in_subj, sii_int in_subj_size, sii_int start_offset,
        sii_int in_cl_option);

#ifdef REGEXPKT_DEBUG
/* For debug use only.  */
void dbg_print_precomp(sii_int *exp, sii_int exp_size);
void dbg_print_regexpkt(FKTRE *rgx);
void dbg_print_stateset(FKTREStateSet *ss);
#endif

SII_END_C_LINKAGE

#endif
