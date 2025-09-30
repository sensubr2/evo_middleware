/*
	slim_css_parser.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htcl.h>
#include <slim/private/token/cssmt.h>
#include <slim/private/token/cssdm.h>
#include <slim/private/token/csssc.h>
#include <slim/private/token/cssk.h>
#include <slim/private/token/cssmf.h>

static slim_bool TCSSParser_ParseStatement(TCSSParser *iself, slim_bool in_apply, TCSSParserCookie *in_cookie);

extern slim_bool TCSSParser_TokenNum(TCSSParser *iself, slim_int *out_type, slim_int *out_num_int);
extern slim_bool TPageLayout_NeedIgnoreHScrollBar(TPageLayout *self);
extern slim_bool TPageLayout_NeedIgnoreVScrollBar(TPageLayout *self);

/* local function */

#define TCSSParser_MediaTypes(iself)		((iself)->fDepot->fPane->fPanePref.fMediaTypes)
#define TCSSParser_MediaGroups(iself)	((iself)->fDepot->fPane->fPanePref.fMediaGroups)

static slim_int
TCSSParser_ParseRGBArg(TCSSParser *iself)
{
	slim_int num_int;
	slim_decimal_fixed_point num_fp;
	slim_int dim, type, value = 0;

	TCSSParser_TokenSkipSpaces(iself);
	if (TCSSParser_TokenDimNumPct(iself, &type, &num_int, &num_fp, &dim)) {
		if (type == SLIM_CSS_VALUE_TYPE_PERCENTAGE) {
			if (num_fp <= 0) {
				value = 0;
			} else if (num_fp >= 100 * SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)num)) {
				value = 255;
			} else {
				value = slim_www_adjust_coord2(255, SLIM_DECIMAL_FIXED_POINT_NUMER(num_fp),
					100 * SLIM_DECIMAL_FIXED_POINT_DENOM(num_fp));
			}
		} else if (type == SLIM_CSS_VALUE_TYPE_INTEGER || type == SLIM_CSS_VALUE_TYPE_NUMBER) {
			value = num_int;
			if (value <= 0)
				value = 0;
			else if (value >= 255)
				value = 255;
		} else {
			/* Ugh!: need error handling */
		}
		TCSSParser_TokenSkipSpaces(iself);
	}
	return value;
}

static void
TCSSParser_ParseRGBFunc(TCSSParser *iself, TStyleTuple_Scalar *inout_scalar)
{
	/* The format of an RGB value in the functional notation is 'rgb(' followed by a comma-separated list of 	*/
	/* three numerical values (either three integer values or three percentage values) followed by ')'			*/
	/* (REC-CSS2-19980512 4.3.6)																				*/
	slim_int col[3], i;

	/* skip '(' */
	TCSSParser_Shift1(iself);

	col[0] = TCSSParser_ParseRGBArg(iself);
	for (i=1; i<3; i++) {
		/* check S* ',' S* */
		TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(','));
		col[i] = TCSSParser_ParseRGBArg(iself);
	}
	/* check S* ')' S* */
	if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(')')))
		TCSSParser_SetParseError(iself, SLIM_T("RGBFunc"), SLIM_T("rgb function is not treminated by ')'"));
	inout_scalar->fType = SLIM_STYLE_TUPLE_COLOR;
	inout_scalar->fFlag = SLIM_STYLE_COLOR_RGB;
	inout_scalar->u.Color = SLIM_COLOR_RGB(col[0], col[1], col[2]);
}

slim_bool
TCSSParser_ParseColorValue(TCSSParser *iself, slim_split_ss *in_ss, TStyleTuple_Scalar *out_scalar)
{
	TCSSFuncInfo *func_id;
	THTMLColorInfo *htcol_id;
	TCSSSysColorInfo *syscol_id;
	
	/* color value = rgb(), sys color, html color, HEXCOLOR */
	if (in_ss->len) {
		/* in case token is found */
		/* FUNCTION */
		if (TCSSParser_TokenChar(iself) == SLIM_C('(')) {
			func_id = CSSFuncInfo_FindSS(in_ss->s, in_ss->len);
			if (func_id == SLIM_TOKEN_CSSF_rgb) {
				TCSSParser_ParseRGBFunc(iself, out_scalar);
				return slim_true;
			}
		}
		/* html color, look up rgb value from dict, treat as HEXCOLOR */
		htcol_id = HTMLColorInfo_FindSS(in_ss->s, in_ss->len);
		if (htcol_id) {
			out_scalar->fType = SLIM_STYLE_TUPLE_COLOR;
			out_scalar->fFlag = SLIM_STYLE_COLOR_HTML;
			out_scalar->u.Integer = htcol_id->fBase.fID;
			return slim_true;
		}
		/* sys color */
		if (!(iself->fClass->fFlag & SLIM_CSS_FLAG_DONOT_USE_SYSCOLOR)) {
			syscol_id = CSSSysColorInfo_FindSS(in_ss->s, in_ss->len);
			if (syscol_id) {
				out_scalar->fType = SLIM_STYLE_TUPLE_COLOR;
				out_scalar->fFlag = SLIM_STYLE_COLOR_SYSTEM;
				out_scalar->u.Integer = syscol_id->fBase.fID;
				return slim_true;
			}
		}
		/* transparent */
		if (slim_ss_istreq_ss(in_ss->s, in_ss->len, SLIM_TKNAM_CSSSV_transparent, SLIM_TKLEN_CSSSV_transparent)) {
			out_scalar->fType = SLIM_STYLE_TUPLE_COLOR;
			out_scalar->u.Color = SLIM_COLOR_TRANSPARENT;
			out_scalar->fFlag = SLIM_STYLE_COLOR_HEX;
			return slim_true;
		}

		/* recover !! if integer value, treat as color value */
		if ((iself->fRecovery & SLIM_CSS_RECOVERY_HEXCOLOR) && TCSSParser_TokenHexcolor(iself, slim_true, in_ss, out_scalar))
			return slim_true;
	
	} else {
		/* HASH (hexcolor)*/
		if (TCSSParser_TokenHexcolor(iself, slim_false, slim_nil, out_scalar))
			return slim_true;
	}

	return slim_false;
}

/* error is set by TCSSParser_SetParseError() and returns slim_false						*/
/* 	in ParseSelectorId(), ParseSelectorClass(), ParseSelectorAttr(), ParseSelectorPseudo()	*/
static slim_int
TCSSParser_ParseSelectorId(TCSSParser *iself, TCSSRulePrecSelInfo *in_prec_sel_info, slim_int *inout_id_num)
{
	slim_split_ss ss;

	if (TCSSParser_TokenHash(iself, &ss)) {
		TCSSParser_DebugDumpSS(iself, SLIM_T("Selector"), SLIM_T("id"), &ss);
		in_prec_sel_info->fType = SLIM_CSS_PRECSEL_ID;
		/* finish parse hash (parse proceed) but, cannot allocate string */
		in_prec_sel_info->fVal.fID.fIDFS =
			TCSSParser_NewClassIDProcessEscape(iself, &ss, &in_prec_sel_info->fVal.fID.fIDStr);
		if (in_prec_sel_info->fVal.fID.fIDFS != slim_nil) {
			(*inout_id_num)++;
			return SLIM_E_OK;
		}
		TCSSParser_SetParseError(iself, SLIM_T("SelectorId"), SLIM_T("no memory"));
		return SLIM_E_NOMEM;
	} else {
		TCSSParser_SetParseError(iself, SLIM_T("SelectorId"), SLIM_T("no id string"));
		return SLIM_E_GENERIC;
	}
}

static slim_int
TCSSParser_ParseSelectorClass(TCSSParser *iself, TCSSRulePrecSelInfo *in_prec_sel_info, slim_int *inout_class_num)
{
	/*  class : '.' IDENT ;															*/
	slim_split_ss ss;

	if (TCSSParser_TokenContinue(iself) && TCSSParser_TokenUndefIdent(iself, &ss)) {
		TCSSParser_DebugDumpSS(iself, SLIM_T("Selector"), SLIM_T("class"), &ss);
		in_prec_sel_info->fType = SLIM_CSS_PRECSEL_CLASS;
		/* finish parse class (parse proceed) but, cannot allocate string */
		in_prec_sel_info->fVal.fClass.fClassFS =
			TCSSParser_NewClassIDProcessEscape(iself, &ss, &in_prec_sel_info->fVal.fClass.fClassStr);
		if (in_prec_sel_info->fVal.fClass.fClassFS != slim_nil) {
			(*inout_class_num)++;
			return SLIM_E_OK;
		}
		TCSSParser_SetParseError(iself, SLIM_T("SelectorClass"), SLIM_T("no memory"));
		return SLIM_E_NOMEM;
	} else {
		/* parse proceed by TokenCheckAndShiftChar */
		TCSSParser_SetParseError(iself, SLIM_T("SelectorClass"), SLIM_T("class name is required"));
		return SLIM_E_GENERIC;
	}
}

static slim_int
TCSSParser_ParseSelectorAttr(TCSSParser *iself, TCSSRulePrecSelInfo *in_prec_sel_info, slim_int *inout_attr_num)
{
	/*  attrib : '[' S* IDENT S* [ [ '=' | INCLUDES | DASHMATCH ] S* [ IDENT | STRING ] S* ]? ']' 	;	*/
	slim_split_ss ss;
	
	TCSSParser_TokenSkipSpaces(iself);
	if (TCSSParser_TokenUndefIdent(iself, &ss)) {
		TCSSParser_DebugDumpSS(iself, SLIM_T("Selector"), SLIM_T("attr(name)"), &ss);

		/* S* [= | ~= | |= | ^= | $= | *= | none] S* */
		if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C('='))) {
			TCSSParser_DebugDump(iself, SLIM_T("Selector"), SLIM_T("attr(operator =)"));
			in_prec_sel_info->fType = SLIM_CSS_PRECSEL_ATTR_EQUAL;
		} else if (TCSSParser_TokenIncludes(iself)) {
			TCSSParser_DebugDump(iself, SLIM_T("Selector"), SLIM_T("attr(operator ~=)"));
			in_prec_sel_info->fType = SLIM_CSS_PRECSEL_ATTR_INCLUDES;
		} else if (TCSSParser_TokenDashmatch(iself)) {
			TCSSParser_DebugDump(iself, SLIM_T("Selector"), SLIM_T("attr(operator |=)"));
			in_prec_sel_info->fType = SLIM_CSS_PRECSEL_ATTR_DASHMATCH;
		} else if (TCSSParser_TokenCheckChar(iself, SLIM_C(']'))) {
			TCSSParser_Shift1(iself);
			TCSSParser_DebugDump(iself, SLIM_T("Selector"), SLIM_T("attr(operator none)"));
			in_prec_sel_info->fType = SLIM_CSS_PRECSEL_ATTR;
#ifdef SLIM_CONFIG_CSS_LEVEL_3
		} else if (TCSSParser_TokenBegins(iself)) {
			TCSSParser_DebugDump(iself, SLIM_T("Selector"), SLIM_T("attr(operator ^=)"));
			in_prec_sel_info->fType = SLIM_CSS_PRECSEL_ATTR_BEGINS;
		} else if (TCSSParser_TokenEnds(iself)) {
			TCSSParser_DebugDump(iself, SLIM_T("Selector"), SLIM_T("attr(operator $=)"));
			in_prec_sel_info->fType = SLIM_CSS_PRECSEL_ATTR_ENDS;
		} else if (TCSSParser_TokenContains(iself)) {
			TCSSParser_DebugDump(iself, SLIM_T("Selector"), SLIM_T("attr(operator *=)"));
			in_prec_sel_info->fType = SLIM_CSS_PRECSEL_ATTR_CONTAINS;
#endif
		} else {
			TCSSParser_SetParseError(iself, SLIM_T("SelectorAttr"), SLIM_T("invalid operator"));
			return SLIM_E_GENERIC;
		}
		
		if (!TCSSParser_NewSSProcessEscape(iself, &ss, &in_prec_sel_info->fVal.fAttr.fAttrStr)) {
			TCSSParser_SetParseError(iself, SLIM_T("SelectorAttr"), SLIM_T("no memory"));
			return SLIM_E_NOMEM;
		}
		if (in_prec_sel_info->fType != SLIM_CSS_PRECSEL_ATTR) {
			/* parse after operator */
			TCSSParser_TokenSkipSpaces(iself);
			if (TCSSParser_TokenUndefIdent(iself, &ss) || TCSSParser_TokenString(iself, &ss)) {
				TCSSParser_DebugDumpSS(iself, SLIM_T("Selector"), SLIM_T("attr(token or string value)"), &ss);
				if (!TCSSParser_NewSSProcessEscape(iself, &ss, &in_prec_sel_info->fVal.fAttr.fValStr)) {
					TCSSParser_SetParseError(iself, SLIM_T("SelectorAttr"), SLIM_T("no memory"));
					return SLIM_E_NOMEM;
				}
			}
#ifdef SLIM_CONFIG_CSS_LEVEL_3
			if (in_prec_sel_info->fType == SLIM_CSS_PRECSEL_ATTR_CONTAINS && in_prec_sel_info->fVal.fAttr.fValStr.len > iself->fDict.fMaxContainsValueLen) {
				iself->fDict.fMaxContainsValueLen = in_prec_sel_info->fVal.fAttr.fValStr.len;
			}
#endif
			/* S* ']' */
			if (TCSSParser_TokenCheckChar(iself, SLIM_C(']'))) {
				TCSSParser_Shift1(iself);
			} else {
				TCSSParser_SetParseError(iself, SLIM_T("SelectorAttr"), SLIM_T("] is required"));
				return SLIM_E_GENERIC;
			}
		}
		(*inout_attr_num)++;
		return SLIM_E_OK;
	} else {
		TCSSParser_SetParseError(iself, SLIM_T("SelectorAttr"), SLIM_T("no attr"));
	}
	return SLIM_E_GENERIC;
}

static slim_int
TCSSParser_ParseSelectorPseudo(TCSSParser *iself, TCSSRulePrecSelInfo *in_prec_sel_info,
							   slim_int *inout_attr_num, slim_bool *out_pseudo_elem)
{
	/*  pseudo : ':' [ IDENT | FUNCTION S* IDENT S* ')' ] ;							*/
	TCSSPseudoInfo *pseudo_id;
	slim_split_ss ss;
	slim_bool ok, css3_pseudo_elem = slim_false;

	/* check CSS3-format pseudo elements ("::first-child" etc.) */
	if (TCSSParser_TokenChar(iself) == SLIM_C(':')) {
		TCSSParser_Shift1(iself);
		css3_pseudo_elem = slim_true;
	}
	
	TCSSParser_TokenContinue(iself);
	pseudo_id = TCSSParser_TokenPseudoInfo(iself);
	if (pseudo_id == slim_nil) {
		*out_pseudo_elem = slim_false;
		ok = slim_false;
	} else {
		switch (pseudo_id->fPseudoType) {
		case SLIM_CSS_PSEUDO_TYPE_CSS2ELEMENT:
			*out_pseudo_elem = slim_true;
			ok = slim_true;
			break;
		case SLIM_CSS_PSEUDO_TYPE_CSS3ELEMENT:
			*out_pseudo_elem = slim_true;
			ok = css3_pseudo_elem;
			break;
		default:
			*out_pseudo_elem = slim_false;
			ok = !css3_pseudo_elem;
			break;
		}
	}

	if (!ok) {
		TCSSParser_SetParseError(iself, SLIM_T("SelectorPseudo"), SLIM_T("no func, nor indent, unknown pseudo"));
		return SLIM_E_GENERIC;
	}
	/* bit-wise or pseudo flag */
	CSSParser_SetPseudo(iself->fCurPseudo, pseudo_id->fBase.fID);
	
	/* S* '(' S* */
	if (pseudo_id == SLIM_TOKEN_CSSPD_lang && TCSSParser_TokenChar(iself) == SLIM_C('(')) {
		TCSSParser_Shift1(iself);
		/* pseudo function, parse argment and ')' */
		TCSSParser_DebugDumpToken(iself, SLIM_T("SelectorPseudo"), SLIM_T("pseudo(function name)"), SLIM_TKNAM_CSSPD_lang);
		in_prec_sel_info->fType = SLIM_CSS_PRECSEL_PSEUDO_FUNC;
		in_prec_sel_info->fVal.fPseudoFunc.fPseudoId = pseudo_id;
		if (!TCSSParser_TokenUndefIdent(iself, &ss)) {
			TCSSParser_SetParseError(iself, SLIM_T("SelectorPseudo"), SLIM_T("no function argument"));
			return SLIM_E_GENERIC;
		}
		TCSSParser_DebugDumpSS(iself, SLIM_T("Selector"), SLIM_T("pseudo(function args)"), &ss);
		if (!TCSSParser_NewSSProcessEscape(iself, &ss, &in_prec_sel_info->fVal.fPseudoFunc.fArgStr)) {
			TCSSParser_SetParseError(iself, SLIM_T("SelectorPseudo"), SLIM_T("no memory"));
			return SLIM_E_NOMEM;
		}
		/* S* ')' */
		if (TCSSParser_TokenCheckChar(iself, SLIM_C(')'))) {
			TCSSParser_Shift1(iself);
		} else {
			TCSSParser_SetParseError(iself, SLIM_T("SelectorPseudo"), SLIM_T(") is required"));
			return SLIM_E_GENERIC;
		}
	} else {
		TCSSParser_DebugDumpToken(iself, SLIM_T("SelectorPseudo"), SLIM_T("pseudo"),
			CSSPseudoInfo_GetItemName(pseudo_id->fBase.fID));
		in_prec_sel_info->fType = SLIM_CSS_PRECSEL_PSEUDO;
		in_prec_sel_info->fVal.fPseudo.fPseudoId = pseudo_id;
	}
	(*inout_attr_num)++;
	return SLIM_E_OK;
}

static slim_bool
TCSSParser_TokenContinueNormalChar(TCSSParser *iself, slim_bool in_skip_str, slim_int *out_char)
{
	TI18NChar one_ch;
	slim_split_ss ss;
	slim_int read_len;

	while (TCSSParser_TokenContinue(iself)) {
		if (in_skip_str) {
			/* skip string or uri */
			if (TCSSParser_TokenString(iself, &ss) || TCSSParser_TokenURI(iself, &ss))
				continue;
			if (!TCSSParser_TokenContinue(iself))
				return slim_false;
		}

		/* skip multibyte or escaped char */
		CharSet_GetChar(iself->fCharset, iself->fSS.s, iself->fSS.len, &read_len, &one_ch);
		if (read_len > 1) {
			TCSSParser_ShiftN(iself, read_len);
		} else if (*iself->fSS.s == SLIM_C('\\')) {
			TCSSParser_ShiftN(iself, 2);
		} else {
			*out_char = (slim_int)(*iself->fSS.s);
			return slim_true;
		}
	}
	return slim_false;
}

