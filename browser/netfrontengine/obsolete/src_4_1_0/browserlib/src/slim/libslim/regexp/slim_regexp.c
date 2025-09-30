/*
	slim_regexp.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#undef SLIM_CONFIG_REGEXP_DEBUG
/*#define SLIM_CONFIG_REGEXP_PREVIEW*/

#ifdef SLIM_CONFIG_REGEXP_DEBUG
#define SLIM_REGEXP_DPW(args) SLIM_DPW(args)
#define SLIM_REGEXP_DP(args) SLIM_DP(args)
#else
#define SLIM_REGEXP_DPW(args) {}
#define SLIM_REGEXP_DP(args) {}
#endif

#define slim_ss_dpw(iss) {SLIM_REGEXP_DPW(("%.*s", SLIM_MIN((iss)->len, 256), (iss)->s));}
#define slim_ss_dp(iss) {SLIM_REGEXP_DP(("%.*s", SLIM_MIN((iss)->len, 256), (iss)->s));}

#define RegExp_Is8bit(c) (((c) & ~0xff) == 0)
#define slim_regexp_iswordchar(c) (RegExp_Is8bit(c) && (slim_isalnum(c) || (c) == SLIM_C('_')))

#if 0
static slim_bool
(slim_regexp_iswordchar)(slim_int in_c)
{
	return slim_regexp_iswordchar(in_c);
}
#endif

static slim_int
regexp_tolower(slim_int in_c, slim_int in_charset)
{
	slim_i18n_mbsinfo mbsinfo;
	slim_int c;
	if (in_c < 0x80)
		return slim_tolower(in_c);
	slim_i18n_getmbsinfo(&mbsinfo, in_charset);
	c = slim_i18n_wchartolower((slim_wchar)in_c, &mbsinfo);
	if (c < 0x80)
		return in_c; /* to support Canonicalize of ECMA 262 */
	return c;
}

static slim_int
regexp_toupper(slim_int in_c, slim_int in_charset)
{
	slim_i18n_mbsinfo mbsinfo;
	slim_int c;
	if (in_c < 0x80)
		return slim_toupper(in_c);
	slim_i18n_getmbsinfo(&mbsinfo, in_charset);
	c = slim_i18n_wchartoupper((slim_wchar)in_c, &mbsinfo);
	if (c < 0x80)
		return in_c; /* to support Canonicalize of ECMA 262 */
	return c;
}

static slim_int
regexp_format_wchar(slim_char *out_s, slim_int in_c, slim_int in_charset)
{
	slim_i18n_mbsinfo mbsinfo;
	SLIM_ASSERT(out_s != slim_nil);
	slim_i18n_getmbsinfo(&mbsinfo, in_charset);
	return slim_i18n_writewchar(in_c, out_s, SLIM_I18N_MBCHAR_MAXLEN, &mbsinfo);
}

static slim_bool
RegExp_TString_FormatWChar(TString self, TStringFormatCookie *inout_cookie, slim_int in_c,
					slim_int in_charset)
{
	if (!TString_FormatReserve(self, inout_cookie, SLIM_I18N_MBCHAR_MAXLEN))
		return slim_false;
	inout_cookie->fOffset += regexp_format_wchar(inout_cookie->fBuf + inout_cookie->fOffset, in_c, in_charset);
	return slim_true;
}

static slim_int
RegExp_ParseWChar(slim_char *in_s, slim_int in_l, slim_int in_charset, slim_int *out_c)
{
	slim_i18n_mbsinfo mbsinfo;
	slim_wchar wc;
	slim_int len;
	SLIM_ASSERT(out_c != slim_nil);
	if (in_l > 0) {
		slim_i18n_getmbsinfo(&mbsinfo, in_charset);
		len = slim_i18n_readwchar(&wc, in_s, in_l, &mbsinfo);
		if (len == 0) {
			*out_c = (slim_int)in_s[0];
			return in_l;
		}
		if (wc == -1) {
			wc = in_s[0];
		}
		*out_c = (slim_int)wc;
		return len;
	}
	*out_c = -1;
	return 0;
}

#define	SLIM_REGEXP_CLASS_EMPTY		0
#define	SLIM_REGEXP_CLASS_DIGIT		0x0001
#define	SLIM_REGEXP_CLASS_SPACE		0x0002
#define	SLIM_REGEXP_CLASS_WORD		0x0004

struct TRECharClass_ {
	TString fRange;
	slim_int fRangeLen;
	slim_bool fNeg;
	slim_short fClsSet;
	slim_short fClsNeg;
};
typedef struct TRECharClass_ TRECharClass;

static void
RECharClass_Range(slim_char **inout_s, slim_int *inout_l, slim_int *out_st,
				 slim_int *out_ed, slim_int in_charset)
{
	slim_char *s;
	slim_int l, l1, l2;

	s = *inout_s;
	l = *inout_l;
	if (l <= 0)
		return;
	l1 = RegExp_ParseWChar(s, l, in_charset, out_st);
	SLIM_SS_FORWARD(s, l, l1);
	SLIM_ASSERT(l1 > 0 && l > 0);
	l2 = RegExp_ParseWChar(s, l, in_charset, out_ed);
	SLIM_SS_FORWARD(s, l, l2);
	SLIM_ASSERT(l2 > 0);
	*inout_s = s;
	*inout_l = l;
}

static slim_bool
TRECharClass_Initialize(TRECharClass *self, TString in_rng, slim_int in_rng_len, slim_bool in_neg,
					   slim_short in_c_s, slim_short in_c_n)
{
	self->fRange = in_rng;
	self->fRangeLen = in_rng_len;
	self->fNeg = in_neg;
	self->fClsSet = in_c_s;
	self->fClsNeg = in_c_n;
	return slim_true;
}

static void
TRECharClass_Finalize(TRECharClass *self)
{
	if (self->fRange)
		TString_Delete(self->fRange);
	self->fRangeLen = 0;
}

static slim_bool
TRECharClass_IsEmpty(TRECharClass *self)
{
	return (self->fClsSet | self->fClsNeg) == SLIM_REGEXP_CLASS_EMPTY &&
		!self->fRange && !self->fNeg;
}

static void
TRECharClass_Info(TRECharClass *self, slim_bool *out_neg, TString *out_ts,
				slim_int *out_ts_len, slim_short *out_cls_set, slim_short *out_cls_neg)
{
	*out_ts = self->fRange;
	*out_ts_len = self->fRangeLen;
	*out_neg = self->fNeg;
	*out_cls_set = self->fClsSet;
	*out_cls_neg = self->fClsNeg;
}

static slim_bool
TRECharClass_ContainChar(TRECharClass *self, slim_int in_c, slim_bool in_icase, slim_int in_charset)
{
	slim_int l, c1, c2, c_c;
	slim_char *s;
	slim_bool neg;
	TString ts;
	slim_short cls_set, cls_neg;

	TRECharClass_Info(self, &neg, &ts, &l, &cls_set, &cls_neg);
	if (cls_set & cls_neg)
		goto cls_matched;
	if (in_c < 256) {
		if ((cls_set & SLIM_REGEXP_CLASS_DIGIT) && slim_isdigit(in_c) ||
			(cls_set & SLIM_REGEXP_CLASS_SPACE) && slim_isspace(in_c) ||
			(cls_set & SLIM_REGEXP_CLASS_WORD) && slim_regexp_iswordchar(in_c))
			goto cls_matched;
		if ((cls_neg & SLIM_REGEXP_CLASS_DIGIT) && !slim_isdigit(in_c) ||
			(cls_neg & SLIM_REGEXP_CLASS_SPACE) && !slim_isspace(in_c) ||
			(cls_neg & SLIM_REGEXP_CLASS_WORD) && !slim_regexp_iswordchar(in_c))
			goto cls_matched;
	}
	if (ts) {
		s = TString_Lock(ts);
		while(l > 0) {
			RECharClass_Range(&s, &l, &c1, &c2, in_charset);
			/* Ugh!: optimize */
			if (!in_icase) {
				if (c1 <= in_c && in_c <= c2)
					goto cls_matched2;
			} else {
				if (c1 <= (c_c = regexp_tolower(in_c, in_charset)) && c_c <= c2 ||
					c1 <= (c_c = regexp_toupper(in_c, in_charset)) && c_c <= c2)
					goto cls_matched2;
			}
		}
		TString_Unlock(ts);
	}
	/* not matched */
	return neg;

cls_matched2:
	TString_Unlock(ts);
cls_matched:
	return !neg;
}

#if 0
static slim_bool
TRECharClass_HasCommon(TRECharClass *in_set1, TRECharClass *in_set2)
{
	/* Ugh!: optimize */
	return slim_true;
}
#endif

#ifdef SLIM_CONFIG_REGEXP_DEBUG
static void
TRECharClass_DebugPrint(TRECharClass *self)
{
	slim_split_ss ss;

	SLIM_REGEXP_DPW(("["));
	if (self->fNeg)
		SLIM_REGEXP_DPW(("^"));
	if (self->fClsSet & SLIM_REGEXP_CLASS_DIGIT)
		SLIM_REGEXP_DPW(("\\d"));
	if (self->fClsSet & SLIM_REGEXP_CLASS_SPACE)
		SLIM_REGEXP_DPW(("\\s"));
	if (self->fClsSet & SLIM_REGEXP_CLASS_WORD)
		SLIM_REGEXP_DPW(("\\w"));
	if (self->fClsNeg & SLIM_REGEXP_CLASS_DIGIT)
		SLIM_REGEXP_DPW(("\\D"));
	if (self->fClsNeg & SLIM_REGEXP_CLASS_SPACE)
		SLIM_REGEXP_DPW(("\\S"));
	if (self->fClsNeg & SLIM_REGEXP_CLASS_WORD)
		SLIM_REGEXP_DPW(("\\W"));
	ss.s = TString_Locate(self->fRange);
	ss.len = self->fRangeLen;
	slim_ss_dpw(&ss);
	TString_Unlocate(self->fRange);
	SLIM_REGEXP_DPW(("]"));
}
#else
#define TRECharClass_DebugPrint(self) {}
#endif /* SLIM_CONFIG_REGEXP_DEBUG */

#define TRegExpTree_Initialize(tree) (TTree_Initialize(&(tree)->fBase))
#define TRegExpTree_Finalize(tree) (TTree_Finalize(&(tree)->fBase))
#define TRegExpTree_SetRoot(tree,re) (TTree_SetRoot(&(tree)->fBase, (re)))
#define TRegExpTree_NextSibling(tree,re) (TTree_Next(&(tree)->fBase, (re)))
#define TRegExpTree_PrevSibling(tree,re) (TTree_Prev(&(tree)->fBase, (re)))
#define TRegExpTree_FirstChild(tree,re) (TTree_FirstChild(&(tree)->fBase, (re)))
#define TRegExpTree_LastChild(tree,re) (TTree_LastChild(&(tree)->fBase, (re)))
#define TRegExpTree_Parent(tree,re) (TTree_Parent(&(tree)->fBase,(re)))
#define TRegExpTree_ChainChildAfter(tree,parent,after,re) (TTree_ChainChildAfter(&(tree)->fBase, (parent), (after), (re)))
#define TRegExpTree_ChainChildFirst(tree,parent,re) (TTree_ChainChildFirst(&(tree)->fBase, (parent), (re)))
#define TRegExpTree_ChainChildBefore(tree,parent,before,re) (TTree_ChainChildBefore(&(tree)->fBase, (parent), (before), (re)))
#define TRegExpTree_ChainChildLast(tree,parent,re) (TTree_ChainChildLast(&(tree)->fBase, (parent), (re)))
#define TRegExpTree_Unchain(tree,re) (TTree_Unchain(&(tree)->fBase, (re)))
#define TRegExpTree_IsChained(tree,re) (TTree_IsChained(&(tree)->fBase, (re)))
#define TRegExpTree_IsChild(tree,re,parent) (TTree_IsChild(&(tree)->fBase, (re), (parent)))
#define TRegExpTree_IsParent(tree,re,child) (TTree_IsParent(&(tree)->fBase, (re), (child)))
#define TRegExpTree_IsDescendant(tree,re,ancestor) (TTree_IsDescendant(&(tree)->fBase, (re), (ancestor)))
#define TRegExpTree_IsAncestor(tree,re,descendant) (TTree_IsAncestor(&(tree)->fBase, (re), (descendant)))

#define TRegExpTree_NewItem(tree,size) (TTree_NewItem(&(tree)->fBase, (size)))
#define TRegExpTree_Remove(tree,re) (TTree_Remove(&(tree)->fBase, (re)))
#define TRegExp_Lock(tree,re) (TTree_LockItem(&(tree)->fBase, (re)))
#define TRegExp_Unlock(tree,re) (TTree_UnlockItem(&(tree)->fBase, (re)))
#define TRegExp_Locate(tree,re) (TTree_LocateItem(&(tree)->fBase, (re)))
#define TRegExp_Unlocate(tree,re) (TTree_UnlocateItem(&(tree)->fBase, (re)))

#define TRegExpTree_BeginVisit(tree,pix, visit) (TTree_BeginVisit(&(tree)->fBase,(pix),(visit)))
#define TRegExpTree_EndVisit(tree,visit) (TTree_EndVisit(&(tree)->fBase,(visit)))
#define TRegExpTree_VisitAt(tree,pix, visit) (TTree_VisitAt(&(tree)->fBase,(pix),(visit)))
#define TRegExpTree_VisitNextSibling(tree,visit) (TTree_VisitNext(&(tree)->fBase,(visit)))
#define TRegExpTree_VisitPrevSibling(tree,visit) (TTree_VisitPrev(&(tree)->fBase,(visit)))
#define TRegExpTree_VisitParent(tree,visit) (TTree_VisitParent(&(tree)->fBase,(visit)))
#define TRegExpTree_VisitFirstChild(tree,visit) (TTree_VisitFirstChild(&(tree)->fBase,(visit)))
#define TRegExpTree_VisitLastChild(tree,visit) (TTree_VisitLastChild(&(tree)->fBase,(visit)))

#define TRegExpTree_Tidy(classe, re) (TRegExp_Delete((classe), (TRegExp)(re)))

enum {
	SLIM_RETYPE_ROOT,
	SLIM_RETYPE_DISJUNCTION,
	SLIM_RETYPE_ALTERNATIVE,
	SLIM_RETYPE_PAREN,
	SLIM_RETYPE_EMPTY,
	SLIM_RETYPE_CHARSEQ,
	SLIM_RETYPE_DECIMALESCAPE,
	SLIM_RETYPE_WILDCARD,
	SLIM_RETYPE_LINEHEAD,
	SLIM_RETYPE_LINETAIL,
	SLIM_RETYPE_WORDBORDER,
	SLIM_RETYPE_NONE_WORDBORDER,
	SLIM_RETYPE_DIGIT,
	SLIM_RETYPE_NONE_DIGIT,
	SLIM_RETYPE_SPACE,
	SLIM_RETYPE_NONE_SPACE,
	SLIM_RETYPE_WORD,
	SLIM_RETYPE_NONE_WORD,
	SLIM_RETYPE_CLASS,
	SLIM_RETYPE_DISJUNCTION2,	/* for parsing */
	SLIM_RETYPES
};

#define SLIM_RETYPE_PARENQ (1 << 29)
#define SLIM_RETYPE_QUANTIFIER (1 << 30)
#define SLIM_RETYPE_QUANTIFIER2 (1 << 28)

struct iTRegExpRoot_ {
	slim_int fType;
	slim_int fFlag;
	slim_int fParenCount;
	slim_int fUseCount;
};
typedef struct iTRegExpRoot_ iTRegExpRoot;

struct iTRegExpDisjunction_ {
	slim_int fType;
	TRECharClass fSet;
};
typedef struct iTRegExpDisjunction_ iTRegExpDisjunction;

struct iTRegExpAlternative_ {
	slim_int fType;
};
typedef struct iTRegExpAlternative_ iTRegExpAlternative;

struct iTRegExpParen_ {
	slim_int fType;
	slim_int fParenIndex;
};
typedef struct iTRegExpParen_ iTRegExpParen;

struct iTRegExpParenQ_ {
	slim_int fType;
	slim_int fParenQType;
};
typedef struct iTRegExpParenQ_ iTRegExpParenQ;

struct iTRegExpQuantifier_ {
	slim_int fType;
	slim_int fMin;
	slim_int fMax;
	slim_int fGreedy;
	slim_int fParenIndex;
	slim_int fParenCount;
	slim_int fAtomLength;
};
typedef struct iTRegExpQuantifier_ iTRegExpQuantifier;

