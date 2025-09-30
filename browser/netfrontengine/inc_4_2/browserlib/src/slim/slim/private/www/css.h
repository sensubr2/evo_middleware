/*
	css.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CSS_H_PRIVATE
#define SLIM_CSS_H_PRIVATE

#include <slim/private/token/cssp.h>
#include <slim/private/token/cssak.h>
#include <slim/private/token/cssf.h>
#include <slim/private/token/csspd.h>
#include <slim/private/token/csssv.h>
#include <slim/private/token/cssdm.h>
#include <slim/private/token/htel.h>

SLIM_BEGIN_C_LINKAGE

/* CSS system colors */
/* Ugh! use SLIM_TKID_CSSSC_* */
enum {
	SLIM_CSS_SYSCOLOR_ACTIVEBORDER = 0,
	SLIM_CSS_SYSCOLOR_ACTIVECAPTION,
	SLIM_CSS_SYSCOLOR_APPWORKSPACE,
	SLIM_CSS_SYSCOLOR_BACKGROUND,
	SLIM_CSS_SYSCOLOR_BUTTONFACE,
	SLIM_CSS_SYSCOLOR_BUTTONHIGHLIGHT,
	SLIM_CSS_SYSCOLOR_BUTTONSHADOW,
	SLIM_CSS_SYSCOLOR_BUTTONTEXT,
	SLIM_CSS_SYSCOLOR_CAPTIONTEXT,
	SLIM_CSS_SYSCOLOR_GRAYTEXT,
	SLIM_CSS_SYSCOLOR_HIGHLIGHT,
	SLIM_CSS_SYSCOLOR_HIGHLIGHTTEXT,
	SLIM_CSS_SYSCOLOR_INACTIVEBORDER,
	SLIM_CSS_SYSCOLOR_INACTIVECAPTION,
	SLIM_CSS_SYSCOLOR_INACTCAPTTEXT,
	SLIM_CSS_SYSCOLOR_INFOBACKGROUND,
	SLIM_CSS_SYSCOLOR_INFOTEXT,
	SLIM_CSS_SYSCOLOR_MENU,
	SLIM_CSS_SYSCOLOR_MENUTEXT,
	SLIM_CSS_SYSCOLOR_SCROLLBAR,
	SLIM_CSS_SYSCOLOR_THREEDDARKSHADOW,
	SLIM_CSS_SYSCOLOR_THREEDFACE,
	SLIM_CSS_SYSCOLOR_THREEDHIGHLIGHT,
	SLIM_CSS_SYSCOLOR_THREEDLIGHTSHADOW,
	SLIM_CSS_SYSCOLOR_THREEDSHADOW,
	SLIM_CSS_SYSCOLOR_WINDOW,
	SLIM_CSS_SYSCOLOR_WINDOWFRAME,
	SLIM_CSS_SYSCOLOR_WINDOWTEXT,

	SLIM_CSS_SYSCOLORS
};


/* shift, sub-string acquire macro */
#define TCSSParser_StartSS(iself,ss)	{*(ss) = (iself)->fSS; (ss)->len = 0;}
#define TCSSParser_EndSS(iself,ss)		{(ss)->len = (iself)->fSS.s - (ss)->s;}
#define TCSSParser_ShiftN(iself,n)		(SLIM_SS_FORWARD((iself)->fSS.s,(iself)->fSS.len,(n)))
#define TCSSParser_Shift1(iself)		(SLIM_SS_INC((iself)->fSS.s,(iself)->fSS.len))

/* parse error handling macro */
#ifdef SLIM_CONFIG_CSS_DEBUG
#define TCSSParser_SetParseError(iself, syntax, reason) {\
	TCSSParser_SetError((iself), slim_true); \
	SLIM_CSS_DP((iself), ("Syntax Error \"%s\" in TCSSParser_Parse%s(): at,", (reason), (syntax))); \
	TCSSParser_DebugDumpParsePos(iself); \
}
#define TCSSParser_SetLexError(iself, syntax, reason) {\
	TCSSParser_SetError((iself), slim_true); \
	SLIM_CSS_DP((iself), ("Syntax Error \"%s\" in TCSSParser_Lex%s(): at,", (reason), (syntax))); \
	TCSSParser_DebugDumpParsePos(iself); \
}
#else
#define TCSSParser_SetParseError(iself, syntax, reason) {TCSSParser_SetError(iself, slim_true);}
#define TCSSParser_SetLexError(iself, syntax, reason) {TCSSParser_SetError(iself, slim_true);}
#endif /* SLIM_CONFIG_CSS_DEBUG */

#define TCSSParser_ParseClearError(iself) 		{TCSSParser_SetError(iself, slim_false);}
#define TCSSParser_ParseCheckError(iself) 		(TCSSParser_IsError(iself))

/* token type */
enum {
	SLIM_CSS_TOKEN_NONE	= 0,/* none										*/
	SLIM_CSS_TOKEN_CP,		/* property									*/
	SLIM_CSS_TOKEN_CPS,		/* property symbol value					*/
	SLIM_CSS_TOKEN_CPF,		/* property function value 					*/
	SLIM_CSS_TOKEN_CSC,		/* property system color symbol value 		*/
	SLIM_CSS_TOKEN_CPD, 	/* property pseudo class or pseudo element	*/
	SLIM_CSS_TOKEN_HC,		/* property html color symbol value			*/
	SLIM_CSS_TOKEN_CDM,		/* dimension								*/
	SLIM_CSS_TOKEN_HE,		/* selectors = (HE : html emements)			*/
	SLIM_CSS_TOKEN_CAK, 	/* at keyword								*/
	SLIM_CSS_TOKEN_CMT,		/* media type								*/
	SLIM_CSS_TOKEN_CD,		/* description								*/
	SLIM_CSS_TOKEN_CDS, 	/* description symbol value					*/
	SLIM_CSS_TOKEN_CDF,		/* description function value	 			*/
	SLIM_CSS_TOKEN_CMF,		/* media feature	 						*/
	SLIM_CSS_TOKEN_CK,		/* keyword	 								*/
	SLIM_CSS_TOKENS
};