static slim_int
TCSSParser_ParseSelector(TCSSParser *iself, slim_int *inout_pedigree, slim_int in_last_pedigree,
						 slim_pix *out_prec_sel_pix, slim_int *out_sel_flag)
{
	/*  selector : simple_selector [ combinator simple_selector ]* 	;				*/
	/*  simple_selector : element_name? [ HASH | class | attrib | pseudo ]* S* ;	*/
	/*  combinator : '+' S* | '>' S* |  empty ;	 									*/
	/*  element_name : IDENT | '*' ;												*/
	slim_bool no_selector;
	TCSSRulePrecSel prec_sel;
	slim_pix prec_sel_pix;
	slim_int id_num, class_num, attr_num, sel_num, err, err_org = SLIM_E_OK;
	TCSSDict *dict;
	slim_split_ss ss;
	slim_int c, sel_flag;
	slim_bool asterisk_specified = slim_false;
	slim_bool combinator_found = slim_true;
	slim_bool pseudo_element_found = slim_false;

	SLIM_STRUCT_UNINITIALIZE(prec_sel);

	dict = &iself->fDict;
	*out_prec_sel_pix = slim_pix_nil;
	sel_flag = SLIM_FLAG_NONE;

	if (!TCSSParser_TokenContinue(iself)) {
		*out_sel_flag = SLIM_FLAG_NONE;
		return SLIM_E_OK;
	}

 parse_selector:
	no_selector = slim_false;
	id_num = class_num = attr_num = sel_num = 0;
		
	/* find selector */
	TCSSRulePrecSel_Tidy(&prec_sel);
	if (TCSSParser_IsFS(iself)) {
		prec_sel.fSelId.fFS = SLIM_CSS_SEL_NAME_ASTER;
		prec_sel.fSelType = SLIM_CSS_SEL_TYPE_FS;
	} else {
		prec_sel.fSelId.fTK = SLIM_CSS_SEL_ID_ASTER;
		prec_sel.fSelType = SLIM_CSS_SEL_TYPE_TK;
	}
 next:
	/* S* '*' */
	if (TCSSParser_TokenCheckChar(iself, SLIM_C('*'))) {
		/* selecter '*', however, selector num = 0 */
		TCSSParser_Shift1(iself);
		TCSSParser_DebugDump(iself, SLIM_T("Selector"), SLIM_T("selector *"));
		asterisk_specified = slim_true;
	} else if (TCSSParser_TokenUndefIdent(iself, &ss)) {
		if (TCSSParser_IsFS(iself)) {
			/* XML selector */
			TCSSParser_DebugDumpSS(iself, SLIM_T("Selector"), SLIM_T("XML selector"), &ss);
			prec_sel.fSelId.fFS = TCSSParser_NewFSProcessEscape(iself, &ss);
			if (prec_sel.fSelId.fFS == slim_nil) {
				TCSSParser_SetParseError(iself, SLIM_T("Selector"), SLIM_T("no memory"));
				return SLIM_E_NOMEM;
			}
		} else {
			/* Token selector */
 			prec_sel.fSelId.fTK = (TToken *)TxxMLSchemaStore_FindElementBySS(
				&TPageDepot_Browser(iself->fDepot)->fSchemaStore, ss.s, ss.len);
			if (iself->fClass->fSelectorCheckProc != slim_nil && !(*iself->fClass->fSelectorCheckProc)(iself, ss.s, ss.len))
				prec_sel.fSelId.fTK = slim_nil;
			if (prec_sel.fSelId.fTK == slim_nil) {
				TCSSParser_SetParseError(iself, SLIM_T("Selector"), SLIM_T("invalid selector, skip this selector"));
				while (TCSSParser_TokenContinueNormalChar(iself, slim_false, &c)) {
					if (c == SLIM_C('}'))
						goto err_exit;
					if (c == SLIM_C(',') || c == SLIM_C('{'))
						break;
					TCSSParser_Shift1(iself);
				}
				goto next;
			}
			TCSSParser_DebugDumpSS(iself, SLIM_T("Selector"), SLIM_T("selector"), &ss);
		}
		sel_num = 1;
	} else {
		/* if no selector but if id or class or attr is specified, treat as '*' (REC-CSS2-19980512 5.3)*/
		no_selector = slim_true;
		asterisk_specified = slim_true;
		TCSSParser_DebugDump(iself, SLIM_T("Selector"), SLIM_T("no selector"));
	}

	/* find selector modifier */
	while (TCSSParser_TokenContinueNormalChar(iself, slim_false, &c)) {
		TCSSRulePrecSelInfo prec_sel_info;
		slim_pix prec_sel_info_pix;
		slim_bool pseudo_element = slim_false;

		TCSSRulePrecSelInfo_Tidy(&prec_sel_info);
		err = SLIM_E_GENERIC;
		if (slim_iscss_sel_mod(c)) {
			if (c == SLIM_C('#')) {
				err = TCSSParser_ParseSelectorId(iself, &prec_sel_info, &id_num);
			} else {
				TCSSParser_Shift1(iself);
				if (c == SLIM_C('.')) {
					err = TCSSParser_ParseSelectorClass(iself, &prec_sel_info, &class_num);
				} else if (c == SLIM_C('[')) {
					err = TCSSParser_ParseSelectorAttr(iself, &prec_sel_info, &attr_num);
				} else if (c == SLIM_C(':')) {
					err = TCSSParser_ParseSelectorPseudo(iself, &prec_sel_info, &attr_num, &pseudo_element);
				}
			}
			if (err == SLIM_E_OK && pseudo_element_found) {
				/* One pseudo-element may be appended to the last simple selector in a chain */ 
				err = SLIM_E_GENERIC;
			}
			if (pseudo_element)
				pseudo_element_found = slim_true;
		} else {
			/* no selector modifier */
			break;
		}
		
		if (err != SLIM_E_OK) {
			err_org = err;
			if (err == SLIM_E_GENERIC) {
				/* even if error, we must continue to skip the rest */
				continue;
			}
			goto err_exit;
		}
		
		/* make PrecSelInfo and chain to prec_sel */
		prec_sel_info_pix = TCSSDict_NewPrecSelInfo(dict);
		if (prec_sel_info_pix == slim_pix_nil) {
			err_org = SLIM_E_NOMEM;
			goto err_exit;
		}
		/* insert head of prec_sel_info list */
		prec_sel_info.fNextPrecSelInfo = prec_sel.fPrecSelInfo;
		prec_sel.fPrecSelInfo = prec_sel_info_pix;
		TCSSDict_SetPrecSelInfo(dict, prec_sel_info_pix, &prec_sel_info);
	}

	/* check no selector , nor id, nor class, nor attr */
	if (err_org == SLIM_E_OK && (no_selector) && (id_num == 0) && (class_num == 0) && (attr_num == 0)) {
		TCSSParser_SetParseError(iself, SLIM_T("Selector"), SLIM_T("no selector, no id, no class, no attr"));
		err_org = SLIM_E_GENERIC;
	}

	/* check combinator S* [ + | > ]*/
	if (!TCSSParser_TokenContinue(iself)) {
		err_org = SLIM_E_GENERIC;
	}
	ss = iself->fSS;
	if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C('+'))) {
		TCSSParser_DebugDump(iself, SLIM_T("Selector"), SLIM_T("combinator '+' "));
		prec_sel.fCombinator = SLIM_CSS_COMBINATOR_SIBLING;
	} else if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C('>'))) {
		TCSSParser_DebugDump(iself, SLIM_T("Selector"), SLIM_T("combinator '>' "));
		prec_sel.fCombinator = SLIM_CSS_COMBINATOR_PARENT;
	} else {
		iself->fSS = ss;
		if (slim_isspace(TCSSParser_TokenChar(iself))) {
			TCSSParser_DebugDump(iself, SLIM_T("Selector"), SLIM_T("combinator ' ' "));
			prec_sel.fCombinator = SLIM_CSS_COMBINATOR_NONE;
			TCSSParser_TokenSkipSpaces(iself);
		} else {
			combinator_found = slim_false;
		}
	}

	if (err_org == SLIM_E_OK) {
		/* make PrecSel and chain it to inout_prec_sel_pix */
		prec_sel_pix = TCSSDict_NewPrecSel(dict);
		if (prec_sel_pix == slim_pix_nil) {
			err_org = SLIM_E_NOMEM;
			goto err_exit;
		}
		prec_sel.fNextPrecSel = *out_prec_sel_pix;
		prec_sel.fHasIDClass = SLIM_FLAG_NONE;
		if (id_num > 0) {
			prec_sel.fHasIDClass |= SLIM_CSS_RULEPRECSEL_HAS_ID;
			TCSSDict_SetIDClass(dict, slim_true);
		}
		if (class_num > 0) {
			prec_sel.fHasIDClass |= SLIM_CSS_RULEPRECSEL_HAS_CLASS;
			TCSSDict_SetIDClass(dict, slim_true);
		}
		*out_prec_sel_pix = prec_sel_pix;
		TCSSDict_SetPrecSel(dict, prec_sel_pix, &prec_sel);
		/* calc specificity */
		CSSParser_IncSpecificity(&iself->fCurSpecificity, id_num, class_num + attr_num, sel_num);
		/* add this selector to pedegree (except sibling) */
		if (prec_sel.fCombinator != SLIM_CSS_COMBINATOR_SIBLING) {
			in_last_pedigree = *inout_pedigree;
			*inout_pedigree |= SLIM_CSS_PEDIGREE(&prec_sel);
		}
	}

	/* check selector list treminates or not */
	if (slim_iscss_sel_term(TCSSParser_TokenChar(iself))) {
		/* selector list will terminated by ',' or '{' */
		/* selector itself should not be contained pedigree */
		*inout_pedigree = in_last_pedigree;
		if (err_org == SLIM_E_OK) {
			if (id_num > 0)
				sel_flag |= SLIM_CSS_RULESEL_SBJ_ID;
			if (class_num > 0)
				sel_flag |= SLIM_CSS_RULESEL_SBJ_CLASS;
			*out_sel_flag = sel_flag;
			return SLIM_E_OK;
		}
		goto err_exit;
	} else if (!combinator_found) {
		TCSSParser_SetParseError(iself, SLIM_T("Selector"), SLIM_T("multiple selectors without combinator"));
		err_org = SLIM_E_GENERIC;
	}

	/* go on next selector */
	if (asterisk_specified)
		in_last_pedigree = *inout_pedigree = SLIM_CSS_ALL_PEDIGREE;
	if ((no_selector) && (id_num == 0) && (class_num == 0) && (attr_num == 0) && iself->fSS.len > 0) {
		TCSSParser_Shift1(iself);
	}
	if (TCSSParser_TokenContinue(iself)) {
		if (id_num > 0)
			sel_flag |= SLIM_CSS_RULESEL_SUBSEL_ID;
		if (class_num > 0)
			sel_flag |= SLIM_CSS_RULESEL_SUBSEL_CLASS;
		goto parse_selector;
	}
	
	if (err_org == SLIM_E_OK) {
		if (id_num > 0)
			sel_flag |= SLIM_CSS_RULESEL_SBJ_ID;
		if (class_num > 0)
			sel_flag |= SLIM_CSS_RULESEL_SBJ_CLASS;
		*out_sel_flag = sel_flag;
		return SLIM_E_OK;
	}
	
 err_exit:
	/* no memory or parse error occurred, delete allocated (but unchained to PrecSel) PrecSelInfo list */
	TCSSDict_DeletePrecSelInfo(dict, prec_sel.fPrecSelInfo);
	return err_org;
}

static slim_bool
TCSSParser_IsTheSameDeclList(TCSSParser *iself, slim_pix in_decllist_pix, slim_pix in_first_decl_pix, slim_pix in_last_decl_pix)
{
	TCSSDict *dict;
	slim_pix src_pix, src_tmp_pix;
	slim_pix dest_pix, dest_tmp_pix;
	slim_int total_count, found_count;
	TCSSRuleDeclList *dest_list;
	TCSSRuleDecl *src_p, *dest_p;
	TCSSRuleValue *src_value, *dest_value;
	slim_bool same, src_short, dest_short;

	SLIM_ASSERT(in_decllist_pix != slim_pix_nil);
	dict = &iself->fDict;

	total_count = 0;
	found_count = 0;
	dest_list = TCSSDict_LocateItem(dict, in_decllist_pix);
	dest_pix = dest_list->fFirstDecl;
	TCSSDict_UnlocateItem(dict, in_decllist_pix);
	src_pix = in_first_decl_pix;
	while(src_pix != slim_pix_nil && dest_pix != slim_pix_nil) {
		src_p = TCSSDict_LocateItem(dict, src_pix);
		dest_p = TCSSDict_LocateItem(dict, dest_pix);
		total_count++;

		same = slim_false;
		if (src_p->fPropId == dest_p->fPropId
			&& src_p->fFlag == dest_p->fFlag
			&& src_p->fSpecificity == dest_p->fSpecificity) {
			/* compare fValue */
			src_short = TCSSRuleDecl_IsShorthandDefault(src_p);
			dest_short = TCSSRuleDecl_IsShorthandDefault(dest_p);
			if (src_short && dest_short) {
				same = slim_true;
			} else if (!src_short && !dest_short) {
				/* compare fValue */
				if (!(iself->fClass->fFlag & SLIM_CSS_FLAG_DONOT_SHARE_RULE_VALUE)) {
					same = (src_p->fValue == dest_p->fValue);
				} else {
					src_value = TCSSDict_LocateItem(dict, src_p->fValue);
					dest_value = TCSSDict_LocateItem(dict, dest_p->fValue);
					if (TCSSRuleValue_GetType(src_value) == TCSSRuleValue_GetType(dest_value)) {
						slim_byte *p1, *p2;
						p1 = (slim_byte*)&src_value->fTuple;
						p2 = (slim_byte*)&dest_value->fTuple;
						same = !slim_memcmp(p1, p2, TCSSRuleValue_TupleSize(src_value));
					}
					TCSSDict_UnlocateItem(dict, src_p->fValue);
					TCSSDict_UnlocateItem(dict, dest_p->fValue);
				}
			}
		}
		if(!same) {
			TCSSDict_UnlocateItem(dict, src_pix);
			TCSSDict_UnlocateItem(dict, dest_pix);
			return slim_false;
		} else {
			found_count++;
		}

		src_tmp_pix = src_p->fNextDecl;
		dest_tmp_pix = dest_p->fNextDecl;
		TCSSDict_UnlocateItem(dict, src_pix);
		TCSSDict_UnlocateItem(dict, dest_pix);
		src_pix = src_tmp_pix;
		dest_pix = dest_tmp_pix;
	}

	/* the length is not identic */
	if((src_pix == slim_pix_nil && dest_pix != slim_pix_nil) ||
		(src_pix != slim_pix_nil && dest_pix == slim_pix_nil)) {
		return slim_false;
	}

	/* all decls already exist */
	if (total_count > 0 && total_count == found_count) {
		return slim_true;
	}
	return slim_false;
}

slim_pix
TCSSParser_AddSelector(TCSSParser *iself, slim_pix in_new_sel_pix,
					   slim_pix in_first_decl_pix, slim_pix in_last_decl_pix,
					   TCSSSelectorId in_sel_id, slim_int in_sel_type, slim_pix in_equiv_list_pix)
{
	TCSSDict *dict;
	TCSSRuleEntry new_entry, *entry;
	slim_pix entry_pix, cur_pix, new_list;
	TCSSRuleSel *new_sel, *cur_sel;
	slim_int hash;
	TCSSRuleDeclList *decl_list;
	TCSSRuleSelHashArg arg;
	slim_bool ok, original_share;

	SLIM_ENTER(TCSSDict_AddSel);
	dict = &iself->fDict;

	TCSSRuleEntry_Tidy(&new_entry);
	/* just shallow copy, before deciding create new entry or not */
	new_entry.fSelId = in_sel_id;
	new_entry.fSelType = in_sel_type;
	/* search entry */
	entry_pix = TCSSHash_Find(&dict->fRuleHash, &new_entry, &hash);
	if (entry_pix == slim_pix_nil) {
		/* make new entry and insert into hash table */
		entry_pix = TCSSDict_NewEntry(dict);
		if (entry_pix == slim_pix_nil)
			return slim_pix_nil;
		if (TCSSDict_IsFS(dict) && (in_sel_id.fFS != SLIM_CSS_SEL_NAME_ASTER)) {
			/* shallow copy new string if necessary */
			new_entry.fSelId.fFS = in_sel_id.fFS;
		}
		/* insert hash before set entry, to copy in hash next */
		TCSSHash_Insert(&dict->fRuleHash, entry_pix, &new_entry, hash);
		TCSSDict_SetEntry(dict, entry_pix, &new_entry);
	}
	new_list = TCSSDict_NewDeclList(dict);
	if (new_list == slim_pix_nil)
		return slim_pix_nil;
	decl_list = TCSSDict_LocateItem(dict, new_list);
	TCSSRuleDeclList_Tidy(decl_list);
	decl_list->fFirstDecl = in_first_decl_pix;
	decl_list->fLastDecl = in_last_decl_pix;
	/* set the fShareChildDecl */
	if(in_equiv_list_pix != slim_pix_nil) {
		decl_list->fShareChildDecl = slim_true;
	}
	TCSSDict_UnlocateItem(dict, new_list);
	original_share = slim_false;
	if (in_equiv_list_pix != slim_pix_nil) {
		decl_list = TCSSDict_LocateItem(dict, in_equiv_list_pix);
		decl_list->fEquivDeclList = new_list;
		original_share = decl_list->fShareChildDecl;
		decl_list->fShareChildDecl = slim_true;
		TCSSDict_UnlocateItem(dict, in_equiv_list_pix);
	}

	entry = TCSSDict_LocateItem(dict, entry_pix);

	/* set fHasClass */ 
	new_sel = TCSSDict_LocateItem(dict, in_new_sel_pix);
	new_sel->fDeclList = new_list;
	new_sel->fHashFlag = SLIM_FLAG_NONE;
	if (new_sel->fPedigree != SLIM_CSS_PEDIGREE_NONE) {
		TCSSDict_SetCascade(dict, slim_true);
	}
	arg.fDict = dict;
	arg.fSel = new_sel;
	cur_pix = TCSSHash_Find(&dict->fSelHash, &arg, &hash);

	/* check equality and ordered by specificity */
	if (cur_pix != slim_pix_nil) {
		/* same sel & prec_sel & prec_sel_info, remove these and chain decl */
		slim_pix decl_list_pix, decl_list_next;
		slim_pix src_pix, src_tmp_pix, dest_pix, dest_tmp_pix;
		TCSSRuleDecl *src_p, *dest_p;
		slim_bool same, src_short, dest_short;

		cur_sel = TCSSDict_LocateItem(dict, cur_pix);
		decl_list_pix = cur_sel->fDeclList;
		if (decl_list_pix != slim_pix_nil) {
			/* ok... chain it */
			while (decl_list_pix != slim_pix_nil) {
				decl_list = TCSSDict_LocateItem(dict, decl_list_pix);
				decl_list_next = decl_list->fNextDeclList;
				if(!decl_list->fShareChildDecl) {
					same = TCSSParser_IsTheSameDeclList(iself, decl_list_pix, in_first_decl_pix, in_last_decl_pix);
				} else {
					same = slim_false;
				}
				/* the new decl list is the same as the old one ==> update the old one & delete the new one */
				if(same) {
					dest_pix = decl_list->fFirstDecl;
					src_pix = in_first_decl_pix;
					while(src_pix != slim_pix_nil && dest_pix != slim_pix_nil) {
						src_p = TCSSDict_LocateItem(dict, src_pix);
						dest_p = TCSSDict_LocateItem(dict, dest_pix);
						src_short = TCSSRuleDecl_IsShorthandDefault(src_p);
						dest_short = TCSSRuleDecl_IsShorthandDefault(dest_p);
						if(!src_short && !dest_short) {
							dest_p->fSerialNo = src_p->fSerialNo;	/* since other values are identic, we only update fSeralNo */
						}
						src_tmp_pix = src_p->fNextDecl;
						dest_tmp_pix = dest_p->fNextDecl;
						TCSSDict_UnlocateItem(dict, src_pix);
						TCSSDict_UnlocateItem(dict, dest_pix);
						src_pix = src_tmp_pix;
						dest_pix = dest_tmp_pix;
					}
					/* free the new one and return */
					decl_list = TCSSDict_LocateItem(dict, new_list);
					TCSSRuleDeclList_Tidy(decl_list);
					TCSSDict_UnlocateItem(dict, new_list);
					TCSSDict_DeleteDeclList(dict, new_list);

					if (in_equiv_list_pix != slim_pix_nil) {
						decl_list = TCSSDict_LocateItem(dict, in_equiv_list_pix);
						decl_list->fEquivDeclList = slim_pix_nil;
						decl_list->fShareChildDecl = original_share;
						TCSSDict_UnlocateItem(dict, in_equiv_list_pix);
					}
					new_sel->fDeclList = slim_pix_nil;

					TCSSDict_UnlocateItem(dict, cur_pix);
					TCSSDict_UnlocateItem(dict, in_new_sel_pix);
					TCSSDict_UnlocateItem(dict, entry_pix);
					TCSSDict_UnlocateItem(dict, decl_list_pix);
					return slim_pix_nil;
				}
				if (decl_list_next == slim_pix_nil)
					decl_list->fNextDeclList = new_sel->fDeclList;
				TCSSDict_UnlocateItem(dict, decl_list_pix);
				decl_list_pix = decl_list_next;
			}
		} else {
			cur_sel->fDeclList =  new_sel->fDeclList;
		}
		new_sel->fDeclList = slim_pix_nil;
		TCSSDict_UnlocateItem(dict, cur_pix);
		TCSSDict_UnlocateItem(dict, in_new_sel_pix);
		TCSSDict_UnlocateItem(dict, entry_pix);
		TCSSDict_DeleteSel(dict, in_new_sel_pix);
		return new_list;
	}

	/* new rule selector, chain it */
	TCSSHash_Insert(&dict->fSelHash, in_new_sel_pix, new_sel, hash);
	new_sel->fHashFlag = TCSSDict_RuleSelHash(dict, new_sel, &new_sel->fHash);
	if (entry->fSel != slim_pix_nil) {
		cur_sel = TCSSDict_LocateItem(dict, entry->fSel);
		new_sel->fNextSel = entry->fSel;
		TCSSDict_UnlocateItem(dict, entry->fSel);
	} else {
		new_sel->fNextSel = slim_pix_nil;
	}
	entry->fSel = in_new_sel_pix;

	TCSSDict_UnlocateItem(dict, in_new_sel_pix);
	TCSSDict_UnlocateItem(dict, entry_pix);

#ifdef SLIM_CONFIG_CSS_LEVEL_3
	if (iself->fDict.fPattern.fBufferLen < dict->fMaxContainsValueLen + 1) {
		ok = TI18NPatternInfo_ReallocBuffer(&iself->fDict.fPattern, dict->fMaxContainsValueLen);
		if (!ok) {
			return slim_pix_nil;
		}
	}
#endif

	return new_list;
}

