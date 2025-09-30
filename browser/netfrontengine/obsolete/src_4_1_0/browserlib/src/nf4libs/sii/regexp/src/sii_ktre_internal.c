/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/*   sii_ktre_internal.c
    Internal functions for K.Thompson's regular expression engine,

    A regular expression library based on the famous article:
    "Regular Expression Matching Can Be Simple And Fast" by Russ Cox (2007).

Scope:
    This library concentrates on simple regular expressions, i.e.,
    only with classic meta characteres and their escapes.
    The algorithm is essentially K.Thompson's NFA-DFA.
    But this may be extended as far as it can keep the simplicity
    and the power of Thompson's algorithm.
    For examples, to implement a submatching, to make it faster
    with a transformation to DFA, etc. may be the reasonable targets.

Supported functions:
  * Support "|", "*", "+", "?", and the simplest classes like [abc]
    and their escaped meta characters, and the escaped escape "\\".
      NOT support the classes like [a-k], or [^A-K1-5]
      NOT support ".", i.e., the class of all characters.
  * Support NONE, CASELESS, ANCHORED options.

    <Remark>
*   does NOT support the brackets "("and ")" essentially because
*   "back reference" seems very hard to implement with Thompson's NFA.
*   On the other hand, "grouping" is very easy. A good news is that
*   "submatching" is possible with Thompson. So, if we find a good
*   way to cut off only "back reference", we can add the brackets
*   to handle "grouping" and "submatching".
*   To find an algorithm for "back reference" that goes well
*   with Thompson's NFA-DFA seems to be a big challenge.
*/

#include <sii/regexp.h>
#include "regexp_internal.h"
#include "ktre_internal.h"

/*
 *   Part 1: Precompile.
 *

(Part 2: small functions, Part 3: Weave NFA, Part 4: Run on NFA,
 and Appendix: Debug Tools).

  Compile a given regular expression to a so-called "postfix" one
 or "inverse Poland" one:
(Example: "a*b|c[de]*|f"  --> a STAR b CAT c d e OR STAR CAT f OR OR ).
  Return the error code in the precompiling session.
*/

static void
write_catop(sii_int *exp, sii_int *jp, sii_int *nm_oprnd_p)
{
    if (*nm_oprnd_p > 1) {
        (*nm_oprnd_p)--;
        exp[*jp] = CAT_OP;
        (*jp)++;
    }
}

static void
flush_op(sii_int *exp, sii_int *jp, sii_int *nm_oprnd_p, sii_int op_code, sii_int lastnum)
{
    while ((*nm_oprnd_p)-- > lastnum) {
        exp[*jp] = op_code;
        (*jp)++;
    }
}

#define REGEXPKT_ERR_RETURN(errornum) {*err_offsetp = i; return (errornum);}
#define REGEXPKT_CANNOT_REPEAT(i) ((nm_oprnd == 0) || \
        (((rgx[(i)-1] == '*') || (rgx[(i)-1] == '+') || (rgx[(i)-1] == '?')) \
       && (rgx[(i)-2] != '\\')))