/* media group */
#define SLIM_CSS_MG_PAGED					0x00000001
#define SLIM_CSS_MG_CONTINUOUS				0x00000002
#define SLIM_CSS_MG_VISUAL					0x00000004
#define SLIM_CSS_MG_AURAL					0x00000008
#define SLIM_CSS_MG_TACTILE					0x00000010
#define SLIM_CSS_MG_GRID					0x00000020
#define SLIM_CSS_MG_BITMAP					0x00000040
#define SLIM_CSS_MG_INTERACTIVE				0x00000080
#define SLIM_CSS_MG_STATIC					0x00000100
#define SLIM_CSS_MG_PAGED_OR_CONTINUOUS		(SLIM_CSS_MG_PAGED | SLIM_CSS_MG_CONTINUOUS)
#define SLIM_CSS_MG_GRID_OR_BITMAP			(SLIM_CSS_MG_GRID | SLIM_CSS_MG_BITMAP)
#define SLIM_CSS_MG_INTERACTIVE_OR_STATIC 	(SLIM_CSS_MG_INTERACTIVE | SLIM_CSS_MG_STATIC)
#define SLIM_CSS_MG_VISUAL_INTERACTIVE		(SLIM_CSS_MG_VISUAL | SLIM_CSS_MG_INTERACTIVE)
#define SLIM_CSS_MG_VISUAL_PAGED			(SLIM_CSS_MG_VISUAL | SLIM_CSS_MG_PAGED)
#define SLIM_CSS_MG_VISUAL_TACTILE			(SLIM_CSS_MG_VISUAL | SLIM_CSS_MG_TACTILE)
#define SLIM_CSS_MG_ALL						0x000001FF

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
#define SLIM_CSS_MT_OTHER_ALL	((SLIM_CSS_MTID2MTFLAG(SLIM_TKID_CSSMT_ENUMS)-1)&~SLIM_CSS_MT_ALL) /* other all*/


/* symbol, func type */
#define	SLIM_CSS_SYM_TYPE_PROP 	0x00000001
#define	SLIM_CSS_SYM_TYPE_DESC	0x00000002
#define	SLIM_CSS_FUNC_TYPE_PROP	0x00000004
#define	SLIM_CSS_FUNC_TYPE_DESC	0x00000008

/* pseudo type */
enum {
	SLIM_CSS_PSEUDO_TYPE_CLASS = 0,
	SLIM_CSS_PSEUDO_TYPE_CSS2ELEMENT,
	SLIM_CSS_PSEUDO_TYPE_CSS3ELEMENT,
	SLIM_CSS_PSEUDO_TYPE_PAGE,
	SLIM_CSS_PSEUDO_TYPES
};

/* selector combinator type */
enum {
	SLIM_CSS_COMBINATOR_NONE = 0,		/* S1 S2	*/
	SLIM_CSS_COMBINATOR_SIBLING,		/* S1 + S2	*/
	SLIM_CSS_COMBINATOR_PARENT,			/* S1 > S2	*/
	SLIM_CSS_COMBINATORS
};

/* selector modifier type (precise seceltor) */
enum {
	SLIM_CSS_PRECSEL_NONE = 0,
	SLIM_CSS_PRECSEL_ID,				/* #xxx			*/
	SLIM_CSS_PRECSEL_CLASS,				/* .xxx			*/
	SLIM_CSS_PRECSEL_ATTR,				/* [xxx]		*/
	SLIM_CSS_PRECSEL_ATTR_EQUAL,		/* [xxx=yyy]	*/
	SLIM_CSS_PRECSEL_ATTR_INCLUDES,		/* [xxx~=yyy]	*/
	SLIM_CSS_PRECSEL_ATTR_DASHMATCH,	/* [xxx|=yyy]	*/
	SLIM_CSS_PRECSEL_PSEUDO,			/* :xxx			*/
	SLIM_CSS_PRECSEL_PSEUDO_FUNC,		/* :lang(xxx)	*/
#ifdef SLIM_CONFIG_CSS_LEVEL_3
	SLIM_CSS_PRECSEL_ATTR_BEGINS,		/* [xxx^=yyy]	*/
	SLIM_CSS_PRECSEL_ATTR_ENDS,			/* [xxx$=yyy]	*/
	SLIM_CSS_PRECSEL_ATTR_CONTAINS,		/* [xxx*=yyy]	*/
#endif
	SLIM_CSS_PRECSELS
};

