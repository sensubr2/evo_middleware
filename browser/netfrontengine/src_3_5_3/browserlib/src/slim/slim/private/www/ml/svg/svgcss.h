/*
	svgcss.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_CSS_H_PRIVATE
#define SLIM_WWW_SVG_CSS_H_PRIVATE

#include <slim/libcore.h>
#include <slim/private/www/ml/svg/svg.h>
#include <slim/private/www/ml/svg/svgbase.h>
#include <slim/private/www/ml/svg/svgtypes.h>
#include <slim/private/www/ml/svg/svgstyle.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG
#ifdef SLIM_CONFIG_SVG_USE_CSS

/*
 * TSVGCSSRulePrecSel
 */
enum {
	SLIM_SVG_CSS_PRECSEL_MOD_NONE,
	SLIM_SVG_CSS_PRECSEL_MOD_ID,
	SLIM_SVG_CSS_PRECSEL_MOD_CLASS,
	SLIM_SVG_CSS_PRECSEL_MOD_TYPES
};

enum {
	SLIM_SVG_CSS_COMBINATOR_NONE = 0,		/* S1 S2	*/
	SLIM_SVG_CSS_COMBINATOR_SIBLING,		/* S1 + S2	*/
	SLIM_SVG_CSS_COMBINATOR_PARENT,			/* S1 > S2	*/
	SLIM_SVG_CSS_COMBINATORS
};

struct TSVGCSSRulePrecSel_ {
	TToken *fElementToken;		/* element selector */
	slim_short fModifierType;	/* modifier type (SLIM_SVG_CSS_PRECSEL_MOD_*) */
	slim_short fCombinator;		/* combinator type (none, +, >)	*/
	union {
		struct {
			slim_offlen fIDStr;
		} fID;
		struct {
			slim_offlen fClassStr;
		} fClass;
	} uVal;
};
typedef struct TSVGCSSRulePrecSel_ TSVGCSSRulePrecSel;

void TSVGCSSRulePrecSel_Tidy(TSVGCSSRulePrecSel *self);
slim_int TSVGCSSRulePrecSel_GetHash(TSVGCSSRulePrecSel *self);
void TSVGCSSRulePrecSel_SetElementToken(TSVGCSSRulePrecSel *self, TToken *in_token);
void TSVGCSSRulePrecSel_SetID(TSVGCSSRulePrecSel *self, slim_int in_off, slim_int in_len);
void TSVGCSSRulePrecSel_SetClass(TSVGCSSRulePrecSel *self, slim_int in_off, slim_int in_len);
#define TSVGCSSRulePrecSel_ModifierType(self) ((self)->fModifierType)
void TSVGCSSRulePrecSel_GetID(TSVGCSSRulePrecSel *self, slim_int *out_off, slim_int *out_len);
void TSVGCSSRulePrecSel_GetClass(TSVGCSSRulePrecSel *self, slim_int *out_off, slim_int *out_len);

/*
 * TSVGCSSRuleSel
 */
struct TSVGCSSRuleSel_ {
	TSVGCSSRulePrecSel fPrecSel;
	slim_int fSerialNo;             /* unique number for each selector */
	slim_pix fFirstDeclPix;         /* head of list of TSVGCSSRuleDecl */
	slim_pix fLastDeclPix;          /* tail of list of TSVGCSSRuleDecl */
	slim_pix fNextSelPix;
};
typedef struct TSVGCSSRuleSel_ TSVGCSSRuleSel;



/*
 * TSVGCSSRuleDecl
 */
struct TSVGCSSRuleDecl_ {
	slim_int fFlag;
	slim_pix fTuplePix;
	slim_pix fNextDeclPix;
};
typedef struct TSVGCSSRuleDecl_ TSVGCSSRuleDecl;


/*
 * TSVGCSSDict
 */
#define SLIM_CONFIG_SVG_CSS_STRING_POOL_LEN 1024 /* default length of TSVGCSSStringPool */

struct TSVGCSSStringPool_ {
	slim_vhandle fString;
	slim_int fLength;
};
typedef struct TSVGCSSStringPool_ TSVGCSSStringPool;