sii_int
ktre_precompile(sii_wchar *rgx, sii_int rgx_size, sii_int *exp, sii_int *exp_sizep, sii_int *err_offsetp, sii_bool *assert_op)
{
    sii_int i;
    sii_int j;
    sii_int nm_oprnd;
    sii_int nm_or;
    sii_int nm_inclas;
    sii_wchar nextc;
    sii_bool top_assert;

    j = 0;
    nm_oprnd = 0;
    nm_or = 0;
    nm_inclas = 0;
    top_assert = sii_false;

    for (i = 0; i < rgx_size; i++) {
        switch (rgx[i]) {
        case '(': case ')': case '{': case  '}': case '$': case '.':
            /* out of scope */
            REGEXPKT_ERR_RETURN(FRegExp_ERR_C98);
            break;
        case '^':
            if (i == 0) {
                top_assert = sii_true;
            } else {
                REGEXPKT_ERR_RETURN(FRegExp_ERR_C98);
            }
            break;
        case '|':
            if (top_assert) {
                REGEXPKT_ERR_RETURN(FRegExp_ERR_C98);
            }
            if (nm_oprnd == 0) {
                /* For empty match (like /|/, /|a/, etc.) */
                exp[j++] = EPSILON_ST;
                nm_oprnd++;
            }
            if (i + 1 == rgx_size) {
                write_catop(exp, &j, &nm_oprnd);
                exp[j++] = EPSILON_ST;
            }
            flush_op(exp, &j, &nm_oprnd, CAT_OP, 1);
            nm_or++;
            break;
        case '*': case '+':
            if (REGEXPKT_CANNOT_REPEAT(i)) {
                REGEXPKT_ERR_RETURN(FRegExp_ERR_C08);
            }
            exp[j++] = ((rgx[i] == '*') ? STAR_OP : PLUS_OP);
            break;
        case '?':
            if (REGEXPKT_CANNOT_REPEAT(i)) {
                /* might be 'Non-greedy' expression (out of scope) */
                REGEXPKT_ERR_RETURN(FRegExp_ERR_C98);
            }
            exp[j++] = QUEST_OP;
            break;
        case '[':
            write_catop(exp, &j, &nm_oprnd);
            if (i + 1 == rgx_size) {
                REGEXPKT_ERR_RETURN(FRegExp_ERR_C06);
            }
            i++;
            if (rgx[i] == ']') {
                /* For empty class */
                exp[j++] = EMPTY_ST;
                nm_oprnd++;
                break;
            }
            for ( ; rgx[i] != ']'; i++) {
                if (i + 1 == rgx_size) {
                    REGEXPKT_ERR_RETURN(FRegExp_ERR_C06);
                }
                if ((rgx[i] == '^') || (rgx[i] == '-') || (rgx[i] == '\\') || (rgx[i] == '[')) {
                    REGEXPKT_ERR_RETURN(FRegExp_ERR_C98);
                }
                exp[j++] = rgx[i];
                nm_inclas++;
            }
            if (nm_inclas > 0) {
                flush_op(exp, &j, &nm_inclas, OR_OP, 1);
                nm_oprnd++;
            }
            break;
        case ']':
            /* missing the pair ']' */
            REGEXPKT_ERR_RETURN(FRegExp_ERR_C07);
            break;
        case '\\':
            if (i + 1 == rgx_size) {
                /* \ at the end */
                REGEXPKT_ERR_RETURN(FRegExp_ERR_C01);
            }
            nextc = rgx[++i];
            if (!((nextc == '|') || (nextc == '*') || (nextc == '+')
             || (nextc == '?') || (nextc == '[') || (nextc == ']')
             || (nextc == '.') || (nextc == '^') || (nextc == '$')
             || (nextc == '\\'))) {
                REGEXPKT_ERR_RETURN(FRegExp_ERR_C98);
            }
            /* ! Fall through to defalut (the usual literal characters) ! */
        default:
            write_catop(exp, &j, &nm_oprnd);
            exp[j++] = rgx[i];
            nm_oprnd++;
            break;
        }
    SII_ASSERT_MSG((0  <= nm_oprnd) && (nm_oprnd  <= 2), "0 <= nm_oprnd <= 2 broken");
    SII_ASSERT_MSG((0  <= nm_or), "0 <= nm_or broken");
    }

    flush_op(exp, &j, &nm_oprnd, CAT_OP, 1);
    flush_op(exp, &j, &nm_or, OR_OP, 0);

    *exp_sizep =  j;
    *assert_op = top_assert;
    REGEXPKT_ERR_RETURN(FRegExp_ERR_C00);    /* no error */
}

/*
 *  Part 2: small functions to make NFA.
 */

/* the values of NFA state.
 c == MATCH_ST means that the state has no arrows out, i.e., the matching state.
 c == SPLIT_ST means that the state has unlabeled arrows to out and out2.
 c == the other (i.e, c is a usual UTF-16 char value) means that
      the state has a labeled arrow with a character c to out.
 */

SII_PRIVATE FKTREState SII_ROM MatchState = {MATCH_ST, sii_nil, sii_nil};

static void
set_state(FKTREState *s, sii_int c, FKTREState *out, FKTREState *out2)
{
    s->fValue = c;
    s->fNext = out;
    s->fNext2 = out2;
}