/* value type of property (may be or-ed with !important value defined last line)	*/
/* only FUNC types are unfolding in order to reduce TCSSRuleDecl size	.			*/
enum {
	/* checked by TCSSPropInfo_CanAcceptParsedValue (DO NOT CHANGE ORDER, same as libslim/token/css_prop_val.pl)*/
	SLIM_CSS_VALUE_TYPE_ANGLE = 0,		/* parse as value determined by CSSDimensionInfo	*/
	SLIM_CSS_VALUE_TYPE_FREQUENCY,		/* parse as value determined by CSSDimensionInfo	*/
	SLIM_CSS_VALUE_TYPE_INTEGER,		/* parse as value determined by CSSDimensionInfo	*/
	SLIM_CSS_VALUE_TYPE_LENGTH,			/* parse as value determined by CSSDimensionInfo	*/
	SLIM_CSS_VALUE_TYPE_NUMBER,			/* parse as value determined by CSSDimensionInfo	*/
	SLIM_CSS_VALUE_TYPE_PERCENTAGE,		/* parse as value determined by CSSDimensionInfo	*/
	SLIM_CSS_VALUE_TYPE_TIME,			/* parse as value determined by CSSDimensionInfo	*/
	SLIM_CSS_VALUE_TYPE_COLOR,			/* parse as HASH, serch from HTMLColorInfo, CSSSysColorInfo, CSSFunctionInfo */
	SLIM_CSS_VALUE_TYPE_IDENTIFIER,		/* parse as IDENT									*/
	SLIM_CSS_VALUE_TYPE_STRING,			/* parse as STRING									*/
	SLIM_CSS_VALUE_TYPE_URANGE,			/* parse as URANGE									*/
	/* checked by TCSSPropInfo_CanAcceptFunction */
	SLIM_CSS_VALUE_TYPE_FUNC_ATTR,		/* serch from CSSFunctonInfo						*/
	SLIM_CSS_VALUE_TYPE_FUNC_COUNTER,	/* serch from CSSFunctonInfo						*/
	SLIM_CSS_VALUE_TYPE_FUNC_RECT,		/* serch from CSSFunctonInfo						*/
	SLIM_CSS_VALUE_TYPE_FUNC_URL,		/* serch from CSSFunctonInfo						*/
	SLIM_CSS_VALUE_TYPE_FUNC_FORMAT,	/* serch from CSSFunctonInfo (@font description)	*/
	SLIM_CSS_VALUE_TYPE_FUNC_LOCAL,		/* serch from CSSFunctonInfo (@font description)	*/
	/* each symbol is checked by TCSSPropInfo_CanAcceptSymbolValue */
	SLIM_CSS_VALUE_TYPE_RESOLUTION,		/* parse as value determined by CSSDimensionInfo	*/	
	SLIM_CSS_VALUES,
	SLIM_CSS_VALUE_TYPE_IMPORTANT = 0x40000000	 /* may be or-ed with value defined above	*/
};

/* default value */
#define SLIM_CSS_NO_TOKEN		slim_nil
#define SLIM_CSS_SEL_ID_ASTER	SLIM_CSS_NO_TOKEN
#define SLIM_CSS_SEL_NAME_ASTER slim_nil

/*              */
/* specificity	*/
/*              */

/* -------------------------- word ------------------------------ */
/* | Def/User/Author/StyleAttr | ids | classs+attrs | selectors | */
/* we assume each specificity is within each bitfields */
#define SLIM_CSS_SPECIFICITY_NONE				0
#define SLIM_CSS_SPECIFICITY_IMPORTANT_OFFS		28
#define SLIM_CSS_SPECIFICITY_TYPE_OFFS			24
#define SLIM_CSS_SPECIFICITY_ID_OFFS			16
#define SLIM_CSS_SPECIFICITY_CLASS_ATTR_OFFS	8
#define SLIM_CSS_SPECIFICITY_SEL_OFFS			0
 
#define SLIM_CSS_SPECIFICITY_TYPE(spec)			(((spec) >> SLIM_CSS_SPECIFICITY_TYPE_OFFS) & 0xf)
#define SLIM_CSS_SPECIFICITY_ID(spec)			(((spec) >> SLIM_CSS_SPECIFICITY_ID_OFFS) & 0xff)
#define SLIM_CSS_SPECIFICITY_CLASS_ATTR(spec)	(((spec) >> SLIM_CSS_SPECIFICITY_CLASS_ATTR_OFFS) & 0xff)
#define SLIM_CSS_SPECIFICITY_SEL(spec)			(((spec) >> SLIM_CSS_SPECIFICITY_SEL_OFFS) & 0xff)
#define SLIM_CSS_SPECIFICITY_SET_IMPORTANT(spec, type)	{(spec) |= ((type) << SLIM_CSS_SPECIFICITY_IMPORTANT_OFFS);}
#define SLIM_CSS_SPECIFICITY_ISIMPORTANT(spec)	(((spec) >> SLIM_CSS_SPECIFICITY_TYPE_OFFS) & 0xf0)

enum {
	/* special case Author > User > default. CSS 6.4.1 */
	SLIM_CSS_STYLE_TYPE_DEFAULT = 0,
	SLIM_CSS_STYLE_TYPE_USER,
	SLIM_CSS_STYLE_TYPE_AUTHOR,
	/* inline style is stronger than specificity. CSS2.1 6.4.3 */
	SLIM_CSS_STYLE_TYPE_STYLEATTR,

	/* !important is stronger than specificity. CSS2 6.4.1 2 */
	/* special case User > Author > default. CSS 6.4.1 */
	SLIM_CSS_STYLE_TYPE_IMPORTANT_DEFAULT,
	SLIM_CSS_STYLE_TYPE_IMPORTANT_AUTHOR,
	/* inline style is stronger than specificity. CSS2.1 6.4.3 */
	SLIM_CSS_STYLE_TYPE_IMPORTANT_STYLEATTR,
	SLIM_CSS_STYLE_TYPE_IMPORTANT_USER
};

/* cascading order ( = important + origin ) */
#define SLIM_CSS_SPECIFICITY_CASORDER(spec)		(((spec) >> SLIM_CSS_SPECIFICITY_TYPE_OFFS) & 0xff)
#define SLIM_CSS_CASORDER_DEFAULT	SLIM_CSS_STYLE_TYPE_DEFAULT
#define SLIM_CSS_CASORDER_USER		SLIM_CSS_STYLE_TYPE_USER
#define SLIM_CSS_CASORDER_AUTHOR		SLIM_CSS_STYLE_TYPE_AUTHOR
#define SLIM_CSS_CASORDER_STYLEATTR	SLIM_CSS_STYLE_TYPE_STYLEATTR
#define SLIM_CSS_CASORDER_IMPORTANT_DEFAULT	(SLIM_CSS_STYLE_TYPE_DEFAULT | (SLIM_CSS_STYLE_TYPE_IMPORTANT_DEFAULT << 4))
#define SLIM_CSS_CASORDER_IMPORTANT_AUTHOR	(SLIM_CSS_STYLE_TYPE_AUTHOR | (SLIM_CSS_STYLE_TYPE_IMPORTANT_AUTHOR << 4))
#define SLIM_CSS_CASORDER_IMPORTANT_STYLEATTR	(SLIM_CSS_STYLE_TYPE_STYLEATTR | (SLIM_CSS_STYLE_TYPE_IMPORTANT_STYLEATTR << 4))
#define SLIM_CSS_CASORDER_IMPORTANT_USER		(SLIM_CSS_STYLE_TYPE_USER | (SLIM_CSS_STYLE_TYPE_IMPORTANT_USER << 4))