struct iTRegExpEmpty_ {
	slim_int fType;
};
typedef struct iTRegExpEmpty_ iTRegExpEmpty;

struct iTRegExpCharSeq_ {
	slim_int fType;
	TString	fCharSeq;
	slim_int fSeqLen;
};
typedef struct iTRegExpCharSeq_ iTRegExpCharSeq;

struct iTRegExpDecimalEscape_ {
	slim_int fType;
	slim_int fParenIndex;
};
typedef struct iTRegExpDecimalEscape_ iTRegExpDecimalEscape;

struct iTRegExpCharType_ {
	slim_int fType;
};
typedef struct iTRegExpCharType_ iTRegExpCharType;

struct iTRegExpCharClass_ {
	slim_int fType;
	TRECharClass fSet;
};
typedef struct iTRegExpCharClass_ iTRegExpCharClass;

#define iTRegExp_Type(iself) (((iTRegExpEmpty *)iself)->fType)

static slim_int
TRegExp_TreeType(TRegExpClass *in_class, slim_pix self)
{
	slim_int type;
	type = iTRegExp_Type(TRegExp_Locate(&in_class->fTree, self));
	TRegExp_Unlocate(&in_class->fTree, self);
	return type;
}

static slim_pix
RegExpRoot_New(TRegExpClass *in_class, slim_int in_flag, slim_int in_p_c)
{
	slim_pix t;
	iTRegExpRoot *it;

	t = TRegExpTree_NewItem(&in_class->fTree, sizeof(iTRegExpRoot));
	if (t) {
		it = TRegExp_Locate(&in_class->fTree, t);
		it->fType = SLIM_RETYPE_ROOT;
		it->fFlag = in_flag;
		it->fParenCount = in_p_c;
		it->fUseCount = 1;
		TRegExp_Unlocate(&in_class->fTree, t);
	}
	return t;
}

void
TRegExpRoot_SetFlag(TRegExpClass *in_class, slim_pix self, slim_int in_flag)
{
	iTRegExpRoot *it;

	SLIM_ASSERT(TRegExp_TreeType(in_class, self) == SLIM_RETYPE_ROOT);

	it = TRegExp_Locate(&in_class->fTree, self);
	it->fFlag = in_flag;
	TRegExp_Unlocate(&in_class->fTree, self);
}

slim_int
TRegExpRoot_ParenCount(TRegExpClass *in_class, slim_pix self)
{
	iTRegExpRoot *it;
	slim_int p_c;

	SLIM_ASSERT(TRegExp_TreeType(in_class, self) == SLIM_RETYPE_ROOT);

	it = TRegExp_Locate(&in_class->fTree, self);
	p_c = it->fParenCount;
	TRegExp_Unlocate(&in_class->fTree, self);
	return p_c;
}

slim_int
TRegExpRoot_Flag(TRegExpClass *in_class, slim_pix self)
{
	iTRegExpRoot *it;
	slim_int flag;

	SLIM_ASSERT(TRegExp_TreeType(in_class, self) == SLIM_RETYPE_ROOT);

	it = TRegExp_Locate(&in_class->fTree, self);
	flag = it->fFlag;
	TRegExp_Unlocate(&in_class->fTree, self);
	return flag;
}

static slim_pix
RegExpDisjunction_New(TRegExpClass *in_class)
{
	slim_pix t;
	iTRegExpDisjunction *it;

	t = TRegExpTree_NewItem(&in_class->fTree, sizeof(iTRegExpDisjunction));
	if (t) {
		it = TRegExp_Locate(&in_class->fTree, t);
		it->fType = SLIM_RETYPE_DISJUNCTION;
		TRECharClass_Initialize(&it->fSet, slim_nil, 0, slim_false, SLIM_REGEXP_CLASS_EMPTY, SLIM_REGEXP_CLASS_EMPTY);
		TRegExp_Unlocate(&in_class->fTree, t);
	}
	return t;
}

static slim_pix
RegExpAlternative_New(TRegExpClass *in_class)
{
	slim_pix t;
	iTRegExpAlternative *it;

	t = TRegExpTree_NewItem(&in_class->fTree, sizeof(iTRegExpAlternative));
	if (t) {
		it = TRegExp_Locate(&in_class->fTree, t);
		it->fType = SLIM_RETYPE_ALTERNATIVE;
		TRegExp_Unlocate(&in_class->fTree, t);
		return t;
	}
	return slim_pix_nil;
}

static slim_pix
RegExpParen_New(TRegExpClass *in_class, slim_int in_p_i)
{
	iTRegExpParen *it;
	slim_pix t;

	t = TRegExpTree_NewItem(&in_class->fTree, sizeof(iTRegExpParen));
	if (t) {
		it = TRegExp_Locate(&in_class->fTree, t);
		it->fType = SLIM_RETYPE_PAREN;
		it->fParenIndex = in_p_i;
		TRegExp_Unlocate(&in_class->fTree, t);
	}
	return t;
}

#ifdef SLIM_CONFIG_REGEXP_DEBUG
static slim_int
TRegExpParen_ParenIndex(TRegExpClass *in_class, slim_pix self)
{
	slim_int p_i;

	SLIM_ASSERT(TRegExp_TreeType(in_class, self) == SLIM_RETYPE_PAREN);

	p_i = ((iTRegExpParen *)TRegExp_Locate(&in_class->fTree, self))->fParenIndex;
	TRegExp_Unlocate(&in_class->fTree, self);
	return p_i;
}
#endif

static slim_pix
RegExpParenQ_New(TRegExpClass *in_class, slim_int in_p_type)
{
	iTRegExpParenQ *it;
	slim_pix t;

	t = TRegExpTree_NewItem(&in_class->fTree, sizeof(iTRegExpParenQ));
	if (t) {
		it = TRegExp_Locate(&in_class->fTree, t);
		it->fType = SLIM_RETYPE_PARENQ;
		it->fParenQType = in_p_type;
		TRegExp_Unlocate(&in_class->fTree, t);
	}
	return t;
}

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
#ifdef SLIM_CONFIG_DEBUG
static slim_int
TRegExpParenQ_ParenQType(TRegExpClass *in_class, slim_pix self)
{
	slim_int p_type;

	SLIM_ASSERT(TRegExp_TreeType(in_class, self) == SLIM_RETYPE_PARENQ);

	p_type = ((iTRegExpParenQ *)TRegExp_Locate(&in_class->fTree, self))->fParenQType;
	TRegExp_Unlocate(&in_class->fTree, self);
	return p_type;
}
#endif
#else
static slim_int
TRegExpParenQ_ParenQType(TRegExpClass *in_class, slim_pix self)
{
	slim_int p_type;
	
	SLIM_ASSERT(TRegExp_TreeType(in_class, self) == SLIM_RETYPE_PARENQ);
	
	p_type = ((iTRegExpParenQ *)TRegExp_Locate(&in_class->fTree, self))->fParenQType;
	TRegExp_Unlocate(&in_class->fTree, self);
	return p_type;
}
#endif

static slim_pix
RegExpQuantifier_New(TRegExpClass *in_class, slim_int in_min, slim_int in_max, slim_int in_greedy,
					 slim_int in_p_i, slim_int in_p_c, slim_int in_ll)
{
	slim_pix t;
	iTRegExpQuantifier *it;

	t = TRegExpTree_NewItem(&in_class->fTree, sizeof(iTRegExpQuantifier));
	if (t) {
		it = TRegExp_Locate(&in_class->fTree, t);
		it->fType = SLIM_RETYPE_QUANTIFIER;
		it->fMin = in_min;
		it->fMax = in_max;
		it->fGreedy = in_greedy;
		it->fParenIndex = in_p_i;
		it->fParenCount = in_p_c;
		it->fAtomLength = in_ll;
		TRegExp_Unlocate(&in_class->fTree, t);
	}
	return t;
}

#define iTRegExpQuantifier_Info(iself, min, max, greedy, i, c, ll) {*min = (iself)->fMin;\
	*max = (iself)->fMax; *greedy = (iself)->fGreedy; *i = (iself)->fParenIndex;\
	*c = (iself)->fParenCount; *ll = (iself)->fAtomLength;\
}

#ifdef SLIM_CONFIG_REGEXP_DEBUG
static void
TRegExpQuantifier_Info(TRegExpClass *in_class, slim_pix self, slim_int *out_min, slim_int *out_max,
						 slim_int *out_greedy, slim_int *out_p_i, slim_int *out_p_c,
						 slim_int *out_ll)
{
	iTRegExpQuantifier *itree;

	itree = TRegExp_Locate(&in_class->fTree, self);
	iTRegExpQuantifier_Info(itree, out_min, out_max, out_greedy,
		out_p_i, out_p_c, out_ll);
	TRegExp_Unlocate(&in_class->fTree, self);
}
#endif

static slim_int
iTRegExpQuantifier_Min(iTRegExpQuantifier *iself)
{
	SLIM_ASSERT(iTRegExp_Type(iself) == SLIM_RETYPE_QUANTIFIER);
	return iself->fMin;
}

#ifdef SLIM_CONFIG_REGEXP_PREVIEW
static slim_int
TRegExpQuantifier_Min(TRegExpClass *in_class, slim_pix self)
{
	slim_int min;
	min = iTRegExpQuantifier_Min(TRegExp_Locate(&in_class->fTree, self));
	TRegExp_Unlocate(&in_class->fTree, self);
	return min;
}
#endif

static void
TRegExpQuantifier_SetAtomLength(TRegExpClass *in_class, slim_pix self, slim_int in_ll)
{
	SLIM_ASSERT(TRegExp_TreeType(in_class, self) == SLIM_RETYPE_QUANTIFIER);
	((iTRegExpQuantifier *)TRegExp_Locate(&in_class->fTree, self))->fAtomLength = in_ll;
	TRegExp_Unlocate(&in_class->fTree, self);
}

static slim_pix
RegExpEmpty_New(TRegExpClass *in_class)
{
	slim_pix t;
	iTRegExpEmpty *it;

	t = TRegExpTree_NewItem(&in_class->fTree, sizeof(iTRegExpEmpty));
	if (t) {
		it = TRegExp_Locate(&in_class->fTree, t);
		it->fType = SLIM_RETYPE_EMPTY;
		TRegExp_Unlocate(&in_class->fTree, t);
	}
	return t;
}

static slim_pix
RegExpCharSeq_New(TRegExpClass *in_class, slim_char *in_s, slim_int in_l)
{
	TString ts;
	iTRegExpCharSeq *it;
	slim_pix t;

	SLIM_FROM_PUSH(SLIM_REGEXP_FROM_REGEXP);
	ts = String_NewSS(in_s, in_l);
	SLIM_FROM_POP();
	if (ts) {
		t = TRegExpTree_NewItem(&in_class->fTree, sizeof(iTRegExpCharSeq));
		if (t) {
			it = TRegExp_Locate(&in_class->fTree, t);
			it->fType = SLIM_RETYPE_CHARSEQ;
			it->fCharSeq = ts;
			it->fSeqLen = in_l;
			TRegExp_Unlocate(&in_class->fTree, t);
			return t;
		}
		TString_Delete(ts);
	}
	return slim_pix_nil;
}

#ifdef SLIM_CONFIG_REGEXP_PREVIEW
static TString
TRegExpCharSeq_CharSeq(TRegExpClass *in_class, slim_pix self)
{
	TString ts;

	SLIM_ASSERT(TRegExp_TreeType(in_class, self) == SLIM_RETYPE_CHARSEQ);

	ts = ((iTRegExpCharSeq *)TRegExp_Locate(&in_class->fTree, self))->fCharSeq;
	TRegExp_Unlocate(&in_class->fTree, self);
	return ts;
}
#endif

static slim_int
TRegExpCharSeq_SeqLen(TRegExpClass *in_class, slim_pix self)
{
	slim_int len;

	SLIM_ASSERT(TRegExp_TreeType(in_class, self) == SLIM_RETYPE_CHARSEQ);

	len = ((iTRegExpCharSeq *)TRegExp_Locate(&in_class->fTree, self))->fSeqLen;
	TRegExp_Unlocate(&in_class->fTree, self);
	return len;
}

static slim_pix
RegExpDecimalEscape_New(TRegExpClass *in_class, slim_int in_p_c)
{
	slim_pix t;
	iTRegExpDecimalEscape *it;

	t = TRegExpTree_NewItem(&in_class->fTree, sizeof(iTRegExpDecimalEscape));
	if (t) {
		it = TRegExp_Locate(&in_class->fTree, t);
		it->fType = SLIM_RETYPE_DECIMALESCAPE;
		it->fParenIndex = in_p_c;
		TRegExp_Unlocate(&in_class->fTree, t);
	}
	return t;
}

#define iTRegExpDecimalEscape_ParenIndex(iself) ((iself)->fParenIndex)

#if 0
static slim_int
TRegExpDecimalEscape_ParenIndex(TRegExpClass *in_class, slim_pix self)
{
	slim_int p_i;

	SLIM_ASSERT(TRegExp_TreeType(self) == SLIM_RETYPE_DECIMALESCAPE);

	p_i = ((iTRegExpDecimalEscape *)TRegExp_Locate(&in_class->fTree, self))->fParenIndex;
	TRegExp_Unlocate(&in_class->fTree, self);
	return p_i;
}
#endif

static slim_pix
RegExpCharType_New(TRegExpClass *in_class, slim_int in_char_type)
{
	slim_pix t;

	t = TRegExpTree_NewItem(&in_class->fTree, sizeof(iTRegExpCharType));
	if (t) {
		((iTRegExpCharType*)TRegExp_Locate(&in_class->fTree, t))->fType = in_char_type;
		TRegExp_Unlocate(&in_class->fTree, t);
	}
	return t;
}

static slim_pix
RegExpCharClass_New(TRegExpClass *in_class, slim_bool in_neg, TString in_ts, slim_int in_ts_len, slim_short in_cls_set,
				slim_short in_cls_neg)
{
	iTRegExpCharClass *it;
	slim_pix t;

	t = TRegExpTree_NewItem(&in_class->fTree, sizeof(iTRegExpCharClass));
	if (t) {
		it = TRegExp_Locate(&in_class->fTree, t);
		it->fType = SLIM_RETYPE_CLASS;
		TRECharClass_Initialize(&it->fSet, in_ts, in_ts_len, in_neg, in_cls_set, in_cls_neg);
		TRegExp_Unlocate(&in_class->fTree, t);
	}
	return t;
}

#if 0
static void
iTRegExpCharClass_Info(iTRegExpCharClass *iself, slim_bool *out_neg, TString *out_ts,
					slim_int *out_cls_set, slim_int *out_cls_neg)
{
	SLIM_ASSERT(iTRegExp_Type(iself) == SLIM_RETYPE_CLASS);

	*out_neg = iself->fNeg;
	*out_ts = iself->fCharSeq;
	*out_cls_set = iself->fClsSet;
	*out_cls_neg = iself->fClsNeg;
}

static void
TRegExpCharClass_Info(TRegExpClass *in_class, slim_pix self, slim_bool *out_neg, TString *out_ts, slim_int *out_ts_len,
					slim_int *out_cls_set, slim_int *out_cls_neg)
{
	iTRegExpCharClass *it;

	it = TRegExp_Locate(self);
	TRECharClass_Info(&it->fSet, out_neg, out_ts, out_ts_len, out_cls_set, out_cls_neg);
	TRegExp_Unlocate(self);
}
#endif

static slim_bool
TREArray_Initialize(TREArray *self, slim_int in_itemsize)
{
	self->fItems = 0;
	return TSpecArray_Initialize(&(self)->fArray, in_itemsize);
}

static void
TREArray_Finalize(TREArray *self)
{
	self->fItems = 0;
	TSpecArray_Finalize(&(self)->fArray);
}

static slim_int
TREArray_Append(TREArray *self, void *in_item)
{
	slim_int index;

	SLIM_ASSERT(TSpecArray_Length(&(self)->fArray) >= self->fItems);

	if (TSpecArray_Length(&(self)->fArray) == self->fItems) {
		index = TSpecArray_Append(&(self)->fArray, in_item);
		if (index == -1) {
			return -1;
		}
	} else {
		if (in_item)
			TSpecArray_SetItem(&(self)->fArray, self->fItems, in_item);
	}
	self->fItems++;
	return self->fItems - 1;
}

static void
TREArray_RemoveLast(TREArray *self)
{
	SLIM_ASSERT(self->fItems > 0);
	self->fItems--;
}