/* Create an arrow list that contains only one outp.*/
static FKTREOpenArrows *
make_singleton(FKTREState **outp)
{
    FKTREOpenArrows *a;

    a = sii_down_cast(FKTREOpenArrows *, outp);
    a->fNext = sii_nil;
    return a;
}

/* Link the open arrows in the list to the state.*/
static void
knot(FKTREOpenArrows *list, FKTREState *s)
{
    FKTREOpenArrows *n;

    while (list) {
        n = list->fNext;
        list->fState = s;
        list = n;
    }
}

/* Append the two lists of open arrows */
static FKTREOpenArrows *
append(FKTREOpenArrows *list1, FKTREOpenArrows *list2)
{
    FKTREOpenArrows *result;

    result = list1;
    while (list1->fNext) {
        list1 = list1->fNext;
    }
    list1->fNext = list2;
    return result;
}

/*
 * Part 3: Weave NFA.
 *
    Compile the precompiled expression to NFA and return the address
    of starting state of NFA, which is NOT necessarily the same as
    the starting address of the data block of NFA, i.e. nfafloorp.
    Usually they are different from each other.
*/

/* NFA weaving function */
#ifdef PUSH
#undef PUSH
#endif
#define PUSH(s) (*stackp++ = s)
#ifdef POP
#undef POP
#endif
#define POP()   (*--stackp)
#ifdef SET_FRAG
#undef SET_FRAG
#endif
#define SET_FRAG(frag, start, out)\
    ((void)((frag).fStart = (start), (frag).fOut = (out)))

sii_bool
ktre_weave_nfa(FBag *in_bag, sii_int *pcexp, sii_int pcexp_size, sii_int in_options, FKTREState *nfafloor, sii_int *nm_branchp, sii_int *nm_charp, FKTREState **nfastartp)
{
    sii_int i;
    sii_int c;
    sii_int nm_branch;
    sii_int nm_char;
    sii_int cl_op;
    FKTREFragment f;
    FKTREFragment f1;
    FKTREFragment f2;
    FKTREFragment tmpf;
    FKTREFragment *stack;
    FKTREFragment *stackp;
    FKTREState *nfa;

    stack = FBag_NewItem(in_bag, sii_sizeof(FKTREFragment) * pcexp_size);
    if (!stack) {
        return sii_false;
    }
    stackp = stack;

    cl_op = in_options & FRegExp_FLAG_CASELESS;
    nfa = nfafloor;
    nm_branch = 0;
    nm_char = 0;

    for (i = 0; i < pcexp_size; i++) {
        switch (pcexp[i]) {
        case CAT_OP:
            f2 = POP();
            f1 = POP();
            knot(f1.fOut, f2.fStart);
            SET_FRAG(tmpf, f1.fStart, f2.fOut);
            PUSH(tmpf);
            break;
        case OR_OP:
            f2 = POP();
            f1 = POP();
            set_state(nfa , SPLIT_ST, f1.fStart, f2.fStart);
            nm_branch++;
            SET_FRAG(tmpf, nfa, append(f1.fOut, f2.fOut));
            PUSH(tmpf);
            nfa++;
            break;
        case STAR_OP:
            f = POP();
            set_state(nfa, SPLIT_ST, f.fStart, sii_nil);
            nm_branch++;
            knot(f.fOut, nfa);
            SET_FRAG(tmpf, nfa, make_singleton(&nfa->fNext2));
            PUSH(tmpf);
            nfa++;
            break;
        case PLUS_OP:
            f = POP();
            set_state(nfa, SPLIT_ST, f.fStart, sii_nil);
            nm_branch++;
            knot(f.fOut, nfa);
            SET_FRAG(tmpf, f.fStart, make_singleton(&nfa->fNext2));
            PUSH(tmpf);
            nfa++;
            break;
        case QUEST_OP:
            f = POP();
            set_state(nfa, SPLIT_ST, f.fStart, sii_nil);
            nm_branch++;
            SET_FRAG(tmpf, nfa, append(f.fOut, make_singleton(&nfa->fNext2)));
            PUSH(tmpf);
            nfa++;
            break;
        case EPSILON_ST:
            set_state(nfa, SPLIT_ST, sii_const_cast(FKTREState *, &MatchState), sii_const_cast(FKTREState *, &MatchState));
            nm_branch++;
            SET_FRAG(tmpf, nfa, make_singleton(&nfa->fNext));
            PUSH(tmpf);
            nfa++;
            break;
        default:    /* usual literal characters */
            c = pcexp[i];
            if (cl_op) {
                c = REGEXPKT_CASELESS_CHAR(c);
            }
            set_state(nfa, c, sii_nil, sii_nil);
            nm_char++;
            SET_FRAG(tmpf, nfa, make_singleton(&nfa->fNext));
            PUSH(tmpf);
            nfa++;
            break;
        }
    }

    f = POP();
    SII_ASSERT_MSG(stackp == stack, "stackp does not point the floor.");
    FBag_DeleteItem(in_bag, stack);
    knot(f.fOut, sii_const_cast(FKTREState *, &MatchState));
    *nm_branchp = nm_branch;
    *nm_charp = nm_char;

    *nfastartp = f.fStart;
    return sii_true;
}
#undef SET_FRAG
#undef PUSH
#undef POP