static void
TCSSParser_ParseSelectorList(TCSSParser *iself, slim_pix* inout_sel_pix)
{
	/*  ruleset : selector [ ',' S* selector ]* */
	slim_int sel_flag, pedigree, err, err_org = SLIM_E_OK;
	slim_pix sel_pix, prec_sel_pix;
	TCSSRuleSel sel;
	TCSSDict *dict;
	
	dict = &iself->fDict;
	do {
		iself->fCurSpecificity = SLIM_CSS_SPECIFICITY_NONE;
		iself->fCurPseudo = SLIM_CSS_PSEUDO_NONE;
		CSSParser_SetTypeSpecificity(&iself->fCurSpecificity, iself->fType);
		pedigree = SLIM_CSS_PEDIGREE_NONE;
		/* If there is invalid selector, ignore whole declaration (REC-CSS2-19980512 4.1.7),
		   but try to parse as long as possible	*/
		err = TCSSParser_ParseSelector(iself, &pedigree, pedigree, &prec_sel_pix, &sel_flag);
		if (err != SLIM_E_OK) {
			err_org = err;
			TCSSDict_DeletePrecSel(dict, prec_sel_pix);
			prec_sel_pix = slim_pix_nil;
		}
		
		if (prec_sel_pix != slim_pix_nil) {
			/* check prec_sel */
			if (iself->fClass->fPrecSelectorCheckProc != slim_nil &&
				!iself->fClass->fPrecSelectorCheckProc(dict, iself->fType, prec_sel_pix)) {
				TCSSDict_DeletePrecSel(dict, prec_sel_pix);
				goto exit;
			}
			/* allocate sel */
			sel_pix = TCSSDict_NewSel(dict);
			if (sel_pix == slim_pix_nil) {
				TCSSDict_DeletePrecSel(dict, prec_sel_pix);
				goto exit;
			}
			TCSSRuleSel_Tidy(&sel);
			sel.fSpecificity = iself->fCurSpecificity;
			sel.fPseudo = iself->fCurPseudo;
			sel.fPedigree = pedigree;
			sel.fPrecSel = prec_sel_pix;
			sel.fFlag = sel_flag;
			/* chain selector to selector list */
			sel.fNextSel = *inout_sel_pix;
			*inout_sel_pix = sel_pix;
			TCSSDict_SetSel(dict, sel_pix, &sel);
		}
	} while (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(',')));

 exit:
	if (err_org != SLIM_E_OK) {
		TCSSDict_DeleteSel(dict, *inout_sel_pix);
		*inout_sel_pix = slim_pix_nil;
	}
}

static slim_bool
TCSSParser_ParseRuleSet(TCSSParser *iself, slim_bool in_apply, TCSSParserCookie *in_cookie)
{
	/*  ruleset : selector [ ',' S* selector ]*  '{' S* declaration [ ';' S* declaration ]* '}' S*    ;	*/
	/*			  -------- selector list ------	 --------------- declaration list ----------------		*/
	slim_pix sel_pix, first_decl_pix, last_decl_pix, decl_list_pix, equiv_list_pix;
	slim_bool addsel_result;
	TCSSDict *dict;
	
	dict = &iself->fDict;
	if (!TCSSParser_TokenContinue(iself))
		return slim_false;

	sel_pix = first_decl_pix = last_decl_pix = slim_pix_nil;

	/* parse selector list and declaration list */
	TCSSParser_ParseClearError(iself);
	TCSSParser_ParseSelectorList(iself, &sel_pix);
	TCSSParser_ParseDeclarationList(iself, &first_decl_pix, &last_decl_pix);

	/* ignore this rule , or  no declaration list in block (ok not error) */
	if (!in_apply || sel_pix == slim_pix_nil || first_decl_pix == slim_pix_nil) {
		TCSSDict_DeleteSel(dict, sel_pix);
		TCSSDict_DeleteDecl(dict, first_decl_pix);
		return !TCSSParser_ParseCheckError(iself);
	}
	
	/* unchain selector list, and insert into each entry, share decl */
	equiv_list_pix = slim_pix_nil;
	addsel_result = slim_false;
	while (sel_pix) {
		slim_pix cur_pix;
		TCSSSelectorId sel_id;
		TCSSRuleSel *rule_sel;
		TCSSRulePrecSel *prec_sel;
		slim_int sel_type;
		
		cur_pix = sel_pix;
		rule_sel = TCSSDict_LocateItem(dict, cur_pix);
		prec_sel = TCSSDict_LocateItem(dict, rule_sel->fPrecSel);
		sel_pix = rule_sel->fNextSel;
		rule_sel->fNextSel = slim_pix_nil;
		rule_sel->fDeclList = slim_pix_nil;
		sel_id = prec_sel->fSelId;
		sel_type = prec_sel->fSelType;
		TCSSDict_UnlocateItem(dict, rule_sel->fPrecSel);
		TCSSDict_UnlocateItem(dict, cur_pix);
		decl_list_pix = TCSSParser_AddSelector(iself, cur_pix,
			first_decl_pix, last_decl_pix, sel_id, sel_type, equiv_list_pix);
		if (decl_list_pix) {
			/* add sel. mark as decl is shared */
			addsel_result = slim_true;
			equiv_list_pix = decl_list_pix;
		} else {
			/* cannot add sel. free it */
			rule_sel = TCSSDict_LocateItem(dict, cur_pix);
			TCSSDict_UnlocateItem(dict, cur_pix);
			TCSSDict_DeleteSel(dict, cur_pix);
		}
	}
	if (!addsel_result) {
		/* no sel is inserted, decl is not shared, free decl */
		TCSSDict_DeleteDecl(dict, first_decl_pix);
	}
	return slim_true;
}

static void
TCSSParser_SkipUnknownAtRule(TCSSParser *iself)
{
	slim_int block, c;
	
	/* skip unknown at rule */
	block = 0;
	for (;;) {
		if (!TCSSParser_TokenContinueNormalChar(iself, slim_true, &c)) {
			TCSSParser_SetParseError(iself, SLIM_T("AtKeyword"), SLIM_T("';' or '}' is required"));
			break;
		}
		TCSSParser_Shift1(iself);
		if (c == SLIM_C(';')) {
			if (block == 0)
				break;
		} else if (c == SLIM_C('{')) {
			block++;
		} else if (c == SLIM_C('}')) {
			if (block > 0) {
				block--;
				if (block == 0)
					break;
			}
		}
	}
}

static slim_bool
TCSSParser_ParseCharset(TCSSParser *iself, slim_bool in_apply, TCSSParserCookie *in_cookie)
{
	slim_bool ok;

	/*  CHARSET_SYM	"@charset"			*/
	/*	[CHARSET_SYM S* STRING S* ';']?	*/
	if (TCSSParser_TokenAtKeyword(iself, SLIM_TOKEN_CSSAK_charset)) {
		slim_split_ss ss;
		TCSSParser_TokenSkipSpaces(iself);
		ok = TCSSParser_TokenString(iself, &ss);
		if (ok) {
			TCSSParser_DebugDumpSS(iself, SLIM_T("Charset"), SLIM_T("STRING"), &ss);
			/* S* ';' */
			ok = TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(';'));
		} else {
			TCSSParser_SkipUnknownAtRule(iself);
			return slim_true;
		}
		if (!ok) {
			/* once parsed, it should be specified statement */
			TCSSParser_SetParseError(iself, SLIM_T("Charset"), SLIM_T("string and ';' is required"));
		}
		return slim_true;
	}
	return slim_false;
}

#ifdef SLIM_CONFIG_CSS_LEVEL_3

static slim_int
TCSSParser_ParseMediaFeatureRatio(TCSSParser *iself, slim_int *out_number, slim_int *out_denom)
{
	slim_char *s;
	slim_int type;
	slim_bool ok;

	if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(':'))) {
		s = iself->fSS.s;
		ok = TCSSParser_TokenNum(iself, &type, out_number);
		if (s == iself->fSS.s || !ok || type != SLIM_CSS_VALUE_TYPE_INTEGER) {
			return SLIM_E_GENERIC;
		}
		if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C('/'))) {
			return SLIM_E_GENERIC;
		}
		s = iself->fSS.s;
		ok = TCSSParser_TokenNum(iself, &type, out_denom);
		if (s == iself->fSS.s || !ok || type != SLIM_CSS_VALUE_TYPE_INTEGER) {
			return SLIM_E_GENERIC;
		}
		return SLIM_E_FOUND;
	} else {
		TCSSParser_TokenSkipSpaces(iself);
		if (TCSSParser_TokenContinue(iself) && TCSSParser_TokenCheckChar(iself, SLIM_C(')'))) {
			return SLIM_E_NOTFOUND;
		}
	}

	return SLIM_E_GENERIC;
}

static slim_int
TCSSParser_ParseMediaFeatureTokenNum(TCSSParser *iself, slim_int *out_type, slim_int *out_num)
{
	if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(':')) &&
		(TCSSParser_TokenNum(iself, out_type, out_num))) {
		return SLIM_E_FOUND;
	} else {
		TCSSParser_TokenSkipSpaces(iself);
		if (TCSSParser_TokenContinue(iself) && TCSSParser_TokenCheckChar(iself, SLIM_C(')'))) {
			return SLIM_E_NOTFOUND;
		}
	}

	return SLIM_E_GENERIC;
}

static slim_int
TCSSParser_ParseMediaFeatureTokenInt(TCSSParser *iself, slim_int *out_int)
{
	slim_int err, num_type, num;

	err = TCSSParser_ParseMediaFeatureTokenNum(iself, &num_type, &num);
	if (err == SLIM_E_FOUND) {
		if (num_type == SLIM_CSS_VALUE_TYPE_INTEGER) {
			*out_int = num;
		} else {
			err = SLIM_E_GENERIC;
		}
	}

	return err;
}

static slim_int
TCSSParser_ParseMediaFeatureTokenDimNumPct(TCSSParser *iself, slim_int *out_type, slim_int *out_num_int, slim_decimal_fixed_point *out_num_fp, slim_int *out_dim)
{
	if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(':')) &&
		TCSSParser_TokenDimNumPct(iself, out_type, out_num_int, out_num_fp, out_dim)) {
			return SLIM_E_FOUND;
	} else {
		TCSSParser_TokenSkipSpaces(iself);
		if (TCSSParser_TokenContinue(iself) && TCSSParser_TokenCheckChar(iself, SLIM_C(')'))) {
			return SLIM_E_NOTFOUND;
		}
	}

	return SLIM_E_GENERIC;
}

static slim_bool
TCSSParser_MediaFeatureCanAcceptValue(TCSSParser *iself, TCSSMediaFeatureInfo *in_media_feature, slim_int in_type, slim_int in_num_int, slim_decimal_fixed_point in_num_fp, slim_int in_dim)
{
	slim_bool nonzero, negative;

	if (in_type == SLIM_CSS_VALUE_TYPE_LENGTH && in_dim == SLIM_TKID_CSSDM_px) {
		if (in_num_int == 0) {
			nonzero = negative = slim_false;
		} else {
			nonzero = slim_true;
			negative = (in_num_int < 0);
		}
	} else {
		if (in_num_fp == 0) {
			nonzero = negative = slim_false;
		} else {
			nonzero = slim_true;
			negative = (in_num_fp < 0);
		}
	}

	if (((in_media_feature->fRestrictions & SLIM_CSS_PINFO_NONNEGATIVE) && negative) ||
		((in_media_feature->fRestrictions & SLIM_CSS_PINFO_ONLY_POSITIVE) && (negative || !nonzero))) {
		/* TODO error message */
		TCSSParser_SetParseError(iself, slim_nil, slim_nil);
		return slim_false;
	}

	return slim_true;
}

/* see CSSParser_ConvertCSSValueToStyleTuple */
static slim_bool
TCSSParser_ConvertCSSValueToPx(TCSSParser *iself, slim_int in_css_type, slim_int in_css_dim,
					slim_int in_css_num_int, slim_decimal_fixed_point in_css_num_fp, slim_int *out_px)
{
	TPageDepot *depot;
	slim_pix page_font_pix;
	TPageFont *page_font;
	slim_int dpi;

	depot = iself->fDepot;
	page_font_pix = TPageDepot_DefaultPageFont(depot);
	dpi = TBrowserPane_CSSDPI(depot->fPane);

	switch (in_css_type) {
	case SLIM_CSS_VALUE_TYPE_INTEGER:
		*out_px = in_css_num_int;
		return slim_true;
	case SLIM_CSS_VALUE_TYPE_NUMBER:
		*out_px = in_css_num_fp / 100;
		return slim_true;
	case SLIM_CSS_VALUE_TYPE_PERCENTAGE:
		return slim_false;
	default:
		switch (in_css_dim) {
		case SLIM_TKID_CSSDM_em:
			page_font = TPageDepot_LockItem(depot, page_font_pix);
			if (page_font->fFontMetricsInfo.fHeight >= 0) {
				*out_px = slim_www_adjust_coord2(page_font->fFontMetricsInfo.fHeight, SLIM_DECIMAL_FIXED_POINT_INT(in_css_num_fp), 1);
			} else if (page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
				*out_px = slim_www_adjust_coord2(SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)page_font->fActualSize),
									   SLIM_DECIMAL_FIXED_POINT_INT(in_css_num_fp),
									   SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)page_font->fActualSize));
			} else {
				*out_px = slim_www_adjust_coord2((slim_int)page_font->fActualSize, SLIM_DECIMAL_FIXED_POINT_INT(in_css_num_fp), 1);
			}
			TPageDepot_UnlockItem(depot, page_font_pix);
			return slim_true;
		case SLIM_TKID_CSSDM_ex:
			page_font = TPageDepot_LockItem(depot, page_font_pix);
			if (page_font->fFontMetricsInfo.fXHeight >= 0) {
				*out_px = slim_www_adjust_coord2(page_font->fFontMetricsInfo.fXHeight, SLIM_DECIMAL_FIXED_POINT_INT(in_css_num_fp), 1);
			} else if (page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
				*out_px = slim_www_adjust_coord2(SLIM_DECIMAL_FIXED_POINT_INT((slim_decimal_fixed_point)page_font->fActualSize),
										SLIM_DECIMAL_FIXED_POINT_INT(in_css_num_fp),
										SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)page_font->fActualSize) * 2);
			} else {
				*out_px = slim_www_adjust_coord2((slim_int)page_font->fActualSize, SLIM_DECIMAL_FIXED_POINT_INT(in_css_num_fp), 2);
			}
			TPageDepot_UnlockItem(depot, page_font_pix);
			return slim_true;
		case SLIM_TKID_CSSDM_px:
			*out_px = in_css_num_int;
			return slim_true;
		case SLIM_TKID_CSSDM_pt:
			*out_px = slim_www_adjust_coord2(dpi, SLIM_DECIMAL_FIXED_POINT_NUMER(in_css_num_fp),
							72 /* 1inch = 72pt */ * SLIM_DECIMAL_FIXED_POINT_DENOM(in_css_num_fp));
			return slim_true;
		case SLIM_TKID_CSSDM_dpi:
		case SLIM_TKID_CSSDM_dpcm:
		case SLIM_TKID_CSSDM_deg:
		case SLIM_TKID_CSSDM_ms:
		case SLIM_TKID_CSSDM_Hz:
			/* Ugh!: N/A */
			SLIM_ASSERT(slim_false);
			return slim_false;
		}
	}
	return slim_false;
}



