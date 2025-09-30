/*
	css.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CSS_H
#define SLIM_CSS_H

#include <slim/token/cssdmid.h>
#include <slim/token/cssmtid.h>
#include <slim/www/csstk.h>

/* configurations */
#ifdef SLIM_CONFIG_DEBUG
#define SLIM_CONFIG_CSS_DEBUG
#endif

SLIM_BEGIN_C_LINKAGE

/* declare */
typedef struct TCSSRuleDecl_ TCSSRuleDecl;
typedef struct TCSSRuleValue_ TCSSRuleValue;
typedef struct TCSSParserClass_ TCSSParserClass;
typedef struct TCSSDict_ TCSSDict;

/*
 * Rules
 */
union TCSSSelectorId_ {
	TToken *fTK;	/* id of HTML selector	*/
	TFixedString fFS;		/* id of XML selector	*/
};
typedef union TCSSSelectorId_ TCSSSelectorId;

struct TCSSRuleEntry_ {
	TCSSSelectorId fSelId;	/* id of selector			*/
	slim_int fSelType;		/* selector type			*/
	slim_pix fSel;			/* pix of style rule list	*/
	slim_opaque fHashNext;	/* pix of next rule entry	*/
};
typedef struct TCSSRuleEntry_ TCSSRuleEntry;

struct TCSSRuleSel_ {
	slim_int fSpecificity;	/* specificity	of selector					*/
	slim_int fPseudo;		/* pseudo bit pattern						*/
	slim_int fPedigree;		/* hash value of elements of pedigree		*/
	slim_int fFlag;			/* selector has id/class attr or not		*/
	slim_int fHashFlag;		/* hash of id/class attrs					*/
	slim_pix fPrecSel; 		/* pix of precice selector list 			*/
	slim_pix fDeclList;		/* pix of rule declaration list of list		*/
	slim_pix fNextSel;		/* pix of next selector						*/
	slim_int fHash;			/* full hash								*/
	slim_opaque fHashNext;	/* hash next 								*/
};
typedef struct TCSSRuleSel_ TCSSRuleSel;

struct TCSSRulePrecSel_ {
	TCSSSelectorId fSelId;	/* id of selector						*/
	slim_byte fSelType;		/* selector type						*/
	slim_byte fCombinator;	/* combinator type (none, +, >)			*/
	slim_short fHasIDClass;	/* selector has id/class or not			*/
	slim_pix fPrecSelInfo;	/* pix of precise selector information 	*/
	slim_pix fNextPrecSel;	/* pix of next precise selector			*/
};
typedef struct TCSSRulePrecSel_ TCSSRulePrecSel;

struct TCSSRulePrecSelInfo_ {
	slim_int fType;					/* information type (id, attribute(=, ~=, |=), pseudo)	*/
	union {
		struct {					/* type = id (#)										*/
			slim_offlen fIDStr;		/* id name												*/
			TFixedString fIDFS;		/* id name (FixedString)								*/
		} fID;
		struct {					/* type = class	(.)										*/
			slim_offlen fClassStr;	/* class name											*/
			TFixedString fClassFS;	/* class name (FixedString)								*/
		} fClass;
		struct {					/* type = attribute (none, =, ~=, |=, ^=, $=, *=)		*/
			slim_offlen fAttrStr;	/* attribute name										*/
			slim_offlen fValStr;	/* attribute value										*/
		} fAttr;
		struct {					/* type = pseudo										*/
			TCSSPseudoInfo *fPseudoId;	/* pseudo token id									*/
			slim_int fPseudoBitPattern;
		} fPseudo;
		struct {					/* type = pseudo func									*/
			TCSSPseudoInfo *fPseudoId;	/* pseudo func token id								*/
			slim_offlen fArgStr;	/* pseudo function argument string						*/
		} fPseudoFunc;
	} fVal;
	slim_pix fNextPrecSelInfo;		/* pix of next precise selector information				*/
};
typedef struct TCSSRulePrecSelInfo_ TCSSRulePrecSelInfo;

struct TCSSRuleValue_ {
	slim_opaque fHashNext;		/* next entry for CSS value */
#ifdef SLIM_CONFIG_CSS_KEEP_HASH
#ifdef SLIM_CONFIG_CSS_DEBUG
	slim_bool fHasValidHash;
#endif
	slim_int fHashValue;
#endif
	slim_int fCounter;
	TStyleTuple fTuple;			/* union of style tuple 	*/
};