/*
 *  Part 4: Run on NFA.
 */

/* ss has already had the state s or not */
static sii_bool
have_state(FKTREStateSet *ss, FKTREState *s, sii_int nm_state)
{
    sii_int i;
    FKTREState **st_arry;

    st_arry = ss->fStateP;
    for (i = 0; i < nm_state; i++) {
        if (*st_arry++ == s) {
             return sii_true;
        }
    }
    return sii_false;
}

/* add a state s to a FStateSet ss if ss does not have s already.
   If s is SPLIT_ST, follow the arrows and add the pointed two states.*/
#define PUSH(s) (*stackp++ = s)
#define POP()   (*--stackp)
#ifdef STACK_TOP
#undef STACK_TOP
#endif
#define STACK_TOP  (*(stackp - 1))
void
add_state(FKTREStateSet *ss, FKTREState *s, FKTREState **stack)
{
    sii_int nm_state;
    FKTREState *last_state;
    FKTREState *right_state;
    FKTREState **stackp;
    FKTREState **st_arry;

    SII_ASSERT_MSG(s != sii_nil, "s shoud not be sii_nil");

    nm_state = ss->fNumOfStates;

    if (s->fValue != SPLIT_ST) {
        if (have_state(ss, s, nm_state)) {
            return;
        }
        ss->fStateP[nm_state] = s;
        (ss->fNumOfStates)++;
        return;
    }

    st_arry = ss->fStateP + nm_state;
    stackp = stack;
    for (;;) {
        /* adding the left state rocedure */
        do {
            PUSH(s);
            s = s->fNext;
        } while (s->fValue == SPLIT_ST);
        last_state = STACK_TOP;
        if (!have_state(ss, s, nm_state)) {
            *st_arry++ = s;
            nm_state++;
        }

        /* adding the right state procedure */
        for (;;) {
            right_state = STACK_TOP->fNext2;
            if ((right_state->fValue == SPLIT_ST)) {
                if (last_state == right_state) {
                    last_state = POP();
                } else {
                    s = right_state;
                    break;
                }
            } else {
                if (!have_state(ss, right_state, nm_state)) {
                    *st_arry++ = right_state;
                    nm_state++;
                }
                last_state = POP();
            }

            if (stackp == stack) {
                /* All traverse is done */
                ss->fNumOfStates = nm_state;
                return;
            }
        }
    }
}