static slim_bool
TCSSParser_ParseMediaFeatureValue(TCSSParser *iself, TCSSMediaTypeInfo *in_media_type, TCSSMediaFeatureInfo *in_media_feature)
{
	TBrowserPane *pane;
	TPageLayout *layout;
	TAWSInterface *aws_if;
	TAWSDeviceCaps *device_caps;
	TWWWImageClass *img_class;
	slim_int err, num_type, num_int, dim;
	slim_decimal_fixed_point num_fp;
	slim_int device_w, device_h, view_w, view_h, dpi, grid;
	slim_int map_type, color, color_index, monochrome, px, denom;
	slim_int vscrollbar_width, hscrollbar_height;
	TCSSKeywordInfo *token;

	pane = iself->fDepot->fPane;
	layout = &pane->fPageLayout;
	aws_if = TBrowser_AWSInterface(TBrowserPane_Browser(pane));
	device_caps = &aws_if->fDeviceCaps;
	device_w = device_caps->fScreenWidth;
	device_h = device_caps->fScreenHeight;

	TBrowserPane_AWSGetPaneGeometry(pane, &view_w, &view_h);
	TBrowserPane_AWSGetPaneScrollBarSize(pane, &vscrollbar_width, &hscrollbar_height);
	if (!TPageLayout_NeedIgnoreVScrollBar(layout) && (layout->fFlag & SLIM_LAYOUT_HAS_V_SCROLL)) {
		view_w += vscrollbar_width;
	}
	if (!TPageLayout_NeedIgnoreHScrollBar(layout) && (layout->fFlag & SLIM_LAYOUT_HAS_H_SCROLL)) {
		view_h += hscrollbar_height;
	}

	dpi = TBrowserPane_CSSDPI(pane);

	/* todo: color index */
	color_index = 0;

	num_type = SLIM_CSS_VALUES;
	dim = SLIM_TKID_CSSDM_ENUMS;
	num_int = num_fp = px = denom = 0;

	img_class = &TBrowserPane_Browser(pane)->fPageDepotClass.fWWWImageClass;
	map_type = img_class->fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB32].fNativePixelMapType;
	switch (map_type) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_RGB32MASK:
		color = 8;
		monochrome = 0;
		break;
	case SLIM_WWWPIXMAP_RGB16:    /* Native Endian */
	case SLIM_WWWPIXMAP_RGB16_RE: /* Reverse Endian */
	case SLIM_WWWPIXMAP_ARGB16:	/* A(trans:1) R(5) G(5) B(5) */
	case SLIM_WWWPIXMAP_ARGB16_RE:
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
	case SLIM_WWWPIXMAP_RGAB16:	/* R(5) G(5) A(opaque:1) B(5) */
		color = 5;
		monochrome = 0;
		break;
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_RGB12MASK:
		color = 4;
		monochrome = 0;
		break;
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_ARGB8:
		color = 2;
		monochrome = 0;
		break;
	case SLIM_WWWPIXMAP_ARGB12:
	case SLIM_WWWPIXMAP_RGB8MASK:
	case SLIM_WWWPIXMAP_RGB8_PAL216:
	case SLIM_WWWPIXMAP_ARGB8_PAL216:
	case SLIM_WWWPIXMAP_RGB8MASK_PAL216:
	case SLIM_WWWPIXMAP_CLUTINDEX:
	case SLIM_WWWPIXMAP_INDEX8:
	case SLIM_WWWPIXMAP_INDEX4:
	case SLIM_WWWPIXMAP_INDEX2:
	case SLIM_WWWPIXMAP_INDEX1:
	case SLIM_WWWPIXMAP_SPECIAL32:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
	case SLIM_WWWPIXMAP_SPECIAL16:
	case SLIM_WWWPIXMAP_SPECIAL16MASK:
	case SLIM_WWWPIXMAP_SPECIAL8:
	case SLIM_WWWPIXMAP_SPECIAL8MASK:
		/* no support */
		return slim_false;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	switch (in_media_feature->fBase.fID) {
	case SLIM_TKID_CSSMF_width:
	case SLIM_TKID_CSSMF_height:
	case SLIM_TKID_CSSMF_device_width:
	case SLIM_TKID_CSSMF_device_height:
		err = TCSSParser_ParseMediaFeatureTokenDimNumPct(iself, &num_type, &num_int, &num_fp, &dim);
		if (err == SLIM_E_NOTFOUND) {
			/* ex. (width) */
			return slim_true;
		} else if (err == SLIM_E_GENERIC) {
			return slim_false;
		}
		if (!TCSSParser_MediaFeatureCanAcceptValue(iself, in_media_feature, num_type, num_int, num_fp, dim)) {
			return slim_false;
		}
		break;
	case SLIM_TKID_CSSMF_min_width:
	case SLIM_TKID_CSSMF_max_width:
	case SLIM_TKID_CSSMF_min_height:
	case SLIM_TKID_CSSMF_max_height:
	case SLIM_TKID_CSSMF_min_device_width:
	case SLIM_TKID_CSSMF_max_device_width:
	case SLIM_TKID_CSSMF_min_device_height:
	case SLIM_TKID_CSSMF_max_device_height:
		err = TCSSParser_ParseMediaFeatureTokenDimNumPct(iself, &num_type, &num_int, &num_fp, &dim);
		if (err != SLIM_E_FOUND) {
			return slim_false;
		}
		if (!TCSSParser_MediaFeatureCanAcceptValue(iself, in_media_feature, num_type, num_int, num_fp, dim)) {
			return slim_false;
		}
		break;
	case SLIM_TKID_CSSMF_color:
	case SLIM_TKID_CSSMF_color_index:
	case SLIM_TKID_CSSMF_monochrome:
		err = TCSSParser_ParseMediaFeatureTokenInt(iself, &num_int);
		if (err == SLIM_E_FOUND) {
			if (!TCSSParser_MediaFeatureCanAcceptValue(iself, in_media_feature, SLIM_CSS_VALUE_TYPE_LENGTH, 0, num_int, SLIM_TKID_CSSDM_px)) {
				return slim_false;
			}
			if (in_media_feature->fBase.fID == SLIM_TKID_CSSMF_color) {
				return color == num_int;
			} else if (in_media_feature->fBase.fID == SLIM_TKID_CSSMF_color_index) {
				return color_index == num_int;
			}
			return monochrome == num_int;
		} else if (err == SLIM_E_NOTFOUND) {
			if (in_media_feature->fBase.fID == SLIM_TKID_CSSMF_color) {
				return color > 0;
			} else if (in_media_feature->fBase.fID == SLIM_TKID_CSSMF_color_index) {
				return color_index > 0;
			}
			return monochrome > 0;
		}
		SLIM_ASSERT(err == SLIM_E_GENERIC);
		return slim_false;
	case SLIM_TKID_CSSMF_min_color:
	case SLIM_TKID_CSSMF_max_color:
	case SLIM_TKID_CSSMF_min_color_index:
	case SLIM_TKID_CSSMF_max_color_index:
	case SLIM_TKID_CSSMF_min_monochrome:
	case SLIM_TKID_CSSMF_max_monochrome:
		err = TCSSParser_ParseMediaFeatureTokenInt(iself, &num_int);
		if (err != SLIM_E_FOUND) {
			return slim_false;
		}
		if (!TCSSParser_MediaFeatureCanAcceptValue(iself, in_media_feature, SLIM_CSS_VALUE_TYPE_LENGTH, 0, num_int, SLIM_TKID_CSSDM_px)) {
			return slim_false;
		}
		if (in_media_feature->fBase.fID == SLIM_TKID_CSSMF_min_color) {
			return color >= num_int;
		} else if (in_media_feature->fBase.fID == SLIM_TKID_CSSMF_max_color) {
			return color <= num_int;
		} else if (in_media_feature->fBase.fID == SLIM_TKID_CSSMF_min_color_index) {
			return color_index >= num_int;
		} else if (in_media_feature->fBase.fID == SLIM_TKID_CSSMF_max_color_index) {
			return color_index <= num_int;
		} else if (in_media_feature->fBase.fID == SLIM_TKID_CSSMF_min_monochrome) {
			return monochrome >= num_int;
		} else {
			SLIM_ASSERT(in_media_feature->fBase.fID == SLIM_TKID_CSSMF_max_monochrome);
			return monochrome >= num_int;
		}
	case SLIM_TKID_CSSMF_resolution:
	case SLIM_TKID_CSSMF_min_resolution:
	case SLIM_TKID_CSSMF_max_resolution:
		err = TCSSParser_ParseMediaFeatureTokenDimNumPct(iself, &num_type, &num_int, &num_fp, &dim);
		if (err != SLIM_E_FOUND || num_type != SLIM_CSS_VALUE_TYPE_RESOLUTION ||
			(dim != SLIM_TKID_CSSDM_dpi && dim != SLIM_TKID_CSSDM_dpcm)) {
			return slim_false;
		}
		if (!TCSSParser_MediaFeatureCanAcceptValue(iself, in_media_feature, num_type, num_int, num_fp, dim)) {
			return slim_false;
		}
		break;
	case SLIM_TKID_CSSMF_aspect_ratio:
	case SLIM_TKID_CSSMF_min_aspect_ratio:
	case SLIM_TKID_CSSMF_max_aspect_ratio:
	case SLIM_TKID_CSSMF_device_aspect_ratio:
	case SLIM_TKID_CSSMF_min_device_aspect_ratio:
	case SLIM_TKID_CSSMF_max_device_aspect_ratio:
		err = TCSSParser_ParseMediaFeatureRatio(iself, &num_int, &denom);
		if (err == SLIM_E_NOTFOUND) {
			return slim_true;
		} else if (err == SLIM_E_GENERIC || num_int <= 0 || denom <= 0) {
			return slim_false;
		}
		break;
	case SLIM_TKID_CSSMF_orientation:
	case SLIM_TKID_CSSMF_scan:
		TCSSParser_TokenSkipSpaces(iself);
		if (!TCSSParser_TokenContinue(iself)) {
			return slim_false;
		}
		if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(':'))) {
			return slim_false;
		}
		token = TCSSParser_TokenKeywordInfo(iself);
		if (in_media_feature == SLIM_TOKEN_CSSMF_orientation) {
			if (token == SLIM_TOKEN_CSSK_portrait) {
				return (view_h >= view_w);
			} else if (token == SLIM_TOKEN_CSSK_landscape) {
				return (view_h < view_w);
			}
		} else {
			if (!(in_media_feature->fMediaGroups & (SLIM_CSS_MG_VISUAL | SLIM_CSS_MG_AURAL))) {
				/* not "tv" media types */
				return slim_false;
			}
			/* no support */
			if (token == SLIM_TOKEN_CSSK_progressive) {
			} else if (token == SLIM_TOKEN_CSSK_interlace) {
			}
		}
		return slim_false;
	case SLIM_TKID_CSSMF_grid:
		grid = 0;
		err = TCSSParser_ParseMediaFeatureTokenInt(iself, &num_int);
		if (err == SLIM_E_GENERIC || (err == SLIM_E_FOUND && num_int != 1 && num_int != 0)) {
			return slim_false;
		} else if (err == SLIM_E_NOTFOUND) {
			num_int = 1;
		}
		if (in_media_feature->fMediaGroups & SLIM_CSS_MG_GRID) {
			grid = 1;
		}
		return grid >= num_int;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	px = 0;
	if ((in_media_feature->fBase.fID == SLIM_TKID_CSSMF_width ||
		in_media_feature->fBase.fID == SLIM_TKID_CSSMF_height ||
		in_media_feature->fBase.fID == SLIM_TKID_CSSMF_device_width ||
		in_media_feature->fBase.fID == SLIM_TKID_CSSMF_device_height ||
		in_media_feature->fBase.fID == SLIM_TKID_CSSMF_min_width ||
		in_media_feature->fBase.fID == SLIM_TKID_CSSMF_max_width ||
		in_media_feature->fBase.fID == SLIM_TKID_CSSMF_min_height ||
		in_media_feature->fBase.fID == SLIM_TKID_CSSMF_max_height ||
		in_media_feature->fBase.fID == SLIM_TKID_CSSMF_min_device_width ||
		in_media_feature->fBase.fID == SLIM_TKID_CSSMF_max_device_width ||
		in_media_feature->fBase.fID == SLIM_TKID_CSSMF_min_device_height ||
		in_media_feature->fBase.fID == SLIM_TKID_CSSMF_max_device_height) &&
		!TCSSParser_ConvertCSSValueToPx(iself, num_type, dim, num_int, num_fp, &px)) {
		return slim_false;
	}

	switch (in_media_feature->fBase.fID) {
	case SLIM_TKID_CSSMF_width:
		return view_w == px;
	case SLIM_TKID_CSSMF_height:
		return view_h == px;
	case SLIM_TKID_CSSMF_device_width:
		return device_w == px;
	case SLIM_TKID_CSSMF_device_height:
		return device_h == px;
	case SLIM_TKID_CSSMF_min_width:
		return view_w >= px;
	case SLIM_TKID_CSSMF_max_width:
		return view_w <= px;
	case SLIM_TKID_CSSMF_min_height:
		return view_h >= px;
	case SLIM_TKID_CSSMF_max_height:
		return view_h <= px;
	case SLIM_TKID_CSSMF_min_device_width:
		return device_w >= px;
	case SLIM_TKID_CSSMF_max_device_width:
		return device_w <= px;
	case SLIM_TKID_CSSMF_min_device_height:
		return device_h >= px;
	case SLIM_TKID_CSSMF_max_device_height:
		return device_h <= px;
	case SLIM_TKID_CSSMF_resolution:
		SLIM_ASSERT(num_type == SLIM_CSS_VALUE_TYPE_RESOLUTION);
		SLIM_ASSERT(dim == SLIM_TKID_CSSDM_dpi || dim == SLIM_TKID_CSSDM_dpcm);
		if (dim == SLIM_TKID_CSSDM_dpcm) {
			/* 1in = 2.54cm -> 1cm = 100/254in -> 1dpcm = 254/100dpi */
			num_fp = (slim_decimal_fixed_point)slim_www_adjust_coord2((slim_int)num_fp, 254, 100);
		}
		return dpi == SLIM_DECIMAL_FIXED_POINT_INT(num_fp);
	case SLIM_TKID_CSSMF_min_resolution:
		SLIM_ASSERT(num_type == SLIM_CSS_VALUE_TYPE_RESOLUTION);
		SLIM_ASSERT(dim == SLIM_TKID_CSSDM_dpi || dim == SLIM_TKID_CSSDM_dpcm);
		if (dim == SLIM_TKID_CSSDM_dpcm) {
			/* 1in = 2.54cm -> 1cm = 100/254in -> 1dpcm = 254/100dpi */
			num_fp = (slim_decimal_fixed_point)slim_www_adjust_coord2((slim_int)num_fp, 254, 100);
		}
		return dpi >= SLIM_DECIMAL_FIXED_POINT_INT(num_fp);
	case SLIM_TKID_CSSMF_max_resolution:
		SLIM_ASSERT(num_type == SLIM_CSS_VALUE_TYPE_RESOLUTION);
		SLIM_ASSERT(dim == SLIM_TKID_CSSDM_dpi || dim == SLIM_TKID_CSSDM_dpcm);
		if (dim == SLIM_TKID_CSSDM_dpcm) {
			/* 1in = 2.54cm -> 1cm = 100/254in -> 1dpcm = 254/100dpi */
			num_fp = (slim_decimal_fixed_point)slim_www_adjust_coord2((slim_int)num_fp, 254, 100);
		}
		return dpi <= SLIM_DECIMAL_FIXED_POINT_INT(num_fp);
	case SLIM_TKID_CSSMF_aspect_ratio:
		if (num_int == view_w && denom == view_h) {
			return slim_true;
		}
		num_int = slim_www_adjust_coord2(view_h, num_int, denom);
		return num_int == view_w;
	case SLIM_TKID_CSSMF_min_aspect_ratio:
		if (num_int == view_w && denom == view_h) {
			return slim_true;
		}
		num_int = slim_www_adjust_coord2(view_h, num_int, denom);
		return view_w >= num_int;
	case SLIM_TKID_CSSMF_max_aspect_ratio:
		if (num_int == view_w && denom == view_h) {
			return slim_true;
		}
		num_int = slim_www_adjust_coord2(view_h, num_int, denom);
		return view_w <= num_int;
	case SLIM_TKID_CSSMF_device_aspect_ratio:
		if (num_int == device_w && denom == device_h) {
			return slim_true;
		}
		num_int = slim_www_adjust_coord2(device_h, num_int, denom);
		return num_int == device_w;
	case SLIM_TKID_CSSMF_min_device_aspect_ratio:
		if (num_int == device_w && denom == device_h) {
			return slim_true;
		}
		num_int = slim_www_adjust_coord2(device_h, num_int, denom);
		return device_w >= num_int;
	case SLIM_TKID_CSSMF_max_device_aspect_ratio:
		if (num_int == device_w && denom == device_h) {
			return slim_true;
		}
		num_int = slim_www_adjust_coord2(device_h, num_int, denom);
		return device_w <= num_int;
	case SLIM_TKID_CSSMF_color:
	case SLIM_TKID_CSSMF_color_index:
	case SLIM_TKID_CSSMF_monochrome:
	case SLIM_TKID_CSSMF_min_color:
	case SLIM_TKID_CSSMF_max_color:
	case SLIM_TKID_CSSMF_min_color_index:
	case SLIM_TKID_CSSMF_max_color_index:
	case SLIM_TKID_CSSMF_min_monochrome:
	case SLIM_TKID_CSSMF_max_monochrome:
	case SLIM_TKID_CSSMF_orientation:
	case SLIM_TKID_CSSMF_scan:
	case SLIM_TKID_CSSMF_grid:
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	return slim_true;
}

static slim_bool
TCSSParser_ParseMediaExpression(TCSSParser *iself, TCSSMediaTypeInfo *in_media_type, slim_int in_end_c)
{
	/* expression
	 * : '(' S* media_feature S* [ ':' S* expr ]? ')' S*
	 * ;
	 */
	TCSSMediaFeatureInfo *media_feature;
	slim_int c;
	slim_char *s;
	slim_bool valid_rule, has_spece, has_closing_parens;
	TCSSKeywordInfo *token;

	valid_rule = slim_true;

	for (;;) {
		/* shift '(' */
		TCSSParser_Shift1(iself);
		TCSSParser_TokenSkipSpaces(iself);
		if (!TCSSParser_TokenContinue(iself)) {
			return slim_false;
		}
		s = iself->fSS.s;
		media_feature = TCSSParser_TokenMediaFeatureInfo(iself);
		if (iself->fSS.s == s) {
			TCSSParser_SetParseError(iself, SLIM_T("MediaQuery"), SLIM_T("media feature should not be empty"));
			return slim_false;
		} else if (media_feature != slim_nil) {
			TCSSParser_TokenSkipSpaces(iself);
			if (!TCSSParser_TokenContinue(iself)) {
				return slim_false;
			}
			valid_rule = TCSSParser_ParseMediaFeatureValue(iself, in_media_type, media_feature);
		} else {
			valid_rule = slim_false;
		}

		TCSSParser_TokenSkipSpaces(iself);
		if (!TCSSParser_TokenContinue(iself)) {
			return slim_false;
		}

		has_spece = has_closing_parens = slim_false;
		if (valid_rule && TCSSParser_TokenCheckChar(iself, SLIM_C(')'))) {
			has_closing_parens = slim_true;
			/* shift ')' */
			TCSSParser_Shift1(iself);
			/* S* [ AND S* */
			has_spece = (TCSSParser_TokenChar(iself) == SLIM_C(' '));
			TCSSParser_TokenSkipSpaces(iself);
			if (!TCSSParser_TokenContinue(iself)) {
				if (in_end_c == 0 && iself->fSS.len == 0) {
					/* call by slim_www_read_html_media */
					return slim_true;
				}
				return slim_false;
			}
			if (TCSSParser_TokenCheckChar(iself, in_end_c) || TCSSParser_TokenCheckChar(iself, SLIM_C(','))) {
				return slim_true;
			}
			token = TCSSParser_TokenKeywordInfo(iself);
			if (token == SLIM_TOKEN_CSSK_and) {
				if (has_spece && (TCSSParser_TokenChar(iself) == SLIM_C(' '))) {
					TCSSParser_TokenSkipSpaces(iself);
					if (!TCSSParser_TokenContinue(iself)) {
						return slim_false;
					}
					if (TCSSParser_TokenCheckChar(iself, SLIM_C('('))) {
						continue;
					}
				}
			}
		}

		for (;;) {
			/* skip unknown media feature */
			if (!TCSSParser_TokenContinueNormalChar(iself, slim_true, &c)) {
				TCSSParser_SetParseError(iself, SLIM_T("MediaQuery"), SLIM_T("no terminator of media expression"));
				return slim_false;
			}
			if (c == in_end_c) {
				if (!has_closing_parens) {
					TCSSParser_SetParseError(iself, SLIM_T("MediaQuery"), SLIM_T("media expression has not closing parenthesis"));
				}
				return slim_false;
			}
			if (has_closing_parens && (c == SLIM_C(',') || c == SLIM_C(';'))) {
				return slim_false;
			}
			TCSSParser_Shift1(iself);
			if (c == SLIM_C(')'))
				return slim_false;
		}
	}

	return slim_false;
}

static slim_bool
TCSSParser_ParseMediaQuery(TCSSParser *iself, slim_int in_end_c, slim_int *out_media_type)
{
	/* media_query
	 * : [ONLY | NOT]? S* media_type S* [ AND S* expression ]*
	 * | expression [ AND S* expression ]*
	 * ;
	 * media_type
	 * : IDENT
	 * ;
	 */
	TCSSKeywordInfo *token;
	TCSSMediaTypeInfo *media_id;
	slim_int c, media_type;
	slim_split_ss ss;
	slim_bool only, not, valid_rule = slim_true;
#ifdef SLIM_CONFIG_CSS_DEBUG
	slim_char *s;
#endif /* SLIM_CONFIG_CSS_DEBUG */

	TCSSParser_ParseClearError(iself);

	only = not = slim_false;
	media_id = slim_nil;

	TCSSParser_TokenSkipSpaces(iself);
	if (!TCSSParser_TokenContinue(iself))
		return slim_false;

	ss = iself->fSS;
	token = TCSSParser_TokenKeywordInfo(iself);
	if (token == SLIM_TOKEN_CSSK_only) {
		/*
		 * The keyword eonlyf can also be used to hide style sheets from older user agents.
		 * User agents must process media queries starting with eonlyf as if the eonlyf keyword was not present.
		 */
		only = slim_true;
	} else if (token == SLIM_TOKEN_CSSK_not) {
		not = slim_true;
	} else {
		iself->fSS = ss;
	}

	if (TCSSParser_TokenCheckChar(iself, SLIM_C('('))) {
		if (only || not) {
			/* case: not|only (xxxx) */
			TCSSParser_SetParseError(iself, SLIM_T("MediaQuery"), SLIM_T("after \"not|Only\" should be media type."));
			goto exit;
		}
		media_id = CSSMediaTypeInfo_GetItem(SLIM_TKID_CSSMT_all);
		valid_rule = TCSSParser_ParseMediaExpression(iself, media_id, in_end_c);
	} else {
		ss = iself->fSS;
		media_id = TCSSParser_TokenMediaTypeInfo(iself);
		if (iself->fSS.s == ss.s) {
			TCSSParser_SetParseError(iself, SLIM_T("MediaQuery"), SLIM_T("media type should not be empty"));
			goto exit;
		} else if (media_id != slim_nil) {
			/* S* [ AND S* */
			TCSSParser_TokenSkipSpaces(iself);
			if (!TCSSParser_TokenContinue(iself)) {
				if (in_end_c == 0 && iself->fSS.len == 0) {
					/* call by slim_www_read_html_media */
					valid_rule = slim_true;
					goto exit;
				}
				return slim_false;
			}
			c = TCSSParser_TokenChar(iself);
			if (c == in_end_c || c == SLIM_C(',')) {
				valid_rule = slim_true;
				goto exit;
			}
		} else {
			iself->fSS = ss;
		}

		token = TCSSParser_TokenKeywordInfo(iself);
		c = TCSSParser_TokenChar(iself);
		if (token == SLIM_TOKEN_CSSK_and) {
			if ((only || not) && media_id == slim_nil) {
				/* case: not|only and (xxxx) */
				TCSSParser_SetParseError(iself, SLIM_T("MediaQuery"), SLIM_T("after \"not|Only\" should be media type."));
				goto exit;
			}
			if (c == SLIM_C(' ')) {
				TCSSParser_TokenSkipSpaces(iself);
				if (!TCSSParser_TokenContinue(iself)) {
					return slim_false;
				}
				if (TCSSParser_TokenCheckChar(iself, SLIM_C('('))) {
					valid_rule = TCSSParser_ParseMediaExpression(iself, media_id, in_end_c);
					goto exit;
				}
			}
		}

		valid_rule = slim_false;
		for (;;) {
			/* skip unknown media feature */
			if (!TCSSParser_TokenContinueNormalChar(iself, slim_true, &c)) {
				TCSSParser_SetParseError(iself, SLIM_T("MediaQuery"), SLIM_T("no terminator of media expression"));
				goto exit;
			}
			if (c == in_end_c || c == SLIM_C(',') || c == SLIM_C(';')) {
				goto exit;
			}
			TCSSParser_Shift1(iself);
		}
	}
exit:
	if (TCSSParser_ParseCheckError(iself)) {
		return slim_false;
	}

	if (media_id != slim_nil) {
		media_type = SLIM_CSS_MTID2MTFLAG(media_id->fBase.fID);
	} else {
		media_type = SLIM_FLAG_NONE;
	}
	if (not) {
		if (media_type == SLIM_CSS_MT_ALL) {
			valid_rule = !valid_rule;
		} else {
			if (valid_rule || !TCSSParser_CanAcceptMediaTypes(iself, media_type)) {
				media_type = (SLIM_CSS_MT_OTHER_ALL & ~media_type);
			}
			valid_rule = slim_true;
		}
	}

	if (valid_rule) {
		*out_media_type = media_type;
#ifdef SLIM_CONFIG_CSS_DEBUG
		if (media_id != slim_nil) {
			s = CSSMediaTypeInfo_GetItemName(media_id->fBase.fID);
		} else {
			s = SLIM_T("Unknown");
		}
		if (not) {
			SLIM_CSS_DP(iself, ("GetToken TCSSParser_Parse%s(): %s = not %s",
				SLIM_T("MediaQuery"), SLIM_T("media"), s));
		} else {
			TCSSParser_DebugDumpToken(iself, SLIM_T("MediaQuery"), SLIM_T("media"), s);
		}
#endif /* SLIM_CONFIG_CSS_DEBUG */
	}

	return valid_rule;
}