#define TSVGCSSStringPool_Length(self) ((self)->fLength)
#define TSVGCSSStringPool_LockString(self, in_off) ((slim_char*)(slim_vhandle_lock((self)->fString)) + (in_off))
#define TSVGCSSStringPool_UnlockString(self) (slim_vhandle_unlock((self)->fString))
#define TSVGCSSStringPool_LocateString(self, in_off) ((slim_char*)(slim_vhandle_locate((self)->fString)) + (in_off))
#define TSVGCSSStringPool_UnlocateString(self) (slim_vhandle_unlocate((self)->fString))
slim_bool TSVGCSSStringPool_Initialize(TSVGCSSStringPool *self);
void TSVGCSSStringPool_Finalize(TSVGCSSStringPool *self);
slim_bool TSVGCSSStringPool_AppendTokenSS(TSVGCSSStringPool *self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int *out_off, slim_int *out_len);


#define SLIM_CONFIG_SVG_CSS_HASHSIZE_SEL 59

typedef THash TSVGCSSSelHash;
#define TSVGCSSSelHash_Insert(self, in_pix, item, in_hash) THash_Insert1((self), (slim_opaque)(in_pix), (item), (in_hash))
#define TSVGCSSSelHash_Find(self, item, out_hash) (slim_pix)THash_Find1((self), (slim_opaque)(item), (out_hash))

struct TSVGCSSSelHashEntry_ {
	slim_pix fFirstSelPix;
	slim_pix fLastSelPix;
	slim_opaque fHashNext;
};
typedef struct TSVGCSSSelHashEntry_ TSVGCSSSelHashEntry;

struct TSVGCSSDict_ {
	TVarBag fVarBag;
	TSVGStyleTupleStore fTupleStore;
	TSVGCSSSelHash fSelHash;
	slim_opaque fRuleSels[SLIM_CONFIG_SVG_CSS_HASHSIZE_SEL];
	TSVGCSSStringPool fStringPool;
	slim_int fNumRuleSels;
};
typedef struct TSVGCSSDict_ TSVGCSSDict;

#define TSVGCSSDict_NumRuleSels(self) ((self)->fNumRuleSels)
#define TSVGCSSDict_NewItem(self, in_size) TVarBag_NewItem(&((self)->fVarBag), (in_size))
#define TSVGCSSDict_RemoveItem(self, in_pix) TVarBag_Remove(&((self)->fVarBag), (in_pix))
#define TSVGCSSDict_LocateItem(self, in_pix) TVarBag_LocateItem(&((self)->fVarBag), (in_pix))
#define TSVGCSSDict_UnlocateItem(self, in_pix) TVarBag_UnlocateItem(&((self)->fVarBag), (in_pix))
slim_bool TSVGCSSDict_Initialize(TSVGCSSDict *self);
void TSVGCSSDict_Finalize(TSVGCSSDict *self);
slim_pix TSVGCSSDict_NewRuleSel(TSVGCSSDict *self, TSVGCSSRulePrecSel *in_prec_sel);
slim_pix TSVGCSSDict_NewRuleDecl(TSVGCSSDict *self, slim_int in_flag, TSVGStyleTuple *in_tuple);
void TSVGCSSDict_AppendRuleDecl(TSVGCSSDict *self, slim_pix in_sel_pix, slim_pix in_decl_pix);
slim_pix TSVGCSSDict_LookUpRule(TSVGCSSDict *self, TSVGCSSRulePrecSel *in_prec_sel);
slim_pix TSVGCSSDict_NextRuleSel(TSVGCSSDict *self, slim_pix in_sel_pix);
slim_int TSVGCSSDict_GetRuleSelListLength(TSVGCSSDict *self, slim_pix in_sel_pix);
slim_bool TSVGCSSDict_AppendTokenSS(TSVGCSSDict *self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int *out_off, slim_int *out_len);
#define TSVGCSSDict_LockStringPool(self, in_off) TSVGCSSStringPool_LockString(&((self)->fStringPool), (in_off))
#define TSVGCSSDict_UnlockStringPool(self) TSVGCSSStringPool_UnlockString(&((self)->fStringPool))
#define TSVGCSSDict_LocateStringPool(self, in_off) TSVGCSSStringPool_LocateString(&((self)->fStringPool), (in_off))
#define TSVGCSSDict_UnlocateStringPool(self) TSVGCSSStringPool_UnlocateString(&((self)->fStringPool))
slim_pix TSVGCSSDict_RegisterRuleSel(TSVGCSSDict *self, TSVGCSSRulePrecSel *in_prec_sel);
slim_pix TSVGCSSDict_RuleSelFirstDeclPix(TSVGCSSDict *self, slim_pix in_sel_pix);
slim_int TSVGCSSDict_GetRuleDeclListLength(TSVGCSSDict *self, slim_pix in_first_decl_pix);