/*               */
/* pedigree hash */
/*               */
#define SLIM_CSS_PEDIGREE_NONE	0
#define SLIM_CSS_ALL_PEDIGREE	0xffffffff
#define SLIM_CSS_PEDIGREE_FROM_ID(id, type) (1 << SLIM_POSITIVE_MOD_P2(TCSSSelectorId_GetSelectorHash((id),(type)),32))
#define SLIM_CSS_PEDIGREE(prec_sel) SLIM_CSS_PEDIGREE_FROM_ID((prec_sel)->fSelId, (prec_sel)->fSelType)

/*          			*/
/* TCSSPropInfo method 	*/
/*          			*/

#define SLIM_CSS_PINFO_ONLY_POSITIVE	1
#define SLIM_CSS_PINFO_FIRST_LINE		2
#define SLIM_CSS_PINFO_FIRST_LETTER		4
#define SLIM_CSS_PINFO_NONNEGATIVE		8

/* property - value check information table																	*/
/*	 implemented by array of slim_word. information bit is stored at corresponding bit in slim_word			*/
/*	 access method : fValueInfo[idx / word] & (1 << idx % word)												*/
/*		Parsed Value: 		parsed value is allowed for specified property or not							*/
/*		Functoin: 			function is allowed for specified property or not								*/
/*		Symvol Value: 		symbol value is allowed for specified property or not							*/
/*	 																										*/
/*	 this data is generated by libslim/token/css_prop_val.pl												*/
/*	 	   css_properties.src, css_symvals.txt, css_functions.txt, css_prop_val.info -> css_properties.txt	*/
/*	 																										*/
/*				|-------------------------|------------------------------|------------------------------|	*/
/*	type		| Parsed Value serial id  | Function serial id  		 | Symbol Value serial id 		|	*/
/*				|-------------------------|------------------------------|------------------------------|	*/
/*	start index	| SLIM_CSS_PINFO_PV_INDEX | SLIM_CSS_PINFO_FUNC_INDEX	 | SLIM_CSS_PINFO_SYMVAL_INDEX  |	*/
/*				|-------------------------|------------------------------|------------------------------|	*/
/*	size		| SLIM_CSS_PINFO_PV_TOKENS| SLIM_CSS_PINFO_FUNC_TOKENS   | SLIM_CSS_PINFO_SYMVAL_TOKENS |	*/
/*				|-------------------------|------------------------------|------------------------------|	*/
/* 	acceptance	|	o x o x ......														  				|	*/
/*				|-------------------------|------------------------------|------------------------------|	*/

#define TCSSPropID_CanAccept(prop_id, index) \
	(CSSPropInfo_GetItem(prop_id)->fValueInfo[(index)/(sizeof(slim_word)*8)] & (1 << (SLIM_POSITIVE_MOD((index),(sizeof(slim_word)*8)))))
#define TCSSPropID_CanAcceptParsedValue(prop_id, parsed_value_type) \
	TCSSPropID_CanAccept((prop_id), SLIM_CSS_PINFO_PV_INDEX + (parsed_value_type))
#define TCSSPropID_CanAcceptParsedNum(prop_id, parsed_value_type, num_int, num_fp) \
	(TCSSPropID_CanAcceptParsedValue(prop_id, parsed_value_type))
#define TCSSPropID_CanAcceptNegativeValue(prop_id) \
	(!(CSSPropInfo_GetItem(prop_id)->fRestrictions & SLIM_CSS_PINFO_ONLY_POSITIVE))
#define TCSSPropID_CanAcceptFirstLine(prop_id) (CSSPropInfo_GetItem(prop_id)->fRestrictions & SLIM_CSS_PINFO_FIRST_LINE)
#define TCSSPropID_CanAcceptFirstLetter(prop_id) (CSSPropInfo_GetItem(prop_id)->fRestrictions & SLIM_CSS_PINFO_FIRST_LETTER)
#define TCSSPropID_CanAcceptFunction(prop_id, func_id) \
	TCSSPropID_CanAccept((prop_id), SLIM_CSS_PINFO_FUNC_INDEX + (func_id)->fBase.fID)
#define TCSSPropID_CanAcceptSymbolValue(prop_id, sym_id) \
	TCSSPropID_CanAccept((prop_id), SLIM_CSS_PINFO_SYMVAL_INDEX + sym_id)
#define TCSSPropID_CanAcceptMediaGroups(prop_id, mg) (CSSPropInfo_GetItem(prop_id)->fMediaGroups & (mg))

/*          			*/
/* Rule for CSS Dict 	*/
/*          			*/

#define SLIM_CSS_SEL_TYPE_TK	1
#define SLIM_CSS_SEL_TYPE_FS	2
#define TCSSSelectorId_GetSelectorHash(id, type)	\
	((type) == SLIM_CSS_SEL_TYPE_TK ? \
		((id).fTK == SLIM_CSS_SEL_ID_ASTER ? 1 : (id).fTK->fID) : \
		((id).fFS == SLIM_CSS_SEL_NAME_ASTER ? 1 : TFixedString_Hash((id).fFS)))
#define TCSSRuleEntry_GetSelectorHash(entry)	(TCSSSelectorId_GetSelectorHash((entry).fSelId, (entry).fSelType))

#define SLIM_CSS_RULESEL_ID_HASH_MASK		 0xf0000000
#define SLIM_CSS_RULESEL_ID_HASH(hash)		(((hash) & 0xf) << 28)
#define SLIM_CSS_RULESEL_CLASS_HASH_MASK	 0x0fffffff
#define SLIM_CSS_RULESEL_CLASS_HASH(hash)	(0x00000001 << SLIM_POSITIVE_MOD(hash, 28))		