slim_bool
TCSSParser_ParseMediaQueryList(TCSSParser *iself, slim_int in_end_c, slim_int *out_media_types)
{
	/* media_query_list
	 * : S* media_query [ ',' S* media_query]* | S*
	 * ;
	 * media_query
	 * : [ONLY | NOT]? S* media_type S* [ AND S* expression ]*
	 * | expression [ AND S* expression ]*
	 * ;
	 * media_type
	 * : IDENT
	 * ;
	 * expression
	 * : '(' S* media_feature S* [':' S* expr]? ')' S*
	 * ;
	 * media_feature
	 * : IDENT
	 * ;
	 */
	slim_int media_types, media_type, c;
	slim_bool valid_rule, has_semicolon, ret;

	valid_rule = slim_true;
	has_semicolon = ret = slim_false;
	media_types = SLIM_FLAG_NONE;

	for (;;) {
		TCSSParser_TokenSkipSpaces(iself);
		if (!TCSSParser_TokenContinue(iself)) {
			break;
		}
		valid_rule = TCSSParser_ParseMediaQuery(iself, in_end_c, &media_type);
		if (valid_rule) {
			/* ',' S* */
			if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(','))) {
				media_types |= media_type;
				ret = slim_true;
				continue;
			} else if (TCSSParser_TokenCheckChar(iself, in_end_c) ||
				in_end_c == 0 && iself->fSS.len == 0/* call by slim_www_read_html_media */) {
				media_types |= media_type;
				ret = slim_true;
				break;
			} else if (TCSSParser_TokenCheckChar(iself, SLIM_C(';'))) {
				/* ';' terminates the @media rule in CSS */
				has_semicolon = slim_true;
			}
		}

		for (;;) {
			/* skip unknown medium */
			if (!TCSSParser_TokenContinueNormalChar(iself, slim_true, &c)) {
				TCSSParser_SetParseError(iself, SLIM_T("MediaQueryList"), SLIM_T("no terminator of media type list"));
				ret = slim_false;
				goto exit;
			}
			if (c == in_end_c)
				goto exit;
			TCSSParser_Shift1(iself);
			if (!has_semicolon && c == SLIM_C(','))
				break;
			if (c == SLIM_C(';'))
				has_semicolon = slim_true;
		}
	}
exit:
	if (ret)
		*out_media_types = media_types;
	return ret;
}

#else /* SLIM_CONFIG_CSS_LEVEL_3 */
static slim_bool
TCSSParser_ParseMediaList(TCSSParser *iself, slim_int in_end_c, slim_int *out_media_types)
{
	/*  medium [ ',' S* medium]* 	*/
	/*  medium  : IDENT S*    ;		*/
	TCSSMediaTypeInfo *media_id;
	slim_int media_types, c;
	slim_char *s;
	slim_bool valid_rule = slim_true;
	
	media_types = SLIM_FLAG_NONE;
	for (;;) {
		TCSSParser_TokenSkipSpaces(iself);
		if (!TCSSParser_TokenContinue(iself))
			break;
		s = iself->fSS.s;
		media_id = TCSSParser_TokenMediaTypeInfo(iself);
		if (iself->fSS.s == s) {
			TCSSParser_SetParseError(iself, SLIM_T("MediaList"), SLIM_T("media type should not be empty"));
			valid_rule = slim_false;
		} else if (media_id != slim_nil) {
			/* S* ',' */
			if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(','))) {
				TCSSParser_DebugDumpToken(iself, SLIM_T("MediaList"), SLIM_T("media"),
					CSSMediaTypeInfo_GetItemName(media_id->fBase.fID));
				media_types |= SLIM_CSS_MTID2MTFLAG(media_id->fBase.fID);
				continue;
			} else if (TCSSParser_TokenCheckChar(iself, in_end_c)) {
				TCSSParser_DebugDumpToken(iself, SLIM_T("MediaList"), SLIM_T("media"),
					CSSMediaTypeInfo_GetItemName(media_id->fBase.fID));
				media_types |= SLIM_CSS_MTID2MTFLAG(media_id->fBase.fID);
				break;
			}
		}
		for (;;) {
			/* skip unknown medium */
			if (!TCSSParser_TokenContinueNormalChar(iself, slim_true, &c)) {
				TCSSParser_SetParseError(iself, SLIM_T("MediaList"), SLIM_T("no terminator of media type list"));
				valid_rule = slim_false;
				goto exit;
			}
			if (c == in_end_c)
				goto exit;
			TCSSParser_Shift1(iself);
			if (c == SLIM_C(','))
				break;
		}
	}
exit:
	if (!valid_rule)
		return slim_false;
	*out_media_types = media_types;
	return slim_true;
}
#endif /* !SLIM_CONFIG_CSS_LEVEL_3 */

static slim_bool
TCSSParser_ParseImport(TCSSParser *iself, slim_bool in_request, TCSSParserCookie *in_cookie)
{
	/*  IMPORT_SYM		"@import"															*/
	/*  import : IMPORT_SYM S* [STRING|URI] S* [ medium [ ',' S* medium]* ]? ';' S*    ;	*/
	TURLString url;
	slim_split_ss ss;
	slim_char *str;
	slim_int media_types, len, err, dummy;
	slim_pix import_page_style_pix;
	slim_bool allocate;
	slim_bool ok;
	
	if (TCSSParser_TokenAtKeyword(iself, SLIM_TOKEN_CSSAK_import)) {
		TCSSParser_TokenSkipSpaces(iself);
		if (TCSSParser_TokenString(iself, &ss) || TCSSParser_TokenURI(iself, &ss)) {
			TCSSParser_DebugDumpSS(iself, SLIM_T("Import"), SLIM_T("STRING|URI"), &ss);
			TCSSParser_TokenSkipSpaces(iself);
			/* 0 times is ok */
			if (TCSSParser_TokenCheckChar(iself, SLIM_C(';'))) {
				media_types = SLIM_CSS_MT_ALL;
				ok = slim_true;
			} else {
#ifdef SLIM_CONFIG_CSS_LEVEL_3
				ok = TCSSParser_ParseMediaQueryList(iself, SLIM_C(';'), &media_types);
#else /* SLIM_CONFIG_CSS_LEVEL_3 */
				ok = TCSSParser_ParseMediaList(iself, SLIM_C(';'), &media_types);
#endif /* !SLIM_CONFIG_CSS_LEVEL_3 */
			}
			if (in_request && in_cookie != slim_nil && ok) {
				allocate = String_NewSSProcessEscape(&ss, iself->fCharset, &str, &len);
				err = slim_www_make_html_url_nocdata(iself->fBaseURL, str, len,
					iself->fCharset, TBrowserPane_OriginalCharSet(iself->fDepot->fPane),
					&iself->fDepot->fPane->fClass->fBrowser->fURLSchemeInfoClass,
					&url, &dummy);
				if (allocate)
					slim_memory_free(str);
				if (err == SLIM_E_OK) {
					err = TPageDepot_RequestImportedStyle(iself->fDepot, ss.s - in_cookie->fStyleSheet.s,
						in_cookie->fPageStylePix, url, media_types, in_cookie->fImportPageStyleFlag,
						&import_page_style_pix);
					TURLString_Delete(url);
				}
			}
			/* S* ';' S* */
			if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(';')))
				TCSSParser_SetParseError(iself, SLIM_T("Import"), SLIM_T("';' is required"));
			return slim_true;
		}
		TCSSParser_SkipUnknownAtRule(iself);
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TCSSParser_ParseMedia(TCSSParser *iself, slim_bool in_apply, TCSSParserCookie *in_cookie)
{
	/*  MEDIA_SYM		"@media"													*/
	/*  media : MEDIA_SYM S* media_list LBRACE S* ruleset* '}' S*    ;				*/
	slim_split_ss ss;
	slim_int media_types;
	slim_bool accept;
	slim_bool ok;

	SLIM_INT_UNINITIALIZE(media_types);

	if (!TCSSParser_TokenAtKeyword(iself, SLIM_TOKEN_CSSAK_media))
		return slim_false;
	TCSSParser_TokenSkipSpaces(iself);
	/* 0 times is ng */
	TCSSParser_ParseClearError(iself);
	if (TCSSParser_TokenCheckChar(iself, SLIM_C('{'))) {
		TCSSParser_SetParseError(iself, SLIM_T("Media"), SLIM_T("at least one media type is required"));
		ok = slim_false;
	} else {
#ifdef SLIM_CONFIG_CSS_LEVEL_3
		ok = TCSSParser_ParseMediaQueryList(iself, SLIM_C('{'), &media_types);
#else /* SLIM_CONFIG_CSS_LEVEL_3 */
		ok = TCSSParser_ParseMediaList(iself, SLIM_C('{'), &media_types);
#endif /* !SLIM_CONFIG_CSS_LEVEL_3 */
		if (in_cookie && ok)
			in_cookie->fAtMediaTypes |= media_types;
	}
	/* S* '{' S* */
	if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C('{'))) {
		TCSSParser_SetParseError(iself, SLIM_T("Media"), SLIM_T("'{' is required"));
		return slim_false;
	}
	accept = in_apply && ok && TCSSParser_CanAcceptMediaTypes(iself, media_types);
	for (;;) {
		ss = iself->fSS;
		/* S* '}' S* */
		if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C('}')))
			break;
		if (!TCSSParser_TokenContinue(iself)) {
			TCSSParser_SetParseError(iself, SLIM_T("Media"), SLIM_T("'}' is required"));
			return slim_false;
		}
		TCSSParser_ParseStatement(iself, accept, in_cookie);
		if (ss.len == iself->fSS.len) {
			SLIM_ASSERT(slim_false);
			TCSSParser_Shift1(iself);	/* Ugh!: avoid infinite loop */
		}
	}
	return slim_true;
}