/* simple version of the above add_state() without check of doubling s */
void
simple_add_state(FKTREStateSet *ss, FKTREState *s, FKTREState **stack)
{
    sii_int nm_state;
    FKTREState *last_state;
    FKTREState *right_state;
    FKTREState **stackp;
    FKTREState **st_arry;

    SII_ASSERT_MSG(s != sii_nil, "s shoud not be sii_nil");

    if (s->fValue != SPLIT_ST) {
        ss->fStateP[ss->fNumOfStates] = s;
        (ss->fNumOfStates)++;
        return;
    }

    nm_state = ss->fNumOfStates;
    st_arry = ss->fStateP + nm_state;
    stackp = stack;
    for (;;) {
        /* adding the left state rocedure */
        do {
            PUSH(s);
            s = s->fNext;
        } while (s->fValue == SPLIT_ST);
        last_state = STACK_TOP;
        *st_arry++ = s;
        nm_state++;

        /* adding the right state procedure */
        for (;;) {
            right_state = STACK_TOP->fNext2;
            if ((right_state->fValue == SPLIT_ST)) {
                if (last_state == right_state) {
                    last_state = POP();
                } else {
                    s = right_state;
                    break;
                }
            } else {
                *st_arry++ = right_state;
                nm_state++;
                last_state = POP();
            }

            if (stackp == stack) {
                /* All traverse is done */
                ss->fNumOfStates = nm_state;
                return;
            }
        }
    }
}

#undef PUSH
#undef POP
#undef STACK_TOP

/* step from a current SteteSet to a next StateSet with a character c.
   Return false if the next state is nothing. */
static sii_bool
step(FKTREStateSet *curr_ss, sii_int c, FKTREStateSet *next_ss, FKTREState **stack)
{
    sii_int i;
    sii_int n;
    FKTREState *s;
    FKTREState **t;

    next_ss->fNumOfStates = 0;
    n = curr_ss->fNumOfStates;
    SII_ASSERT_MSG(n > 0, "curr_ss should have a member.");
    s = curr_ss->fStateP[0];

    if (n == 1) {
        if ((s->fValue) == c) {
            simple_add_state(next_ss, s->fNext, stack);
        }
        return next_ss->fNumOfStates;
    }

    t = curr_ss->fStateP;
    SII_ASSERT_MSG(n > 0, "curr_ss should have a member");
    for (i = 0; i < n ; i++) {
        if (((*t)->fValue) == c) {
            add_state(next_ss, (*t)->fNext, stack);
        }
        t++;
    }
    return next_ss->fNumOfStates;
}

/* The current StateSet has the MatchState or not. */
static sii_bool
is_matchstate(FKTREStateSet *ss)
{
    sii_int i;
    sii_int n;
    FKTREState **t;

    t = ss->fStateP;
    if ((n = ss->fNumOfStates) == 1) {
        return (*t == &MatchState);
    }
    for (i = 0; i < n; i++) {
        if ((*t++) == &MatchState) {
            ss->fNumOfStates = i + 1; /* For ECMA-like alt's behaviour */
            return sii_true;
        }
    }
    return sii_false;
}


/* Run a subject sequence on the NFA from the start state
   to determine if it reaches the Match state or not. */