#define SLIM_CSS_RULESEL_SBJ_ID				0x00000001
#define SLIM_CSS_RULESEL_SBJ_CLASS			0x00000002
#define SLIM_CSS_RULESEL_SUBSEL_ID			0x00000004
#define SLIM_CSS_RULESEL_SUBSEL_CLASS		0x00000008

#define SLIM_CSS_RULESEL_SBJ_MASK			0x00000003
#define SLIM_CSS_RULESEL_SUBSEL_MASK		0x0000000C


#define SLIM_CSS_RULEPRECSEL_HAS_ID				 0x01
#define SLIM_CSS_RULEPRECSEL_HAS_CLASS			 0x02

#define TCSSRuleValue_TupleSize(iself) \
		(cSlim_Style_TupleSizeTable[(iself)->fTuple.uObject.fType])
#define TCSSRuleValue_SizeOf(iself) \
		(SLIM_OFFSETOF(TCSSRuleValue,fTuple) + TCSSRuleValue_TupleSize(iself))

#define TCSSRuleValue_SetEnum(iself, sym_id) \
	{SLIM_ASSERT(0<=sym_id);\
	SLIM_ASSERT(sym_id<SLIM_TOKEN_CSSSV_ENUMS);\
	SLIM_ASSERT_TYPE((iself)->fTuple.uObject.fEnum, slim_byte);\
    (iself)->fTuple.uObject.fEnum=(slim_byte)CSSSymValInfo_GetItem(sym_id)->fStyleEnum; }

#define TCSSRuleValue_GetEnum(iself)	((iself)->fTuple.uObject.fEnum)
#define TCSSRuleValue_GetType(iself)	((iself)->fTuple.uObject.fType)
#define TCSSRuleValue_GetFlag(iself)	((iself)->fTuple.uObject.fFlag)

/* important, default flag */
#define SLIM_CSS_DECL_IMPORTANT 	0x01
#define SLIM_CSS_DECL_DEFAULT 		0x02

#define TCSSRuleDecl_SetShorthandDefault(iself)		((iself)->fFlag |= SLIM_CSS_DECL_DEFAULT)
#define TCSSRuleDecl_ClearShorthandDefault(iself)	((iself)->fFlag &= ~SLIM_CSS_DECL_DEFAULT)
#define TCSSRuleDecl_IsImportant(iself)				((iself)->fFlag & SLIM_CSS_DECL_IMPORTANT)
#define TCSSRuleDecl_IsShorthandDefault(iself)		((iself)->fFlag & SLIM_CSS_DECL_DEFAULT)


/*          */
/* CSS Dict */
/*          */

#ifdef SLIM_CONFIG_POINTER_MEMNODE
#define TCSSDictVarBag_Initialize(varbag)			TPtrVarBag_Initialize(varbag)
#define TCSSDictVarBag_Finalize(varbag)				TPtrVarBag_Finalize(varbag)
#define TCSSDictVarBag_NewItem(varbag, size)		TPtrVarBag_NewItem(varbag, size)
#define TCSSDictVarBag_Remove(varbag, pix)			TPtrVarBag_Remove(varbag, pix)
#define TCSSDictVarBag_DuplicateItem(varbag, pix)	TPtrVarBag_DuplicateItem(varbag, pix)
#define TCSSDictVarBag_LockItem(varbag, pix)		TPtrVarBag_LockItem(varbag, pix)
#define TCSSDictVarBag_UnlockItem(varbag, pix)		TPtrVarBag_UnlockItem(varbag, pix)
#define TCSSDictVarBag_LocateItem(varbag, pix)		TPtrVarBag_LocateItem(varbag, pix)
#define TCSSDictVarBag_UnlocateItem(varbag, pix)	TPtrVarBag_UnlocateItem(varbag, pix)
#define TCSSDictVarBag_DebugOutStatistics(varbag, flag)	TPtrVarBag_DebugOutStatistics(varbag, flag)
#define TCSSDictVarBag_SetItem(varbag, pix, item, size)	TPtrVarBag_SetItem(varbag, pix, item, size)
#else
#define TCSSDictVarBag_Initialize(varbag)			TVarBag_Initialize(varbag)
#define TCSSDictVarBag_Finalize(varbag)				TVarBag_Finalize(varbag)
#define TCSSDictVarBag_NewItem(varbag, size)		TVarBag_NewItem(varbag, size)
#define TCSSDictVarBag_Remove(varbag, pix)			TVarBag_Remove(varbag, pix)
#define TCSSDictVarBag_DuplicateItem(varbag, pix)	TVarBag_DuplicateItem(varbag, pix)
#define TCSSDictVarBag_LockItem(varbag, pix)		TVarBag_LockItem(varbag, pix)
#define TCSSDictVarBag_UnlockItem(varbag, pix)		TVarBag_UnlockItem(varbag, pix)
#define TCSSDictVarBag_LocateItem(varbag, pix)		TVarBag_LocateItem(varbag, pix)
#define TCSSDictVarBag_UnlocateItem(varbag, pix)	TVarBag_UnlocateItem(varbag, pix)
#define TCSSDictVarBag_DebugOutStatistics(varbag, flag)	TVarBag_DebugOutStatistics(varbag, flag)
#define TCSSDictVarBag_SetItem(varbag, pix, item, size)	TVarBag_SetItem(varbag, pix, item, size)
#endif


/* method */