static slim_bool
TCSSParser_ParsePage(TCSSParser *iself, slim_bool in_apply, TCSSParserCookie *in_cookie)
{
	/*	PAGE_SYM		"@page"																				*/
	/*  page : PAGE_SYM S* IDENT? pseudo_page? S* '{' S* declaration [ ';' S* declaration ]* '}' S*    ;	*/
	/*											  --------------- declaration list ----------------			*/
	/*  pseudo_page : ':' IDENT    ;	(left, right, first)												*/
	slim_pix first_decl_pix = slim_pix_nil, last_decl_pix = slim_pix_nil;
	if (TCSSParser_TokenAtKeyword(iself, SLIM_TOKEN_CSSAK_page)) {
		TCSSPseudoInfo *pseudo_id;
		slim_int pseudo = SLIM_CSS_PSEUDO_NONE;
		slim_split_ss ss;
		TCSSParser_TokenSkipSpaces(iself);
		TCSSParser_TokenUndefIdent(iself, &ss);
		TCSSParser_DebugDumpSS(iself, SLIM_T("Page"), SLIM_T("IDENT"), &ss);
		if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(':'))) {
			pseudo_id = TCSSParser_TokenPseudoInfo(iself);
			if ((pseudo_id) && (pseudo_id->fPseudoType == SLIM_CSS_PSEUDO_TYPE_PAGE)) {
				TCSSParser_DebugDumpToken(iself, SLIM_T("Page"), SLIM_T("pseudo"),
					CSSPseudoInfo_GetItemName(pseudo_id->fBase.fID));
				CSSParser_SetPseudo(pseudo, pseudo_id->fBase.fID);
				goto parse_page_decl;
			}
			TCSSParser_SetParseError(iself, SLIM_T("Page"), SLIM_T("pseudo_class (left, right, first) is required"));
		}
	parse_page_decl:
		iself->fCurSpecificity = SLIM_CSS_SPECIFICITY_NONE;
		iself->fCurPseudo = pseudo;
		CSSParser_SetTypeSpecificity(&iself->fCurSpecificity, iself->fType);
		TCSSParser_ParseDeclarationList(iself, &first_decl_pix, &last_decl_pix);
		/* currently, page rule is not supported */
		TCSSDict_DeleteDecl(&iself->fDict, first_decl_pix);
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TCSSParser_ParseFontFace(TCSSParser *iself, slim_bool in_apply, TCSSParserCookie *in_cookie)
{
	/*  FONT_FACE_SYM	"@font-face"														*/
	/*  font_face : FONT_FACE_SYM S* '{' S* declaration [ ';' S* declaration ]* '}' S*    ;	*/
	/*								 ---------------- declaration list ---------------		*/
	slim_pix first_decl_pix = slim_pix_nil, last_decl_pix = slim_pix_nil;
	if (TCSSParser_TokenAtKeyword(iself, SLIM_TOKEN_CSSAK_font_face)) {
		TCSSParser_TokenSkipSpaces(iself);
		iself->fCurSpecificity = SLIM_CSS_SPECIFICITY_NONE;
		iself->fCurPseudo = SLIM_CSS_PSEUDO_NONE;
		CSSParser_SetTypeSpecificity(&iself->fCurSpecificity, iself->fType);
		TCSSParser_ParseDeclarationList(iself, &first_decl_pix, &last_decl_pix);
		/* currently, font-face rule is not supported */
		TCSSDict_DeleteDecl(&iself->fDict, first_decl_pix);
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TCSSParser_ParseAtRule(TCSSParser *iself, slim_bool in_apply, TCSSParserCookie *in_cookie)
{
	if (!TCSSParser_TokenContinue(iself))
		return slim_false;
	if (TCSSParser_TokenCheckChar(iself, SLIM_C('@'))) {
		if (TCSSParser_ParseCharset(iself, slim_false, in_cookie))
			return slim_true;
		if (TCSSParser_ParseImport(iself, slim_false, in_cookie))
			return slim_true;
		if (TCSSParser_ParseMedia(iself, in_apply, in_cookie))
			return slim_true;
		if (TCSSParser_ParsePage(iself, in_apply, in_cookie))
			return slim_true;
		if (TCSSParser_ParseFontFace(iself, in_apply, in_cookie))
			return slim_true;
		TCSSParser_Shift1(iself);

		TCSSParser_SkipUnknownAtRule(iself);
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TCSSParser_ParseStatement(TCSSParser *iself, slim_bool in_apply, TCSSParserCookie *in_cookie)
{
	if (TCSSParser_ParseAtRule(iself, in_apply, in_cookie))
		return slim_true;
	return TCSSParser_ParseRuleSet(iself, in_apply, in_cookie);
}

static void
TCSSParser_ParseStyleSheet(TCSSParser *iself, TCSSParserCookie *in_cookie)
{
	/*  stylesheet	: [ CHARSET_SYM S* STRING S* ';' ]? [S|CDO|CDC]* [ import [S|CDO|CDC]* ]*	*/
	/*  			    [ [ ruleset | media | page | font_face ] [S|CDO|CDC]* ]*    ;			*/
	slim_int c;
	slim_bool import;

	if (in_cookie) {
		import = in_cookie->fDoImport;
	} else {
		import = slim_false;
	}

	TCSSParser_TokenSkipSpaces(iself);
	TCSSParser_ParseCharset(iself, slim_true, in_cookie);
	TCSSParser_TokenSCDOCDC(iself);

	/* ParseImport proceed parsing, if it returns slim_true */
	while (TCSSParser_ParseImport(iself, import, in_cookie))
		TCSSParser_TokenSCDOCDC(iself);
	if (import)
		return;
	while (TCSSParser_TokenContinue(iself)) {
		/* check more specified rule first */
		slim_split_ss ss;
		ss = iself->fSS;
		TCSSParser_TokenSCDOCDC(iself);
		if (TCSSParser_ParseStatement(iself, slim_true, in_cookie))
			continue;
		/* syntax error, skip char to avoid infinite loop */
		TCSSParser_SetParseError(iself, SLIM_T("StyleSheet"),
								 SLIM_T("ruleset, @media, @page, @font_fase is required"));
		if (ss.len == iself->fSS.len) {
			while (TCSSParser_TokenContinueNormalChar(iself, slim_true, &c)) {
				TCSSParser_Shift1(iself);
				if ((c == SLIM_C(';')) || (c == SLIM_C('>')) || (c == SLIM_C('}') || slim_iswhite(c)))
					break;
			}
			if (ss.len == iself->fSS.len) {
				TCSSParser_Shift1(iself);	/* to avoid infinite loop */
			}
		}
	}
}

/* public functin for CSS module */

slim_int
TCSSParser_Token_x(TCSSParser *iself, slim_int in_mode, slim_int *out_char, slim_int in_char, slim_int in_ctype)
{
	slim_int result;
	TI18NChar one_ch;
	slim_int read_len;
	slim_bool found = slim_false;
	SLIM_ENTER(TCSSParser_TokenChar);

 next_char:
	if (iself->fSS.len <= 0)
		return found;
	
	/* check comment */
	if ((iself->fSS.len > 1) && (*(iself->fSS.s) == SLIM_C('/')) && (*(iself->fSS.s+1) == SLIM_C('*'))) {
		/* skip comment start */
		TCSSParser_ShiftN(iself, 2);

	find_comment_close:
		/* find comment close (find *) */
		while ((iself->fSS.len > 0) && (*iself->fSS.s != SLIM_C('*')))
			TCSSParser_Shift1(iself);
		TCSSParser_Shift1(iself);
		/* check / */
		if (iself->fSS.len > 0) {
			if (*iself->fSS.s == SLIM_C('/')) {
				/* comment end */
				TCSSParser_Shift1(iself);
				TCSSParser_DebugDump(iself, SLIM_T("ParseChar"), SLIM_T("Comment"));
			} else {
				/* comment continue */
				goto find_comment_close;
			}
		}
		/* next token after comment */
		goto next_char;
	}
	
	/* no comment */
	result = *iself->fSS.s;
	
	switch (in_mode) {
	case SLIM_CSS_TOKEN_CONT_GET_CHAR:
		SLIM_ASSERT(out_char);
		*out_char = result;
		/* go through */
	case SLIM_CSS_TOKEN_CONT:
		/* continuing or not */
		return slim_true; /* because len is already checked at first */
		
	case SLIM_CSS_TOKEN_GET_CHAR:
		return result;
		
	case SLIM_CSS_TOKEN_CHAR_AND_SHIFT:
		SLIM_ASSERT(!slim_isspace(in_char));
		if (slim_isspace(result)) {
			TCSSParser_Shift1(iself);
			goto next_char;
		} else if ((result == in_char) && !found) {
			TCSSParser_Shift1(iself);
			found = slim_true;
			goto next_char;
		}
		return found;
		
	case SLIM_CSS_TOKEN_CHAR:
		SLIM_ASSERT(!slim_isspace(in_char));
		if (slim_isspace(result)) {
			TCSSParser_Shift1(iself);
			goto next_char;
		}
		return (result == in_char);
		
	case SLIM_CSS_TOKEN_SKIP_SAME:
		if (slim_isctype(result, in_ctype)) {
			TCSSParser_Shift1(iself);
			goto next_char;
		}
		return slim_true;
		
	case SLIM_CSS_TOKEN_SKIP_OTHER:
		CharSet_GetChar(iself->fCharset, iself->fSS.s, iself->fSS.len, &read_len, &one_ch);
		if ((read_len == 1) || (read_len < 0)) {
			if (result == SLIM_C('\\')) {
				/* ignore next cahr */
				TCSSParser_ShiftN(iself, 2);
				goto next_char;
			}
			if (!slim_isctype(result, in_ctype)) {
				TCSSParser_Shift1(iself);
				goto next_char;
			}
		} else {
			/* skip I18N char */
			TCSSParser_ShiftN(iself, read_len);
			goto next_char;
		}
		return slim_true;
	}
	SLIM_ASSERT(slim_false);
	return slim_false;
}

void
CSSParser_SetTypeSpecificity(slim_int *inout_specificity, slim_int in_type) {
	*inout_specificity = SLIM_CSS_SPECIFICITY_NONE;
	*inout_specificity += in_type << SLIM_CSS_SPECIFICITY_TYPE_OFFS;
}

void
CSSParser_IncSpecificity(slim_int *inout_specificity, slim_int in_id, slim_int in_class_attr, slim_int in_sel) {
	*inout_specificity += in_id << SLIM_CSS_SPECIFICITY_ID_OFFS;
	*inout_specificity += in_class_attr << SLIM_CSS_SPECIFICITY_CLASS_ATTR_OFFS;
	*inout_specificity += in_sel << SLIM_CSS_SPECIFICITY_SEL_OFFS;
}

void
CSSParser_ConvertCSSValueToStyleTuple(slim_int in_css_type, slim_int in_css_dim,
									  slim_int in_css_num_int,
									  slim_decimal_fixed_point in_css_num_fp,
									  TStyleTuple_Scalar *out_style_tuple)
{
	/* convert css value to style value */
	switch (in_css_type) {
	case SLIM_CSS_VALUE_TYPE_INTEGER:
		out_style_tuple->fType = SLIM_STYLE_TUPLE_INTEGER;
		out_style_tuple->fFlag = SLIM_STYLE_UNIT_NONE;
		out_style_tuple->u.Integer = in_css_num_int;
		break;
	case SLIM_CSS_VALUE_TYPE_NUMBER:
		out_style_tuple->fType = SLIM_STYLE_TUPLE_FLOAT;
		out_style_tuple->fFlag = SLIM_STYLE_UNIT_NONE;
		out_style_tuple->u.Float = in_css_num_fp;
		break;
	case SLIM_CSS_VALUE_TYPE_PERCENTAGE:
		out_style_tuple->fType = SLIM_STYLE_TUPLE_FLOAT;
		out_style_tuple->fFlag = SLIM_STYLE_UNIT_PERCENT;
		out_style_tuple->u.Float = in_css_num_fp;
		break;
	default:
		switch (in_css_dim) {
		case SLIM_TKID_CSSDM_em:
			out_style_tuple->fType = SLIM_STYLE_TUPLE_FLOAT;
			out_style_tuple->fFlag = SLIM_STYLE_UNIT_EM;
			out_style_tuple->u.Float = in_css_num_fp;
			break;
		case SLIM_TKID_CSSDM_ex:
			out_style_tuple->fType = SLIM_STYLE_TUPLE_FLOAT;
			out_style_tuple->fFlag = SLIM_STYLE_UNIT_EX;
			out_style_tuple->u.Float = in_css_num_fp;
			break;
		case SLIM_TKID_CSSDM_px:
			out_style_tuple->fType = SLIM_STYLE_TUPLE_INTEGER;
			out_style_tuple->fFlag = SLIM_STYLE_UNIT_PX;
			out_style_tuple->u.Integer = in_css_num_int;
			break;
		case SLIM_TKID_CSSDM_pt:
			out_style_tuple->fType = SLIM_STYLE_TUPLE_FLOAT;
			out_style_tuple->fFlag = SLIM_STYLE_UNIT_PT;
			out_style_tuple->u.Float = in_css_num_fp;
			break;
		case SLIM_TKID_CSSDM_deg:
		case SLIM_TKID_CSSDM_ms:
		case SLIM_TKID_CSSDM_Hz:
			/* Ugh!: N/A */
			out_style_tuple->fType = SLIM_STYLE_TUPLE_FLOAT;
			out_style_tuple->fFlag = SLIM_STYLE_UNIT_NONE;
			out_style_tuple->u.Float = in_css_num_fp;
			SLIM_ASSERT(slim_false);
			break;
		}
	}
}

slim_bool
TCSSParser_ParseImportant(TCSSParser *iself)
{
	/*  prio : IMPORTANT_SYM S*	;													*/
	/* important */
	SLIM_ENTER(TCSSParser_ParseImportant);
	if (TCSSParser_TokenImportant(iself)) {
		TCSSParser_TokenSkipSpaces(iself);
		return slim_true;
	}
	return slim_false;
}

slim_bool
TCSSParser_ParseSingleValue(TCSSParser *iself, TCSSRuleValue *out_value, slim_int in_prop_id, slim_bool in_shorthand)
{
	/*  declaration	: property ':' S* expr prio?	| / * empty * /	;				*/
	/*  expr : term [ operator term ]*	;											*/
	/*  term																		*/
	/*    : unary_operator?															*/
	/*      [ NUMBER S* | PERCENTAGE S* | LENGTH S* | EMS S* | EXS S* | ANGLE S* |	*/
	/*        TIME S* | FREQ S* | function ]										*/
	/*    | STRING S* | IDENT S* | URI S* | RGB S* | UNICODERANGE S* | hexcolor	;	*/
	/*  hexcolor : HASH S*	;														*/
 
	slim_split_ss ss, prev_ss;
	TCSSFuncInfo *func_info;
	TCSSSymValInfo *val_info;
	slim_int num_int;
	slim_decimal_fixed_point num_fp;
	slim_int num_type, dim, c;
	TStyleTuple_Scalar *out_scalar = &out_value->fTuple.uScalar;
	TStyleTuple_Pointer *out_pointer = &out_value->fTuple.uPointer;
	
	SLIM_ENTER(TCSSParser_ParseSingleValue);
	if (!TCSSParser_TokenContinue(iself))
		return slim_false;
	prev_ss = iself->fSS;

	/* STRING */
	if (TCSSPropID_CanAcceptParsedValue(in_prop_id, SLIM_CSS_VALUE_TYPE_STRING))
		if (TCSSParser_TokenString(iself, &ss)) {
			out_scalar->fType = SLIM_STYLE_TUPLE_STRING;
			goto parse_value_new_string;
		}
	/* URL */
	if (TCSSPropID_CanAcceptFunction(in_prop_id, SLIM_TOKEN_CSSF_url))
		if (TCSSParser_TokenURI(iself, &ss)) {
			out_scalar->fType = SLIM_STYLE_TUPLE_URL;
			goto parse_value_new_string;
		}
	/* NUMBER | PERCENTAGE | DIMENSION (LENGTH, EMS, EXS, ANGLE, TIME, FREQ) */
	if (TCSSParser_TokenDimNumPct(iself, &num_type, &num_int, &num_fp, &dim)) {
		slim_bool nonzero, negative;
		if (num_type == SLIM_CSS_VALUE_TYPE_LENGTH && dim == SLIM_TKID_CSSDM_px) {
			if (num_int == 0) {
				nonzero = negative = slim_false;
			} else {
				nonzero = slim_true;
				negative = (num_int < 0);
			}
		} else {
			if (num_fp == 0) {
				nonzero = negative = slim_false;
			} else {
				nonzero = slim_true;
				negative = (num_fp < 0);
			}
		}
		if (negative && !TCSSPropID_CanAcceptNegativeValue(in_prop_id))
			goto no_recovery;
		if (!TCSSPropID_CanAcceptParsedNum(in_prop_id, num_type, num_int, num_fp)) {
			if (in_prop_id == SLIM_TKID_CSSP_font_weight) {
				if (num_type == SLIM_CSS_VALUE_TYPE_INTEGER) {
					switch (num_int) {
					case 100: case 200: case 300: case 400: case 500:
					case 600: case 700: case 800: case 900:
						TCSSRuleValue_SetEnum(out_value, SLIM_TKID_CSSSV_100 + num_int/100 - 1);
						goto parse_value_exit;
					default:
						break;
					}
				}
				goto no_ident;
			}
			if ((num_type == SLIM_CSS_VALUE_TYPE_NUMBER) || (num_type == SLIM_CSS_VALUE_TYPE_INTEGER)) {
				/* if value is number or integer, but the property does not allow number nor integer,
				   convert number or integer to appropriate dimension for recover */
				if (TCSSPropID_CanAcceptParsedValue(in_prop_id, SLIM_CSS_VALUE_TYPE_INTEGER)) {
					num_type = SLIM_CSS_VALUE_TYPE_INTEGER;
					/* no dimension */
				} else if (TCSSPropID_CanAcceptParsedValue(in_prop_id, SLIM_CSS_VALUE_TYPE_NUMBER)) {
					num_type = SLIM_CSS_VALUE_TYPE_NUMBER;
					/* no dimension */
				} else if (!(iself->fRecovery & SLIM_CSS_RECOVERY_NOUNIT) && nonzero) {
					goto no_recovery;
				} else if (TCSSPropID_CanAcceptParsedValue(in_prop_id, SLIM_CSS_VALUE_TYPE_LENGTH)) {
					num_type = SLIM_CSS_VALUE_TYPE_LENGTH;
					dim = SLIM_TKID_CSSDM_px;
				} else if (TCSSPropID_CanAcceptParsedValue(in_prop_id, SLIM_CSS_VALUE_TYPE_ANGLE)) {
					num_type = SLIM_CSS_VALUE_TYPE_ANGLE;
					dim = SLIM_TKID_CSSDM_deg;
				} else if (TCSSPropID_CanAcceptParsedValue(in_prop_id, SLIM_CSS_VALUE_TYPE_TIME)) {
					num_type = SLIM_CSS_VALUE_TYPE_TIME;
					dim = SLIM_TKID_CSSDM_ms;
				} else if (TCSSPropID_CanAcceptParsedValue(in_prop_id, SLIM_CSS_VALUE_TYPE_FREQUENCY)) {
					num_type = SLIM_CSS_VALUE_TYPE_FREQUENCY;
					dim = SLIM_TKID_CSSDM_Hz;
				} else if (TCSSPropID_CanAcceptParsedValue(in_prop_id, SLIM_CSS_VALUE_TYPE_PERCENTAGE)) {
					num_type = SLIM_CSS_VALUE_TYPE_PERCENTAGE;
					/* no dimension */
				} else {
					goto no_recovery;
				}
			} else {
				goto no_recovery;
			}
			/* go through */
		}
		/* convert css value to style value */
		CSSParser_ConvertCSSValueToStyleTuple(num_type, dim, num_int, num_fp, out_scalar);
		goto parse_value_exit;
	}
 no_recovery:	
	/* invalid parsed value, do not skip it for other possible value type */
 	iself->fSS = prev_ss;

	/* get identifier */
	TCSSParser_TokenUndefIdent(iself, &ss);
	/* HASH (hexcolor), rgb(), sys color, html color */
	if (TCSSPropID_CanAcceptParsedValue(in_prop_id, SLIM_CSS_VALUE_TYPE_COLOR)) {
		if (TCSSParser_ParseColorValue(iself, &ss, out_scalar)) {
#ifndef SLIM_CONFIG_CSS_LEVEL_3
			if (out_scalar->fFlag != SLIM_STYLE_COLOR_HEX || out_scalar->u.Color != SLIM_COLOR_TRANSPARENT)
				goto parse_value_exit;
			if (in_prop_id != SLIM_TKID_CSSP_color
#ifdef SLIM_CONFIG_CSS_LEVEL_2
				&& in_prop_id != SLIM_TKID_CSSP_outline_color
#endif
				)
#endif
				goto parse_value_exit;
		}
	}
	
	/* FUNCTION, IDENT, undefined identifier */
	if (ss.len) {
		/* FUNCTION (without url, rgb, rect) */
		if (TCSSParser_TokenChar(iself) == SLIM_C('(')) {
			TCSSParser_Shift1(iself);
			func_info = CSSFuncInfo_FindSS(ss.s, ss.len);
			if (func_info && TCSSPropID_CanAcceptFunction(in_prop_id, func_info) &&
				(func_info->fFuncType & SLIM_CSS_FUNC_TYPE_PROP)) {
				out_scalar->fType = SLIM_STYLE_TUPLE_STRING;
				/* parse argument */
				TCSSParser_StartSS(iself, &ss);
				while (TCSSParser_TokenContinueChar(iself, c) && (c != SLIM_C(')')))
					TCSSParser_Shift1(iself);
				TCSSParser_EndSS(iself, &ss);
				if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(')'))) {
					/* no ')' */
					TCSSParser_SetParseError(iself, SLIM_T("Value"), SLIM_T("this function is not treminated by ')'"));
					return slim_false;
				}
				goto parse_value_new_string;
			} 
		} else {
			/* IDENT */
			val_info = CSSSymValInfo_FindSS(ss.s, ss.len);
			if (val_info && TCSSPropID_CanAcceptSymbolValue(in_prop_id, val_info->fBase.fID) &&
				(val_info->fSymType & SLIM_CSS_SYM_TYPE_PROP)) {
				slim_int e;
				if (val_info->fStyleEnum == SLIM_STYLE_ENUM_ANON) {
					/* ENUM_ANON means property is not supported by style, skip this property */
					return slim_false;
				}

				TCSSRuleValue_SetEnum(out_value, val_info->fBase.fID);
				e = out_scalar->fEnum;

				/* special case, font-size: convert enum-> integer */
				if (in_prop_id == SLIM_TKID_CSSP_font_size) {
					out_scalar->fEnum = SLIM_STYLE_ENUM_ANON;
					out_scalar->fFlag = SLIM_STYLE_UNIT_PX;
					switch (e){
					case SLIM_STYLE_ENUM_XX_SMALL:
						if (TCSSParser_HTMLQuirksMode(iself)
							&& !(iself->fClass->fFlag & SLIM_CSS_FLAG_DONOT_ADJUST_FONTSIZE)) {
							out_scalar->u.Integer = SLIM_FONT_SIZE_XSMALL;
						} else {
							out_scalar->u.Integer = SLIM_FONT_SIZE_XXSMALL;
						}
						break;
					case SLIM_STYLE_ENUM_X_SMALL:
						if (TCSSParser_HTMLQuirksMode(iself)
							&& !(iself->fClass->fFlag & SLIM_CSS_FLAG_DONOT_ADJUST_FONTSIZE)) {
							out_scalar->u.Integer = SLIM_FONT_SIZE_SMALL;
						} else {
							out_scalar->u.Integer = SLIM_FONT_SIZE_XSMALL;
						}
						break;
					case SLIM_STYLE_ENUM_SMALL:
						if (TCSSParser_HTMLQuirksMode(iself)
							&& !(iself->fClass->fFlag & SLIM_CSS_FLAG_DONOT_ADJUST_FONTSIZE)) {
							out_scalar->u.Integer = SLIM_FONT_SIZE_MEDIUM;
						} else {
							out_scalar->u.Integer = SLIM_FONT_SIZE_SMALL;
						}
						break;
					case SLIM_STYLE_ENUM_MEDIUM:
						if (TCSSParser_HTMLQuirksMode(iself)
							&& !(iself->fClass->fFlag & SLIM_CSS_FLAG_DONOT_ADJUST_FONTSIZE)) {
							out_scalar->u.Integer = SLIM_FONT_SIZE_LARGE;
						} else {
							out_scalar->u.Integer = SLIM_FONT_SIZE_MEDIUM;
						}
						break;
					case SLIM_STYLE_ENUM_LARGE:
						if (TCSSParser_HTMLQuirksMode(iself)
							&& !(iself->fClass->fFlag & SLIM_CSS_FLAG_DONOT_ADJUST_FONTSIZE)) {
							out_scalar->u.Integer = SLIM_FONT_SIZE_XLARGE;
						} else {
							out_scalar->u.Integer = SLIM_FONT_SIZE_LARGE;
						}
						break;
					case SLIM_STYLE_ENUM_X_LARGE:
						if (TCSSParser_HTMLQuirksMode(iself)
							&& !(iself->fClass->fFlag & SLIM_CSS_FLAG_DONOT_ADJUST_FONTSIZE)) {
							out_scalar->u.Integer = SLIM_FONT_SIZE_XXLARGE;
						} else {
							out_scalar->u.Integer = SLIM_FONT_SIZE_XLARGE;
						}
						break;
					case SLIM_STYLE_ENUM_XX_LARGE:
						if (TCSSParser_HTMLQuirksMode(iself)
							&& !(iself->fClass->fFlag & SLIM_CSS_FLAG_DONOT_ADJUST_FONTSIZE)) {
							out_scalar->u.Integer = SLIM_FONT_SIZE_XXXLARGE;
						} else {
							out_scalar->u.Integer = SLIM_FONT_SIZE_XXLARGE;
						}
						break;
					default:
						SLIM_ASSERT_TYPE(out_scalar->fEnum, slim_byte);
						out_scalar->fEnum = (slim_byte)e;
						out_scalar->fFlag = SLIM_STYLE_UNIT_NONE;
						break;
					}
				}

				if ((e == SLIM_STYLE_ENUM_THICK) ||
					(e == SLIM_STYLE_ENUM_MEDIUM) ||
					(e == SLIM_STYLE_ENUM_THIN)) {
					if ((in_prop_id == SLIM_TKID_CSSP_border_top_width) ||
						(in_prop_id == SLIM_TKID_CSSP_border_bottom_width) ||
						(in_prop_id == SLIM_TKID_CSSP_border_left_width) ||
						(in_prop_id == SLIM_TKID_CSSP_border_right_width)
#ifdef SLIM_CONFIG_CSS_LEVEL_2
						|| (in_prop_id == SLIM_TKID_CSSP_outline_width)
#endif
						) {
						out_scalar->fEnum = SLIM_STYLE_ENUM_ANON;
						out_scalar->fFlag = SLIM_STYLE_UNIT_PX;
						switch (e) {
						case SLIM_STYLE_ENUM_THICK:	out_scalar->u.Integer = iself->fConvertValue.fThick;	break;
						case SLIM_STYLE_ENUM_MEDIUM:out_scalar->u.Integer = iself->fConvertValue.fMedium;	break;
						case SLIM_STYLE_ENUM_THIN:	out_scalar->u.Integer = iself->fConvertValue.fThin;		break;
						}
					}
				}
				goto parse_value_exit;
			}
			/* undefined identifier */
			if (TCSSPropID_CanAcceptParsedValue(in_prop_id, SLIM_CSS_VALUE_TYPE_IDENTIFIER)) {
				out_scalar->fType = SLIM_STYLE_TUPLE_STRING;
				goto parse_value_new_string;
			}
		}
	}
no_ident:
	/* value type doesn't match with property */
 	iself->fSS = prev_ss;
	return slim_false;

 parse_value_new_string:
	/* if string is pre-allocated, it will be maintained by css resource */
	if (out_pointer->fType == SLIM_STYLE_TUPLE_STRING) {
		if ((out_pointer->u.String = TCSSParser_NewFSProcessEscape(iself, &ss)) == slim_nil) {
			TCSSParser_SetParseError(iself, SLIM_T("Value"), SLIM_T("no memory"));
		}
	} else {
		if ((out_pointer->u.URL = TCSSParser_NewURLProcessEscape(iself, &ss)) == slim_nil) {
			TCSSParser_SetParseError(iself, SLIM_T("Value"), SLIM_T("no memory"));
		}
	}
 parse_value_exit:
	TCSSParser_TokenSkipSpaces(iself);
	
	if (!in_shorthand && !(iself->fRecovery & SLIM_CSS_RECOVERY_COMPLETEVALUE)) {
		if (iself->fSS.len > 0 &&
			iself->fSS.s[0] != SLIM_C(';') &&
			iself->fSS.s[0] != SLIM_C('}') &&
			!TCSSParser_TokenCheckImportant(iself)) {
			return slim_false;
		}
	}
	return slim_true;
}

TCSSPropInfo *
TCSSParser_ParseProperty(TCSSParser *iself)
{
	return TCSSParser_TokenPropInfo(iself);
}

slim_bool
TCSSParser_ParseDeclaration(TCSSParser *iself, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	/*  declaration : property ':' S* expr prio?    | / * empty * /   	*/
	/*  property : IDENT S*    ;										*/
	/*  prio : IMPORTANT_SYM S*    ;									*/
	/*  expr : term [ operator term ]*    ;								*/
	/*  operator : '/' S* | ',' S* | / * empty * /    ;					*/
	TCSSPropInfo *prop_info;
	slim_int prop_id, c;
	slim_bool result;
	
	/* find property */
	prop_info = (*iself->fClass->fParsePropertyProc)(iself);
	if (!prop_info) {
		/* no property, skip to next declaration (REC-CSS2-19980512 4.2)*/
		TCSSParser_SetParseError(iself, SLIM_T("Declaration"), SLIM_T("no property or unknown property"));
		goto error_exit;
	}
	prop_id = prop_info->fBase.fID;
	/* S* ':' S* */
	if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(':'))) {
		/* syntax error */
		TCSSParser_SetParseError(iself, SLIM_T("Declaration"), SLIM_T("No ':'"));
		goto error_exit;
	}
	
	if (!TCSSPropID_CanAcceptMediaGroups(prop_id, TCSSParser_MediaGroups(iself))) {
		TCSSParser_DebugDumpToken(iself, SLIM_T("Declaration"),
			SLIM_T("property cannot be used in this media group"),
			CSSPropInfo_GetItemName(prop_id));
		goto error_exit;
	}
	if (CSSParser_IsPseudo(iself->fCurPseudo, SLIM_TKID_CSSPD_first_line) &&
		!TCSSPropID_CanAcceptFirstLine(prop_id)) {
		TCSSParser_DebugDumpToken(iself, SLIM_T("Declaration"),
			SLIM_T("property cannot be used in first-line pseudo"),
			CSSPropInfo_GetItemName(prop_id));
		goto error_exit;
	}
	if (CSSParser_IsPseudo(iself->fCurPseudo, SLIM_TKID_CSSPD_first_letter) &&
		!TCSSPropID_CanAcceptFirstLetter(prop_id)) {
		TCSSParser_DebugDumpToken(iself, SLIM_T("Declaration"),
			SLIM_T("property cannot be used in first-letter pseudo"),
			CSSPropInfo_GetItemName(prop_id));
		goto error_exit;
	}
	TCSSParser_DebugDumpToken(iself, SLIM_T("Declaration"), SLIM_T("property"),
		CSSPropInfo_GetItemName(prop_id));

	/* call parse procedure */

	if (!TCSSParser_TokenContinue(iself)) {
		/* no value found */
		result = slim_false;
	} else {
		c =  TCSSParser_TokenChar(iself);
		if (c == SLIM_C(';') || c == SLIM_C('}')) {
			/* no value found for this declaration */
			result = slim_false;
		} else {
			if (iself->fClass->fParsePropValProcTable[prop_id]) {
				result = (*iself->fClass->fParsePropValProcTable[prop_id])(iself, prop_id, inout_first_decl_pix, inout_last_decl_pix);
			} else {
				result = TCSSParser_ParsePropSingleValue(iself, prop_id, inout_first_decl_pix, inout_last_decl_pix);
			}
		}
	}
	if (result) {
		TCSSParser_TokenSkipSpaces(iself);
		return slim_true;
	}
	TCSSParser_SetParseError(iself, SLIM_T("Declaration"), SLIM_T("Prop value parse error"));

error_exit:
	while (TCSSParser_TokenContinueNormalChar(iself, slim_true, &c)) {
		if (c == SLIM_C(';') || c == SLIM_C('}'))
			break;
		TCSSParser_Shift1(iself);
	}
	return slim_false;
}

void
TCSSParser_ParseDeclarationList(TCSSParser *iself, slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	/*   '{' S* declaration? [ ';' S* declaration? ]* '}' S*	*/

	if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C('{'))) {
		TCSSParser_SetParseError(iself, SLIM_T("DeclarationList"), SLIM_T("'{' is required"));
		return;
	}
	
	while (TCSSParser_TokenContinue(iself)) {
		/* allow no declaration */
		if (TCSSParser_TokenCheckChar(iself, SLIM_C('}')))
			break;
		/* allow just ';' */
		if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(';')))
			continue;
		if (TCSSParser_ParseDeclaration(iself, inout_first_decl_pix, inout_last_decl_pix))
			continue;
	}

	/* S* '}' S* */
	if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C('}')))
		TCSSParser_SetParseError(iself, SLIM_T("DeclarationList"), SLIM_T("'}' is required"));
	return;
}