/*
 * TSVGCSSReadBuffer
 */
struct TSVGCSSReadBuffer_ {
	TTree fTree;
	slim_pix fSelRoot; /* root pix of selector list */
	slim_pix fDeclRoot; /* root pix of declaration list */
};
typedef struct TSVGCSSReadBuffer_ TSVGCSSReadBuffer;

struct TSVGCSSReadBufferToken_ {
	slim_int fType; /* SLIM_SVG_CSSTOKEN_TYPE_* */
	slim_offlen fOfflen;
};
typedef struct TSVGCSSReadBufferToken_ TSVGCSSReadBufferToken;

#define TSVGCSSReadBuffer_LockItem(self, in_pix) TTree_LockItem(&((self)->fTree), (in_pix))
#define TSVGCSSReadBuffer_UnlockItem(self, in_pix) TTree_UnlockItem(&((self)->fTree), (in_pix))
#define TSVGCSSReadBuffer_LocateItem(self, in_pix) TTree_LocateItem(&((self)->fTree), (in_pix))
#define TSVGCSSReadBuffer_UnlocateItem(self, in_pix) TTree_UnlocateItem(&((self)->fTree), (in_pix))
#define TSVGCSSReadBuffer_ChainChildLast(self, in_par_pix, in_pix) TTree_ChainChildLast(&((self)->fTree), (in_par_pix), (in_pix))
#define TSVGCSSReadBuffer_ChainSelector(self, in_pix) TSVGCSSReadBuffer_ChainChildLast((self), (self)->fSelRoot, (in_pix))
#define TSVGCSSReadBuffer_ChainDeclaration(self, in_pix) TSVGCSSReadBuffer_ChainChildLast((self), (self)->fDeclRoot, (in_pix))
#define TSVGCSSReadBuffer_FirstChild(self, in_pix) TTree_FirstChild(&((self)->fTree), (in_pix))
#define TSVGCSSReadBuffer_LastChild(self, in_pix) TTree_LastChild(&((self)->fTree), (in_pix))
#define TSVGCSSReadBuffer_Next(self, in_pix) TTree_Next(&((self)->fTree), (in_pix))
#define TSVGCSSReadBuffer_NewUnivSelItem(self) TSVGCSSReadBuffer_NewItem((self), SLIM_SVG_CSSTOKEN_TYPE_ELEMENT, -1, -1)

/*
 * TSVGCSSTokenizer
 */
struct TSVGCSSTokenizerClass_ {
	TTokenizerClass fBase;
};
typedef struct TSVGCSSTokenizerClass_ TSVGCSSTokenizerClass;

enum {
	SLIM_SVG_CSSTOKEN_TYPE_UNKNOWN = SLIM_XXTOKEN_TYPE_UNKNOWN,
	SLIM_SVG_CSSTOKEN_TYPE_ELEMENT = 0,
	SLIM_SVG_CSSTOKEN_TYPE_ID,
	SLIM_SVG_CSSTOKEN_TYPE_CLASS,
	SLIM_SVG_CSSTOKEN_TYPE_PROPERTY,
	SLIM_SVG_CSSTOKEN_TYPE_VALUE,
	SLIM_SVG_CSSTOKEN_TYPE_ENDOFRULESET,
	SLIM_SVG_CSSTOKEN_TYPES
};

struct TSVGCSSTokenizer_ {
	TTokenizer fBase;
	TxxToken   fCurrentToken;
};
typedef struct TSVGCSSTokenizer_ TSVGCSSTokenizer;

void SVGCSSTokenizer_Initialize(TSVGCSSTokenizerClass *self);
void SVGCSSTokenizer_Finalize(TSVGCSSTokenizerClass *self);

/* for test */
slim_bool SVGCSSTokenizer_SkipComment(slim_char **inout_char, slim_int *inout_len);
slim_bool SVGCSSTokenizer_SkipImportant(slim_char **inout_char, slim_int *inout_len);
slim_bool SVGCSSTokenizer_GetBeforeComment(slim_char **inout_char, slim_int *inout_len);
slim_bool SVGCSSTokenizer_GetBeforeImportant(slim_char **inout_char, slim_int *inout_len);

/*
 * TSVGCSSTokenHandler
 */