struct TCSSRuleDecl_ {
	TCSSPropInfo *fPropId;	/* token id of property					*/
	slim_int fSpecificity;	/* rule specificity	of selector			*/
	slim_short fFlag;		/* important or not, default or not		*/
	slim_short fSerialNo;	/* serial number of occurrence			*/
	slim_pix fNextDecl;		/* pix of next rule declaration 		*/
	slim_pix fValue;		/* pix of rule value (when CSS Default value, this property is missing) */
};

struct TCSSRuleDeclList_ {
	slim_pix fFirstDecl;
	slim_pix fLastDecl;
	slim_pix fNextDeclList;
	slim_pix fEquivDeclList;
	slim_bool fShareChildDecl;
};
typedef struct TCSSRuleDeclList_ TCSSRuleDeclList;

enum {
	SLIM_CSS_RESOURCE_STRING,
	SLIM_CSS_RESOURCE_URL,
	SLIM_CSS_RESOURCES
};
struct TCSSRuleResource_ {
	slim_pix fNextResource;	/* next resource */
	slim_int fType;			/* resource type */
	union {
		TFixedString fString;
		TURLString fURL;
	} fResource;
};
typedef struct TCSSRuleResource_ TCSSRuleResource;

/*
 * CSSDict
 */

struct TCSSStyleCascadeItem_ {
	slim_pix fValuePix;		/* pix of RuleValues */
	slim_int fPseudo;		/* pseudo flags */
	slim_int fSpecificity;	/* specificity */
	slim_int fSerialNo;		/* serial number */
};
typedef struct TCSSStyleCascadeItem_ TCSSStyleCascadeItem;

struct TCSSStyleCascade_ {
	slim_int fItems;				/* number of CascadeItems */
	slim_int fPseudoAccumulator;	/* accumulated fItem[n].fPseudo */
	TCSSStyleCascadeItem fItem[1];	/* item (varable length) */
};
typedef struct TCSSStyleCascade_ TCSSStyleCascade;


#ifdef SLIM_CONFIG_POINTER_MEMNODE
typedef TPtrVarBag TCSSDictVarBag;
#else
typedef TVarBag TCSSDictVarBag;
#endif

#define SLIM_CONFIG_CSS_HASHSIZE_RULE	89
#define SLIM_CONFIG_CSS_HASHSIZE_SEL	59
#define SLIM_CONFIG_CSS_HASHSIZE_VALUE	23
#define SLIM_CONFIG_CSS_HASHSIZE_LOOKUP	23

struct TCSSDict_ {
	TCSSDictVarBag fVarBag;		/* bag of variable length items		*/
	TCSSParser *fParser;
	slim_int fFlag;				/* flag (XML)						*/
	slim_pix fDummyEntry;		/* dummy lookup entry				*/
	slim_pix fResource;			/* pix of resource list				*/
	slim_vhandle fToken;		/* handle of string pool			*/
	slim_int fTokenLen;			/* lenegth of string pool			*/
	
	/* hash for rule entry */
	THash fRuleHash;			/* hash of rule entry 				*/
	slim_opaque fRuleEntries[SLIM_CONFIG_CSS_HASHSIZE_RULE];/* hash table (pix of rule entries) */

	/* hash for rule sel */
	THash fSelHash;			/* hash of value				 	*/
	slim_opaque fRuleSels[SLIM_CONFIG_CSS_HASHSIZE_SEL];/* hash table (pix of rule selectors) */
	
	/* hash for value */
	THash fValueHash;			/* hash of value				 	*/
	slim_opaque fRuleValues[SLIM_CONFIG_CSS_HASHSIZE_VALUE];/* hash table (pix of values) */
	
	/* hash for look up result */
	THash fLookUpHash;			/* hash of looked up rule entry 	*/
	slim_opaque fLookUpEntries[SLIM_CONFIG_CSS_HASHSIZE_LOOKUP];/* hash table (pix of looked up rules) */