slim_bool
TCSSDict_DefaultLoopUpCheck(TCSSDict *in_dict, TCSSRuleDecl *in_rule_decl, slim_int in_pseudo, TPageOutline* in_outline, slim_pix in_outline_pix)
{
	TBrowserPane *pane = TPageDepot_Pane(in_dict->fParser->fDepot);
	slim_bool valid;
	slim_int type;

	/* Ugh!: check called from CSSParser_ReadInlineStyle() or TPageMaker_SetStyleProperty() */
	if (TCSSDict_IsInlineStyle(in_dict))
		return slim_true;
	type = SLIM_CSS_SPECIFICITY_TYPE(in_rule_decl->fSpecificity);
	if (in_dict->fParser->fDepot->fDepotFlag2 & SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE) {
		switch (type) {
		case SLIM_CSS_STYLE_TYPE_DEFAULT:
		case SLIM_CSS_STYLE_TYPE_USER:
			break;
		default:
			return slim_false;
		}
	}
	if (!TBrowserPane_IgnoreDisplayNone(pane))
		return slim_true;
	valid = slim_true;
	if (type == SLIM_CSS_STYLE_TYPE_AUTHOR || type == SLIM_CSS_STYLE_TYPE_STYLEATTR) {
		if (in_rule_decl->fPropId->fStyleName == SLIM_STYLE_NAME_DISPLAY) {
			if (!TCSSRuleDecl_IsShorthandDefault(in_rule_decl)) {
				TCSSRuleValue *value = (TCSSRuleValue*)TCSSDictVarBag_LocateItem(&in_dict->fVarBag, in_rule_decl->fValue);
				TStyleTuple_Object *object = &value->fTuple.uObject;
				if (object->fEnum == SLIM_STYLE_ENUM_NONE)
					valid = slim_false;
				TCSSDictVarBag_UnlocateItem(&in_dict->fVarBag, in_rule_decl->fValue);
			}
		}
	}
	return valid;
}

/* API */

void
CSSParser_Initialize(TCSSParserClass *in_class, TCSSParsePropertyProc in_proc)
{
	slim_int i;
	SLIM_ENTER(CSSParser_Initialize);
	in_class->fDefaultStyleSheet = slim_nil;
	in_class->fUserStyleSheet = slim_nil;
	in_class->fDefaultConvertValue.fDPI = SLIM_CSS_PARSER_DEFAULT_DPI;
	in_class->fDefaultConvertValue.fThick = SLIM_CSS_PARSER_DEFAULT_WIDTH_THICK;
	in_class->fDefaultConvertValue.fMedium = SLIM_CSS_PARSER_DEFAULT_WIDTH_MEDIUM;
	in_class->fDefaultConvertValue.fThin = SLIM_CSS_PARSER_DEFAULT_WIDTH_THIN;
	in_class->fParsePropertyProc = in_proc;
	in_class->fFlag = SLIM_FLAG_NONE;

	in_class->fStandardsRecovery = SLIM_CSS_RECOVERY_STANDARDS;
	in_class->fQuirksRecovery = SLIM_CSS_RECOVERY_QUIRKS;

	in_class->fPreCheckSelPrecThreshold[SLIM_CSS_PRECHKTH_DIRECT_CONST] = SLIM_CONFIG_CSS_PRECHKTH_DIRECT_CONST_DEFAULT;
	in_class->fPreCheckSelPrecThreshold[SLIM_CSS_PRECHKTH_INDIRECT_NUMER] = SLIM_CONFIG_CSS_PRECHKTH_INDIRECT_NUMER_DEFAULT;
	in_class->fPreCheckSelPrecThreshold[SLIM_CSS_PRECHKTH_INDIRECT_DENOM] = SLIM_CONFIG_CSS_PRECHKTH_INDIRECT_DENOM_DEFAULT;
	in_class->fPreCheckSelPrecThreshold[SLIM_CSS_PRECHKTH_INDIRECT_CONST] = SLIM_CONFIG_CSS_PRECHKTH_INDIRECT_CONST_DEFAULT;

	for (i=0; i<SLIM_TOKEN_CSSDM_ENUMS; i++)
		in_class->fDisableDimensions[i] = slim_false;
	in_class->fValueCheckProc = slim_nil;
	in_class->fLookUpCheckProc = TCSSDict_DefaultLoopUpCheck;
	in_class->fSelectorCheckProc = slim_nil;
	in_class->fPrecSelectorCheckProc = slim_nil;
	in_class->fSystemColorTable = slim_nil;
#ifdef SLIM_CONFIG_CSS_DEBUG
	in_class->fPrintfProc = slim_nil;
	in_class->fNotifyProc = slim_nil;
#endif

	CSSParser_SetParsePropValProcTable(in_class);
}

void
CSSParser_Finalize(TCSSParserClass *in_class)
{
	SLIM_ENTER(CSSParser_Finalize);
	if (in_class->fDefaultStyleSheet)
		TString_Delete(in_class->fDefaultStyleSheet);
	if (in_class->fUserStyleSheet)
		TString_Delete(in_class->fUserStyleSheet);
}

void
CSSParser_SetDefaultConvertValue(TCSSParserClass *in_class, TCSSParserConvertValue *in_value)
{
	slim_memcpy(&in_class->fDefaultConvertValue, in_value, sizeof(TCSSParserConvertValue));
}

slim_bool
TCSSParser_AddBaseStyle(TCSSParser *iself)
{
	slim_bool result;
	TCSSRulePrecSelInfo info;
	TStyleTuple style;
	TString style_sheet;

	SLIM_ENTER(TCSSParser_AddBaseStyle);

	/* Ugh!: hard coded built in style (weakest).
		should these styles be defined by US style sheet? */
	TCSSRulePrecSelInfo_Tidy(&info);
	info.fType = SLIM_CSS_PRECSEL_PSEUDO;
	info.fNextPrecSelInfo = slim_pix_nil;
	style.uScalar.fName = SLIM_STYLE_NAME_COLOR;
	style.uScalar.fType = SLIM_STYLE_TUPLE_COLOR;
	style.uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
	style.uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
	style.uScalar.u.Color = SLIM_COLOR_RGB(0, 0, 0xff);
	info.fVal.fPseudo.fPseudoId = SLIM_TOKEN_CSSPD_link;
	result = TCSSParser_AddRule(iself, &SLIM_TOKEN_HTEL_a->fBase, &info, SLIM_TOKEN_CSSP_color, &style, 0);
	if (!result)
		return slim_false;

	info.fType = SLIM_CSS_PRECSEL_PSEUDO;
	info.fNextPrecSelInfo = slim_pix_nil;
	style.uScalar.fName = SLIM_STYLE_NAME_COLOR;
	style.uScalar.fType = SLIM_STYLE_TUPLE_COLOR;
	style.uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
	style.uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
	style.uScalar.u.Color = SLIM_COLOR_RGB(0, 0, 0xff);
	info.fVal.fPseudo.fPseudoId = SLIM_TOKEN_CSSPD_visited;
	result = TCSSParser_AddRule(iself, &SLIM_TOKEN_HTEL_a->fBase, &info, SLIM_TOKEN_CSSP_color, &style, 0);
	if (!result)
		return slim_false;

	/* default/user style sheet, one time */
	style_sheet = iself->fClass->fDefaultStyleSheet;
	if (style_sheet && 
		!(TBrowserPane_CSSDisables(TPageDepot_Pane(iself->fDepot)) & SLIM_DEPOT_DISABLE_CSS_DEFAULT)) {
		iself->fType = SLIM_CSS_STYLE_TYPE_DEFAULT;
		iself->fSS.s = TString_Lock(style_sheet);
		iself->fSS.len = TString_Length(style_sheet);
		SLIM_CSS_NTFY(iself, SLIM_CSS_PARSER_OP_START_PARSING, &iself->fSS, slim_nil);
		TCSSParser_ParseStyleSheet(iself, slim_nil);
		TString_Unlock(style_sheet);
		iself->fSS.s = slim_nil;
		iself->fSS.len = 0;
		SLIM_CSS_NTFY(iself, SLIM_CSS_PARSER_OP_FINISH_PARSING, slim_nil, slim_nil);
	}
	style_sheet = iself->fClass->fUserStyleSheet;
	if (style_sheet && 
		!(TBrowserPane_CSSDisables(TPageDepot_Pane(iself->fDepot)) & SLIM_DEPOT_DISABLE_CSS_USER)) {
		iself->fType = SLIM_CSS_STYLE_TYPE_USER;
		iself->fSS.s = TString_Lock(style_sheet);
		iself->fSS.len = TString_Length(style_sheet);
		SLIM_CSS_NTFY(iself, SLIM_CSS_PARSER_OP_START_PARSING, &iself->fSS, slim_nil);
		TCSSParser_ParseStyleSheet(iself, slim_nil);
		TString_Unlock(style_sheet);
		iself->fSS.s = slim_nil;
		iself->fSS.len = 0;
		SLIM_CSS_NTFY(iself, SLIM_CSS_PARSER_OP_FINISH_PARSING, slim_nil, slim_nil);
	}

	return slim_true;
}

slim_bool
TCSSParser_Initialize(TCSSParser *iself, TCSSParserClass *in_class, TPageDepot *in_depot)
{
	slim_bool result;

	SLIM_ENTER(TCSSParser_Initialize);

	slim_memset(iself, 0, sizeof(TCSSParser));

	iself->fClass = in_class;
	iself->fDepot = in_depot;
	iself->fFlag = 0;
	iself->fSerialNo = 0;
	iself->fConvertValue = in_class->fDefaultConvertValue;
	iself->fEscapedIdent = slim_nil;
	TCSSParser_SetHTMLQuirksMode(iself, !(in_class->fFlag & SLIM_CSS_FLAG_STRICT));

	SLIM_CSS_NTFY(iself, SLIM_CSS_PARSER_OP_INITIALIZE, slim_nil, slim_nil);

	result = TCSSDict_Initialize(&iself->fDict, iself, TCSSParser_IsFS(iself));
	if (!result)
		return slim_false;

#ifdef SLIM_CONFIG_CSS_DEBUG
	iself->fDict.fPrintfProc = in_class->fPrintfProc;
#endif /* SLIM_CONFIG_CSS_DEBUG */

	return slim_true;
}

void
TCSSParser_Finalize(TCSSParser *iself)
{
	SLIM_ENTER(TCSSParser_Finalize);
	TCSSDict_Finalize(&iself->fDict);
	if (iself->fEscapedIdent) {
		TString_Unlock(iself->fEscapedIdent);
		TString_Delete(iself->fEscapedIdent);
	}
	SLIM_CSS_NTFY(iself, SLIM_CSS_PARSER_OP_FINALIZE, slim_nil, slim_nil);
}

slim_bool
TCSSParser_Restart(TCSSParser *iself)
{
	SLIM_ENTER(TCSSParser_Restart);

	iself->fConvertValue = iself->fClass->fDefaultConvertValue;
	if (iself->fEscapedIdent) {
		TString_Unlock(iself->fEscapedIdent);
		TString_Delete(iself->fEscapedIdent);
		iself->fEscapedIdent = slim_nil;
	}
	TCSSParser_ParseClearError(iself);
	iself->fBaseURL = slim_nil;
	iself->fSS.s = slim_nil;
	iself->fSS.len = 0;
	iself->fCharset = SLIM_CHARSET_US_ASCII;
	iself->fType = SLIM_CSS_STYLE_TYPE_DEFAULT;;
	iself->fSerialNo = iself->fCurSpecificity = iself->fCurPseudo = 0;

	SLIM_CSS_NTFY(iself, SLIM_CSS_PARSER_OP_RESTART, slim_nil, slim_nil);

	TCSSDict_Restart(&iself->fDict);
	return TCSSParser_AddBaseStyle(iself);
}

slim_bool 
CSSParser_SetDefaultStyleSheet(TCSSParserClass *in_class, slim_char* in_s, slim_int in_len)
{
	TString style;

	if (in_s == slim_nil) {
		style = slim_nil;
	} else {
		style = String_NewSS(in_s, in_len);
		if (style == slim_nil)
			return slim_false;
	}
	if (in_class->fDefaultStyleSheet)
		TString_Delete(in_class->fDefaultStyleSheet);
	in_class->fDefaultStyleSheet = style;
	return slim_true;
}

slim_bool 
CSSParser_SetUserStyleSheet(TCSSParserClass *in_class, slim_char* in_s, slim_int in_len)
{
	TString style;

	if (in_s == slim_nil) {
		style = slim_nil;
	} else {
		style = String_NewSS(in_s, in_len);
		if (style == slim_nil)
			return slim_false;
	}
	if (in_class->fUserStyleSheet)
		TString_Delete(in_class->fUserStyleSheet);
	in_class->fUserStyleSheet = style;
	return slim_true;
}

slim_int
CSSParser_MediaGroups(TCSSParserClass *in_class, slim_int in_media_types)
{
	slim_int media_groups;

	media_groups = SLIM_FLAG_NONE;
	if (in_media_types & SLIM_CSS_MT_ALL)
		media_groups |= CSSMediaTypeInfo_GetItem(SLIM_TKID_CSSMT_all)->fMediaGroups;
	if (in_media_types & SLIM_CSS_MT_AURAL)
		media_groups |= CSSMediaTypeInfo_GetItem(SLIM_TKID_CSSMT_aural)->fMediaGroups;
	if (in_media_types & SLIM_CSS_MT_BRAILLE)
		media_groups |= CSSMediaTypeInfo_GetItem(SLIM_TKID_CSSMT_braille)->fMediaGroups;
	if (in_media_types & SLIM_CSS_MT_EMBOSSED)
		media_groups |= CSSMediaTypeInfo_GetItem(SLIM_TKID_CSSMT_embossed)->fMediaGroups;
	if (in_media_types & SLIM_CSS_MT_HANDHELD)
		media_groups |= CSSMediaTypeInfo_GetItem(SLIM_TKID_CSSMT_handheld)->fMediaGroups;
	if (in_media_types & SLIM_CSS_MT_PRINT)
		media_groups |= CSSMediaTypeInfo_GetItem(SLIM_TKID_CSSMT_print)->fMediaGroups;
	if (in_media_types & SLIM_CSS_MT_PROJECTION)
		media_groups |= CSSMediaTypeInfo_GetItem(SLIM_TKID_CSSMT_projection)->fMediaGroups;
	if (in_media_types & SLIM_CSS_MT_SCREEN)
		media_groups |= CSSMediaTypeInfo_GetItem(SLIM_TKID_CSSMT_screen)->fMediaGroups;
	if (in_media_types & SLIM_CSS_MT_TTY)
		media_groups |= CSSMediaTypeInfo_GetItem(SLIM_TKID_CSSMT_tty)->fMediaGroups;
	if (in_media_types & SLIM_CSS_MT_TV)
		media_groups |= CSSMediaTypeInfo_GetItem(SLIM_TKID_CSSMT_tv)->fMediaGroups;
	return media_groups;
}

slim_bool
TCSSParser_CanAcceptMediaTypes(TCSSParser *iself, slim_int in_media_types)
{
	return ((TCSSParser_MediaTypes(iself) & in_media_types) ||
			(TCSSParser_MediaTypes(iself) & SLIM_CSS_MT_ALL) ||
			(in_media_types & SLIM_CSS_MT_ALL));
}

void
TCSSParser_Parse(TCSSParser *iself, TCSSParserCookie *in_cookie)
{
	SLIM_ENTER(TCSSParser_Parse);
	SLIM_CSS_NTFY(iself, SLIM_CSS_PARSER_OP_START_PARSING, &in_cookie->fStyleSheet, slim_nil);
	/* style sheet */
	iself->fBaseURL = in_cookie->fBaseURL;
	iself->fSS = in_cookie->fStyleSheet;
	iself->fCharset = in_cookie->fCharset;
	iself->fType = SLIM_CSS_STYLE_TYPE_AUTHOR;
	TCSSParser_ParseStyleSheet(iself, in_cookie);
	TCSSDict_DebugDump(&iself->fDict, slim_false);
	SLIM_CSS_NTFY(iself, SLIM_CSS_PARSER_OP_FINISH_PARSING, slim_nil, slim_nil);
}

void
TCSSParser_SetHTMLQuirksMode(TCSSParser *self, slim_bool in_quirks)
{
	if (in_quirks) {
		self->fFlag |= SLIM_CSS_PARSER_FLAG_HTMLQUIRKSMODE;
		self->fRecovery = self->fClass->fQuirksRecovery;
	} else {
		self->fFlag &= ~SLIM_CSS_PARSER_FLAG_HTMLQUIRKSMODE;
		self->fRecovery = self->fClass->fStandardsRecovery;
	}
}

slim_int
CSSParser_ReadInlineStyle(TPageDepot *in_depot, TNetDoc *in_netdoc, slim_pix in_outline_pix, slim_int in_csspid,
	TString *out_string, slim_int *out_len)
{
	TCSSParser *parser;
	TPageOutline *outline;
	slim_pix style_attr_pix;
	TURLString base_url;
	TOutlineItem_Element *outline_item;
	slim_int serial_no;
	slim_char *content_string;
	slim_bool ok;
	TString string;
	TCSSStyleCascadeResolver *resolver;
	TPageMaker *pmaker;
	slim_int len;

	parser = &in_depot->fCSSParser;
	resolver = &in_depot->fInlineStyleResolver;
	string = slim_nil;
	len = 0;
	if (in_depot->fInlineStyleCachingOutlinePix == in_outline_pix) {
		string = TCSSDict_MakePropValueString(&parser->fDict, resolver->fCascade, in_csspid, &len);
	} else {
		outline = TNetDoc_PageOutline(in_netdoc);
		base_url = TNetDoc_BaseURL(in_netdoc);
		pmaker = TBrowserPane_PageMaker(in_depot->fPane);

		TCSSStyleCascadeResolver_Finalize(resolver);

		serial_no = parser->fSerialNo;
		parser->fSerialNo = 0;
		TCSSDict_SetInlineStyle(&parser->fDict, slim_true);
		TCSSStyleCascadeResolver_Initialize(resolver, &parser->fDict, slim_true);
		in_depot->fInlineStyleCachingOutlinePix = in_outline_pix;

		outline_item = TPageOutline_LockItem(outline, in_outline_pix);
		content_string = TPageOutline_LockContentString(outline, 0);
		ok = TCSSParser_RegisterStyleAttr(parser, base_url, outline_item, content_string, outline_item->fAttrPix, &style_attr_pix);
		ok = ok && TCSSStyleCascadeResolver_OverWrite(resolver, style_attr_pix, SLIM_CSS_PSEUDO_NONE, -1, outline, in_outline_pix);
		TCSSDict_DeleteDecl(&parser->fDict, style_attr_pix);
		TPageOutline_UnlockContentString(outline);
		TPageOutline_UnlockItem(outline, in_outline_pix);
		if (ok) {
			string = TCSSDict_MakePropValueString(&parser->fDict, resolver->fCascade, in_csspid, &len);
		}

		TCSSDict_SetInlineStyle(&parser->fDict, slim_false);
		in_depot->fInlineStyleCachingSerialNo = parser->fSerialNo;
		parser->fSerialNo = serial_no;
	}
	if (string == slim_nil)
		return SLIM_E_NOMEM;
	*out_string = string;
	*out_len = len;
	return SLIM_E_OK;
}

/* debug */
#ifdef SLIM_CONFIG_CSS_DEBUG
void CSSParser_SetDebugProc(TCSSParserClass *in_class,
							void (*in_printf_proc)(char *in_format, ...),
							void (*in_notify_proc)(TCSSParser *iself, slim_int in_op, slim_opaque in_p1, slim_opaque in_p2))
{
	in_class->fPrintfProc = in_printf_proc;
	in_class->fNotifyProc = in_notify_proc;
}

void
TCSSParser_DebugDumpParsePos(TCSSParser *iself)
{
	slim_int i, len, slen;
	slim_char s[34];

	SLIM_ENTER(TCSSParser_DebugDumpParsePos);
	if (!iself->fSS.s)
		return;
	len = iself->fSS.len;
	slen = 0;
	s[slen++] = SLIM_C('\t');
	for (i=-15; i<15; i++) {
		if (i >= len)
			break;
		if (i == 0) {
			s[slen++] = SLIM_C('\'');
			s[slen++] = *(iself->fSS.s+i);
			s[slen++] = SLIM_C('\'');
		} else {
			s[slen++] = *(iself->fSS.s+i);
		}
	}
	s[slen] = 0;
	SLIM_CSS_DP(iself, ("%s", s));
}

void
TCSSParser_DebugDump(TCSSParser *iself, slim_char *syntax, slim_char *explanation)
{
	SLIM_ENTER(TCSSParser_DebugDumpSS);
	SLIM_CSS_DP(iself, ("GetToken TCSSParser_Parse%s(): %s", syntax, explanation));
}