#define SLIM_REARRAY_MAX_RESERVEDITEMS	10

static void
TREArray_MakeEmpty(TREArray *self)
{
	if (TSpecArray_Length(&(self)->fArray) > SLIM_REARRAY_MAX_RESERVEDITEMS) {
		TSpecArray_MakeEmpty(&(self)->fArray);
	}
	self->fItems = 0;
}

#define TREArray_Length(self) ((self)->fItems)
#define TREArray_IsEmpty(self) TSpecArray_IsEmpty(&(self)->fArray)
#define TREArray_GetItem(self,index,item) TSpecArray_GetItem(&(self)->fArray,(index),(item))
#define TREArray_SetItem(self,index,item) TSpecArray_SetItem(&(self)->fArray,(index),(item))
#define TREArray_LockItem(self,index) TSpecArray_LockItem(&(self)->fArray,(index)) 
#define TREArray_UnlockItem(self,index) TSpecArray_UnlockItem(&(self)->fArray,(index)) 
#define TREArray_LocateItem(self,index) TSpecArray_LocateItem(&(self)->fArray,(index)) 
#define TREArray_UnlocateItem(self,index) TSpecArray_UnlocateItem(&(self)->fArray,(index))
#define TREArray_BeginVisit(self,index,visit) TSpecArray_BeginVisit(&(self)->fArray, (index), (visit)) 
#define TREArray_EndVisit(self,visit) TSpecArray_EndVisit(&(self)->fArray,visit)
#define TREArray_VisitAt(self,index,visit) TSpecArray_VisitAt(&(self)->fArray,(index),(visit)) 

/* parse */

struct TREParseState_ {
	slim_pix fNode;
	slim_int fNodeType;
	slim_int fChar;
};
typedef struct TREParseState_ TREParseState;

struct TREParse_ {
	TRegExpClass *fClass;
	slim_split_ss ss[2];
	slim_int fChar;
	slim_int fLastChar;	/* '/' */
	slim_int fParenIndex;
	slim_int fError;
	slim_int fCharSet; /* multibyte */
	TREArray fParseStack;
};
typedef struct TREParse_ TREParse; 

#define TREParse_PeekcX(self) ((self)->fChar)
#define TREParse_Peekc(self) ((self)->fChar != (self)->fLastChar ? (self)->fChar : -1)
#define TREParse_PeekcEscape(self) (TREParse_PeekcX(self))
#define TREParse_PeekcClass(self) (TREParse_PeekcX(self))

static void
TREParse_Nextc(TREParse *self)
{
	slim_i18n_mbsinfo mbsinfo;
	slim_wchar wc;
	slim_int len;

	if (self->ss[0].len <= 0) {
		self->fChar = -1;
		return;
	}
	
	slim_i18n_getmbsinfo(&mbsinfo, self->fCharSet);
	len = slim_i18n_readwchar(&wc, self->ss[0].s, self->ss[0].len, &mbsinfo);
	if (len == 0) {
		wc = -1;
		len = self->ss[0].len;
	}
	if (wc == -1) {
		wc = (slim_wchar)self->ss[0].s[0];
	}
	self->ss[1].s = self->ss[0].s;
	self->ss[1].len = len;
	SLIM_SS_FORWARD(self->ss[0].s, self->ss[0].len, len);
	self->fChar = (slim_int)wc;
}

/*
	in_c may not equal self->fLastChar. 
*/