sii_int
ktre_does_match(FKTRE *self, sii_wchar *subj, sii_int subj_size, sii_int start_ofst, sii_int cl_op)
{
    sii_int i;
    sii_int j;
    sii_int c;
    sii_int msize;
    sii_int last_ofst;
    sii_wchar *cp;
    sii_bool is_startss;
    sii_bool in_match;
    FKTREStateSet ss0;
    FKTREStateSet ss1;
    FKTREStateSet ss2;
    FKTREStateSet *curr_ss;
    FKTREStateSet *next_ss;
    FKTREStateSet *temp_ss;
    FKTREState **stack;

    /* memory for "juggling" to skip re-computing the starting state */
    msize =  self->fNumChar + 2;
    ss0.fStateP = self->fWorkingMemoryP;
    ss1.fStateP = ss0.fStateP + msize;
    ss2.fStateP = ss1.fStateP + msize;
    /* memory for stack in add_state() */
    stack = ss2.fStateP + msize;

    /* start setting */
    ss0.fNumOfStates = 0;
    add_state(&ss0, self->fNfaStart, stack);
    curr_ss = &ss0;
    next_ss = &ss1;
    temp_ss = &ss2;
    is_startss = sii_true;
    in_match = is_matchstate(curr_ss);
	last_ofst = 0; /* just to avoid compiler warning */

    for (j = start_ofst; j < subj_size; j++) {
        cp = subj + j;
        for (i = j; i < subj_size; i++) {
#ifdef REGEXPKT_DEBUG
            SII_DP(("\n READ (%c): j = %d, i = %d", subj[i], j, i));
            dbg_print_stateset(curr_ss);
#endif
            c = *cp++;
            if (cl_op) {
                c = REGEXPKT_CASELESS_CHAR(c);
            }
            /* "Juggling" to skip re-computing the starting state set. */
            if (step(curr_ss, c, next_ss, stack)) {
                if (is_matchstate(next_ss)) {
                    in_match = sii_true;
                    last_ofst = i + 1;
                }
                if (is_startss) {
                    /* start ss --> usual ss */
                    curr_ss = next_ss;
                    next_ss = temp_ss;
                    is_startss = sii_false;
                } else {
                    /* usual ss --> usual ss */
                    temp_ss = curr_ss;
                    curr_ss = next_ss;
                    next_ss = temp_ss;
                }
            } else {
                if (in_match) {
                    REGEXPKT_MATCH_RETURN(j, i);
                }
                if (is_startss) {
                    /* start ss -> start ss */
                    goto NEXT_START_OFFSET; /* For the speed. */
                } else {
                    /* usual ss --> start ss */
                    temp_ss = curr_ss;
                    curr_ss = &ss0;
                    is_startss = sii_true;
                    goto NEXT_START_OFFSET;
                }
            }
        }
        /* Special case: Reach the end of the subject in regex */
        if (in_match) {
            REGEXPKT_MATCH_RETURN(j, last_ofst);
        }
        /* else, usual ss --> start ss */
        temp_ss = curr_ss;
        curr_ss = &ss0;
        is_startss = sii_true;

NEXT_START_OFFSET:
        /* try the next start offset */
        continue;
    }

    /* Special case: Match at the start offset and the end of the subject */
    if (in_match) {
        REGEXPKT_MATCH_RETURN(start_ofst, start_ofst);
    }
    self->fIsMatch = sii_false;
    return FRegExp_ERR_E_NOMATCH;
}

/* ANCHORED special version of the above does_match() */
sii_int
ktre_anc_does_match(FKTRE *self, sii_wchar *subj, sii_int subj_size, sii_int start_ofst, sii_int cl_op)
{
    sii_int i;
    sii_int c;
    sii_int msize;
    sii_int last_ofst;
    sii_wchar *cp;
    sii_bool in_match;
    FKTREStateSet ss0;
    FKTREStateSet ss1;
    FKTREStateSet *curr_ss;
    FKTREStateSet *next_ss;
    FKTREStateSet *temp_ss;
    FKTREState **stack;

    /* memory for "swaping" of current and next state set */
    msize = self->fNumChar + 2;
    ss0.fStateP = self->fWorkingMemoryP;
    ss1.fStateP = ss0.fStateP + msize;
    /* memory for stack in add_state() */
    stack = ss1.fStateP + msize;

    /* start setting */
    ss0.fNumOfStates = 0;
    add_state(&ss0, self->fNfaStart, stack);
    curr_ss = &ss0;
    next_ss = &ss1;
    in_match = is_matchstate(curr_ss);
    last_ofst = start_ofst;

    cp = subj + start_ofst;
    for (i = start_ofst; i < subj_size; i++) {
#ifdef REGEXPKT_DEBUG
            SII_DP(("\n ANC READ (%c): i = %d", subj[i], i));
            dbg_print_stateset(curr_ss);
#endif
        c = *cp++;
        if (cl_op) {
            c = REGEXPKT_CASELESS_CHAR(c);
        }
        if (step(curr_ss, c, next_ss, stack)) {
            if (is_matchstate(next_ss)) {
                in_match = sii_true;
                last_ofst = i + 1;
            }
            temp_ss = curr_ss;
            curr_ss = next_ss;
            next_ss = temp_ss;
        } else {
            if (in_match) {
                REGEXPKT_MATCH_RETURN(start_ofst, i);
            }
            self->fIsMatch = sii_false;
            return FRegExp_ERR_E_NOMATCH;
        }
    }
    /* Special case: Reach the end of the subject in regex */
    REGEXPKT_MATCH_RETURN(start_ofst, last_ofst);
}

/*
 *  Appendix: Tools for debug. Do NOT use except debugging session.
 */