void
TCSSParser_DebugDumpSS(TCSSParser *iself, slim_char *syntax, slim_char *explanation, slim_split_ss *ss)
{
	SLIM_ENTER(TCSSParser_DebugDumpSS);	
	if (ss) {
		SLIM_CSS_DP(iself, ("GetToken TCSSParser_Parse%s(): %s = %.*s", syntax, explanation, ss->len, ss->s));
	} else {
		SLIM_CSS_DP(iself, ("GetToken TCSSParser_Parse%s(): %s", syntax, explanation));
	}
}

void
TCSSParser_DebugDumpToken(TCSSParser *iself, slim_char *syntax, slim_char *explanation, slim_char *s)
{
	SLIM_ENTER(TCSSParser_DebugDumpToken);	
	if (s) {
		SLIM_CSS_DP(iself, ("GetToken TCSSParser_Parse%s(): %s = %s", syntax, explanation, s));
	} else {
		SLIM_CSS_DP(iself, ("GetToken TCSSParser_Parse%s(): %s = slim_nil", syntax, explanation));
	}
}
#endif /* SLIM_CONFIG_CSS_DEBUG */


/* for slim_www_read_css_color */
enum {
	SLIM_PARSE_LEX_COLOR_SHARP,
	SLIM_PARSE_LEX_COLOR_RGB,
	SLIM_PARSE_LEX_COLOR_RGBA,
	SLIM_PARSE_LEX_COLOR_HSL,
	SLIM_PARSE_LEX_COLOR_HSLA,
	SLIM_PARSE_LEX_COLOR_PARENTHESIS_OPEN,
	SLIM_PARSE_LEX_COLOR_PARENTHESIS_CLOSE,
	SLIM_PARSE_LEX_COLOR_COMMA,
	SLIM_PARSE_LEX_COLOR_MINUS,
	SLIM_PARSE_LEX_COLOR_NUM,
	SLIM_PARSE_LEX_COLOR_HEX_DIGIT,
	SLIM_PARSE_LEX_COLOR_STRING,
	SLIM_PARSE_LEX_COLOR_TRANSPARENT
};


/* for slim_www_read_css_color */
static slim_int
slim_www_lex_css_color_value(slim_split_ss *inout_ss)
{
	slim_char *head;

	slim_ss_zapwhite(&inout_ss[0].s, &inout_ss[0].len);

	if (inout_ss[0].len >= 4) {
		if (slim_ss_streq_ss(inout_ss[0].s, 4, SLIM_T("rgba"), 4)) {
			inout_ss[1].s = inout_ss[0].s;
			inout_ss[1].len = 4;
			inout_ss[0].s += 4;
			inout_ss[0].len -= 4;
			return SLIM_PARSE_LEX_COLOR_RGBA;
		}
		if (slim_ss_streq_ss(inout_ss[0].s, 4, SLIM_T("hsla"), 4)) {
			inout_ss[1].s = inout_ss[0].s;
			inout_ss[1].len = 4;
			inout_ss[0].s += 4;
			inout_ss[0].len -= 4;
			return SLIM_PARSE_LEX_COLOR_HSLA;
		}
	}
	if (inout_ss[0].len >= 3) {
		if (slim_ss_streq_ss(inout_ss[0].s, 3, SLIM_T("rgb"), 3)) {
			inout_ss[1].s = inout_ss[0].s;
			inout_ss[1].len = 3;
			inout_ss[0].s += 3;
			inout_ss[0].len -= 3;
			return SLIM_PARSE_LEX_COLOR_RGB;
		}
		if (slim_ss_streq_ss(inout_ss[0].s, 3, SLIM_T("hsl"), 3)) {
			inout_ss[1].s = inout_ss[0].s;
			inout_ss[1].len = 3;
			inout_ss[0].s += 3;
			inout_ss[0].len -= 3;
			return SLIM_PARSE_LEX_COLOR_HSL;
		}
	}

	if (slim_isdigit(*inout_ss[0].s)) {
		slim_splbefore_span_ctype_proc(inout_ss, slim_isdigit);
		return SLIM_PARSE_LEX_COLOR_NUM;
	}

	if (inout_ss[0].len >= 1) {
		head = inout_ss[0].s;
		if (*head == SLIM_C('(') || *head == SLIM_C(')') || *head == SLIM_C(',') || *head == SLIM_C('#') || *head == SLIM_C('-') || slim_isxdigit(*head)) {
			inout_ss[1].s = inout_ss[0].s;
			inout_ss[1].len = 1;
			inout_ss[0].s++;
			inout_ss[0].len--;
			if (*head == SLIM_C('(')) {
				return SLIM_PARSE_LEX_COLOR_PARENTHESIS_OPEN;
			} else if (*head == SLIM_C(')')) {
				return SLIM_PARSE_LEX_COLOR_PARENTHESIS_CLOSE;
			} else if (*head == SLIM_C(',')) {
				return SLIM_PARSE_LEX_COLOR_COMMA;
			} else if (*head == SLIM_C('#')) {
				return SLIM_PARSE_LEX_COLOR_SHARP;
			} else if (*head == SLIM_C('-')) {
				return SLIM_PARSE_LEX_COLOR_MINUS;
			} else if (slim_isxdigit(*head)) {
				return SLIM_PARSE_LEX_COLOR_HEX_DIGIT;
			} else {
				SLIM_ASSERT(slim_false);
			}
		}
	}

	if (slim_isdigit(*inout_ss[0].s)) {
		slim_splbefore_span_ctype_proc(inout_ss, slim_isdigit);
		return SLIM_PARSE_LEX_COLOR_NUM;
	}

	if (inout_ss[0].len >= SLIM_TKLEN_CSSSV_transparent) {
		if (slim_ss_istreq_ss(inout_ss[0].s, SLIM_TKLEN_CSSSV_transparent, SLIM_TKNAM_CSSSV_transparent, SLIM_TKLEN_CSSSV_transparent)) {
			inout_ss[1].s = inout_ss[0].s;
			inout_ss[1].len = SLIM_TKLEN_CSSSV_transparent;
			inout_ss[0].s += SLIM_TKLEN_CSSSV_transparent;
			inout_ss[0].len -= SLIM_TKLEN_CSSSV_transparent;
			return SLIM_PARSE_LEX_COLOR_TRANSPARENT;
		}
	}

	return SLIM_PARSE_LEX_COLOR_STRING;
}


/* for slim_www_read_css_color */
static slim_bool
slim_www_parse_css_color_hex_digit(slim_split_ss *inout_ss, TColor *out_color)
{
	slim_int r, g, b;
	slim_int num;
	slim_int length;

	if (inout_ss[0].len < 3) {
		return slim_false;
	}

	length = inout_ss[0].len;
	num = slim_ss_strtoi(inout_ss[0].s, inout_ss[0].len, &inout_ss[1].s, &inout_ss[0].len, 16);
	if (length == 3) {
		/* each byte is doubled  #abc -> #aabbcc */
		if (num < 0 || num > 0xfff) {
			return slim_false;
		}
		r = ((num & 0xf00) >> 4) | ((num & 0xf00) >> 8);
		g = (num & 0xf0) | ((num & 0xf0) >> 4);
		b = (num & 0xf) | ((num & 0xf) << 4);
	} else if (length == 6) {
		/* treat as 6 hex characters */
		if (num < 0 || num > 0xffffff) {
			return slim_false;
		}
		r = (num >> 16) & 0xff;
		g = (num >> 8) & 0xff;
		b = (num) & 0xff;
	} else {
		return slim_false;
	}
	*out_color = SLIM_COLOR_RGB(r, g, b);
	return slim_true;
}

static slim_bool
slim_www_parse_css_color_integer(slim_split_ss *inout_ss, slim_int *out_value)
{
	slim_char *s;
	slim_int slen, old_len;

	s = inout_ss[0].s;
	slen = inout_ss[0].len;
	SLIM_SPLIT_SS_SET(inout_ss[1], s, 0);

	old_len = slen;
	*out_value = slim_ss_atoi(s, slen, &s, &slen);
	if (slen == old_len) {
		return slim_false;
	}

	if (*out_value < 0) {
		*out_value = 0;
	} else if (*out_value > 255) {
		*out_value = 255;
	}
	inout_ss[1].len = inout_ss[0].len - slen;
	SLIM_SPLIT_SS_SET(inout_ss[0], s, slen);
	return slim_true;
}

static slim_bool
slim_www_parse_css_color_percentage(slim_split_ss *inout_ss, slim_int *out_value)
{
	slim_char *s;
	slim_int i, f, slen, old_len, permillage;
	slim_bool positive;

	s = inout_ss[0].s;
	slen = inout_ss[0].len;
	SLIM_SPLIT_SS_SET(inout_ss[1], s, 0);
	slim_ss_skipwhite(&s, &slen);

	positive = slim_true;
	if (slen >= 1 && *s == SLIM_C('-')) {
		positive = slim_false;
		SLIM_SS_INC(s, slen);
		if (slen < 1 || (!slim_isdigit(*s) && *s != SLIM_C('.'))) {
			return slim_false;
		}
	}

	old_len = slen;
	i = slim_ss_atoi(s, slen, &s, &slen);
	if (slen == old_len && *s != SLIM_C('.')) {
		return slim_false;
	}
	permillage = i * 10;

	if (slen >= 1 && *s == SLIM_C('.')) {
		SLIM_SS_INC(s, slen);
		if (slen < 1) {
			return slim_false;
		}
		f = slim_ctoi(*s);
		if (f < 0 || f > 9) {
			return slim_false;
		}
		permillage += f;
		while (slen >= 1 && slim_isdigit(*s)) {
			SLIM_SS_INC(s, slen);
		}
	}

	if (slen < 1 || *s != SLIM_C('%')) {
		return slim_false;
	}
	SLIM_SS_INC(s, slen);

	if (!positive) {
		*out_value = 0;
	} else if (permillage > 1000) {
		*out_value = 255;
	} else {
		*out_value = permillage * 255 / 1000;
	}
	inout_ss[1].len = inout_ss[0].len - slen;
	SLIM_SPLIT_SS_SET(inout_ss[0], s, slen);
	return slim_true;
}

static slim_bool
slim_www_parse_css_color_alpha(slim_split_ss *inout_ss, slim_int *out_alpha)
{
	slim_char *s;
	slim_int i, f, slen, old_len, permillage, denom = 1000;
	slim_bool positive;

	s = inout_ss[0].s;
	slen = inout_ss[0].len;
	SLIM_SPLIT_SS_SET(inout_ss[1], s, 0);
	slim_ss_skipwhite(&s, &slen);

	positive = slim_true;
	if (slen >= 1 && *s == SLIM_C('-')) {
		positive = slim_false;
		SLIM_SS_INC(s, slen);
		if (slen < 1 || (!slim_isdigit(*s) && *s != SLIM_C('.'))) {
			return slim_false;
		}
	}

	old_len = slen;
	i = slim_ss_atoi(s, slen, &s, &slen);
	if (slen == old_len && *s != SLIM_C('.')) {
		return slim_false;
	}
	permillage = i * denom;

	if (slen >= 1 && *s == SLIM_C('.')) {
		SLIM_SS_INC(s, slen);
		if (slen < 1) {
			return slim_false;
		}
		f = slim_ctoi(*s);
		if (f < 0 || f > 9) {
			return slim_false;
		}
		do {
			denom /= 10;
			permillage += f * denom;
			SLIM_SS_INC(s, slen);
			if (slen < 1) {
				return slim_false;
			}
			f = slim_ctoi(*s);
			if (f < 0 || f > 9) {
				break;
			}
		} while (denom > 1);
		while (slen >= 1 && slim_isdigit(*s)) {
			SLIM_SS_INC(s, slen);
		}
	}

	if (!positive) {
		*out_alpha = SLIM_COLOR_ALPHA_TRANSPARENT;
	} else if (permillage > 1000) {
		*out_alpha = SLIM_COLOR_ALPHA_OPAQUE;
	} else {
		*out_alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(permillage * 255 / 1000);
	}
	inout_ss[1].len = inout_ss[0].len - slen;
	SLIM_SPLIT_SS_SET(inout_ss[0], s, slen);
	return slim_true;
}

/* for slim_www_read_css_color */
static slim_bool
slim_www_parse_css_color_RGBX(slim_split_ss *inout_ss, slim_int *out_r, slim_int *out_g, slim_int *out_b)
{
	slim_int type;
	slim_bool percentage;

	percentage = slim_www_parse_css_color_percentage(inout_ss, out_r);
	if (!percentage) {
		if (!slim_www_parse_css_color_integer(inout_ss, out_r)) {
			return slim_false;
		}
	}

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_COMMA) {
		return slim_false;
	}

	if (percentage) {
		if (!slim_www_parse_css_color_percentage(inout_ss, out_g)) {
			return slim_false;
		}
	} else {
		if (!slim_www_parse_css_color_integer(inout_ss, out_g)) {
			return slim_false;
		}
	}

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_COMMA) {
		return slim_false;
	}

	if (percentage) {
		if (!slim_www_parse_css_color_percentage(inout_ss, out_b)) {
			return slim_false;
		}
	} else {
		if (!slim_www_parse_css_color_integer(inout_ss, out_b)) {
			return slim_false;
		}
	}

	return slim_true;
}

static slim_bool
slim_www_parse_css_color_RGB(slim_split_ss *inout_ss, TColor *out_color)
{
	slim_int type, r, g, b;

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_PARENTHESIS_OPEN) {
		return slim_false;
	}

	if (!slim_www_parse_css_color_RGBX(inout_ss, &r, &g, &b)) {
		return slim_false;
	}

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_PARENTHESIS_CLOSE) {
		return slim_false;
	}

	*out_color = SLIM_COLOR_RGB(r, g, b);

	return slim_true;
}

static slim_bool
slim_www_parse_css_color_RGBA(slim_split_ss *inout_ss, TColor *out_color)
{
	slim_int type, r, g, b, a;

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_PARENTHESIS_OPEN) {
		return slim_false;
	}

	if (!slim_www_parse_css_color_RGBX(inout_ss, &r, &g, &b)) {
		return slim_false;
	}

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_COMMA) {
		return slim_false;
	}

	if (!slim_www_parse_css_color_alpha(inout_ss, &a)) {
		return slim_false;
	}

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_PARENTHESIS_CLOSE) {
		return slim_false;
	}

	*out_color = SLIM_COLOR_ARGB(a, r, g, b);

	return slim_true;
}

/*
  see section 4.2.4 of the CSS3COLOR specification (http://www.w3.org/TR/css3-color/)
*/
static TColor
Color_HueToRGB(slim_int in_m1, slim_int in_m2, slim_int in_h)
{
	slim_int h = in_h;

	if (h < 0) {
		h = h + 360;
	}
	if (h > 360) {
		h = h - 360;
	}
	if (h < 60) {
		return in_m1 + (in_m2 - in_m1) * h / 60;
	}
	if (h < 180) {
		return in_m2;
	}
	if (h < 240) {
		return in_m1 + (in_m2 - in_m1) * (240 - h) / 60;
	}
	return in_m1;
}

/*
  see section 4.2.4 of the CSS3COLOR specification (http://www.w3.org/TR/css3-color/)
*/
static TColor
Color_FromHSL(slim_int in_h, slim_int in_s, slim_int in_l)
{
	TColor r, g, b;
	slim_int m1, m2;

	if (in_l < 128) {
		m2 = in_l * (in_s + 255) / 255;
	} else {
		m2 = in_l + in_s - in_l * in_s / 255;
	}
	m1 = in_l * 2 - m2;
	r = Color_HueToRGB(m1, m2, in_h + 120);
	g = Color_HueToRGB(m1, m2, in_h);
	b = Color_HueToRGB(m1, m2, in_h - 120);
	return SLIM_COLOR_RGB(r, g, b);
}

static slim_bool
slim_www_parse_css_color_HSLX(slim_split_ss *inout_ss, slim_int *out_h, slim_int *out_s, slim_int *out_l)
{
	slim_int type, h;

	SLIM_SPLIT_SS_SET(inout_ss[1], inout_ss[0].s, inout_ss[0].len);
	h = slim_ss_atoi(inout_ss[1].s, inout_ss[1].len, &inout_ss[0].s, &inout_ss[0].len);
	if (inout_ss[1].len == inout_ss[0].len) {
		return slim_false;
	}
	if (h >= 0) {
		h = h % 360;
	} else {
		h = 360 - ((-h) % 360);
	}
	*out_h = h;

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_COMMA) {
		return slim_false;
	}

	if (!slim_www_parse_css_color_percentage(inout_ss, out_s)) {
		return slim_false;
	}

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_COMMA) {
		return slim_false;
	}

	if (!slim_www_parse_css_color_percentage(inout_ss, out_l)) {
		return slim_false;
	}

	return slim_true;
}

static slim_bool
slim_www_parse_css_color_HSL(slim_split_ss *inout_ss, TColor *out_color)
{
	slim_int type, h, s, l;

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_PARENTHESIS_OPEN) {
		return slim_false;
	}

	if (!slim_www_parse_css_color_HSLX(inout_ss, &h, &s, &l)) {
		return slim_false;
	}

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_PARENTHESIS_CLOSE) {
		return slim_false;
	}

	*out_color = Color_FromHSL(h, s, l);

	return slim_true;
}

static slim_bool
slim_www_parse_css_color_HSLA(slim_split_ss *inout_ss, TColor *out_color)
{
	slim_int type, h, s, l, a;

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_PARENTHESIS_OPEN) {
		return slim_false;
	}

	if (!slim_www_parse_css_color_HSLX(inout_ss, &h, &s, &l)) {
		return slim_false;
	}

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_COMMA) {
		return slim_false;
	}

	if (!slim_www_parse_css_color_alpha(inout_ss, &a)) {
		return slim_false;
	}

	type = slim_www_lex_css_color_value(inout_ss);
	if (type != SLIM_PARSE_LEX_COLOR_PARENTHESIS_CLOSE) {
		return slim_false;
	}

	*out_color = (a << 24) | (0x00ffffff & Color_FromHSL(h, s, l));

	return slim_true;
}


/* for slim_www_read_css_color */
static slim_bool
slim_www_read_css_color_name(slim_char *in_s, slim_int in_len, TColor *out_color)
{
	THTMLColorInfo *color_info;
	color_info = HTMLColorInfo_FindSS(in_s, in_len);
	if (!color_info) {
		return slim_false;
	}
	*out_color = color_info->fColor;
	return slim_true;
}


/*
  see section 4.3.6 of the CSS2 specification (http://www.w3.org/TR/REC-CSS2/)

  accebtable types:
    #rrggbb
    #rgb
    rgb(0-255, 0-255, 0-255)
    rgb(0.0%-100.0%, 0.0%-100.0%, 0.0%-100.0%)
    keyword color names
 */
slim_bool
slim_www_read_css_color(slim_char *in_s, slim_int in_len, TColor *out_color)
{
	slim_split_ss ss[2];
	slim_int type;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	type = slim_www_lex_css_color_value(ss);
	if (type == SLIM_PARSE_LEX_COLOR_SHARP) {
		return slim_www_parse_css_color_hex_digit(ss, out_color);
	} else if (type == SLIM_PARSE_LEX_COLOR_RGB) {
		return slim_www_parse_css_color_RGB(ss, out_color);
	} else {
		return slim_www_read_css_color_name(in_s, in_len, out_color);
	}
	SLIM_ASSERT(slim_false);
}

/*
  see section 4.1, 4.2, 4.3 of the CSS3COLOR specification (http://www.w3.org/TR/css3-color/)

  accebtable types:
    #rrggbb
    #rgb
    rgb(0-255, 0-255, 0-255)
    rgb(0.0%-100.0%, 0.0%-100.0%, 0.0%-100.0%)
    rgba(0-255, 0-255, 0-255, 0.0-1.0)
    rgba(0.0%-100.0%, 0.0%-100.0%, 0.0%-100.0%, 0.0-1.0)
    hsl(0-360, 0.0%-100.0%, 0.0%-100.0%)
    hsla(0-360, 0.0%-100.0%, 0.0%-100.0%, 0.0-1.0)
    HTML4 color keywords
    SVG color keywords
    'transparent' color keyword
*/
slim_bool
slim_www_read_css3_color(slim_char *in_s, slim_int in_len, TColor *out_color)
{
	slim_split_ss ss[2];
	slim_int type;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	type = slim_www_lex_css_color_value(ss);
	switch (type) {
	case SLIM_PARSE_LEX_COLOR_SHARP:
		return slim_www_parse_css_color_hex_digit(ss, out_color);
	case SLIM_PARSE_LEX_COLOR_RGB:
		return slim_www_parse_css_color_RGB(ss, out_color);
	case SLIM_PARSE_LEX_COLOR_RGBA:
		return slim_www_parse_css_color_RGBA(ss, out_color);
	case SLIM_PARSE_LEX_COLOR_HSL:
		return slim_www_parse_css_color_HSL(ss, out_color);
	case SLIM_PARSE_LEX_COLOR_HSLA:
		return slim_www_parse_css_color_HSLA(ss, out_color);
	case SLIM_PARSE_LEX_COLOR_TRANSPARENT:
		*out_color = SLIM_COLOR_TRANSPARENT;
		return slim_true;
	default:
		return slim_www_read_css_color_name(in_s, in_len, out_color);
	}
	SLIM_ASSERT(slim_false);
}