struct TSVGCSSTokenHandlerClass_ {
	TTokenHandlerClass fBase;
};
typedef struct TSVGCSSTokenHandlerClass_ TSVGCSSTokenHandlerClass;

struct TSVGCSSTokenHandler_ {
	TTokenHandler fBase;
};
typedef struct TSVGCSSTokenHandler_ TSVGCSSTokenHandler;

void SVGCSSTokenHandler_Initialize(TSVGCSSTokenHandlerClass *self);
void SVGCSSTokenHandler_Finalize(TSVGCSSTokenHandlerClass *self);
slim_bool TSVGCSSTokenHandler_Initialize(TSVGCSSTokenHandler *self, TSVGCSSTokenHandlerClass *in_cls);
void TSVGCSSTokenHandler_Finalize(TSVGCSSTokenHandler *self);

/*
 * TSVGCSSParser
 */
struct TSVGCSSParser_ {
	slim_int fState;
	TSVGCSSDict fDict;
	TSVGCSSTokenizerClass fTokenizerClass;
	TSVGCSSTokenizer fTokenizer;
	TReader fReader;
	TReaderInput fInput;
	TSVGCSSTokenHandlerClass fTokenHandlerClass;
	TSVGCSSTokenHandler fTokenHandler;
	slim_char *fStyleSheet;
	slim_int fStyleSheetOffset;
	slim_int fStyleSheetLength;
	slim_int fStyleSheetCharset;
	TSVGCSSReadBuffer fReadBuffer;
	TSVGDocument *fDocument;
};
typedef struct TSVGCSSParser_ TSVGCSSParser;

slim_bool TSVGCSSParser_Initialize(TSVGCSSParser *self, TSVGDocument *in_doc);
void TSVGCSSParser_Finalize(TSVGCSSParser *self);
slim_int TSVGCSSParser_Parse(TSVGCSSParser *self);
slim_bool TSVGCSSParser_RegisterRuleSet(TSVGCSSParser *self);

/*
 * TSVGCSSLookUpInfo
 */
struct TSVGCSSLookUpInfo_ {
	TToken *fElementToken;
	slim_char *fIDString;
	slim_int fIDLength;
	slim_char *fClassString;
	slim_int fClassLength;
};
typedef struct TSVGCSSLookUpInfo_ TSVGCSSLookUpInfo;

void TSVGCSSLookUpInfo_Tidy(TSVGCSSLookUpInfo *in_info);

/*
 * TSVGStyleCollector
 */
struct TSVGStyleCollectEntry_ {
	TSVGStyleTuple fTuple;
	slim_int fSelSerialNo;
};
typedef struct TSVGStyleCollectEntry_ TSVGStyleCollectEntry;

struct TSVGStyleCollector_ {
	TSVGCSSDict *fDict;
	TLinearArray fTupleArray;
};
typedef struct TSVGStyleCollector_ TSVGStyleCollector;

struct TSVGStyleCollectorVisit_ {
	TLinearArrayVisit fBase;
};
typedef struct TSVGStyleCollectorVisit_ TSVGStyleCollectorVisit;

slim_bool TSVGStyleCollector_Initialize(TSVGStyleCollector *self, TSVGCSSDict *in_dict);
void TSVGStyleCollector_Finalize(TSVGStyleCollector *self);
slim_int TSVGStyleCollector_CollectTuples(TSVGStyleCollector *self, TSVGCSSLookUpInfo *in_info);
slim_bool TSVGStyleCollector_AddLocalTuple(TSVGStyleCollector *self, TSVGStyleTuple *in_tuple);
#define TSVGStyleCollector_Length(self) TLinearArray_Length(&((self)->fTupleArray))
#define TSVGStyleCollector_BeginVisit(self, out_visit) TLinearArray_BeginVisit(&((self)->fTupleArray), 0, &((out_visit)->fBase))
#define TSVGStyleCollector_EndVisit(self, in_visit) TLinearArray_EndVisit(&((self)->fTupleArray), &((in_visit)->fBase))
#define TSVGStyleCollector_VisitTupleAt(self, in_index, in_visit) (&((TSVGStyleCollectEntry*)TLinearArray_VisitAt(&((self)->fTupleArray), (in_index), (&(in_visit)->fBase)))->fTuple)

#endif /* SLIM_CONFIG_SVG_USE_CSS */
#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_CSS_H_PRIVATE*/