static slim_bool
TREParse_Matchc(TREParse *self, slim_int in_c)
{
	SLIM_ASSERT(in_c != self->fLastChar);

	if (TREParse_Peekc(self) == in_c) {
		TREParse_Nextc(self);
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TREParse_Initialize(TREParse *self, TRegExpClass *in_class, slim_char *in_s, slim_int in_l,
					slim_int in_charset, slim_int in_l_c)
{
	slim_bool b;

	self->fClass = in_class;
	SLIM_SPLIT_SS_SET(self->ss[0], in_s, in_l);
	self->fParenIndex = 0;
	self->fLastChar = in_l_c;
	self->fCharSet = in_charset;
	self->fError = SLIM_REGEXP_ERR_NOERR;
	TREParse_Nextc(self);
	SLIM_FROM_PUSH(SLIM_REGEXP_FROM_REGEXP);
	b = TREArray_Initialize(&self->fParseStack, sizeof(TREParseState));
	SLIM_FROM_POP();
	return b;
}

static void
TREParse_Finalize(TREParse *self)
{
	self->fClass = slim_nil;
	TREArray_Finalize(&self->fParseStack);
}

#define TREParse_CheckError(self) ((self)->fError != SLIM_REGEXP_ERR_NOERR)

static void
TREParse_ParseError(TREParse *self)
{
	SLIM_REGEXP_DP(("parse error"));
	self->fError = SLIM_REGEXP_ERR_PARSE;
}

static void
TREParse_MemoryError(TREParse *self)
{
	SLIM_REGEXP_DP(("memory error"));
	self->fError = SLIM_REGEXP_ERR_MEMORY;
}

static slim_int
TREParse_ParseSI(TREParse *self)
{
	slim_int i;
	SLIM_ASSERT(RegExp_Is8bit(TREParse_Peekc(self)) && slim_isdigit(TREParse_Peekc(self)));

	i = slim_ss_strtoi(self->ss[1].s, self->ss[1].len + self->ss[0].len,
		&self->ss[0].s, &self->ss[0].len, 0);
	TREParse_Nextc(self);
	return i;
}

static slim_int
TREParse_ParseHex(TREParse *self, slim_int in_dgt)
{
	slim_int radix, num, i, d, len;
	slim_char *s;

	len = self->ss[1].len + self->ss[0].len;
	s = self->ss[1].s;

	if (len < in_dgt)
		return -1;

	radix = 16;
	num = 0;
	for(i = 0; i < in_dgt; i++) {
		d = slim_ctoi(s[i]);
		if (d < 0 || d >= radix)
			return -1;
		num = num * radix + d;
	}
	SLIM_SPLIT_SS_SET(self->ss[0], s + in_dgt, len - in_dgt);
	TREParse_Nextc(self);
	return num;
}

/*
	digit
	digit,
	digit,digit
 */

static slim_bool
TREParse_DigitPair(TREParse *self, slim_int *out_min, slim_int *out_max)
{
	slim_int c;

	c = TREParse_Peekc(self);/* multibyte, Ugh!: */
	if (!RegExp_Is8bit(c) || !slim_isdigit(c))
		return slim_false;
	*out_min = TREParse_ParseSI(self);
	if (!TREParse_Matchc(self, SLIM_C(','))) {
		*out_max = *out_min;
		return slim_true;
	}
	c = TREParse_Peekc(self);
	if (!RegExp_Is8bit(c) || !slim_isdigit(c)) {
		*out_max = SLIM_INT_MAX;
		return slim_true;
	}
	*out_max = TREParse_ParseSI(self);
	return slim_true;
}

/* \0, \number */

static slim_int
TREParse_DecimalEscape(TREParse *self)
{
	slim_int c;

	if (TREParse_Matchc(self, SLIM_C('0')))
		return 0;	/* \0 */
	c = TREParse_Peekc(self);
	if (!RegExp_Is8bit(c) || !slim_isdigit(c))
		return -1;
	return TREParse_ParseSI(self);
}

/* (\)0 - (\)377
 NOTE:
	This function may return w-char;
*/

static slim_int
TREParse_OctalEscape(TREParse *self)
{
	slim_int c, i, len, n, n2, oct;
	slim_i18n_mbsinfo mbsinfo;
	slim_char *s;

	c = TREParse_Peekc(self);
	if (!RegExp_Is8bit(c) || !slim_isoct(c))
		return -1;
	s = self->ss[1].s;
	len = self->ss[1].len + self->ss[0].len;
	n = 0;
	for(i = 0; i < 3; i++) {
		if (len <= 0)
			break;
		oct = slim_ctoi(s[0]);
		if (oct < 0 || oct >= 8)
			break;
		n2 = n * 8 + oct;
		if (n2 > 255)
			break;
		n = n2;
		SLIM_SS_INC(s, len);
	}
	self->ss[0].s = s;
	self->ss[0].len = len;
	TREParse_Nextc(self);

	slim_i18n_getmbsinfo(&mbsinfo, self->fCharSet);
	return slim_i18n_uchartowchar(n, &mbsinfo);
}

/*
	t n v f r
	c [A-Za-z]
	x hex hex
	u hex hex hex hex
	other characters
NOTE:
	This function may return w-char;
*/

static slim_int
TREParse_CharacterEscape(TREParse *self)
{
	slim_i18n_mbsinfo mbsinfo;
	slim_int c;

	c = TREParse_PeekcEscape(self);
	if (c == -1)
		return -1;
	TREParse_Nextc(self);
	switch(c) {
		/* ControleEscape */
	case SLIM_C('t'):
		return SLIM_C('\t');
	case SLIM_C('n'):
		return SLIM_C('\n');
	case SLIM_C('v'):
		return SLIM_C('\v');
	case SLIM_C('f'):
		return SLIM_C('\f');
	case SLIM_C('r'):
		return SLIM_C('\r');
	case SLIM_C('c'):
		/* c ControleLetter */
		c = TREParse_PeekcEscape(self);
		if (RegExp_Is8bit(c) && slim_isalpha(c)) {
			TREParse_Nextc(self);
			return c & 31;
		}
		return SLIM_C('c');
	case SLIM_C('x'):
		/* x hex hex */
		c = TREParse_ParseHex(self, 2);
		slim_i18n_getmbsinfo(&mbsinfo, self->fCharSet);
		c = slim_i18n_uchartowchar(c, &mbsinfo);
		if (c != -1)
			return c;
		return SLIM_C('x');
	case SLIM_C('u'):
		/* u hex hex hex hex */
		c = TREParse_ParseHex(self, 4);
		slim_i18n_getmbsinfo(&mbsinfo, self->fCharSet);
		c = slim_i18n_uchartowchar(c, &mbsinfo);
		if (c != -1)
			return c;
		return SLIM_C('u');
	}
	return c;
}

#define SLIM_REGEXP_CLSATM_EOF (-1)
#define SLIM_REGEXP_CLSATM_SET (-2)

/*
	This function may return w-char. 
*/

static slim_int
TREParse_ClassAtom(TREParse *self, slim_short *inout_set, slim_short *inout_neg)
{
	slim_int c;

	switch(TREParse_PeekcClass(self)) {
	case -1:
	case SLIM_C(']'):
		return SLIM_REGEXP_CLSATM_EOF;
	case SLIM_C('\\'):
		TREParse_Nextc(self);
		switch(TREParse_PeekcEscape(self)) {
		case -1:
			TREParse_ParseError(self);
			return SLIM_REGEXP_CLSATM_EOF; /* -3; */
		case SLIM_C('b'):
			TREParse_Nextc(self);
			return SLIM_C('\b');
		default:
			c = TREParse_OctalEscape(self);
			if (c == -1) {
				c = TREParse_CharacterEscape(self);
			}
			if (c != -1)
				return c;
			return SLIM_REGEXP_CLSATM_EOF;
		case SLIM_C('w'):
			*inout_set |= SLIM_REGEXP_CLASS_WORD;
			break;
		case SLIM_C('W'):
			*inout_neg |= SLIM_REGEXP_CLASS_WORD;
			break;
		case SLIM_C('d'):
			*inout_set |= SLIM_REGEXP_CLASS_DIGIT;
			break;
		case SLIM_C('D'):
			*inout_neg |= SLIM_REGEXP_CLASS_DIGIT;
			break;
		case SLIM_C('s'):
			*inout_set |= SLIM_REGEXP_CLASS_SPACE;
			break;
		case SLIM_C('S'):
			*inout_neg |= SLIM_REGEXP_CLASS_SPACE;
		}
		TREParse_Nextc(self);
		return SLIM_REGEXP_CLSATM_SET;
	}
	c = TREParse_PeekcClass(self);
	TREParse_Nextc(self);
	return c;
}

static slim_pix
TREParse_Class(TREParse *self)
{
	slim_bool neg_flag;
	TString ts;
	TStringFormatCookie cookie;
	slim_int c, c2, len;
	slim_short cls_set, cls_neg;
	slim_pix pix;

	SLIM_FROM_PUSH(SLIM_REGEXP_FROM_REGEXP);
	ts = String_NewSS(slim_nil, 0);
	SLIM_FROM_POP();
	if (!ts)
		return slim_pix_nil;
	TString_ContinueFormat(ts, &cookie, 0);

	neg_flag = TREParse_Matchc(self, SLIM_C('^')); /* Ugh!: */
	cls_set = SLIM_REGEXP_CLASS_EMPTY;/* \d\s\w */
	cls_neg = SLIM_REGEXP_CLASS_EMPTY;/* \D\S\W */

	/*
		emca3 doesn't process ']' at the head of the class specially. 
		However, 
		Mozilla: '[]]' ==> '[\]]'
		Mozilla: '[^]]' ==> '[^]' + ']'
	*/
	if (TREParse_Matchc(self, SLIM_C(']'))) { /* Ugh!: */
		if (!TString_FormatSS(ts, &cookie, SLIM_T("]]"), 2))
			goto mem_err;
	}
	while((c = TREParse_ClassAtom(self, &cls_set, &cls_neg)) != SLIM_REGEXP_CLSATM_EOF) {
		if (c == SLIM_REGEXP_CLSATM_SET)
			continue;
		if (TREParse_Matchc(self, SLIM_C('-'))) { /* Ugh!: */
			if (TREParse_PeekcClass(self) != SLIM_C(']')) {
				c2 = TREParse_ClassAtom(self, &cls_set, &cls_neg);
				if (c2 >= 0) {
					/* [a-b] */
					if (c > c2) {
						TREParse_ParseError(self);
						goto prs_err;
					}
					if (!RegExp_TString_FormatWChar(ts, &cookie, c, self->fCharSet) ||
						!RegExp_TString_FormatWChar(ts, &cookie, c2, self->fCharSet))
						goto mem_err;
					continue;
				} else {
					/* [a- [eof], [a-\s], etc. */
					TREParse_ParseError(self);
					goto prs_err;
				}
			}
			/* [a-] */
			if (!TString_FormatSS(ts, &cookie, SLIM_T("--"), 2))
				goto mem_err;
		}
		/* [a] */
		if (!RegExp_TString_FormatWChar(ts, &cookie, c, self->fCharSet) ||
			!RegExp_TString_FormatWChar(ts, &cookie, c, self->fCharSet))
			goto mem_err;
	}/* **** the end of while **** */

	len = TString_EndFormat(ts, &cookie);
	pix = RegExpCharClass_New(self->fClass, neg_flag, ts, len, cls_set, cls_neg);
	if (!pix) {
		TREParse_MemoryError(self);
		TString_Delete(ts);
	}
	return pix;

mem_err:
	TREParse_MemoryError(self);
prs_err:
	TString_EndFormat(ts, &cookie);
	TString_Delete(ts);
	return slim_pix_nil;
}

static slim_bool
TREParse_CheckCharSeq(TREParse *self)
{
	slim_int ch1, ch2;

	if (TREParse_Peekc(self) == -1)
		return slim_false;

	ch1 = self->ss[1].s[0];
	ch2 = self->ss[1].s[1];
	switch(ch1) {
/*	case SLIM_C('}'):
	case SLIM_C(']'):
		SLIM_ASSERT(slim_false);
*/	case SLIM_C(')'):
	case SLIM_C('|'):
	case SLIM_C('/'):
	case SLIM_C('*'):
	case SLIM_C('+'):
	case SLIM_C('?'):
	case SLIM_C('{'):
	case SLIM_C('['):
	case SLIM_C('('):
	case SLIM_C('.'):
	case SLIM_C('^'):
	case SLIM_C('$'):
	case SLIM_C('\\'):
		return slim_false;
	default:
		switch(ch2) {
		case SLIM_C('*'):
		case SLIM_C('+'):
		case SLIM_C('?'):
		case SLIM_C('{'):
			return slim_false;
		default:
			return slim_true;
		}
	}
}

static slim_pix
TREParse_Term(TREParse *self)
{
	slim_int c, len;
	slim_pix t_l;
	slim_char buf[SLIM_I18N_MBCHAR_MAXLEN], *s;

	/* Atom */
	switch(TREParse_Peekc(self)) {
/*	case SLIM_C('}'):
	case SLIM_C(']'):*/
	case SLIM_C(')'):
	case SLIM_C('|'):
	case -1:
		SLIM_ASSERT(slim_false);
	case SLIM_C('*'):
	case SLIM_C('+'):
	case SLIM_C('?'):
/*	case SLIM_C('{'):*/
		TREParse_ParseError(self);
		return slim_pix_nil;

	case SLIM_C('^'):
		TREParse_Nextc(self);
		/* quantifier check */
		t_l = RegExpCharType_New(self->fClass, SLIM_RETYPE_LINEHEAD);
		break;

	case SLIM_C('$'):
		TREParse_Nextc(self);
		t_l = RegExpCharType_New(self->fClass, SLIM_RETYPE_LINETAIL);
		break;

	case SLIM_C('['):
		TREParse_Nextc(self);
		t_l = TREParse_Class(self);
		if (!t_l)
			return slim_pix_nil;
		if (!TREParse_Matchc(self, SLIM_C(']'))) {/* Ugh!: */
			TRegExpTree_Tidy(self->fClass, t_l);
			TREParse_ParseError(self);
			return slim_pix_nil;
		}
		break;

	case SLIM_C('('):
		TREParse_ParseError(self);
		return slim_pix_nil;

	case SLIM_C('.'):
		t_l = RegExpCharType_New(self->fClass, SLIM_RETYPE_WILDCARD);
		TREParse_Nextc(self);
		break;

	case SLIM_C('\\'):
		s = self->ss[0].s; len = self->ss[0].len;
		TREParse_Nextc(self);
		switch(TREParse_PeekcEscape(self)) {
		case -1:
			TREParse_ParseError(self);
			return slim_pix_nil;
		case SLIM_C('b'):
			TREParse_Nextc(self);
			t_l = RegExpCharType_New(self->fClass, SLIM_RETYPE_WORDBORDER);
			break;

		case SLIM_C('B'):
			TREParse_Nextc(self);
			t_l = RegExpCharType_New(self->fClass, SLIM_RETYPE_NONE_WORDBORDER);
			break;

		case SLIM_C('d'):
			t_l = RegExpCharType_New(self->fClass, SLIM_RETYPE_DIGIT);
			TREParse_Nextc(self);
			break;

		case SLIM_C('D'):
			t_l = RegExpCharType_New(self->fClass, SLIM_RETYPE_NONE_DIGIT);
			TREParse_Nextc(self);
			break;

		case SLIM_C('s'):
			t_l = RegExpCharType_New(self->fClass, SLIM_RETYPE_SPACE);
			TREParse_Nextc(self);
			break;

		case SLIM_C('S'):
			t_l = RegExpCharType_New(self->fClass, SLIM_RETYPE_NONE_SPACE);
			TREParse_Nextc(self);
			break;

		case SLIM_C('w'):
			t_l = RegExpCharType_New(self->fClass, SLIM_RETYPE_WORD);
			TREParse_Nextc(self);
			break;

		case SLIM_C('W'):
			t_l = RegExpCharType_New(self->fClass, SLIM_RETYPE_NONE_WORD);
			TREParse_Nextc(self);
			break;

		default:
			c = TREParse_DecimalEscape(self);
			if (c >= 1 && c <= self->fParenIndex) {
				t_l = RegExpDecimalEscape_New(self->fClass, c - 1);
				break;
			} else if (c == 0 || c > self->fParenIndex) {
				self->ss[0].s = s; self->ss[0].len = len;
				TREParse_Nextc(self);
				c = TREParse_OctalEscape(self);
			}
			if (c == -1) {
				c = TREParse_CharacterEscape(self);
			}
			SLIM_ASSERT(c >= 0);
			t_l = RegExpCharSeq_New(self->fClass, buf, regexp_format_wchar(buf, c, self->fCharSet));
		}
		break;

	default:
		{
			slim_char *str_start;
			slim_int str_len;

			str_start = self->ss[1].s;
			do {
				TREParse_Nextc(self);
			} while (TREParse_CheckCharSeq(self));

			if ((self->fChar == -1) && (self->fLastChar == -1)) {
				str_len = self->ss[1].s - str_start + 1;
			} else {
				str_len = self->ss[1].s - str_start;
			}

			t_l = RegExpCharSeq_New(self->fClass, str_start, str_len);
		}
	}

	if (!t_l) {
		TREParse_MemoryError(self);
	}
	return t_l;
}

static slim_bool
TREParse_PredictiveAtom(TREParse *self, slim_pix in_parent)
{
	slim_pix node;

	node = TREParse_Term(self);
	if (!node)
		return slim_false;
	TRegExpTree_ChainChildFirst(&self->fClass->fTree, in_parent, node);
	return slim_true;
}

static slim_bool
TREParse_PredictiveQuantifier(TREParse *self, slim_pix in_quantifier_pix)
{
	slim_int min, max, greedy;
	iTRegExpQuantifier *it;

	switch(TREParse_Peekc(self)) {
	case SLIM_C('*'):
		min = 0;
		max = SLIM_INT_MAX;
		break;
	case SLIM_C('+'):
		min = 1;
		max = SLIM_INT_MAX;
		break;
	case SLIM_C('?'):
		min = 0;
		max = 1;
		break;
	case SLIM_C('{'):
		TREParse_Nextc(self);
		if (!TREParse_DigitPair(self, &min, &max))
			return slim_false;
		if (TREParse_Peekc(self) != SLIM_C('}')) {
			TREParse_ParseError(self);
			return slim_false;
		}
		break;
	default:
		return slim_false;
	}
	TREParse_Nextc(self);

	greedy = !TREParse_Matchc(self, SLIM_C('?'));

	it = TRegExp_Locate(&self->fClass->fTree, in_quantifier_pix);
	SLIM_ASSERT(it->fType == SLIM_RETYPE_QUANTIFIER);
	it->fMin = min;
	it->fMax = max;
	it->fGreedy = greedy;
	if (it->fParenIndex < self->fParenIndex) {
		it->fParenCount = self->fParenIndex - it->fParenIndex;
	} else {
		it->fParenIndex = -1;
		it->fParenCount = 0;
	}
	it->fAtomLength = -1;
	TRegExp_Unlocate(&self->fClass->fTree, in_quantifier_pix);
	return slim_true;
}

static slim_pix
TREParse_AppendNonterm(TREParse *self, slim_pix in_parent, slim_int in_type)
{
	TREParseState state;

	state.fNode = slim_pix_nil;
	state.fNodeType = in_type;
	state.fChar = -1;

	switch(in_type) {
	case SLIM_RETYPE_DISJUNCTION:
		state.fNode = RegExpDisjunction_New(self->fClass);
		break;
	case SLIM_RETYPE_DISJUNCTION2:
		state.fNode = RegExpEmpty_New(self->fClass);
		break;
	case SLIM_RETYPE_ALTERNATIVE:
		state.fNode = RegExpAlternative_New(self->fClass);
		break;
	case SLIM_RETYPE_QUANTIFIER:
		state.fNode = RegExpQuantifier_New(self->fClass, -1, -1, slim_false, self->fParenIndex, 0, -1);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	if (!state.fNode) {
		TREParse_MemoryError(self);
		return slim_pix_nil;
	}

	if (TREArray_Append(&self->fParseStack, &state) < 0) {
		TRegExpTree_Remove(&self->fClass->fTree, state.fNode);
		TREParse_MemoryError(self);
		return slim_pix_nil;
	}
	if (in_parent)
		TRegExpTree_ChainChildFirst(&self->fClass->fTree, in_parent, state.fNode);
	return state.fNode;
}

static slim_bool
TREParse_AppendTerm(TREParse *self, slim_int in_char)
{
	TREParseState state;

	state.fNode = slim_pix_nil;
	state.fNodeType = -1;
	state.fChar = in_char;

	if (TREArray_Append(&self->fParseStack, &state) < 0) {
		TREParse_MemoryError(self);
		return slim_false;
	}
	return slim_true;
}

#ifdef SLIM_CONFIG_REGEXP_DEBUG
static void
TREParse_DebugPrint(TREParse *self)
{
	slim_int i;
	TREParseState *state;
	slim_char buf[SLIM_I18N_MBCHAR_MAXLEN + 1];
	slim_int len;

	for(i = 0; i < TREArray_Length(&(self)->fParseStack); i++) {
		state = TREArray_LockItem(&(self)->fParseStack, i);
		if (state->fChar != -1) {
			SLIM_REGEXP_DPW(("[%c] ", state->fChar));
		} else {
			SLIM_REGEXP_DPW(("[%x: ", state->fNode));
			switch(state->fNodeType) {
			case SLIM_RETYPE_DISJUNCTION:
				SLIM_REGEXP_DPW(("dis ] "));
				break;
			case SLIM_RETYPE_DISJUNCTION2:
				SLIM_REGEXP_DPW(("dis2] "));
				break;
			case SLIM_RETYPE_ALTERNATIVE:
				SLIM_REGEXP_DPW(("alte] "));
				break;
			case SLIM_RETYPE_QUANTIFIER:
				SLIM_REGEXP_DPW(("quan] "));
				break;
			}
		}
		TREArray_UnlockItem(&(self)->fParseStack, i);
	}
	len = regexp_format_wchar(buf, TREParse_PeekcX(self), self->fCharSet);
	buf[len] = SLIM_C('\0');
	SLIM_REGEXP_DP((" char = %s", buf));
}
#else
#define TREParse_DebugPrint(self) {}
#endif

static slim_pix
TREParse_Predictive(TREParse *self)
{
	TREParseState top;
	slim_int c;
	slim_pix node, root, parent;

	root = TREParse_AppendNonterm(self, slim_pix_nil, SLIM_RETYPE_DISJUNCTION);
	if (!root)
		return slim_pix_nil;

	while(TREArray_Length(&self->fParseStack) > 0) {
		TREParse_DebugPrint(self);
		c = TREParse_Peekc(self);
		TREArray_GetItem(&self->fParseStack, TREArray_Length(&self->fParseStack) - 1, &top);
		TREArray_RemoveLast(&self->fParseStack);
		if (top.fChar != -1) {
			if (c == top.fChar) {
				TREParse_Nextc(self);
				continue;
			} else {
				TREParse_ParseError(self);
				goto err_exit;
			}
		}
		/* c = id or '|' or '(' or ')' or $(-1) */
		switch(top.fNodeType) {
		case SLIM_RETYPE_DISJUNCTION:
			if (!TREParse_AppendNonterm(self, top.fNode, SLIM_RETYPE_DISJUNCTION2))
				goto err_exit;
			if (!TREParse_AppendNonterm(self, top.fNode, SLIM_RETYPE_ALTERNATIVE))
				goto err_exit;
			break;
		case SLIM_RETYPE_DISJUNCTION2:
			/* remove temporary node */
			if (c == SLIM_C(')') || c == -1) {
				TRegExpTree_Remove(&self->fClass->fTree, top.fNode);
				break;
			} else if (c == SLIM_C('|')) {
				TREParse_Nextc(self);
				node = TREParse_AppendNonterm(self, top.fNode, SLIM_RETYPE_DISJUNCTION);
				if (!node)
					goto err_exit;
				parent = TRegExpTree_Parent(&self->fClass->fTree, top.fNode);
				SLIM_ASSERT(parent);
				TRegExpTree_ChainChildAfter(&self->fClass->fTree, parent, top.fNode, node);
				TRegExpTree_Remove(&self->fClass->fTree, top.fNode);
				break;
			} else {	/* c is id or '(' */
				TREParse_ParseError(self);
				goto err_exit;
			}
		case SLIM_RETYPE_ALTERNATIVE:
			if (c == SLIM_C('|') || c == SLIM_C(')') || c == -1) {
				node = RegExpEmpty_New(self->fClass);
				if (!node) {
					TREParse_MemoryError(self);
					goto err_exit;
				}
				parent = TRegExpTree_Parent(&self->fClass->fTree, top.fNode);
				SLIM_ASSERT(parent);
				TRegExpTree_ChainChildAfter(&self->fClass->fTree, parent, top.fNode, node);
				TRegExpTree_Remove(&self->fClass->fTree, top.fNode);
				break;
			} else if (c == SLIM_C('(')) {
				/* Ugh!: (? ... ) */
				TREParse_Nextc(self);
				if (!TREParse_AppendNonterm(self, top.fNode, SLIM_RETYPE_ALTERNATIVE))
					goto err_exit;
				if (!TREParse_AppendNonterm(self, top.fNode, SLIM_RETYPE_QUANTIFIER))
					goto err_exit;
				c = TREParse_Peekc(self);
				if (c != SLIM_C('?')) {	/* (D) */
					node = RegExpParen_New(self->fClass, self->fParenIndex);
					self->fParenIndex++;
				} else {	/* (?:D) (?=D) (?!D) */
					TREParse_Nextc(self);
					c = TREParse_Peekc(self);
					if (c == SLIM_C(':')) {
						node = top.fNode;
					} else if (c == SLIM_C('=') || c == SLIM_C('!')) {
						node = RegExpParenQ_New(self->fClass, c);
					} else {
						TREParse_ParseError(self);
						goto err_exit;
					}
					TREParse_Nextc(self);
				}
				if (!node) {
					TREParse_MemoryError(self);
					goto err_exit;
				}
				if (top.fNode != node)
					TRegExpTree_ChainChildFirst(&self->fClass->fTree, top.fNode, node);
				if (!TREParse_AppendTerm(self, SLIM_C(')')))
					goto err_exit;
				if (!TREParse_AppendNonterm(self, node, SLIM_RETYPE_DISJUNCTION))
					goto err_exit;
				break;
			} else {	/* c is id */
				/* Ugh!: ^ $ \b \B  This source accepts ^*, etc. */
				if (!TREParse_AppendNonterm(self, top.fNode, SLIM_RETYPE_ALTERNATIVE))
					goto err_exit;
				if (!TREParse_AppendNonterm(self, top.fNode, SLIM_RETYPE_QUANTIFIER))
					goto err_exit;
				if (!TREParse_PredictiveAtom(self, top.fNode))
					goto err_exit;
				break;
			}
		case SLIM_RETYPE_QUANTIFIER:
			/* reform tree */
			if (TREParse_PredictiveQuantifier(self, top.fNode)) {
				/* empty node */
				node = RegExpEmpty_New(self->fClass);
				if (!node) {
					TREParse_MemoryError(self);
					goto err_exit;
				}
				TRegExpTree_ChainChildFirst(&self->fClass->fTree, top.fNode, node);
				node = TRegExpTree_PrevSibling(&self->fClass->fTree, top.fNode);
				SLIM_ASSERT(node);
				TRegExpTree_ChainChildFirst(&self->fClass->fTree, top.fNode, node);
			} else {
				if (TREParse_CheckError(self))
					goto err_exit;
				TRegExpTree_Remove(&self->fClass->fTree, top.fNode);
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}

	return root;

err_exit:
	TRegExp_Delete(self->fClass, (TRegExp)root);
	return slim_pix_nil;
}

/* optimize */

static slim_bool
TRegExp_ConcatCharSeq(TRegExpClass *in_class, slim_pix in_c1, slim_pix in_c2)
{
	slim_bool b;
	iTRegExpCharSeq *itcs1, *itcs2;
	TStringFormatCookie cookie;

	SLIM_ASSERT(TRegExp_TreeType(in_class, in_c1) == SLIM_RETYPE_CHARSEQ);
	SLIM_ASSERT(TRegExp_TreeType(in_class, in_c2) == SLIM_RETYPE_CHARSEQ);
	itcs1 = TRegExp_Lock(&in_class->fTree, in_c1);
	itcs2 = TRegExp_Lock(&in_class->fTree, in_c2);
	TString_ContinueFormat(itcs1->fCharSeq, &cookie, itcs1->fSeqLen);
	b = TString_FormatSS(itcs1->fCharSeq, &cookie, TString_Lock(itcs2->fCharSeq), itcs2->fSeqLen);
	TString_Unlock(itcs2->fCharSeq);
	itcs1->fSeqLen = TString_EndFormat(itcs1->fCharSeq, &cookie);
	TRegExp_Unlock(&in_class->fTree, in_c2);
	TRegExp_Unlock(&in_class->fTree, in_c1);
	return b;
}

static slim_pix
TRegExp_TreeOpt(TRegExpClass *in_class, slim_pix in_root)
{
	TTreeTraverse trav;
	slim_pix pix, parent, c1, c2, c21, c22;
	slim_int dir;

	TTreeTraverse_Initialize(&trav, in_root, SLIM_DOWN);
	/* Ugh!: may use chain ? */
	for (;;){
		if (TTreeTraverse_Visited(&trav, in_root, SLIM_UP))
			break;
		TTreeTraverse_Next(&trav, &in_class->fTree.fBase, &pix, &dir);
		if (dir == SLIM_UP) {
			switch(TRegExp_TreeType(in_class, pix)) {
			case SLIM_RETYPE_ALTERNATIVE:
				c1 = TRegExpTree_FirstChild(&in_class->fTree, pix);
				c2 = TRegExpTree_LastChild(&in_class->fTree, pix);
				SLIM_ASSERT(c1 != c2);

				switch(TRegExp_TreeType(in_class, c2)) {
				case SLIM_RETYPE_EMPTY:
					parent = TRegExpTree_Parent(&in_class->fTree, pix);
					TRegExpTree_ChainChildBefore(&in_class->fTree, parent, pix, c1);
					TRegExpTree_Tidy(in_class, pix);
					trav.fPix = c1;
					goto next;

				case SLIM_RETYPE_CHARSEQ:
					if (TRegExp_TreeType(in_class, c1) != SLIM_RETYPE_CHARSEQ)
						goto next;
					if (!TRegExp_ConcatCharSeq(in_class, c1, c2))
						goto next;
					parent = TRegExpTree_Parent(&in_class->fTree, pix);
					TRegExpTree_ChainChildBefore(&in_class->fTree, parent, pix, c1);
					TRegExpTree_Tidy(in_class, pix);
					trav.fPix = c1;
					goto next;

				case SLIM_RETYPE_ALTERNATIVE:
					c21 = TRegExpTree_FirstChild(&in_class->fTree, c2);
					c22 = TRegExpTree_LastChild(&in_class->fTree, c2);
					SLIM_ASSERT(c21 != c22);
					if (TRegExp_TreeType(in_class, c1)  != SLIM_RETYPE_CHARSEQ ||
						TRegExp_TreeType(in_class, c21) != SLIM_RETYPE_CHARSEQ)
						goto next;
					if (!TRegExp_ConcatCharSeq(in_class, c1, c21))
						goto next;
					TRegExpTree_ChainChildBefore(&in_class->fTree, pix, c2, c22);
					TRegExpTree_Tidy(in_class, c2);
					goto next;
				}
				goto next;
			case SLIM_RETYPE_DISJUNCTION:
				c1 = TRegExpTree_FirstChild(&in_class->fTree, pix);
				c2 = TRegExpTree_LastChild(&in_class->fTree, pix);
				SLIM_ASSERT(c1 && c2);
				if (c1 == c2) {
					parent = TRegExpTree_Parent(&in_class->fTree, pix);
					TRegExpTree_ChainChildBefore(&in_class->fTree, parent, pix, c1);
					TRegExpTree_Tidy(in_class, pix);
					trav.fPix = c1;
				}
				goto next;
			}
		}
next:;
	}

	return in_root;
}

/*
	Atom Quantifier
	calculate a length of Atom. 
 */

static slim_int
TRegExp_TreeAtomLengthQ(TRegExpClass *in_class, slim_pix in_q_pix)
{
	TTreeTraverse trav;
	slim_pix pix;
	slim_int dir, len;

	len = 0;

	TTreeTraverse_Initialize(&trav, in_q_pix, SLIM_DOWN);
	for (;;){
		if (TTreeTraverse_Visited(&trav, in_q_pix, SLIM_UP))
			break;
		TTreeTraverse_Next(&trav, &in_class->fTree.fBase, &pix, &dir);
		if (pix == in_q_pix)
			continue;
		if (dir == SLIM_UP)
			continue;

		switch(TRegExp_TreeType(in_class, pix)) {
		case SLIM_RETYPE_DISJUNCTION:
		case SLIM_RETYPE_PAREN:
		case SLIM_RETYPE_PARENQ:
		case SLIM_RETYPE_DECIMALESCAPE:
		case SLIM_RETYPE_NONE_DIGIT:
		case SLIM_RETYPE_NONE_SPACE:
		case SLIM_RETYPE_NONE_WORD:
		case SLIM_RETYPE_WILDCARD:
		case SLIM_RETYPE_CLASS:
			return -1;
		case SLIM_RETYPE_QUANTIFIER:
			return -1;
		case SLIM_RETYPE_ALTERNATIVE:
		case SLIM_RETYPE_EMPTY:
		case SLIM_RETYPE_LINEHEAD:
		case SLIM_RETYPE_LINETAIL:
		case SLIM_RETYPE_WORDBORDER:
		case SLIM_RETYPE_NONE_WORDBORDER:
			len += 0;
			continue;
		case SLIM_RETYPE_CHARSEQ:
			len += TRegExpCharSeq_SeqLen(in_class, pix);
			continue;
		case SLIM_RETYPE_DIGIT:
		case SLIM_RETYPE_SPACE:
		case SLIM_RETYPE_WORD:
			len += 1;	/* Ugh!: \d \s \w match 1 byte ? */
			continue;

		default:;
			SLIM_ASSERT(slim_false);
			return -1;
		}
	}
	return len;
}

/*
	check simple quantifiers. 
	a*, (?:ab)*, etc. 
 */

static void
TRegExp_TreeAtomLength(TRegExpClass *in_class, slim_pix in_root)
{
	TTreeTraverse trav;
	slim_pix pix;
	slim_int dir, len;

	TTreeTraverse_Initialize(&trav, in_root, SLIM_DOWN);
	for (;;){
		if (TTreeTraverse_Visited(&trav, in_root, SLIM_UP))
			break;
		TTreeTraverse_Next(&trav, &in_class->fTree.fBase, &pix, &dir);
		if (dir == SLIM_UP && TRegExp_TreeType(in_class, pix) == SLIM_RETYPE_QUANTIFIER) {
			len = TRegExp_TreeAtomLengthQ(in_class, pix);
			TRegExpQuantifier_SetAtomLength(in_class, pix, len);
		}
	}
}

#ifdef SLIM_CONFIG_REGEXP_PREVIEW
/* preview */

struct TREPreview_ {
	TRegExpClass *fClass;
	slim_split_ss ss;
	slim_int fFlag;
	slim_int fCharSet;
};
typedef struct TREPreview_ TREPreview;

/*
	return slim_false	=>	never match.
	return slim_true	=>	can't decide whether match or no-match
*/

static slim_bool
TREPreview_Exec(TREPreview *self, slim_pix in_root)
{
	TTreeTraverse trav;
	slim_pix pix, parent;
	slim_int dir;
	slim_bool b;
	slim_split_ss ss[2];
	slim_char *cs;
	TString ts;

	b = slim_true;
	TTreeTraverse_Initialize(&trav, in_root, SLIM_DOWN);
	for (;;){
		if (TTreeTraverse_Visited(&trav, in_root, SLIM_UP))
			break;
		TTreeTraverse_Next(&trav, &self->fClass->fTree.fBase, &pix, &dir);
		if (pix == in_root)
			continue;
		if (dir == SLIM_DOWN) {
			switch(TRegExp_TreeType(self->fClass, pix)) {
			case SLIM_RETYPE_QUANTIFIER:
				if (TRegExpQuantifier_Min(self->fClass, pix) <= 0) {
					TTreeTraverse_SkipDescendants(&trav);
					b = slim_true;
					continue;
				}
				break;
			case SLIM_RETYPE_PARENQ:
				if (TRegExpParenQ_ParenQType(self->fClass, pix) == SLIM_C('!')) {
					TTreeTraverse_SkipDescendants(&trav);
					b = slim_true;
					continue;
				}
				break;
			case SLIM_RETYPE_CHARSEQ:
				ts = TRegExpCharSeq_CharSeq(self->fClass, pix);
				ss[0] = self->ss;
				cs = TString_Lock(ts);
				b = (self->fFlag & SLIM_REGEXP_FLAG_ICASE)
					? slim_i18n_splbefore_istr(ss, self->fCharSet, cs, slim_strlen(cs), self->fCharSet)
					: slim_i18n_splbefore_str(ss, self->fCharSet, cs, slim_strlen(cs), self->fCharSet);
				TString_Unlock(ts);
				break;
			case SLIM_RETYPE_EMPTY:
			case SLIM_RETYPE_DECIMALESCAPE:
			case SLIM_RETYPE_WILDCARD:
			case SLIM_RETYPE_LINEHEAD:
			case SLIM_RETYPE_LINETAIL:
			case SLIM_RETYPE_WORDBORDER:
			case SLIM_RETYPE_NONE_WORDBORDER:
			case SLIM_RETYPE_DIGIT:
			case SLIM_RETYPE_NONE_DIGIT:
			case SLIM_RETYPE_SPACE:
			case SLIM_RETYPE_NONE_SPACE:
			case SLIM_RETYPE_WORD:
			case SLIM_RETYPE_NONE_WORD:
			case SLIM_RETYPE_CLASS:
				b = slim_true;
				break;
			}
		} else {
			parent = TRegExpTree_Parent(&self->fClass->fTree, pix);
			SLIM_ASSERT(parent);
			switch(TRegExp_TreeType(self->fClass, parent)) {
			case SLIM_RETYPE_DISJUNCTION:	/* or node */
				if (b) {
					TTreeTraverse_SkipSiblings(&trav, parent);
					continue;
				}
				break;
			case SLIM_RETYPE_ALTERNATIVE:	/* and node */
			case SLIM_RETYPE_QUANTIFIER:
				if (!b) {
					TTreeTraverse_SkipSiblings(&trav, parent);
					continue;
				}
				break;
			case SLIM_RETYPE_ROOT:
			case SLIM_RETYPE_PAREN:
			case SLIM_RETYPE_PARENQ:
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
		}
	}
	return b;
}
#endif

slim_bool
TRegExp_Preview(TRegExpClass *in_class, TRegExp self, slim_char *in_s, slim_int in_l, slim_int in_charset)
{
#ifdef SLIM_CONFIG_REGEXP_PREVIEW
	TREPreview prvw;
	slim_bool b;

	SLIM_ENTER(TRegExp_Preview);

	SLIM_SPLIT_SS_SET(prvw.ss, in_s, in_l);
	prvw.fFlag = TRegExp_Flag(in_class, self);
	prvw.fCharSet = in_charset;
	prvw.fClass = in_class;

	b = TREPreview_Exec(&prvw, (slim_pix)self);
	if (!b) {
		SLIM_REGEXP_DP(("TRegExp_Preview: never match"));
	}
	return b;
#else
	return slim_true;
#endif
}

/* Matching */

typedef slim_int slim_cnt;
#define slim_cnt_nil (-1)

struct TREMatchState_ {
	slim_int fCntType;
	slim_pix fTree;
	slim_cnt fNextCnt;
	slim_char *fIndex;
	slim_split_ss fCapture[64];	/* variable length */
};

typedef struct TREMatchState_ TREMatchState;

struct TREMatch_ {
	TRegExpClass *fClass;
	TREArray *fStack;
	TREArray fStackArray;
	TArrayVisit fAVisit;
	slim_split_ss fInput;/* the given whole text */
	slim_int fCharSet;
	slim_int fParenCount;
	slim_bool fFlag;
	slim_bool fEOR;
	iTRegExpEmpty *fiTree;
	TTreeVisit fTVisit;
	slim_int fCnt;
	slim_char *fIndex;
	slim_split_ss *fCapture;
};
typedef struct TREMatch_ TREMatch;

#define TREMatch_CurrentTree(self) (TTreeVisit_CurrentPix(&(self)->fTVisit))

#define TREMatch_Length(self) (TREArray_Length((self)->fStack))
#define TREMatch_NormIndex(self, i) ((i) >= 0 ? (i) : (i) + TREMatch_Length(self))

#define TREMatch_BeginVisit(self, i) (TREArray_BeginVisit((self)->fStack, i, &(self)->fAVisit))
#define TREMatch_EndVisit(self) (TREArray_EndVisit((self)->fStack, &(self)->fAVisit))
#define TREMatch_VisitAt(self, i) (TREArray_VisitAt((self)->fStack, TREMatch_NormIndex(self, i), &(self)->fAVisit))
#define TREMatch_VisitLast(self) (TREArray_VisitAt((self)->fStack, TREMatch_Length(self) - 1, &(self)->fAVisit))

#define TREMatch_Append(self, iss) (TREArray_Append((self)->fStack, iss))

static slim_bool
TREMatch_Initialize(TREMatch *self, TRegExpClass *in_class, slim_pix in_root_pix,
					slim_char *in_s, slim_int in_l, slim_int in_charset)
{
	slim_bool b;

	self->fClass = in_class;
	self->fInput.s = in_s;
	self->fInput.len = in_l;
	self->fCharSet = in_charset;
	self->fParenCount = TRegExpRoot_ParenCount(in_class, in_root_pix);
	self->fFlag = TRegExpRoot_Flag(in_class, in_root_pix);
	SLIM_FROM_PUSH(SLIM_REGEXP_FROM_REGEXP);

	self->fCapture = slim_nil;
	if (self->fParenCount > 0 ) {
		self->fCapture = slim_memory_alloc(sizeof(slim_split_ss) * self->fParenCount);
		if (!self->fCapture) {
			SLIM_FROM_POP();
			return slim_false;
		}
	}
	SLIM_FROM_POP();

	SLIM_FROM_PUSH(SLIM_REGEXP_FROM_REGEXP);

	if (self->fParenCount != 0) {
		b = TREArray_Initialize(&self->fStackArray, sizeof(slim_int) + sizeof(slim_pix) +
			sizeof(slim_cnt) + sizeof(slim_char *) + sizeof(slim_split_ss) * self->fParenCount);
		if (b) {
			self->fStack = &self->fStackArray;
		}
	} else {
		self->fStack = &in_class->fStack;
		b = slim_true;
	}
	SLIM_FROM_POP();
	if (!b) {
		if (self->fCapture) {
			slim_memory_free(self->fCapture);
		}
		return slim_false;
	}
	return slim_true;
}

static void
TREMatch_Finalize(TREMatch *self)
{
	self->fClass = slim_nil;
	if (self->fStack == &self->fStackArray) {
		TREArray_Finalize(&self->fStackArray);
	} else {
		TREArray_MakeEmpty(self->fStack);
	}
	self->fStack = slim_nil;

	if (self->fCapture) {
		slim_memory_free(self->fCapture);
	}
}

#if 1
#ifdef SLIM_CONFIG_REGEXP_DEBUG
static void
TREMatch_DebugPrint(TREMatch *self, slim_int in_st, slim_int in_ed)
{
	if (in_st == -1) {
		SLIM_REGEXP_DPW((">> %.*s", self->fIndex - self->fInput.s, self->fInput.s));
		in_st++;
	}
	for(; in_st < in_ed; in_st++) {
		SLIM_REGEXP_DPW(("    %d:", in_st));
		if (self->fCapture[in_st].len > 0) {
			SLIM_REGEXP_DPW(("%.*s", self->fCapture[in_st].len, self->fCapture[in_st].s));
		}
	}
	SLIM_REGEXP_DP((""));
}
#else
#define TREMatch_DebugPrint(self, in_st, in_ed) {}
#endif /* SLIM_CONFIG_REGEXP_DEBUG */
#endif

/*
	push current state
*/

static slim_int
TREMatch_DuplicateState(TREMatch *self, slim_int in_ctp, slim_pix in_t,
						slim_cnt in_cnt)
{
	slim_int i, n;
	TREMatchState *ims;

	TREMatch_EndVisit(self);
	n = TREMatch_Append(self, slim_nil);
	TREMatch_BeginVisit(self, TREMatch_Length(self) - 1);
	if (n != slim_cnt_nil) {
		ims = TREMatch_VisitLast(self);
		ims->fIndex = self->fIndex;
		for(i = 0; i < self->fParenCount;i++) {
			ims->fCapture[i] = self->fCapture[i];
		}
		ims->fCntType = in_ctp;
		ims->fTree = in_t;
		ims->fNextCnt = in_cnt;
	}
	return n;
}

static void
TREMatch_Restore(TREMatch *self, TREMatchState *in_ims)
{
	slim_int i;

	self->fIndex = in_ims->fIndex;
	for(i = 0; i < self->fParenCount; i++) {
		self->fCapture[i] = in_ims->fCapture[i];
	}
}

static void
TREMatch_RemoveLast(TREMatch *self)
{
	TREMatch_EndVisit(self);
	TREArray_RemoveLast((self)->fStack);
	SLIM_ASSERT(!TREArray_IsEmpty(self->fStack));
	TREMatch_BeginVisit(self, TREMatch_Length(self) - 1);
}

/*
	set the current capture into stack[in_dst]
*/

static void
TREMatch_CopyCapture(TREMatch *self, slim_int in_dst, slim_int in_st, slim_int in_ed)
{
	TREMatchState *idst;

	idst = TREMatch_VisitAt(self, in_dst);

	if (in_st == -1) {
		idst->fIndex = self->fIndex;
		in_st++;
	}
	for(; in_st < in_ed; in_st++)
		idst->fCapture[in_st] = self->fCapture[in_st];
}

static void
TREMatch_ClearCurrentCapture(TREMatch *self, slim_int in_st, slim_int in_ed)
{
	if (in_st == -1 || in_st == in_ed)
		return;
	for(; in_st < in_ed; in_st++) {
		self->fCapture[in_st].s = slim_nil;
		self->fCapture[in_st].len = 0;
	}
}

static void
TREMatch_ClearCapture(TREMatch *self, slim_int in_i, slim_int in_st, slim_int in_ed)
{
	TREMatchState *iss;

	if (in_st == -1 || in_st == in_ed)
		return;
	iss = TREMatch_VisitAt(self, in_i);
	for(; in_st < in_ed; in_st++) {
		iss->fCapture[in_st].s = slim_nil;
		iss->fCapture[in_st].len = 0;
	}
}

static void
TREMatch_ContinuationInfo(TREMatch *self, slim_cnt in_cnt, slim_int *out_type,
						 slim_pix *out_tree, slim_cnt *out_cnt)
{
	TREMatchState *ims;

	ims = TREMatch_VisitAt(self, in_cnt);
	if (out_type) *out_type = ims->fCntType;
	if (out_tree) *out_tree = ims->fTree;
	if (out_cnt) *out_cnt = ims->fNextCnt;
}

static slim_bool TREMatch_Continuation(TREMatch *self);
static slim_bool TREMatch_BackTrace(TREMatch *self);

static slim_bool
TREMatch_Empty(TREMatch *self)
{
	return slim_true;
}

static slim_bool
TREMatch_CharSeq(TREMatch *self)
{
	slim_char *s;
	slim_int len, i_len;
	slim_bool b;
	TString ts;

	ts = ((iTRegExpCharSeq*)(self->fiTree))->fCharSeq;

	i_len = self->fInput.s + self->fInput.len - self->fIndex;
	s = TString_Locate(ts);
	len = ((iTRegExpCharSeq*)(self->fiTree))->fSeqLen;
	b = (self->fFlag & SLIM_REGEXP_FLAG_ICASE)
		? CharSet_SS_IPrefix_SS(self->fIndex, i_len, s, len, self->fCharSet)
		: slim_ss_prefix_ss(self->fIndex, i_len, s, len);
	TString_Unlocate(ts);

	if (b) {
		self->fIndex += len;
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TREMatch_DecimalEscape(TREMatch *self)
{
	slim_int p_i, t_len;
	slim_bool b;

	p_i = iTRegExpDecimalEscape_ParenIndex((iTRegExpDecimalEscape*)(self->fiTree));
	SLIM_ASSERT(p_i >= 0 && p_i < self->fParenCount);
	/* for safety */
	if (p_i < 0 || p_i >= self->fParenCount)
		return slim_false;

	t_len = self->fInput.s + self->fInput.len - self->fIndex;
	b = (self->fFlag & SLIM_REGEXP_FLAG_ICASE)
		? CharSet_SS_IPrefix_SS(self->fIndex, t_len, self->fCapture[p_i].s, self->fCapture[p_i].len, self->fCharSet)
		: slim_ss_prefix_ss(self->fIndex, t_len, self->fCapture[p_i].s, self->fCapture[p_i].len);

	if (b) {
		self->fIndex += self->fCapture[p_i].len;
		return slim_true;
	}
	return slim_false;
}

static slim_int
TREMatch_Prevc(TREMatch *self)
{
	slim_int i, l, c, max_bytes;
	TREMatchState *iss2;
	slim_split_ss ss;
	slim_char *p, *nonascii_p;

	SLIM_PTR_UNINITIALIZE(iss2);

	if (self->fIndex == self->fInput.s) {
		return -1;
	}
	i = TREArray_Length(self->fStack) - 1;
	for(;i >= 1; i--) {
		iss2 = TREMatch_VisitAt(self, i);
		if (iss2->fIndex < self->fIndex)
			break;
	}
	if (i < 1) {
		ss = self->fInput;
	} else {
		ss.s = iss2->fIndex;
		ss.len = self->fInput.s + self->fInput.len - iss2->fIndex;
	}
	nonascii_p = self->fIndex - 1;
	if (nonascii_p > ss.s) {
		if (self->fCharSet == SLIM_CHARSET_UTF_8) {
			while (nonascii_p > ss.s) {
				if ((nonascii_p[0] < 0x80) || (nonascii_p[0] > 0xBF)) {
					break;
				}
				nonascii_p--;
			}
			ss.s = nonascii_p;
			ss.len = self->fInput.s + self->fInput.len - nonascii_p;
		} else {
			max_bytes = TCharSetInfo_MaxLength(CharSetInfo_IDToInfo(self->fCharSet));
			if (max_bytes <= 0) {
				/* 0 means indeterminable */
			} else if (max_bytes == 1) {
				ss.s = nonascii_p;
				ss.len = self->fInput.s + self->fInput.len - nonascii_p;
			} else {
				max_bytes--;
				p = nonascii_p - 1;
				while (p >= ss.s) {
					if (p[0] < 0x80) {
						if (nonascii_p - p >= max_bytes) {
							break;
						}
					} else {
						nonascii_p = p;
					}
					p--;
				}
				ss.s = nonascii_p;
				ss.len = self->fInput.s + self->fInput.len - nonascii_p;
			}
		}
	}
	SLIM_ASSERT(ss.s < self->fIndex);
	do {
		l = RegExp_ParseWChar(ss.s, ss.len, self->fCharSet, &c);
		SLIM_ASSERT(l > 0);
		SLIM_SS_FORWARD(ss.s, ss.len, l);
	} while(ss.s < self->fIndex);

	SLIM_ASSERT(ss.s == self->fIndex);

	return c;
}

static slim_bool
TREMatch_CharType(TREMatch *self)
{
	slim_int type, c, l, prev_c;

	/* multi-byte ? */
	l = RegExp_ParseWChar(self->fIndex, self->fInput.s + self->fInput.len - self->fIndex,
		self->fCharSet, &c);

	type = iTRegExp_Type(self->fiTree);
	switch(type) {
	case SLIM_RETYPE_WILDCARD:	/* . */
		if (c != -1) {
			if (!RegExp_Is8bit(c) || !slim_iseol(c))
				break;
			if (self->fFlag & SLIM_REGEXP_FLAG_WILDSPACE)
				break;
		}
		l = -1;
		break;

	case SLIM_RETYPE_DIGIT:
		if (RegExp_Is8bit(c) && slim_isdigit(c))
			break;
		l = -1;
		break;

	case SLIM_RETYPE_NONE_DIGIT:
		if (c != -1 && (!RegExp_Is8bit(c) || !slim_isdigit(c)))
			break;
		l = -1;
		break;

	case SLIM_RETYPE_SPACE:
		if (RegExp_Is8bit(c) && slim_isspace(c))
			break;
		l = -1;
		break;

	case SLIM_RETYPE_NONE_SPACE:
		if (c != -1 && (!RegExp_Is8bit(c) || !slim_isspace(c)))
			break;
		l = -1;
		break;

	case SLIM_RETYPE_WORD:
		if (slim_regexp_iswordchar(c))
			break;
		l = -1;
		break;

	case SLIM_RETYPE_NONE_WORD:
		if (c != -1 && (!slim_regexp_iswordchar(c)))
			break;
		l = -1;
		break;

	case SLIM_RETYPE_LINEHEAD:	/* ^ */
		prev_c = TREMatch_Prevc(self);
		l = (prev_c == -1 || ((self->fFlag & SLIM_REGEXP_FLAG_MULTILINE) &&
							   RegExp_Is8bit(prev_c) && slim_iseol(prev_c)))
			? 0 : -1;
		break;

	case SLIM_RETYPE_LINETAIL:	/* $ */
		l = (c == -1 || ((self->fFlag & SLIM_REGEXP_FLAG_MULTILINE) &&
						  RegExp_Is8bit(c) && slim_iseol(c)))
			? 0 : -1;
		break;

	case SLIM_RETYPE_WORDBORDER:	/* \b */
		prev_c = TREMatch_Prevc(self);
		l = (slim_regexp_iswordchar(c) != slim_regexp_iswordchar(prev_c))
			? 0 : -1;
		break;

	case SLIM_RETYPE_NONE_WORDBORDER:	/* \B */
		prev_c = TREMatch_Prevc(self);
		l = (slim_regexp_iswordchar(c) == slim_regexp_iswordchar(prev_c))
			? 0 : -1;
		break;

	default:
		SLIM_ASSERT(slim_false);
		l = -1;
	}
	/*
		(l >   0) => matched and increment
		(l ==  0) => matched but not increment
		(l == -1) => not matched
	*/
	if (l >= 0) {
		self->fIndex += l;
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TREMatch_Class(TREMatch *self)
{
	slim_int c, l;

	l = RegExp_ParseWChar(self->fIndex, self->fInput.s + self->fInput.len - self->fIndex,
		self->fCharSet, &c);
	if (l > 0 && TRECharClass_ContainChar(&((iTRegExpCharClass*)self->fiTree)->fSet, c,
		self->fFlag & SLIM_REGEXP_FLAG_ICASE, self->fCharSet)) {
		self->fIndex += l;
		return slim_true;
	}
	return slim_false;
}

/*
	return slim_false
			=> fail to match
	return slim_true && self->fiTree == slim_nil 
			=> success to match the given partial tree to text. 
	return slim_true && self->fiTree != slim_nil
			=> success to match, but the control nodes are remained. 
 */

static slim_bool
TREMatch_Leaf(TREMatch *self)
{
	slim_bool b;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	b = slim_false;
#endif

	SLIM_BOOL_UNINITIALIZE(b);

	SLIM_ASSERT(self->fiTree);
	for (;;) {
		switch(iTRegExp_Type(self->fiTree)) {
		case SLIM_RETYPE_DISJUNCTION:
		case SLIM_RETYPE_PARENQ:
		case SLIM_RETYPE_PAREN:
		case SLIM_RETYPE_QUANTIFIER:
		case SLIM_RETYPE_ALTERNATIVE:
			return slim_true;

		case SLIM_RETYPE_CHARSEQ:
			b = TREMatch_CharSeq(self);
			break;

		case SLIM_RETYPE_EMPTY:
			b = TREMatch_Empty(self);
			break;

		case SLIM_RETYPE_DECIMALESCAPE:
			b = TREMatch_DecimalEscape(self);
			break;

		case SLIM_RETYPE_WILDCARD:
		case SLIM_RETYPE_LINEHEAD:
		case SLIM_RETYPE_LINETAIL:
		case SLIM_RETYPE_WORDBORDER:
		case SLIM_RETYPE_NONE_WORDBORDER:
		case SLIM_RETYPE_DIGIT:
		case SLIM_RETYPE_NONE_DIGIT:
		case SLIM_RETYPE_SPACE:
		case SLIM_RETYPE_NONE_SPACE:
		case SLIM_RETYPE_WORD:
		case SLIM_RETYPE_NONE_WORD:
			b = TREMatch_CharType(self);
			break;

		case SLIM_RETYPE_CLASS:
			b = TREMatch_Class(self);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TREMatch_DebugPrint(self, -1, self->fParenCount);
		if (b) {
			self->fiTree = TRegExpTree_VisitNextSibling(&self->fClass->fTree, &self->fTVisit);
			if (self->fiTree)
				continue;
			return slim_true;
		}
		return slim_false;
	}
}

static slim_bool
TREMatch_Alternative(TREMatch *self)
{
	slim_pix child;

	self->fiTree = TRegExpTree_VisitFirstChild(&self->fClass->fTree, &self->fTVisit);
	if (!TREMatch_Leaf(self))
		return TREMatch_BackTrace(self);
	if (!self->fiTree) {
		if (TREMatch_Continuation(self))
			return slim_true;
		else
			return TREMatch_BackTrace(self);
	}

	child = TRegExpTree_NextSibling(&self->fClass->fTree, TREMatch_CurrentTree(self));
	if (!child)
		return slim_true;
	self->fCnt = TREMatch_DuplicateState(self, SLIM_RETYPE_ALTERNATIVE, child, self->fCnt);
	if (self->fCnt == slim_cnt_nil)
		return slim_false;
	return slim_true;
}

static slim_bool
TREMatch_AlternativeContinuation(TREMatch *self)
{
	slim_pix tree;

	TREMatch_ContinuationInfo(self, self->fCnt, slim_nil, &tree, &self->fCnt);
	self->fiTree = TRegExpTree_VisitAt(&self->fClass->fTree, tree, &self->fTVisit);
	return slim_true;
}

/*
	return slim_false => memory_error 
*/

static slim_bool
TREMatch_Disjunction(TREMatch *self)
{
	slim_pix child;
	iTRegExpEmpty *ichild;
	iTRegExpDisjunction *it;

	it = (iTRegExpDisjunction *)self->fiTree;
	if (!TRECharClass_IsEmpty(&it->fSet)) {
		if (self->fIndex < self->fInput.s + self->fInput.len &&
			TRECharClass_ContainChar(&it->fSet, *(self->fIndex),
			self->fFlag & SLIM_REGEXP_FLAG_ICASE, self->fCharSet)) {
			self->fiTree = TRegExpTree_VisitFirstChild(&self->fClass->fTree, &self->fTVisit);
		} else {
			self->fiTree = TRegExpTree_VisitLastChild(&self->fClass->fTree, &self->fTVisit);
		}
		return slim_true;
	}

	child = TRegExpTree_LastChild(&self->fClass->fTree, TREMatch_CurrentTree(self));
	self->fiTree = ichild = TRegExpTree_VisitAt(&self->fClass->fTree, child, &self->fTVisit);
	while((ichild = TRegExpTree_VisitPrevSibling(&self->fClass->fTree, &self->fTVisit)) != slim_nil) {
		/* If child is not the first child, push it onto a stack */
		if (TREMatch_DuplicateState(self, SLIM_RETYPE_DISJUNCTION, child, self->fCnt) == slim_cnt_nil)
			return slim_false;
		child = TREMatch_CurrentTree(self);
		self->fiTree = ichild;
	}
	/* child must be the first child */
	return slim_true;
}

static slim_bool
TREMatch_Paren(TREMatch *self)
{
	slim_cnt cnt;

	cnt = TREMatch_DuplicateState(self, SLIM_RETYPE_PAREN, TREMatch_CurrentTree(self), self->fCnt);
	if (cnt == slim_cnt_nil)
		return slim_false;
	self->fiTree = TRegExpTree_VisitFirstChild(&self->fClass->fTree, &self->fTVisit);
	self->fCnt = cnt;
	return slim_true;
}

static slim_bool
TREMatch_ParenContinuation(TREMatch *self)
{
	slim_pix tree;
	slim_cnt cnt;
	slim_int p_i;
	TREMatchState *bfr;

	SLIM_ASSERT(self->fCnt >= 0);

	bfr = TREMatch_VisitAt(self, self->fCnt);
	tree = bfr->fTree;
	p_i = ((iTRegExpParen*)TRegExp_Locate(&self->fClass->fTree, tree))->fParenIndex;
	TRegExp_Unlocate(&self->fClass->fTree, tree);
	cnt = bfr->fNextCnt;
	self->fCapture[p_i].s = bfr->fIndex;
	self->fCapture[p_i].len = self->fIndex - bfr->fIndex;

	self->fCnt = cnt;
	return slim_false;
}

static slim_bool
TREMatch_ParenQ(TREMatch *self)
{
	slim_cnt cnt;
	slim_int qtype;

	qtype = ((iTRegExpParenQ*)(self->fiTree))->fParenQType;
	switch(qtype) {
	case SLIM_C('='): /* (?= ... ) */
	case SLIM_C('!'): /* (?! ... ) */
		cnt = TREMatch_DuplicateState(self, SLIM_RETYPE_PARENQ | qtype,
			TREMatch_CurrentTree(self), self->fCnt);
		if (cnt == slim_cnt_nil)
			return slim_false;
		self->fiTree = TRegExpTree_VisitFirstChild(&self->fClass->fTree, &self->fTVisit);
		self->fCnt = cnt;
		return slim_true;
#if 0
	/* (?: ... ) */
	case SLIM_C(':'):
		self->fiTree = TRegExpTree_VisitFirstChild(&self->fTVisit);
		return slim_true;
#endif
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}

/* (?= ... ) */

static slim_bool
TREMatch_ParenQEqualContinuation(TREMatch *self)
{
	slim_pix tree;
	slim_cnt cnt;

	SLIM_ASSERT(self->fCnt > 0);
	TREMatch_ContinuationInfo(self, self->fCnt, slim_nil, &tree, &cnt);
	SLIM_ASSERT(TRegExpParenQ_ParenQType(self->fClass, tree) == SLIM_C('='));
	TREMatch_CopyCapture(self, self->fCnt, 0, self->fParenCount);
	/* To avoid back-tracing in (?...), remove continuations. */
	while(TREMatch_Length(self) > self->fCnt) {
		TREMatch_Restore(self, TREMatch_VisitLast(self));
		TREMatch_RemoveLast(self);
	}
	self->fCnt = cnt;
	return slim_true;
}

static slim_bool
TREMatch_ParenQInequalContinuation(TREMatch *self)
{
	slim_pix tree;
	slim_cnt cnt;

	SLIM_ASSERT(self->fCnt > 0);
	TREMatch_ContinuationInfo(self, self->fCnt, slim_nil, &tree, &cnt);
	SLIM_ASSERT(TRegExpParenQ_ParenQType(self->fClass, tree) == SLIM_C('!'));
	/* To avoid back-tracing in (?...), remove continuations. */
	while(TREMatch_Length(self) > self->fCnt) {
		TREMatch_Restore(self, TREMatch_VisitLast(self));
		TREMatch_RemoveLast(self);
	}
	self->fCnt = cnt;
	return slim_false;
}

static slim_bool
TREMatch_RepeatMatcher(TREMatch *self, slim_int in_loop)
{
	slim_int min, max, greedy, p_i, p_c, ll;
	slim_cnt cnt;
	TREMatchState *ims1;
	iTRegExpQuantifier *itree;

	itree = (iTRegExpQuantifier*)self->fiTree;
	iTRegExpQuantifier_Info(itree, &min, &max, &greedy, &p_i, &p_c, &ll);
	SLIM_ASSERT(min <= max);

	if (in_loop >= max) {
		self->fiTree = TRegExpTree_VisitLastChild(&self->fClass->fTree, &self->fTVisit);
		return slim_true;
	}

	if (ll >= 0) {
		/* special case. 'regexp' * , where 'regexp' is a fixed lenth. */
		if (in_loop == 0) {
			cnt = TREMatch_DuplicateState(self, SLIM_RETYPE_QUANTIFIER | (in_loop + 1),
				TREMatch_CurrentTree(self), self->fCnt);
			if (cnt == slim_cnt_nil)
				return slim_false;
		} else {
			ims1 = TREMatch_VisitLast(self);
			SLIM_ASSERT((SLIM_RETYPE_QUANTIFIER | in_loop) == ims1->fCntType);
			ims1->fCntType++;
			ims1->fIndex += ll;
			self->fIndex = ims1->fIndex;
			cnt = TREMatch_Length(self) - 1;
		}

		SLIM_ASSERT(p_c == 0);
		if (greedy || in_loop < min) {
			self->fiTree = TRegExpTree_VisitFirstChild(&self->fClass->fTree, &self->fTVisit);
			self->fCnt = cnt;
			return slim_true;
		}

		cnt = TREMatch_DuplicateState(self, SLIM_RETYPE_DISJUNCTION,
			TRegExpTree_FirstChild(&self->fClass->fTree, TREMatch_CurrentTree(self)), cnt);
		if (cnt == slim_cnt_nil)
			return slim_false;
		self->fiTree = TRegExpTree_VisitLastChild(&self->fClass->fTree, &self->fTVisit);
		return slim_true;
	}

	/* general case */
	/* create the next iteration's continuation */
	cnt = TREMatch_DuplicateState(self, SLIM_RETYPE_QUANTIFIER | (in_loop + 1),
		TREMatch_CurrentTree(self), self->fCnt);
	if (cnt == slim_cnt_nil)
		return slim_false;

	if (greedy || in_loop < min) {
		TREMatch_ClearCurrentCapture(self, p_i, p_i + p_c);
		self->fiTree = TRegExpTree_VisitFirstChild(&self->fClass->fTree, &self->fTVisit);
		self->fCnt = cnt;
		return slim_true;
	}
	if (TREMatch_DuplicateState(self, SLIM_RETYPE_DISJUNCTION,
		TRegExpTree_FirstChild(&self->fClass->fTree, TREMatch_CurrentTree(self)), cnt) == slim_cnt_nil)
		return slim_false;
	TREMatch_ClearCapture(self, -1, p_i, p_i + p_c);
	self->fiTree = TRegExpTree_VisitLastChild(&self->fClass->fTree, &self->fTVisit);
	return slim_true;
}

static slim_bool
TREMatch_Quantifier(TREMatch *self)
{
	return TREMatch_RepeatMatcher(self, 0);
}

/*
	return slim_true	=> retry to match
	return slim_false	=> fail to match
*/

static slim_bool
TREMatch_BackTrace(TREMatch *self)
{
	slim_int type, loop, min, max, greedy, p_i, p_c, ll;
	slim_pix tree;
	TREMatchState *ims;
	iTRegExpQuantifier *itree;

	while(TREMatch_Length(self) > 1) {
		ims = TREMatch_VisitLast(self);
		type = ims->fCntType;
		tree = ims->fTree;
		switch(type) {
		case SLIM_RETYPE_DISJUNCTION:
			self->fiTree = TRegExpTree_VisitAt(&self->fClass->fTree, tree, &self->fTVisit);
			self->fCnt = ims->fNextCnt;
			TREMatch_Restore(self, ims);
			TREMatch_RemoveLast(self);
			return slim_true;
		case SLIM_RETYPE_PARENQ | SLIM_C('!'):
			self->fCnt = ims->fNextCnt;
			TREMatch_Restore(self, ims);
			TREMatch_RemoveLast(self);
			if (TREMatch_Continuation(self))
				return slim_true;
			continue;

		default:
			/* quantifier */
			if (type & (SLIM_RETYPE_QUANTIFIER | SLIM_RETYPE_QUANTIFIER2)) {
				self->fiTree = TRegExpTree_VisitAt(&self->fClass->fTree, tree, &self->fTVisit);
				itree = (iTRegExpQuantifier*)self->fiTree;
				iTRegExpQuantifier_Info(itree, &min, &max, &greedy, &p_i, &p_c, &ll);
				SLIM_ASSERT(SLIM_IF_THEN(type & SLIM_RETYPE_QUANTIFIER2, greedy && ll >= 0));
				loop = (type & (~SLIM_RETYPE_QUANTIFIER & ~SLIM_RETYPE_QUANTIFIER2)) - 1;
				if (loop < min || !greedy)
					break;
				self->fiTree = TRegExpTree_VisitLastChild(&self->fClass->fTree, &self->fTVisit);
				self->fCnt = ims->fNextCnt;
				if (ll >= 0 && loop >= 0) {
					ims->fCntType = SLIM_RETYPE_QUANTIFIER2 | loop;
					if (type & SLIM_RETYPE_QUANTIFIER2)
						ims->fIndex -= ll;
					self->fIndex = ims->fIndex;
					return slim_true;
				}
				TREMatch_Restore(self, ims);
				TREMatch_RemoveLast(self);
				return slim_true;
			}
		} /* end switch */
		TREMatch_Restore(self, ims);
		TREMatch_RemoveLast(self);
	} /* end while */
	return slim_false;
}

static slim_bool
TREMatch_Continuation(TREMatch *self)
{
	slim_int type, loop;
	TREMatchState *ibfr;
	slim_pix tree;
	slim_cnt cnt;
	slim_bool b;

	for (;;) {
		if (self->fCnt < 0) {
			SLIM_ASSERT(self->fCnt == slim_cnt_nil);
			if (self->fCnt == slim_cnt_nil) {
				self->fEOR = slim_true;
				SLIM_REGEXP_DP(("%d bytes", self->fStack->fArray.fBase.fItems * self->fStack->fArray.fBase.fItemSize));
			}
			return slim_true;
		}
		TREMatch_ContinuationInfo(self, self->fCnt, &type, &tree, &cnt);
		switch(type) {
		case SLIM_RETYPE_ALTERNATIVE:
			TREMatch_AlternativeContinuation(self);
			return slim_true;
		case SLIM_RETYPE_PAREN:
			TREMatch_ParenContinuation(self);
			continue;
		case SLIM_RETYPE_PARENQ | SLIM_C('='):
			TREMatch_ParenQEqualContinuation(self);
			continue;
		case SLIM_RETYPE_PARENQ | SLIM_C('!'):
			TREMatch_ParenQInequalContinuation(self);
			return slim_false;/* start to back-trace */

		default:
			/* Quantifier */
			if (type & SLIM_RETYPE_QUANTIFIER) {
				loop = type & ~SLIM_RETYPE_QUANTIFIER;
				SLIM_ASSERT(self->fCnt >= 0);

				ibfr = TREMatch_VisitAt(self, self->fCnt);
				b = (ibfr->fIndex == self->fIndex);
				self->fiTree = TRegExpTree_VisitAt(&self->fClass->fTree, tree, &self->fTVisit);
				if (b && (iTRegExpQuantifier_Min((iTRegExpQuantifier*)self->fiTree) <= loop - 1))
					return slim_false;/* start to back-trace */
				self->fCnt = cnt;
				return TREMatch_RepeatMatcher(self, loop);
			}
			SLIM_ASSERT(slim_false);
			return slim_false;
		} /* end switch */
	} /* end while */
}

static slim_int
TREMatch_Exec(TREMatch *self, slim_pix in_tree, slim_char *in_s, slim_int in_l, TRegExpResult *inout_result)
{
	slim_bool b;
	slim_int i, last_index, size;

	SLIM_ASSERT(in_tree != slim_pix_nil);

	SLIM_ASSERT(TREArray_Length((self)->fStack) == 1);
	TREArray_BeginVisit(self->fStack, 0, &self->fAVisit); /* != 0 */

	if (!TRegExpTree_BeginVisit(&self->fClass->fTree, in_tree, &self->fTVisit)) {
		TREArray_EndVisit(self->fStack, &self->fAVisit);
		return SLIM_E_NOTFOUND;
	}

	TREMatch_VisitAt(self, 0);
	self->fiTree = TRegExpTree_VisitAt(&self->fClass->fTree, in_tree, &self->fTVisit);

	self->fIndex = in_s; /* start point */
	self->fCnt = slim_cnt_nil;
	for(i = 0; i < self->fParenCount; i++) {
		self->fCapture[i].s = slim_nil;
		self->fCapture[i].len = 0;
	}
	self->fEOR = slim_false;

	SLIM_REGEXP_DPW(("start "));
	TREMatch_DebugPrint(self, -1, 0);
	while(!self->fEOR) {
		SLIM_REGEXP_DPW(("[%x]", TREMatch_CurrentTree(self)));
		TREMatch_DebugPrint(self, -1, self->fParenCount);
		switch(iTRegExp_Type(self->fiTree)) {
		case SLIM_RETYPE_DISJUNCTION:
			if (TREMatch_Disjunction(self))
				continue;
			goto match_err;

		case SLIM_RETYPE_ALTERNATIVE:
			if (TREMatch_Alternative(self))
				continue;
			goto match_err;

		case SLIM_RETYPE_PAREN:
			if (TREMatch_Paren(self))
				continue;
			goto match_err;

		case SLIM_RETYPE_PARENQ:
			if (TREMatch_ParenQ(self))
				continue;
			goto match_err;

		case SLIM_RETYPE_QUANTIFIER:
			if (TREMatch_Quantifier(self))
				continue;
			goto match_err;

		case SLIM_RETYPE_CHARSEQ:
			b = TREMatch_CharSeq(self);
			break;

		case SLIM_RETYPE_EMPTY:
			b = TREMatch_Empty(self);
			break;

		case SLIM_RETYPE_DECIMALESCAPE:
			b = TREMatch_DecimalEscape(self);
			break;

		case SLIM_RETYPE_WILDCARD:
		case SLIM_RETYPE_LINEHEAD:
		case SLIM_RETYPE_LINETAIL:
		case SLIM_RETYPE_WORDBORDER:
		case SLIM_RETYPE_NONE_WORDBORDER:
		case SLIM_RETYPE_DIGIT:
		case SLIM_RETYPE_NONE_DIGIT:
		case SLIM_RETYPE_SPACE:
		case SLIM_RETYPE_NONE_SPACE:
		case SLIM_RETYPE_WORD:
		case SLIM_RETYPE_NONE_WORD:
			b = TREMatch_CharType(self);
			break;

		case SLIM_RETYPE_CLASS:
			b = TREMatch_Class(self);
			break;

		default:
			SLIM_ASSERT(slim_false);
			goto match_err;
		} /* end switch */

		if (b && TREMatch_Continuation(self))
			continue;
		if (TREMatch_BackTrace(self))
			continue;
		goto match_failure;

	} /* end while */

	last_index = self->fIndex - self->fInput.s;
	if (inout_result) {
		inout_result->fFlag |= SLIM_REGEXP_RESULT_FLAG_VALID;
		inout_result->fWhole.s = in_s;
		inout_result->fWhole.len = in_l;
		if (inout_result->fBufSize >= 1) {
			SLIM_SPLIT_SS_SET(inout_result->fBuf[0], in_s, self->fIndex - in_s);
			size = SLIM_MIN(inout_result->fBufSize, self->fParenCount + 1);
			for(i = 1; i < size; i++) {
				inout_result->fBuf[i] = self->fCapture[i - 1];
			}
		}
	}

	TREArray_EndVisit(self->fStack, &self->fAVisit);
	TRegExpTree_EndVisit(&self->fClass->fTree, &self->fTVisit);
	return last_index;

match_err:
match_failure:
	TREArray_EndVisit(self->fStack, &self->fAVisit);
	TRegExpTree_EndVisit(&self->fClass->fTree, &self->fTVisit);
	return SLIM_E_NOTFOUND;
}

slim_bool
RegExp_Initialize(TRegExpClass *in_class)
{
	slim_bool b;
	SLIM_ENTER(RegExp_Initialize);

	SLIM_FROM_PUSH(SLIM_REGEXP_FROM_REGEXP);
	b = TRegExpTree_Initialize(&in_class->fTree);
	SLIM_FROM_POP();

	/* TREArray's buffer of the fParenCount == 0. See the TREMatch_Initialize(). */
	b = TREArray_Initialize(&in_class->fStack, sizeof(slim_int) + sizeof(slim_pix) +
		sizeof(slim_cnt) + sizeof(slim_char *));
	if (!b) {
		TRegExpTree_Finalize(&in_class->fTree);
		return b;
	}

	return b;
}

void
RegExp_Finalize(TRegExpClass *in_class)
{
	SLIM_ENTER(RegExp_Finalize);

	TREArray_Finalize(&in_class->fStack);
	TRegExpTree_Finalize(&in_class->fTree);
}

TRegExp
RegExp_NewSS(TRegExpClass *in_class, slim_char *in_s, slim_int in_l, slim_int in_charset, slim_int in_last_char,
				 slim_char **out_s, slim_int *out_l, slim_int *out_err)
{
	TREParse parse;
	slim_pix t, root;
	slim_char *s;
	slim_int l;

	SLIM_ENTER(RegExp_NewSS);

	SLIM_ASSERT(in_last_char >= -1 && in_last_char <= 255);

	s = in_s; l = in_l;

	if (!TREParse_Initialize(&parse, in_class, s, l, in_charset, in_last_char))
		return slim_nil;

	t = TREParse_Predictive(&parse);

	if (t && TREParse_PeekcX(&parse) != in_last_char) {
		TREParse_ParseError(&parse);
		TRegExpTree_Tidy(in_class, t);
		t = slim_pix_nil;
	}
	if (t) {
		root = RegExpRoot_New(in_class, SLIM_REGEXP_FLAG_NORMAL, parse.fParenIndex);
		if (root) {
			TRegExpTree_ChainChildFirst(&in_class->fTree, root, t);
			t = root;
		} else {
			TREParse_MemoryError(&parse);
			TRegExpTree_Tidy(in_class, t);
			t = slim_pix_nil;
		}
	}
	if (t) { t = TRegExp_TreeOpt(in_class, t); }
	if (t) {
		TRegExp_TreeAtomLength(in_class, t);
		if (out_s) *out_s = parse.ss[0].s;
		if (out_l) *out_l = parse.ss[0].len;
	}

	if (out_err) *out_err = parse.fError;

	if (t) {
		TRegExp_DebugPrint(in_class, (TRegExp)t);
	}
	TREParse_Finalize(&parse);
	return (TRegExp)t;
}

/*
	parse flags of RegExp. 
	g
	i
	m
*/

slim_int
RegExp_ParseFlag(slim_char *in_s, slim_int in_l, slim_char **out_s, slim_int *out_l)
{
	slim_int flag, f, l;
	slim_char c;

	SLIM_ENTER(RegExp_ParseFlag);

	flag = SLIM_REGEXP_FLAG_NORMAL;

	l = SLIM_MIN(in_l, 3);

	for(; l > 0;) {
		c = in_s[0];
		if (c == SLIM_C('g')) {
			f = SLIM_REGEXP_FLAG_GLOBAL;
		} else if (c == SLIM_C('i')) {
			f = SLIM_REGEXP_FLAG_ICASE;
		} else if (c == SLIM_C('m')) {
			f = SLIM_REGEXP_FLAG_MULTILINE;
		} else {
			break;
		}
		/* If the string containes same flags more than two,
		parsing is aborted. */
		if (f & flag)
			break;
		flag |= f;
		SLIM_SS_INC(in_s, in_l);
		l--;
	}
	if (out_s) *out_s = in_s;
	if (out_l) *out_l = in_l;
	return flag;
}

static void
TRegExpNode_Tidy(TRegExpClass *in_class, slim_pix self)
{
	iTRegExpCharClass *itc;
	iTRegExpDisjunction *itd;

	SLIM_ENTER(TRegExpNode_Tidy);

	switch(TRegExp_TreeType(in_class, self)) {
	case SLIM_RETYPE_ROOT:
	case SLIM_RETYPE_ALTERNATIVE:
	case SLIM_RETYPE_PAREN:
	case SLIM_RETYPE_PARENQ:
	case SLIM_RETYPE_QUANTIFIER:
	case SLIM_RETYPE_EMPTY:
	case SLIM_RETYPE_DECIMALESCAPE:
	case SLIM_RETYPE_WILDCARD:
	case SLIM_RETYPE_LINEHEAD:
	case SLIM_RETYPE_LINETAIL:
	case SLIM_RETYPE_WORDBORDER:
	case SLIM_RETYPE_NONE_WORDBORDER:
	case SLIM_RETYPE_DIGIT:
	case SLIM_RETYPE_NONE_DIGIT:
	case SLIM_RETYPE_SPACE:
	case SLIM_RETYPE_NONE_SPACE:
	case SLIM_RETYPE_WORD:
	case SLIM_RETYPE_NONE_WORD:
		break;
	case SLIM_RETYPE_DISJUNCTION:
		itd = TRegExp_Locate(&in_class->fTree, self);
		TRECharClass_Finalize(&itd->fSet);
		TRegExp_Unlocate(&in_class->fTree, self);
		break;
	case SLIM_RETYPE_CHARSEQ:
		TString_Delete(((iTRegExpCharSeq *)TRegExp_Locate(&in_class->fTree, self))->fCharSeq);
		TRegExp_Unlocate(&in_class->fTree, self);
		break;
	case SLIM_RETYPE_CLASS:
		itc = TRegExp_Locate(&in_class->fTree, self);
		TRECharClass_Finalize(&itc->fSet);
		TRegExp_Unlocate(&in_class->fTree, self);
		break;
	default:;
		SLIM_ASSERT(slim_false);
	}
}

void
TRegExp_Delete(TRegExpClass *in_class, TRegExp self)
{
	TTreeTraverse trav;
	slim_int dir, prev_dir;
	slim_pix pix, prev_pix, root;
	iTRegExpRoot *iroot;

	root = (slim_pix)self;
	iroot = TRegExp_Locate(&in_class->fTree, root);
	switch (iTRegExp_Type(iroot)) {
	case SLIM_RETYPE_ROOT:
		iroot->fUseCount--;
		SLIM_ASSERT(iroot->fUseCount >= 0);
		if (iroot->fUseCount > 0) {
			TRegExp_Unlocate(&in_class->fTree, root);
			return;
		}
		break;
	default:
		break;
	}
	TRegExp_Unlocate(&in_class->fTree, root);

	prev_pix = slim_pix_nil; prev_dir = SLIM_DOWN;
	TTreeTraverse_Initialize(&trav, root, SLIM_DOWN);	/* Ugh!: Remove? */
	for (;;) {
		if (TTreeTraverse_Visited(&trav, root, SLIM_UP))
			break;
		TTreeTraverse_Next(&trav, &in_class->fTree.fBase, &pix, &dir);
		if (prev_pix && prev_dir == SLIM_UP) {
			TRegExpNode_Tidy(in_class, prev_pix);
			TRegExpTree_Remove(&in_class->fTree, prev_pix);
		}
		prev_pix = pix; prev_dir = dir;
	}
	if (prev_pix && prev_dir == SLIM_UP) {
		TRegExpNode_Tidy(in_class, prev_pix);
		TRegExpTree_Remove(&in_class->fTree, prev_pix);
	}
}

void
TRegExp_AddRef(TRegExpClass *in_class, TRegExp self)
{
	slim_pix root;
	iTRegExpRoot *iroot;

	root = (slim_pix)self;
	iroot = TRegExp_Locate(&in_class->fTree, root);
	switch (iTRegExp_Type(iroot)) {
	case SLIM_RETYPE_ROOT:
		iroot->fUseCount++;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TRegExp_Unlocate(&in_class->fTree, root);
}

/*
return:
		The last index of the matched substring. 
*/

slim_int
TRegExp_MatchAt(TRegExpClass *in_class, TRegExp self, slim_char *in_s, slim_int in_l, slim_int in_index,
				slim_int in_charset, TRegExpResult *inout_result)
{
	slim_int last_index;
	TREMatch match;

	SLIM_ENTER(TRegExp_Match);

	if (!TREMatch_Initialize(&match, in_class, (slim_pix)self, in_s, in_l, in_charset))
		return SLIM_E_NOMEM;
	if (TREMatch_Append(&match, slim_nil) == -1) {
		TREMatch_Finalize(&match);
		return SLIM_E_NOMEM;
	}
	last_index = TREMatch_Exec(&match, TRegExpTree_FirstChild(&in_class->fTree, (slim_pix)self), in_s + in_index, in_l - in_index, inout_result);
	TREMatch_Finalize(&match);
	return last_index;
}

slim_int
RegExp_Inc(slim_char *in_s, slim_int in_l, slim_int in_i, slim_int in_charset)
{
	slim_int len;
	if (in_i >= in_l - 1) {
		return in_i + 1;
	} else {
		len = CharSet_CheckMultiByte(in_s + in_i, in_l - in_i, in_charset);
		if(len == 0)
			len = in_l - in_i;
		else
			len = SLIM_ABS(len);
		return in_i + len;
	}
}

slim_int
RegExp_CharsToIndex(slim_char *in_s, slim_int in_l, slim_int in_chars, slim_int in_charset)
{
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_l);
	CharSet_CharsToBytes(ss, in_chars, in_charset);
	return ss[1].len;
}

/*
input:
  inout_i
	Matching starts at '*inout_i' position if a global flag is true. 
	Otherwise, matching starts at '0' position. 

output:
  inout_i
	The last index of the matched substring.
	If matching fails, *inout_i is set to '0'. 

return:
	The head index of the matched substring. (return value >= 0)
	If matching fails, return SLIM_E_NOTFOUND. 
	If memory crisis occurs, return SLIM_E_NOMEM.

NOTE:
	If you want to know whether matching succeeds or fails, 
	you must check the return value. (not '*inout_i'). 

	The return value is different from that of TRegExp_MatchAt(). 
*/

slim_int
TRegExp_MatchExec(TRegExpClass *in_class, TRegExp self, slim_char *in_s, slim_int in_l, slim_int *inout_i,
				  slim_int in_charset, TRegExpResult *inout_result)
{
	TREMatch match;
	slim_int last_index, i;

	SLIM_ENTER(TRegExp_MatchExec);

	i = (TRegExp_Flag(in_class, self) & SLIM_REGEXP_FLAG_GLOBAL) ? *inout_i : 0;

	if (i >= 0 && TRegExp_Preview(in_class, self, in_s, in_l, in_charset)) {
		if (!TREMatch_Initialize(&match, in_class, (slim_pix)self, in_s, in_l, in_charset))
			return SLIM_E_NOMEM;
		if (TREMatch_Append(&match, slim_nil) == -1) {
			TREMatch_Finalize(&match);
			return SLIM_E_NOMEM;
		}
		for(; i <= in_l; i = RegExp_Inc(in_s, in_l, i, in_charset)) { /* Don't alter to 'i < in_l' */
			last_index = TREMatch_Exec(&match, TRegExpTree_FirstChild(&in_class->fTree, (slim_pix)self), in_s + i, in_l - i, inout_result);
			if (last_index >= 0) {
				*inout_i = last_index;
				TREMatch_Finalize(&match);
				return i; /* match */
			}
			while(TREMatch_Length(&match) > 1) {
				TREMatch_RemoveLast(&match);
			}
		}
		TREMatch_Finalize(&match);
	}
	*inout_i = 0;
	return SLIM_E_NOTFOUND; /* not match */
}

slim_bool
TRegExpResult_Initialize(TRegExpResult *self, TRegExpClass *in_class, TRegExp in_reg_exp)
{
	slim_int paren;
	slim_split_ss *ss;

	paren = TRegExp_NumOfParen(in_class, in_reg_exp);
	SLIM_FROM_PUSH(SLIM_REGEXP_FROM_REGEXP);

	ss = slim_nil;
	if (paren != 0) {
		ss = slim_memory_zeroalloc((paren + 1) * sizeof(slim_split_ss));
		if (!ss) {
			SLIM_FROM_POP();
			return slim_false;
		}
	}
	SLIM_FROM_POP();
	self->fBufSize = paren + 1;
	if (ss) {
		self->fBuf = ss;
	} else {
		self->fBuf = &in_class->fSSbuffer;
	}
	self->fFlag = 0;
	self->fWhole.s = slim_nil;
	self->fWhole.len = 0;
	return slim_true;
}

void
TRegExpResult_Finalize(TRegExpResult *self)
{
	if (self->fBufSize != 1) {
		slim_memory_free(self->fBuf);
	}
}

#ifdef SLIM_CONFIG_REGEXP_DEBUG
static void
TRegExpNode_DebugPrint(TRegExpClass *in_class, slim_pix self)
{
	iTRegExpCharSeq *itcs;
	iTRegExpDecimalEscape *itde;
	iTRegExpDisjunction *itd;
	iTRegExpCharClass *itc;
	slim_int min, max, p_i, p_c, ll, flag;
	slim_int greedy;
	slim_char *s;

	SLIM_REGEXP_DPW(("[%x]", self));
	switch(TRegExp_TreeType(in_class, self)) {
	case SLIM_RETYPE_ROOT:
		p_c = TRegExpRoot_ParenCount(in_class, (slim_pix)self);
		flag = TRegExpRoot_Flag(in_class, (slim_pix)self);
		SLIM_REGEXP_DP(("root paren = %d, flag = %c%c%c", p_c,
			(flag & SLIM_REGEXP_FLAG_GLOBAL) ? SLIM_C('g') : SLIM_C(' '),
			(flag & SLIM_REGEXP_FLAG_ICASE) ? SLIM_C('i') : SLIM_C(' '),
			(flag & SLIM_REGEXP_FLAG_MULTILINE) ? SLIM_C('m') : SLIM_C(' ')));
		break;
	case SLIM_RETYPE_DISJUNCTION:
		SLIM_REGEXP_DPW((" | "));
		itd = TRegExp_Locate(&in_class->fTree, self);
		if (!TRECharClass_IsEmpty(&itd->fSet)) {
			TRECharClass_DebugPrint(&itd->fSet);
		}
		TRegExp_Unlocate(&in_class->fTree, self);
		SLIM_REGEXP_DPW(("\n"));
		break;
	case SLIM_RETYPE_ALTERNATIVE:
		SLIM_REGEXP_DP(("alternative"));
		break;
	case SLIM_RETYPE_PAREN:
		SLIM_REGEXP_DP(("() %d", TRegExpParen_ParenIndex(in_class, self)));
		break;
	case SLIM_RETYPE_PARENQ:
		SLIM_REGEXP_DP(("(?%c)", TRegExpParenQ_ParenQType(in_class, self)));
		break;
	case SLIM_RETYPE_QUANTIFIER:
		TRegExpQuantifier_Info(in_class, self, &min, &max, &greedy, &p_i, &p_c, &ll);
		SLIM_REGEXP_DP(("quantifier {%d, %d}%c [%d,%d], ll = %d", min, max,
			greedy ? SLIM_C(' ') : SLIM_C('?'), p_i, p_c, ll));
		break;
	case SLIM_RETYPE_EMPTY:
		SLIM_REGEXP_DP(("empty"));
		return;
	case SLIM_RETYPE_CHARSEQ:
		itcs = TRegExp_Locate(&in_class->fTree, self);
		s = TString_Locate(itcs->fCharSeq);
		SLIM_REGEXP_DP(("%s", s));
		TString_Unlocate(itcs->fCharSeq);
		TRegExp_Unlocate(&in_class->fTree, self);
		return;
	case SLIM_RETYPE_DECIMALESCAPE:
		itde = TRegExp_Locate(&in_class->fTree, self);
		SLIM_REGEXP_DP(("\\%d", itde->fParenIndex));
		TRegExp_Unlocate(&in_class->fTree, self);
		return;
	case SLIM_RETYPE_WILDCARD:
		SLIM_REGEXP_DP(("."));
		return;
	case SLIM_RETYPE_LINEHEAD:
		SLIM_REGEXP_DP(("^"));
		return;
	case SLIM_RETYPE_LINETAIL:
		SLIM_REGEXP_DP(("$"));
		return;
	case SLIM_RETYPE_WORDBORDER:
		SLIM_REGEXP_DP(("\\b"));
		return;
	case SLIM_RETYPE_NONE_WORDBORDER:
		SLIM_REGEXP_DP(("\\B"));
		return;
	case SLIM_RETYPE_DIGIT:
		SLIM_REGEXP_DP(("\\d"));
		return;
	case SLIM_RETYPE_NONE_DIGIT:
		SLIM_REGEXP_DP(("\\D"));
		return;
	case SLIM_RETYPE_SPACE:
		SLIM_REGEXP_DP(("\\s"));
		return;
	case SLIM_RETYPE_NONE_SPACE:
		SLIM_REGEXP_DP(("\\S"));
		return;
	case SLIM_RETYPE_WORD:
		SLIM_REGEXP_DP(("\\w"));
		return;
	case SLIM_RETYPE_NONE_WORD:
		SLIM_REGEXP_DP(("\\W"));
		return;
	case SLIM_RETYPE_CLASS:
		itc = TRegExp_Locate(&in_class->fTree, self);
		TRECharClass_DebugPrint(&itc->fSet);
		TRegExp_Unlocate(&in_class->fTree, self);
		SLIM_REGEXP_DPW(("\n"));
		return;

	default:;
		SLIM_ASSERT(slim_false);
	}
}
#endif /* SLIM_CONFIG_REGEXP_DEBUG */

void
TRegExp_DebugPrint(TRegExpClass *in_class, TRegExp self)
{
#ifdef SLIM_CONFIG_REGEXP_DEBUG
	slim_int dir, depth;
	TTreeTraverse trav;
	slim_pix pix, root;

	root = (slim_pix)self;

	depth = 0;
	TTreeTraverse_Initialize(&trav, root, SLIM_DOWN);
	for (;;){
		if (TTreeTraverse_Visited(&trav, root, SLIM_UP))
			break;
		depth += TTreeTraverse_Next(&trav, &in_class->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			slim_char *s = SLIM_T("================");
			slim_int l = depth;
			while(l > 0) {
				SLIM_REGEXP_DPW(("%s", s + SLIM_MAX(0, 16 - l)));
				l -= 16;
			}
			SLIM_REGEXP_DPW((">"));
			TRegExpNode_DebugPrint(in_class, pix);
		}
	}
#endif
}