#define TCSSDict_NewEntry(iself)		TCSSDictVarBag_NewItem(&(iself)->fVarBag,sizeof(TCSSRuleEntry))
#define TCSSDict_NewSel(iself)			TCSSDictVarBag_NewItem(&(iself)->fVarBag,sizeof(TCSSRuleSel))
#define TCSSDict_NewPrecSel(iself)		TCSSDictVarBag_NewItem(&(iself)->fVarBag,sizeof(TCSSRulePrecSel))
#define TCSSDict_NewPrecSelInfo(iself)	TCSSDictVarBag_NewItem(&(iself)->fVarBag,sizeof(TCSSRulePrecSelInfo))
#define TCSSDict_NewValue(iself,value)	TCSSDictVarBag_NewItem(&(iself)->fVarBag,TCSSRuleValue_SizeOf(value))
#define TCSSDict_NewDecl(iself,decl)	TCSSDictVarBag_NewItem(&(iself)->fVarBag,\
	(TCSSRuleDecl_IsShorthandDefault(decl) ? SLIM_OFFSETOF(TCSSRuleDecl,fValue) : sizeof(TCSSRuleDecl)))
#define TCSSDict_NewDeclList(iself)		TCSSDictVarBag_NewItem(&(iself)->fVarBag, sizeof(TCSSRuleDeclList))
#define TCSSDict_NewResource(iself)		TCSSDictVarBag_NewItem(&(iself)->fVarBag,sizeof(TCSSRuleResource))
#define TCSSDict_NewItem(iself,size)	TCSSDictVarBag_NewItem(&(iself)->fVarBag,(size))
#define TCSSDict_Remove(iself,pix)		TCSSDictVarBag_Remove(&(iself)->fVarBag,(pix))


#define TCSSDict_SetEntry(iself,pix,p)		 TCSSDictVarBag_SetItem(&(iself)->fVarBag,(pix),(p),sizeof(TCSSRuleEntry))
#define TCSSDict_SetSel(iself,pix,p)		 TCSSDictVarBag_SetItem(&(iself)->fVarBag,(pix),(p),sizeof(TCSSRuleSel))
#define TCSSDict_SetPrecSel(iself,pix,p)	 TCSSDictVarBag_SetItem(&(iself)->fVarBag,(pix),(p),sizeof(TCSSRulePrecSel))
#define TCSSDict_SetPrecSelInfo(iself,pix,p) TCSSDictVarBag_SetItem(&(iself)->fVarBag,(pix),(p),sizeof(TCSSRulePrecSelInfo))
#define TCSSDict_SetValue(iself,pix,p)		 TCSSDictVarBag_SetItem(&(iself)->fVarBag,(pix),(p),TCSSRuleValue_SizeOf(p))
#define TCSSDict_SetDecl(iself,pix,p) 		 TCSSDictVarBag_SetItem(&(iself)->fVarBag,(pix),(p),\
	(TCSSRuleDecl_IsShorthandDefault(p) ? SLIM_OFFSETOF(TCSSRuleDecl,fValue) : sizeof(TCSSRuleDecl)))

#define TCSSDict_LockItem(iself,pix)		TCSSDictVarBag_LockItem(&(iself)->fVarBag,(pix))
#define TCSSDict_UnlockItem(iself,pix)		TCSSDictVarBag_UnlockItem(&(iself)->fVarBag,(pix))
#define TCSSDict_LocateItem(iself,pix)		TCSSDictVarBag_LocateItem(&(iself)->fVarBag,(pix))
#define TCSSDict_UnlocateItem(iself,pix)	TCSSDictVarBag_UnlocateItem(&(iself)->fVarBag,(pix))


/* flag operation */
#define SLIM_CSS_DICT_FLAG_FS		0x00000001
#define SLIM_CSS_DICT_FLAG_CASCADE	0x00000002
#define SLIM_CSS_DICT_FLAG_INLINE	0x00000004	/* read/write element.style */
#define SLIM_CSS_DICT_FLAG_IDCLASS	0x00000008

#define TCSSDict_SetFS(self,val)			SLIM_FLAG_OP((self),SLIM_CSS_DICT_FLAG_FS,(val))
#define TCSSDict_SetCascade(self,val)		SLIM_FLAG_OP((self),SLIM_CSS_DICT_FLAG_CASCADE,(val))
#define TCSSDict_SetInlineStyle(self,val)	SLIM_FLAG_OP((self),SLIM_CSS_DICT_FLAG_INLINE,(val))
#define TCSSDict_SetIDClass(self,val)		SLIM_FLAG_OP((self),SLIM_CSS_DICT_FLAG_IDCLASS,(val))
#define TCSSDict_IsFS(self)					SLIM_FLAG_CK((self),SLIM_CSS_DICT_FLAG_FS)
#define TCSSDict_HasCascade(self)			SLIM_FLAG_CK((self),SLIM_CSS_DICT_FLAG_CASCADE)
#define TCSSDict_IsInlineStyle(self)		SLIM_FLAG_CK((self),SLIM_CSS_DICT_FLAG_INLINE)
#define TCSSDict_HasIDClass(self)			SLIM_FLAG_CK((self),SLIM_CSS_DICT_FLAG_IDCLASS)

#define SLIM_CSS_DICT_TOKEN_SIZE	4096

#ifdef SLIM_CONFIG_CSS_LEVEL_3
#ifndef SLIM_CONFIG_CSS_PATTERN_INITIAL_BUFFERLEN
#define SLIM_CONFIG_CSS_PATTERN_INITIAL_BUFFERLEN 10
#endif
#endif

/*			 	   */
/* CSS Style Entry */
/*			 	   */

#define CSSStyleEntry_Size(items)	(SLIM_OFFSETOF(TCSSStyleEntry, fItem) + sizeof(TCSSStyleEntryItem) * (items))

#define TCSSHash_Insert(iself, in_pix, item, in_hash)	THash_Insert1(iself, (slim_opaque)in_pix, item, in_hash)
#define TCSSHash_Remove(iself, in_pix)					THash_Remove1(iself, (slim_opaque)in_pix)
#define TCSSHash_Find(iself, item, out_hash)			(slim_pix)THash_Find1(iself, (slim_opaque)item, out_hash)