	/* buffers for TCSSStyleCascade */
	slim_int fMaxStyleEntryItems;	/* how many TCSSStyleEntryItem can TCSSStyleEntry have (MUST NOT modify this value) */
	slim_handle fCascade;
	slim_handle fCascadeForCache;
	slim_handle fNextIndexTable;
	slim_handle fNextIndexTableForCache;
	slim_handle fItemSortingBuf[2];

#ifdef SLIM_CONFIG_CSS_LEVEL_3
	TI18NPatternInfo fPattern;
	slim_int fMaxContainsValueLen;
#endif

#ifdef SLIM_CONFIG_CSS_DEBUG
	void (*fPrintfProc)(char *in_format, ...);	/* printf procedure				*/
#endif	
};

/*
 * StyleEntry
 */

struct TCSSStyleCascadeResolver_ {
	TCSSDict *fDict;
	slim_bool fCache;
	TCSSStyleCascade *fCascade;
	TCSSStyleCascadeItem *fItemSortingBuf[2];
	slim_int *fNextIndexTable;
	slim_int fStartIndex[SLIM_STYLE_NAMES];
};
typedef struct TCSSStyleCascadeResolver_ TCSSStyleCascadeResolver;

struct TCSSStyleEntryItem_ {
	slim_pix fValuePix;		/* pix of RuleValues */
	slim_int fPseudo;		/* pseudo flags */
	slim_int fSpecificity;	/* specificity */
};
typedef struct TCSSStyleEntryItem_ TCSSStyleEntryItem;

struct TCSSStyleEntry_ {
	slim_opaque fHashNext;		/* pix of next hashed table */
	slim_int fItems;			/* number of EntryItems */
	slim_int fPseudoAccumulator;/* accumulated fItem[n].fPseudo */
	slim_int fCounter;
	TCSSStyleEntryItem fItem[1];/* item (varable length) */
};
typedef struct TCSSStyleEntry_ TCSSStyleEntry;

struct TCSSRuleSelHashArg_ {
	TCSSDict *fDict;
	TCSSRuleSel *fSel;
};
typedef struct TCSSRuleSelHashArg_ TCSSRuleSelHashArg;

struct TCSSStyleEntryHashArg_ {
	TCSSDictVarBag *fBag;
	TCSSStyleCascade *fCascade;
};
typedef struct TCSSStyleEntryHashArg_ TCSSStyleEntryHashArg;

/* Lookup */
struct TCSSLookUpCookie_ {
	TCSSDictVarBag *fVarBag;		/* bag of parsed css rule dict			*/
	slim_int fPseudoBitPattern;		/* pseudo bitpattern					*/
	slim_pix fEntryPix;				/* pix of TCSSStyleEntry				*/
	TCSSStyleEntry *fLockedEntry;	/* address of locked TCSSStyleEntry		*/
	slim_int fCurIndex;				/* current index of TCSSStyleEntryItem	*/
	slim_pix fCurValuePix;			/* current pix of value					*/
	slim_int fCurValueSpecificity;	/* current specificity of value			*/
	slim_int fSpecificity[SLIM_STYLE_NAMES]; /* specificity value			*/
};
typedef struct TCSSLookUpCookie_ TCSSLookUpCookie;

/*
 * CSSParser
 */

/* recovery */
#define SLIM_CSS_RECOVERY_NOUNIT			0x00000001		/* consider length without unit as "px" is specified */
#define SLIM_CSS_RECOVERY_SPACEUNIT			0x00000002		/* allow spaces and comments between number and unit */
#define SLIM_CSS_RECOVERY_NMSTART			0x00000004		/* allow IDENT starting with a digit */
#define SLIM_CSS_RECOVERY_SELCASE			0x00000008		/* match case-insensitive ID/class selector */
#define SLIM_CSS_RECOVERY_QUOTEDIDENT		0x00000010		/* allow quoted string instead of IDENT */
#define SLIM_CSS_RECOVERY_HEXCOLOR			0x00000020		/* recover imcomplete HEXCOLOR (000001, #0001 -> #000001) */
#define SLIM_CSS_RECOVERY_SHORTHAND			0x00000040		/* allow shorthand property including unknown values */
#define SLIM_CSS_RECOVERY_4VALUE_COMMA		0x00000080		/* allow shorthand 4values are separated with comma */