#ifdef REGEXPKT_DEBUG
void
dbg_print_precomp(sii_int *exp, sii_int exp_size)
{
    sii_int i;
    SII_DP(("<Precomiled data>"));
    for (i = 0; i < exp_size; i++) {
       SII_DPW(("%p:  %c\t%d", &exp[i], exp[i], exp[i]));
       switch (exp[i]) {
       case CAT_OP:
           SII_DP(("  <CAT>"));
           break;
       case OR_OP:
           SII_DP(("  <OR>"));
           break;
       case STAR_OP:
           SII_DP(("  <STAR>"));
           break;
       case QUEST_OP:
           SII_DP(("  <QUEST>"));
           break;
       case PLUS_OP:
           SII_DP(("  <PLUS>"));
           break;
       default:
           SII_DPW(("\n"));
           break;
       }
    }
}

void
dbg_print_regexpkt(FKTRE *rgx)
{
    sii_int i;
    sii_int nm_states;

    nm_states = rgx->fNumChar + rgx->fNumBranch;
    SII_DP(("<FKTRE Object Data:>"));
    SII_DP(("Startstate address: %p,  FKTRE top adress: %p",
                rgx->fNfaStart, rgx->fNfaFloor));
    SII_DP(("Num of States: %d (Char %d, Branch %d), Head Offset: %d, Last Offset: %d",
                nm_states, rgx->fNumChar, rgx->fNumBranch, rgx->fHeadOffset, rgx->fLastOffset));
    SII_DP(("Option: %d", rgx->fOption));
    switch (rgx->fIndexOfStepStone) {
    case NO_STONE:
        SII_DP(("StepStone: NO"));
        break;
    case ONE_STONE:
        SII_DP(("StepStone: ONE, stepstone(%c)", rgx->fStepStone[0]));
        break;
    case ONE_CL_STONE:
        SII_DP(("StepStone: ONE_CL, stepstone(%c)", rgx->fStepStone[0]));
        break;
    case ONE_LETTER_SP:
        SII_DP(("StepStone: ONE_SP, stepstone(%c)", rgx->fStepStone[0]));
        break;
    case TWO_STONE:
        SII_DP(("StepStone: TWO, stepstone(%c, %c)",
                    rgx->fStepStone[0], rgx->fStepStone[1]));
        break;
    case TWO_CL_STONE:
        SII_DP(("StepStone: TWO_CL, stepstone(%c, %c)",
                    rgx->fStepStone[0], rgx->fStepStone[1]));
        break;
    case TWO_LETTER_SP:
        SII_DP(("StepStone: TWO_SP, stepstone(%c, %c)",
                    rgx->fStepStone[0], rgx->fStepStone[1]));
        break;
    }
    for (i = 0; i < nm_states; i++) {
        if ((rgx->fNfaFloor[i]).fValue == SPLIT_ST) {
            SII_DPW(("%p: <SPLIT>\t", &(rgx->fNfaFloor)[i]));
        } else {
            SII_DPW(("%p: %c\t\t",
            &(rgx->fNfaFloor)[i], (rgx->fNfaFloor[i]).fValue));
        }
        SII_DPW(("(out: %p), (out2: %p)",
                    (rgx->fNfaFloor[i]).fNext, (rgx->fNfaFloor[i]).fNext2));
       if (&(rgx->fNfaFloor)[i] == rgx->fNfaStart)
           SII_DPW(("  = Start"));
       if (rgx->fNfaFloor[i].fValue == SPLIT_ST)
           SII_DPW(("  (Split)->->"));
       if (rgx->fNfaFloor[i].fNext == &MatchState)
           SII_DPW(("  -->Match!"));
       if (rgx->fNfaFloor[i].fNext2 == &MatchState)
           SII_DPW(("  -->Match!(2)"));
       SII_DPW(("\n"));
    }
}

void
dbg_print_stateset(FKTREStateSet *ss)
{
    sii_int i;
    SII_DP(("<StateSet> num of members: %d", ss->fNumOfStates));
    SII_DPW(("{"));
    for (i = 0; i < ss->fNumOfStates; i++) {
        SII_DPW((" %c(%p)", (ss->fStateP[i])->fValue,
                    ss->fStateP[i]));
    }
    SII_DP(("}"));
}

#endif