/* debug */
#ifdef SLIM_CONFIG_CSS_DEBUG
#else
#define TCSSDict_DebugDump(iself,disp_chain)							{}
#define TCSSDict_DebugDumpEntry(iself,entry,disp_chain)					{}
#define TCSSDict_DebugDumpSel(iself,sel,disp_chain)						{}
#define TCSSDict_DebugDumpPrecSel(iself,prec_sel,disp_chain)			{}
#define TCSSDict_DebugDumpPrecSelInfo(iself,prec_sel_info,disp_chain)	{}
#define TCSSDict_DebugDumpScalar(iself, in_scalar)						{}
#define TCSSDict_DebugDumpPointer(iself, in_pointer)					{}
#define TCSSDict_DebugDumpScalarPair(iself, in_pair)					{}
#define TCSSDict_DebugDumpClipRect(iself, in_rect)						{}
#define TCSSDict_DebugDumpValue(iself,value,disp_chain)					{}
#define TCSSDict_DebugDumpDecl(iself,decl,disp_chain)					{}
#define TCSSDict_DebugDumpDeclList(iself,decllist,disp_chain)			{}
#endif /* SLIM_CONFIG_CSS_DEBUG */

/*          	*/
/* CSS Parser	*/
/*          	*/

#define SLIM_CSS_PARSER_DEFAULT_DPI				96
#define SLIM_CSS_PARSER_DEFAULT_WIDTH_THICK		6
#define SLIM_CSS_PARSER_DEFAULT_WIDTH_MEDIUM	4
#define SLIM_CSS_PARSER_DEFAULT_WIDTH_THIN		2

/* class flag */
#define SLIM_CSS_FLAG_DONOT_SHARE_RULE_VALUE	0x00000001
#define SLIM_CSS_FLAG_STRICT					0x00000002
#define SLIM_CSS_FLAG_DONOT_USE_SYSCOLOR		0x00000004
#define SLIM_CSS_FLAG_DONOT_ADJUST_FONTSIZE		0x00000008	/* disable font-size adjustment in quirks mode */

/* instance flag */
#define SLIM_CSS_PARSER_FLAG_ERROR				0x00000001
#define SLIM_CSS_PARSER_FLAG_USE_FS				0x00000002
#define SLIM_CSS_PARSER_FLAG_HTMLQUIRKSMODE		0x00000004

#define TCSSParser_SetError(self,val)		SLIM_FLAG_OP((self),SLIM_CSS_PARSER_FLAG_ERROR,(val))
#define TCSSParser_IsError(self)			SLIM_FLAG_CK((self),SLIM_CSS_PARSER_FLAG_ERROR)
#define TCSSParser_SetFS(self,b)			SLIM_FLAG_OP((self),SLIM_CSS_PARSER_FLAG_USE_FS,(b))
#define TCSSParser_IsFS(self)				SLIM_FLAG_CK((self),SLIM_CSS_PARSER_FLAG_USE_FS)

#define TCSSParser_HTMLQuirksMode(self)		SLIM_FLAG_CK((self), SLIM_CSS_PARSER_FLAG_HTMLQUIRKSMODE)

/* class method */

/* method */

/* Pseudo Flags */
#define SLIM_CSS_PSEUDO_NONE 0
#define SLIM_CSS_PSEUDO_UNDEF -1
#define CSSParser_SetPseudo(flag, pseudo)	((flag) |= (1<<(pseudo)))
#define CSSParser_IsPseudo(flag, pseudo)	((flag) & (1<<(pseudo)))


#define TCSSLookUpCookie_LockNextX(self, type) TCSSLookUpCookie_LockLocateNextX((self), slim_true, (type))
#define TCSSLookUpCookie_LockNext(self) TCSSLookUpCookie_LockNextX((self), -1)
#define TCSSLookUpCookie_LocateNextX(self, type) TCSSLookUpCookie_LockLocateNextX((self), slim_false, (type))
#define TCSSLookUpCookie_LocateNext(self) TCSSLookUpCookie_LocateNextX((self), -1)


/* lexical analyze and get token */
#define TCSSParser_TokenIncludes(iself)					TCSSParser_TokenSS((iself), SLIM_T("~="), 2)
#define TCSSParser_TokenDashmatch(iself)				TCSSParser_TokenSS((iself), SLIM_T("|="), 2)
#ifdef SLIM_CONFIG_CSS_LEVEL_3
#define TCSSParser_TokenBegins(iself)				TCSSParser_TokenSS((iself), SLIM_T("^="), 2)
#define TCSSParser_TokenEnds(iself)				TCSSParser_TokenSS((iself), SLIM_T("$="), 2)
#define TCSSParser_TokenContains(iself)			TCSSParser_TokenSS((iself), SLIM_T("*="), 2)
#endif

#define TCSSParser_TokenPropInfo(iself) ((TCSSPropInfo*)TCSSParser_TokenDefIdent((iself),SLIM_CSS_TOKEN_CP))
#define TCSSParser_TokenPseudoInfo(iself) ((TCSSPseudoInfo*)TCSSParser_TokenDefIdent((iself),SLIM_CSS_TOKEN_CPD))
#define TCSSParser_TokenSymValInfo(iself) ((TCSSSymValInfo*)TCSSParser_TokenDefIdent((iself),SLIM_CSS_TOKEN_CPS))
#define TCSSParser_TokenAtKeywordInfo(iself) ((TCSSAtKeywordInfo*)TCSSParser_TokenDefIdent((iself),SLIM_CSS_TOKEN_CAK))
#define TCSSParser_TokenDimensionInfo(iself) ((TCSSDimensionInfo*)TCSSParser_TokenDefIdent((iself),SLIM_CSS_TOKEN_CDM))
#define TCSSParser_TokenMediaTypeInfo(iself) ((TCSSMediaTypeInfo*)TCSSParser_TokenDefIdent((iself),SLIM_CSS_TOKEN_CMT))
#define TCSSParser_TokenKeywordInfo(iself) ((TCSSKeywordInfo*)TCSSParser_TokenDefIdent((iself),SLIM_CSS_TOKEN_CK))
#define TCSSParser_TokenMediaFeatureInfo(iself) ((TCSSMediaFeatureInfo*)TCSSParser_TokenDefIdent((iself),SLIM_CSS_TOKEN_CMF))