#define SLIM_CSS_RECOVERY_COMPLETEVALUE		0x00000100
		/*
			This recovery option is for the compatibility with NFv3.3 CSS parser's loose mode.
			- allow multiple values to the property which should have only a single value
				ex.  "color: red foo;" -> "color: red;"
			- interpret 4values shorthand property including unknown values as complete 4values.
				ex.  "border-width: 1px 1px foo;" -> "border-width: 1px 1px;"
								(not as "border-top: 1px; border-right: 1px;")
		*/

#define SLIM_CSS_RECOVERY_STANDARDS		SLIM_FLAG_NONE
#define SLIM_CSS_RECOVERY_QUIRKS		(SLIM_CSS_RECOVERY_NOUNIT		| \
										 SLIM_CSS_RECOVERY_NMSTART		| \
										 SLIM_CSS_RECOVERY_SELCASE		| \
										 SLIM_CSS_RECOVERY_HEXCOLOR)

/* media type flags */
#define SLIM_CSS_MTID2MTFLAG(id)	(1 << (id))
#define SLIM_CSS_MT_ALL			SLIM_CSS_MTID2MTFLAG(SLIM_TKID_CSSMT_all)
#define SLIM_CSS_MT_AURAL		SLIM_CSS_MTID2MTFLAG(SLIM_TKID_CSSMT_aural)
#define SLIM_CSS_MT_BRAILLE		SLIM_CSS_MTID2MTFLAG(SLIM_TKID_CSSMT_braille)
#define SLIM_CSS_MT_EMBOSSED	SLIM_CSS_MTID2MTFLAG(SLIM_TKID_CSSMT_embossed)
#define SLIM_CSS_MT_HANDHELD	SLIM_CSS_MTID2MTFLAG(SLIM_TKID_CSSMT_handheld)
#define SLIM_CSS_MT_PRINT		SLIM_CSS_MTID2MTFLAG(SLIM_TKID_CSSMT_print)
#define SLIM_CSS_MT_PROJECTION	SLIM_CSS_MTID2MTFLAG(SLIM_TKID_CSSMT_projection)
#define SLIM_CSS_MT_SCREEN		SLIM_CSS_MTID2MTFLAG(SLIM_TKID_CSSMT_screen)
#define SLIM_CSS_MT_TTY			SLIM_CSS_MTID2MTFLAG(SLIM_TKID_CSSMT_tty)
#define SLIM_CSS_MT_TV			SLIM_CSS_MTID2MTFLAG(SLIM_TKID_CSSMT_tv)

struct TCSSParserConvertValue_ {
	slim_short fDPI;		/* inch -> pixel 									*/
	slim_short fThick;		/* border/outline-width: thick -> value	(pixel)		*/
	slim_short fMedium;		/* border/outline-width: medium -> value (pixel)	*/
	slim_short fThin;		/* border/outline-width: thin -> value (pixel)		*/
};
typedef struct TCSSParserConvertValue_ TCSSParserConvertValue;

enum {
	/* for TCSSParserClass::fPreCheckSelPrecThreshold[] */
		/* direct threshold = [_DIRECT_CONST] */
		/* indirect threshold = ancestors * [_INDIRECT_NUMER] / [_INDIRECT_DENOM] + [_INDIRECT_CONST] */
	SLIM_CSS_PRECHKTH_DIRECT_CONST,
	SLIM_CSS_PRECHKTH_INDIRECT_NUMER,
	SLIM_CSS_PRECHKTH_INDIRECT_DENOM,
	SLIM_CSS_PRECHKTH_INDIRECT_CONST,
	SLIM_CSS_PRECHKTH_ENUMS
};

#ifndef SLIM_CONFIG_CSS_PRECHKTH_DIRECT_CONST_DEFAULT
#define SLIM_CONFIG_CSS_PRECHKTH_DIRECT_CONST_DEFAULT		2
#endif
#ifndef SLIM_CONFIG_CSS_PRECHKTH_INDIRECT_NUMER_DEFAULT
#define SLIM_CONFIG_CSS_PRECHKTH_INDIRECT_NUMER_DEFAULT		1
#endif
#ifndef SLIM_CONFIG_CSS_PRECHKTH_INDIRECT_DENOM_DEFAULT
#define SLIM_CONFIG_CSS_PRECHKTH_INDIRECT_DENOM_DEFAULT		1
#endif
#ifndef SLIM_CONFIG_CSS_PRECHKTH_INDIRECT_CONST_DEFAULT
#define SLIM_CONFIG_CSS_PRECHKTH_INDIRECT_CONST_DEFAULT		0
#endif