/* parser */
/*----------------------------------------------------------------------------------*/
/* Parse syntax																		*/
/* 		function can't access freely to iself->fSS,									*/
/*		    because parser has to skip comment between tokens.						*/
/*		to access to iself->fSS, use												*/
/*			ParseTokenChar(), ParseContinueToken(),									*/
/*			ParseCheckTokenChar(), ParseCheckAndShiftTokenChar()					*/
/*		instead of using															*/
/*			ParseChar(), ParseContinueChar(),										*/
/*			ParseCheckChar(), ParseCheckAndShiftChar()								*/

enum {
	SLIM_CSS_TOKEN_GET_CHAR = 0,
	SLIM_CSS_TOKEN_CONT,
	SLIM_CSS_TOKEN_CONT_GET_CHAR,
	SLIM_CSS_TOKEN_CHAR,
	SLIM_CSS_TOKEN_CHAR_AND_SHIFT,
	SLIM_CSS_TOKEN_SKIP_SAME,
	SLIM_CSS_TOKEN_SKIP_OTHER
};

#define TCSSParser_TokenChar(iself) 			   (TCSSParser_Token_x((iself),SLIM_CSS_TOKEN_GET_CHAR,0,0,0))
#define TCSSParser_TokenContinue(iself) 		   (TCSSParser_Token_x((iself),SLIM_CSS_TOKEN_CONT,0,0,0))
#define TCSSParser_TokenContinueChar(iself,c)	   (TCSSParser_Token_x((iself),SLIM_CSS_TOKEN_CONT_GET_CHAR,&(c),0,0))
/* TokenCheckChar and TokenCheckAndShiftChar include skip spaces */
#define TCSSParser_TokenCheckChar(iself,c)		   (TCSSParser_Token_x((iself),SLIM_CSS_TOKEN_CHAR,0,(c),0))
#define TCSSParser_TokenCheckAndShiftChar(iself,c) (TCSSParser_Token_x((iself),SLIM_CSS_TOKEN_CHAR_AND_SHIFT,0,(c),0))
#define TCSSParser_TokenSkipSame(iself,func) 	   (TCSSParser_Token_x((iself),SLIM_CSS_TOKEN_SKIP_SAME,0,0,(func)))
#define TCSSParser_TokenSkipOther(iself,func)	   (TCSSParser_Token_x((iself),SLIM_CSS_TOKEN_SKIP_OTHER,0,0,(func)))
#define TCSSParser_TokenSkipSpaces(iself) 		   (TCSSParser_TokenSkipSame(iself, SLIM_CLIB_CTYPE_SPACE))

#define TCSSParser_TokenImportant(iself)			(TCSSParser_TokenImportantX((iself), slim_false))
#define TCSSParser_TokenCheckImportant(iself)		(TCSSParser_TokenImportantX((iself), slim_true))

/* parse property value (single value, converted value, multiple value, shorthand) */
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
#endif
#ifdef SLIM_CONFIG_CSS_LEVEL_2
#endif
#ifdef SLIM_CONFIG_CSS_LEVEL_2_WITH_AURAL
#endif

extern SLIM_ROM slim_int cSlim_TextDecorationSymId[5];
extern SLIM_ROM slim_int cSlim_TextDecorationFlag[5];

/* debug */
#ifdef SLIM_CONFIG_CSS_DEBUG
enum {
	SLIM_CSS_PARSER_OP_INITIALIZE,
	SLIM_CSS_PARSER_OP_START_PARSING,
	SLIM_CSS_PARSER_OP_FINISH_PARSING,
	SLIM_CSS_PARSER_OP_STYLEATTR,
	SLIM_CSS_PARSER_OP_NEW_LOOKUPRESULT,
	SLIM_CSS_PARSER_OP_FINALIZE,
	SLIM_CSS_PARSER_OP_RESTART,
	SLIM_CSS_PARSER_OPS
};
extern SLIM_ROM slim_char* SLIM_ROM cSlim_style_type_name[SLIM_STYLE_TUPLE_TYPES];
extern SLIM_ROM slim_char* SLIM_ROM cSlim_style_name_name[SLIM_STYLE_NAMES];

#define SLIM_CSS_DP(iself, args)	{if ((iself)->fClass->fPrintfProc) {(*(iself)->fClass->fPrintfProc) args;}}
#define SLIM_CSS_NTFY(iself, op, p1, p2) \
	{if ((iself)->fClass->fNotifyProc) {(*(iself)->fClass->fNotifyProc)((iself),(op),(slim_opaque)(p1),(slim_opaque)(p2));}}
#define SLIM_CSS_DICT_DP(iself, args)	{if ((iself)->fPrintfProc) {(*(iself)->fPrintfProc) args;}}
#define SLIM_CSS_DICT_DP_TOKEN(iself, fmt, name, id) { \
	SLIM_CSS_DICT_DP((iself), (fmt " %s (id %p)", (name), (id))); \
}

#else
#define SLIM_CSS_DP(iself, args)				{}
#define SLIM_CSS_NTFY(iself, op, p1, p2)		{}
#define SLIM_CSS_DICT_DP(iself, args)			{}
#define SLIM_CSS_DICT_DP_TOKEN(iself, fmt, name, id)	{}
#define TCSSParser_DebugDumpParsePos(iself)								{}
#define TCSSParser_DebugDump(iself, syntax, explanation)				{}
#define TCSSParser_DebugDumpSS(iself, syntax, explanation, ss)			{}
#define TCSSParser_DebugDumpToken(iself, syntax, explanation, s)		{}
#endif /* SLIM_CONFIG_CSS_DEBUG */

SLIM_END_C_LINKAGE

#endif