/* Note: XXXCheckProc MUST be locate-safe */
typedef	slim_bool (*TCSSValueCheckProc)(TCSSDict *in_dict, TCSSRuleDecl *in_rule_decl, TCSSRuleValue *in_value);
typedef	slim_bool (*TCSSLookUpCheckProc)(TCSSDict *in_dict, TCSSRuleDecl *in_rule_decl, slim_int in_pseudo, TPageOutline* in_outline, slim_pix in_outline_pix);
typedef	slim_bool (*TCSSSelectorCheckProc)(TCSSParser *iself, slim_char *in_s, slim_int in_len);
typedef	slim_bool (*TCSSPrecSelectorCheckProc)(TCSSDict *in_dict, slim_int in_type, slim_pix in_prec_sel_pix);

typedef TCSSPropInfo *(*TCSSParsePropertyProc)(TCSSParser *iself);
typedef slim_bool (*TCSSParsePropValProc)(TCSSParser *iself, slim_int in_prop_id, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix);

struct TCSSParserClass_ {
	TString fDefaultStyleSheet;						/* default style sheet string */
	TString fUserStyleSheet;						/* user style sheet string */
	TCSSParserConvertValue fDefaultConvertValue;	/* default convert value	*/
	TCSSParsePropertyProc fParsePropertyProc;		/* parse property proc 		*/
	TCSSParsePropValProc *fParsePropValProcTable;	/* parse property value proc table */
	slim_int fFlag;									/* strict parsing or not 	*/
	slim_int fStandardsRecovery;					/* recovery from parse error in standards mode */
	slim_int fQuirksRecovery;						/* recovery from parse error in quirks mode */
	slim_int fPreCheckSelPrecThreshold[SLIM_CSS_PRECHKTH_ENUMS];	/* How many are classes checked about relationship */
	slim_bool fDisableDimensions[SLIM_TOKEN_CSSDM_ENUMS];
	TCSSValueCheckProc fValueCheckProc;
	TCSSLookUpCheckProc fLookUpCheckProc;
	TCSSSelectorCheckProc fSelectorCheckProc;
	TCSSPrecSelectorCheckProc fPrecSelectorCheckProc;
	TColor *fSystemColorTable;
#ifdef SLIM_CONFIG_CSS_DEBUG
	void (*fPrintfProc)(char *in_format, ...);								/* printf procedure				*/
	void (*fNotifyProc)(TCSSParser *iself, slim_int in_op, slim_opaque in_p1, slim_opaque in_p2);	/* callback procedure 			*/
#endif
};

struct TCSSParser_ {
	TCSSParserClass *fClass;				/* pointer to parser class	*/
	TPageDepot *fDepot;						/* pointer to page depot	*/
	TCSSParserConvertValue fConvertValue;	/* convert value			*/
	TCSSDict fDict;							/* parsed css rule dict		*/
	slim_int fRecovery;						/* recovery from parse error*/
	TString fEscapedIdent;					/* escaped identifier		*/
	TURLString fBaseURL;					/* base URL of current style*/
	slim_split_ss fSS;						/* sub string to be parsed	*/
	slim_int fCharset;						/* charset 					*/
 	slim_int fType;							/* style sheet type			*/
	slim_int fFlag;							/* flag (error, xml)		*/
	slim_int fSerialNo;						/* serial no of occurence 	*/
	slim_int fCurSpecificity;				/* current specificity		*/
	slim_int fCurPseudo;					/* current pseudo flag		*/
};

struct TCSSParserCookie_ {
	/* input */
	slim_pix fPageStylePix;
	TURLString fBaseURL;
	slim_split_ss fStyleSheet;
	slim_int fCharset;
	slim_int fImportPageStyleFlag;
	slim_bool fDoImport;
	/* output */
	slim_int fAtMediaTypes;
};
typedef struct TCSSParserCookie_ TCSSParserCookie;

SLIM_END_C_LINKAGE

#endif
