/*
	slim_css_propval.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/cssp.h>
#include <slim/private/token/cssdm.h>

/* function */
#define TCSSParser_TokenInherit(iself)	\
	TCSSParser_TokenSpecifiedSymVal(iself, slim_nil, 0, SLIM_TKID_CSSSV_inherit)

#define TCSSParser_TokenInheritAndSet(iself, value, prop)	\
	TCSSParser_TokenSpecifiedSymVal(iself, value, prop, SLIM_TKID_CSSSV_inherit)

static slim_bool
TCSSParser_ParseBackgroundPositionCommon(TCSSParser *iself, TCSSRuleValue *out_value)
{
	TStyleTuple_Scalar scalar;
	TStyleTuple_ScalarPair *pair = &out_value->fTuple.uScalarPair;
	TCSSSymValInfo *sym_info1, *sym_info2;
	slim_char *sym_name1, *sym_name2;
	slim_int num_int;
	slim_decimal_fixed_point num_fp;
	slim_split_ss ss1, ss2;
	slim_int num_type, dim, sym_id1, sym_id2, x, y;
	slim_bool val1_is_len, val2_is_len, val_pair;

	/*
	     [ [ <percentage> | <length> | left | center | right ] [ <percentage> | <length> | top | center | bottom ]? ]
	   | [ [ left | center | right ] || [ top | center | bottom ] ]
	   | inherit
	 */
	sym_info1 = sym_info2 = slim_nil;
	sym_id1 = sym_id2 = -1;
	sym_name1 = sym_name2 = slim_nil;
	x = y = 0;

	ss1 = iself->fSS;
	val1_is_len = TCSSParser_TokenDimNumPct(iself, &num_type, &num_int, &num_fp, &dim);
	if (val1_is_len) {
		switch (num_type) {
		case SLIM_CSS_VALUE_TYPE_LENGTH:
		case SLIM_CSS_VALUE_TYPE_PERCENTAGE:
			break;
		case SLIM_CSS_VALUE_TYPE_INTEGER:
		case SLIM_CSS_VALUE_TYPE_NUMBER:
			if ((iself->fRecovery & SLIM_CSS_RECOVERY_NOUNIT) || num_fp == 0) {
				/* take it for length px */
				num_type = SLIM_CSS_VALUE_TYPE_LENGTH;
				dim = SLIM_TKID_CSSDM_px;
				break;
			}
			/* fall through */
		default:
			iself->fSS = ss1;
			return slim_false;
		}
		/* set x value */
		CSSParser_ConvertCSSValueToStyleTuple(num_type, dim, num_int, num_fp, &scalar);
		pair->fFlagX = (slim_short)(scalar.fFlag & SLIM_STYLE_UNITMASK);
		if (scalar.fType == SLIM_STYLE_TUPLE_INTEGER) {
			pair->fX.uInteger = scalar.u.Integer;
		} else {
			pair->fX.uFloat = scalar.u.Float;
			pair->fFlagX |= SLIM_STYLE_SCALARPAIR_FLOAT;
		}
	} else {
		sym_info1 = TCSSParser_TokenSymValInfo(iself);
		if (sym_info1 == slim_nil) {
			/* invalid identifier value, skip it */
			iself->fSS = ss1;
			return slim_false;
		} else {
			sym_id1 = sym_info1->fBase.fID;
			sym_name1 = CSSSymValInfo_GetItemName(sym_id1);
			if (!TCSSPropID_CanAcceptSymbolValue(SLIM_TKID_CSSP_background_position, sym_id1)) {
				/* invalid identifier value, skip it */
				iself->fSS = ss1;
				return slim_false;
			}
		}
	}
	TCSSParser_TokenSkipSpaces(iself);

	val_pair = slim_true;
	ss2 = iself->fSS;
	val2_is_len = TCSSParser_TokenDimNumPct(iself, &num_type, &num_int, &num_fp, &dim);
	if (val2_is_len) {
		switch (num_type) {
		case SLIM_CSS_VALUE_TYPE_LENGTH:
		case SLIM_CSS_VALUE_TYPE_PERCENTAGE:
			break;
		case SLIM_CSS_VALUE_TYPE_INTEGER:
		case SLIM_CSS_VALUE_TYPE_NUMBER:
			if ((iself->fRecovery & SLIM_CSS_RECOVERY_NOUNIT) || num_fp == 0) {
				/* take it for length px */
				num_type = SLIM_CSS_VALUE_TYPE_LENGTH;
				dim = SLIM_TKID_CSSDM_px;
				break;
			}
			/* fall through */
		default:
			iself->fSS = ss2;
			return slim_false;
		}
		/* set y value */
		CSSParser_ConvertCSSValueToStyleTuple(num_type, dim, num_int, num_fp, &scalar);
		pair->fFlagY = (slim_short)(scalar.fFlag & SLIM_STYLE_UNITMASK);
		if (scalar.fType == SLIM_STYLE_TUPLE_INTEGER) {
			pair->fY.uInteger = scalar.u.Integer;
		} else {
			pair->fY.uFloat = scalar.u.Float;
			pair->fFlagY |= SLIM_STYLE_SCALARPAIR_FLOAT;
		}
	} else {
		sym_info2 = slim_nil;
		sym_id2 = -1;
		sym_name2 = slim_nil;
		y = 0;
		sym_info2 = TCSSParser_TokenSymValInfo(iself);
		if (sym_info2 == slim_nil) {
			/* this is not background position */
			val_pair = slim_false;
			iself->fSS = ss2;
		} else {
			sym_id2 = sym_info2->fBase.fID;
			sym_name2 = CSSSymValInfo_GetItemName(sym_id2);
			if (!TCSSPropID_CanAcceptSymbolValue(SLIM_TKID_CSSP_background_position, sym_id2)) {
				/* if this is not background position token, treat as no token */
				sym_info2 = slim_nil;
				val_pair = slim_false;
				iself->fSS = ss2;
			}
		}
	}
	if (iself->fSS.s != ss2.s)
		TCSSParser_TokenSkipSpaces(iself);

	if (!val_pair && val1_is_len) {
		/* single length, y is 50 % */
		pair->fFlagY = SLIM_STYLE_UNIT_PERCENT|SLIM_STYLE_SCALARPAIR_FLOAT;
		pair->fY.uFloat = SLIM_DECIMAL_FIXED_POINT(50, 1);
		return slim_true;
	}
	if (val_pair && (val1_is_len || val2_is_len)) {
		if (!val1_is_len) {
			switch (sym_id1) {
			case SLIM_TKID_CSSSV_left:
				x = 0; break;
			case SLIM_TKID_CSSSV_center:
				x = 50; break;
			case SLIM_TKID_CSSSV_right:
				x = 100; break;
			default:
				iself->fSS = ss1;
				return slim_false;
			}
			pair->fFlagX = SLIM_STYLE_UNIT_PERCENT|SLIM_STYLE_SCALARPAIR_FLOAT;
			pair->fX.uFloat = SLIM_DECIMAL_FIXED_POINT(x, 1);
		} else if (!val2_is_len) {
			switch (sym_id2) {
			case SLIM_TKID_CSSSV_top:
				y = 0; break;
			case SLIM_TKID_CSSSV_center:
				y = 50; break;
			case SLIM_TKID_CSSSV_bottom:
				y = 100; break;
			default:
				iself->fSS = ss1;
				return slim_false;
			}
			pair->fFlagY = SLIM_STYLE_UNIT_PERCENT|SLIM_STYLE_SCALARPAIR_FLOAT;
			pair->fY.uFloat = SLIM_DECIMAL_FIXED_POINT(y, 1);
		}
		return slim_true;
	}

	/* sort token alphabetical (nil, bottom, center, left, right, top) order */
	if ((sym_info2 == slim_nil) ||
		((sym_info1 != slim_nil) && (sym_name1[0] > sym_name2[0]))) {
		slim_int temp;
		TCSSSymValInfo *temp_info;
		temp = sym_id1;
		temp_info = sym_info1;
		sym_id1 = sym_id2;
		sym_info1 = sym_info2;
		sym_id2 = temp;
		sym_info2 = temp_info;
	}
	if (sym_info1 == slim_nil)
		sym_id1 = SLIM_TKID_CSSSV_center;
	switch (sym_id1) {
	case SLIM_TKID_CSSSV_center:
		switch (sym_id2) {
		case SLIM_TKID_CSSSV_top:
			x = 50; y = 0; break;
		case SLIM_TKID_CSSSV_left:
			x = 0; y = 50; break;
		case SLIM_TKID_CSSSV_center:
			x = y = 50; break;
		case SLIM_TKID_CSSSV_right:
			x = 100; y = 50; break;
		case SLIM_TKID_CSSSV_bottom:
			x = 50; y = 100; break;
		default:
			/* unknown, do nothing */
			break;
		}
		break;
	case SLIM_TKID_CSSSV_bottom:
		switch (sym_id2) {
		case SLIM_TKID_CSSSV_left:
			x = 0; y = 100; break;
		case SLIM_TKID_CSSSV_center:
			x = 50; y = 100; break;
		case SLIM_TKID_CSSSV_right:
			x = y = 100; break;
		default:
			/* unknown, do nothing */
			break;
		}
		break;
	case SLIM_TKID_CSSSV_left:
		switch (sym_id2) {
		case SLIM_TKID_CSSSV_top:
			x = y = 0; break;
		default:
			/* unknown, do nothing */
			break;
		}
		break;
	case SLIM_TKID_CSSSV_right:
		switch (sym_id2) {
		case SLIM_TKID_CSSSV_top:
			x = 100; y = 0; break;
		default:
			/* unknown, do nothing */
			break;
		}
		break;
	default:
		/* invalid identifier value, skip it */
		iself->fSS = ss1;
		return slim_false;
	}
	/* dim % */
	pair->fFlagX = pair->fFlagY = SLIM_STYLE_UNIT_PERCENT|SLIM_STYLE_SCALARPAIR_FLOAT;
	pair->fX.uFloat = SLIM_DECIMAL_FIXED_POINT(x, 1);
	pair->fY.uFloat = SLIM_DECIMAL_FIXED_POINT(y, 1);

	return slim_true;
}

static slim_bool
TCSSParser_AllocDecl(TCSSParser *iself, TCSSRuleDecl *in_decl, TCSSRuleValue *in_value,
					 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSDict *dict;
	TCSSPropInfo *new_prop;
	slim_bool important;
	slim_pix decl_pix, value_pix, cur_pix, prev_pix;
	TCSSRuleDecl *new_decl, *prev_decl;
	TCSSRuleValue *new_value;
	slim_int hash;

	SLIM_ENTER(TCSSParser_AllocDecl);

	if (in_decl->fPropId->fStyleName == SLIM_STYLE_NAME_ANON){
		/* this property does not have its implementation */
		SLIM_CSS_DP(iself, ("Property %s is not supported yet", CSSPropInfo_GetItemName(in_decl->fPropId->fBase.fID)));
		return slim_false;
	}

	/* initialize */
	in_decl->fSpecificity |= iself->fCurSpecificity;
	SLIM_ASSERT_TYPE(in_value->fTuple.uScalar.fName, slim_byte);
	in_value->fTuple.uScalar.fName = (slim_byte)in_decl->fPropId->fStyleName;
	
	/* value check callback, if slim_false is returned, skip this declaration */
	if (iself->fClass->fValueCheckProc)
		if (!iself->fClass->fValueCheckProc(&iself->fDict, in_decl, in_value))
			return slim_true;
	
	/* check decl of same property, !importatnt value is stronger */
	dict = &iself->fDict;
	new_prop = in_decl->fPropId;
	important = TCSSRuleDecl_IsImportant(in_decl);
	
	cur_pix = *inout_first_decl_pix;
	prev_pix = slim_pix_nil;
	while (cur_pix) {
		TCSSRuleDecl *cur_p, *prev_p;
		cur_p = TCSSDict_LocateItem(dict, cur_pix);
		if (cur_p->fPropId == new_prop) {
			/* same property (fImpInh and fType are placed at same position in each union element) */
			if (important || !TCSSRuleDecl_IsImportant(cur_p)) {	/* new decl is important or new decl is not */
				/* delete old decl */
				if (prev_pix) {
					prev_p = TCSSDict_LocateItem(dict, prev_pix);
					prev_p->fNextDecl = cur_p->fNextDecl;
					TCSSDict_UnlocateItem(dict, prev_pix);
				} else {
					/* cur_pix == *inout_first_decl_pix */
					*inout_first_decl_pix = cur_p->fNextDecl;
				}
				cur_p->fNextDecl = slim_pix_nil;
				if (*inout_last_decl_pix == cur_pix)
					*inout_last_decl_pix = prev_pix;
				if ((iself->fClass->fFlag & SLIM_CSS_FLAG_DONOT_SHARE_RULE_VALUE) && !TCSSRuleDecl_IsShorthandDefault(cur_p))
					TCSSDict_DeleteValue(dict, cur_p->fValue);
				TCSSDict_UnlocateItem(dict, cur_pix);
				TCSSDict_DeleteDecl(dict, cur_pix);
				goto alloc_decl;
			} else {
				/* do nothing */
				TCSSDict_UnlocateItem(dict, cur_pix);
				return slim_true;
			}
		}
		prev_pix = cur_pix;
		cur_pix = cur_p->fNextDecl;
		TCSSDict_UnlocateItem(dict, prev_pix);
	}
	/* there isn't same propety, alloc new decl and chain new decl to inout_last_decl_pix */
 alloc_decl:
	/* alloc new decl */
	decl_pix = TCSSDict_NewDecl(dict, in_decl);
	if (!decl_pix) {
		TCSSParser_SetParseError(iself, SLIM_T("AllocDecl"), SLIM_T("no memory"));
		return slim_false;
	}
	value_pix = slim_pix_nil;
	if (!TCSSRuleDecl_IsShorthandDefault(in_decl)) {
#ifdef SLIM_CONFIG_CSS_KEEP_HASH
#ifdef SLIM_CONFIG_CSS_DEBUG
		SLIM_ASSERT(!in_value->fHasValidHash);
		in_value->fHasValidHash = slim_true;
#endif
		in_value->fHashValue = slim_ss_hash((slim_char*)&in_value->fTuple, TCSSRuleValue_TupleSize(in_value));
#endif
		value_pix = TCSSHash_Find(&dict->fValueHash, in_value, &hash);
		if (!value_pix) {
			value_pix = TCSSDict_NewValue(dict, in_value);
			if (!value_pix) {
				TCSSParser_SetParseError(iself, SLIM_T("AllocDecl"), SLIM_T("no memory"));
				TCSSDict_Remove(dict, decl_pix);
				return slim_false;
			}
			new_value = TCSSDict_LocateItem(dict, value_pix);
			/* set value before insert hash, not to overwrite hash next */
			TCSSDict_SetValue(dict, value_pix, in_value);
			new_value->fHashNext = slim_nil;
			new_value->fCounter = 1;
			if (!(iself->fClass->fFlag & SLIM_CSS_FLAG_DONOT_SHARE_RULE_VALUE))
				TCSSHash_Insert(&dict->fValueHash, value_pix, new_value, hash);
			TCSSDict_UnlocateItem(dict, value_pix);
		} else {
			new_value = TCSSDict_LocateItem(dict, value_pix);
			new_value->fCounter++;
			TCSSDict_UnlocateItem(dict, value_pix);
		}
	}
	/* chain new decl to inout_last_decl_pix */
	new_decl = TCSSDict_LocateItem(dict, decl_pix);
	TCSSDict_SetDecl(dict, decl_pix, in_decl);
	new_decl->fSerialNo = (slim_short)SLIM_MIN(SLIM_SHORT_MAX, iself->fSerialNo);
	iself->fSerialNo++;
	if (!TCSSRuleDecl_IsShorthandDefault(in_decl))
		new_decl->fValue = value_pix;
	TCSSDict_UnlocateItem(dict, decl_pix);
	if (*inout_last_decl_pix != slim_pix_nil) {
		prev_decl = TCSSDict_LocateItem(dict, *inout_last_decl_pix);
		prev_decl->fNextDecl = decl_pix;
		TCSSDict_UnlocateItem(dict, *inout_last_decl_pix);
	}
	*inout_last_decl_pix = decl_pix;
	if (*inout_first_decl_pix == slim_pix_nil)
		*inout_first_decl_pix = decl_pix;
	return slim_true;
}

static slim_bool
TCSSParser_ParseFontFamilyCommon(TCSSParser *iself,	TCSSRuleValue *inout_value)
{
	slim_split_ss ss;
	slim_int c;
	TStyleTuple_Pointer *pointer = &inout_value->fTuple.uPointer;

	TCSSParser_StartSS(iself, &ss);
	while (TCSSParser_TokenContinueChar(iself, c) && !slim_iscss_propval_delim(c))
		TCSSParser_Shift1(iself);
	TCSSParser_EndSS(iself, &ss);
	if (ss.len) {
		/* check pre-allocated string, because this functin may be called several times when parsing one property */
		if ((pointer->fType == SLIM_STYLE_TUPLE_STRING) && pointer->u.String)
			TFixedString_Delete(pointer->u.String);
		/* treat family-name, generic-family list as string */
		pointer->u.String = TCSSParser_NewFSProcessEscape(iself, &ss);
		if (!pointer->u.String)
			return slim_false;
		return slim_true;
	}
	return slim_false;
}

/* API */

slim_bool
TCSSParser_TokenSpecifiedSymVal(TCSSParser *iself, TCSSRuleValue *in_value,
								slim_int in_prop_id, slim_int in_value_id)
{
	slim_split_ss prev_ss, ss;

	prev_ss = iself->fSS;
	if (!TCSSParser_TokenUndefIdent(iself, &ss))
		return slim_false;
	SLIM_ASSERT(0<=in_value_id);
	SLIM_ASSERT(in_value_id<SLIM_TOKEN_CSSSV_ENUMS);
	if (slim_ss_istreq_ss(ss.s, ss.len, CSSSymValInfo_GetItemName(in_value_id), CSSSymValInfo_GetItemNameLen(in_value_id))) {
		if (in_value)
			TCSSRuleValue_SetEnum(in_value, in_value_id);
		return slim_true;
	}
	iself->fSS = prev_ss;
	return slim_false;
}

slim_bool
TCSSParser_ParseImportantAndAllocDecl(TCSSParser *iself, slim_int in_count, TCSSRuleDecl *in_decl, TCSSRuleValue *in_value,
									  slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	slim_int i;
	slim_bool important, result;

	important = slim_false;
	TCSSParser_TokenSkipSpaces(iself);
	if (TCSSParser_ParseImportant(iself))
		important = slim_true;

	result = slim_true;
	for (i=0; i<in_count; i++) {
		if (important)
			TCSSRuleDecl_SetImportant(in_decl+i, iself->fType);
		result = result && TCSSParser_AllocDecl(iself, in_decl+i, in_value+i, inout_first_decl_pix, inout_last_decl_pix);
	}
	return result;
}

slim_bool
TCSSParser_AllocDefaultDecl(TCSSParser *iself, slim_int in_prop_id,
							slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;

	SLIM_ENTER(TCSSParser_AllocDefaultDecl);
	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(in_prop_id));
	TCSSRuleValue_Tidy(&value, &decl);

	return TCSSParser_AllocDecl(iself, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
}

slim_int
TCSSParser_ParseMax4valueAndInherit(TCSSParser *iself, TCSSRuleValue *out_value, slim_int *in_prop_id,
									slim_bool (*in_proc)(TCSSParser *iself, TCSSRuleValue *out_value, slim_int in_prop_id, slim_bool in_shorthand))
{
	slim_int i, valid_values;

	/* inherit */
	if (TCSSParser_TokenInherit(iself)) {
		for (i=0; i<4; i++) {
			TCSSRuleValue_SetEnum(&out_value[i], SLIM_TKID_CSSSV_inherit);
		}
		return 4;
	}

	/* 1 = T(RBL), 2 = T(B), R(L), 3 = T R(L) B, 4 = T R B L */
	/*     0 123       0 2   1 3       0 1 3  2      0 1 2 3 */
	for (i=0; i<4; i++) {
		if (!(*in_proc)(iself, &out_value[i], in_prop_id[i], slim_true  /* shorthand */)) {
			/* i--; */
			/*
				Ugh!: in_proc must not skip trail spaces
				'10px 10px /'	-> only '/' is invalid	(keep i)
				'10px 10px/'    -> '10px/' is invalid	(decrement i)
			*/
			break;
		}
		TCSSParser_TokenSkipSpaces(iself);
		if (iself->fRecovery & SLIM_CSS_RECOVERY_4VALUE_COMMA) {
			/* some contents use ',' like xxx, yyy, zzz */
			/* IE recognize this invalid delimiter */
			if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(','))) {
				/* do nothing: in this case missing comma(s), like "4px, 4px 4px, 4px" */
			}
			TCSSParser_TokenSkipSpaces(iself);
		}
	}

	valid_values = 4;
	if (TCSSParser_TokenContinue(iself) &&
		!TCSSParser_TokenCheckChar(iself, SLIM_C(';')) &&
		!TCSSParser_TokenCheckChar(iself, SLIM_C('}')) &&
		!TCSSParser_TokenCheckImportant(iself)) {
		if (iself->fRecovery & SLIM_CSS_RECOVERY_COMPLETEVALUE) {
			/*
				(NF3.3 compatible)
				border-width: 1px 1px abc;
					-> border-width: 1px 1px;
					  (all of border-{top,right,bottom,left}-width are specified)
			*/
		} else if (iself->fRecovery & SLIM_CSS_RECOVERY_SHORTHAND) {
			/*
				(IE6 compatible)
				border-width: 1px 1px abc;
					-> border-top-width: 1px; border-right-width: 1px;
					  (border-{bottom,right}-width are unspecified)
			*/
			valid_values = i;
			i = 4;
		} else {
			/*
				(W3C compatible)
			    border-width: 1px 1px abc;
					-> invalid
					  (all of border-{top,right,bottom,left}-width are unspecified)
			*/
			i = valid_values = 0;
		}
	}

	switch (i) {
	case 1:
		/* 1 value is specified */
		out_value[1] = out_value[2] = out_value[3] = out_value[0];
		break;
	case 2:
		/* 2 values are specified */
		out_value[2] = out_value[0];
		out_value[3] = out_value[1];
		break;
	case 3:
		/* 3 values are specified */
		out_value[3] = out_value[1];
		break;
	case 4:
		/* 4 values are specified */
		break;
	case 0:
	default:
		/* no value is specified or error */
		return 0;
	}
	return valid_values;
}

slim_bool
TCSSParser_ParsePropSingleValue(TCSSParser *iself, slim_int in_prop_id,
								slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;

	SLIM_ENTER(TCSSParser_ParsePropSingleValue);
	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(in_prop_id));
	TCSSRuleValue_Tidy(&value, &decl);

	if (TCSSParser_ParseSingleValue(iself, &value, in_prop_id, slim_false /* not shorthand */)) {
		TCSSRuleDecl_ClearShorthandDefault(&decl);
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}
	return slim_false;
}

/* converted value */
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
slim_bool
TCSSParser_ParsePropClip(TCSSParser *iself, slim_int in_prop_id,
						 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value, dummy;
	TStyleTuple_ClipRect *clip_rect;
	TCSSSymValInfo *sym_info;
	slim_int i;
	slim_split_ss ss;
	/* <shape> | auto | inherit */

	SLIM_ENTER(TCSSPraser_ParsePropClip);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_clip);
	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(SLIM_TKID_CSSP_clip));
	TCSSRuleValue_Tidy(&value, &decl);
	clip_rect = &value.fTuple.uClipRect;
	
	if (!TCSSParser_TokenContinue(iself)) {
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}

	if (TCSSParser_TokenUndefIdent(iself, &ss)) {
		/* <shape> = rect(<top>, <right>, <bottom>, <left>)
		   According to CSS 2.1, commans can be ommited. */
		if ((CSSFuncInfo_FindSS(ss.s, ss.len) == SLIM_TOKEN_CSSF_rect) &&
			TCSSParser_TokenChar(iself) == SLIM_C('(')) {
			TCSSParser_Shift1(iself);
			for (i=0; i<4; i++) {
				TCSSRuleDecl decl2;

				TCSSRuleDecl_Tidy(&decl2, CSSPropInfo_GetItem(SLIM_TKID_CSSP_top));
				TCSSRuleValue_Tidy(&dummy, &decl2);

				if (i != 0) {
					if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(','))) {
						SLIM_DP(("TCSSParser_ParsePropClip: Commas can be ommited"));
					}
				}
				TCSSParser_TokenSkipSpaces(iself);
				/* parse as property "top", which accept "<length> | <percentage> | auto | inherit " */
				if (TCSSParser_ParseSingleValue(iself, &dummy, SLIM_TKID_CSSP_top, slim_true /* shorthand */)) {
					/* check auto or <length> */
					if ((TCSSRuleValue_GetFlag(&dummy) != SLIM_STYLE_UNIT_PERCENT) &&
						(TCSSRuleValue_GetEnum(&dummy) != CSSSymValInfo_GetItem(SLIM_TKID_CSSSV_inherit)->fStyleEnum)) {
						if (TCSSRuleValue_GetEnum(&dummy) == CSSSymValInfo_GetItem(SLIM_TKID_CSSSV_auto)->fStyleEnum) {
							clip_rect->fFlags[i] = SLIM_STYLE_CLIPRECT_AUTO;
							clip_rect->fEdges[i].uInteger = 0;
						} else {
							clip_rect->fFlags[i] = (slim_byte)(TCSSRuleValue_GetFlag(&dummy) & SLIM_STYLE_UNITMASK);
							if (TCSSRuleValue_GetType(&dummy) == SLIM_STYLE_TUPLE_FLOAT) {
								clip_rect->fEdges[i].uFloat = dummy.fTuple.uScalar.u.Float;
								clip_rect->fFlags[i] |= SLIM_STYLE_CLIPRECT_FLOAT;
							} else {
								clip_rect->fEdges[i].uInteger = dummy.fTuple.uScalar.u.Integer;
							}
						}
						TCSSParser_TokenSkipSpaces(iself);
						continue;
					}
				}
				TCSSParser_SetParseError(iself, SLIM_T("PropClip"),
										 SLIM_T("rect function argument should be length or auto"));
				goto clip_parse_error;
			}
			if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(')'))) {
				TCSSParser_SetParseError(iself, SLIM_T("PropClip"), SLIM_T("rect function should be closed by ')'"));
				goto clip_parse_error;
			}
		} else {
			/* inherit or auto */
			sym_info = CSSSymValInfo_FindSS(ss.s, ss.len);
			if (sym_info &&
				(sym_info->fBase.fID == SLIM_TKID_CSSSV_inherit ||
				 sym_info->fBase.fID == SLIM_TKID_CSSSV_auto)) {
				TCSSRuleValue_SetEnum(&value, sym_info->fBase.fID);
			} else {
				TCSSParser_SetParseError(iself, SLIM_T("PropClip"), SLIM_T("unexpected value"));
				goto clip_parse_error;
			}
		}
	} else {
		TCSSParser_SetParseError(iself, SLIM_T("PropClip"), SLIM_T("no value"));
		goto clip_parse_error;
	}
	TCSSRuleDecl_ClearShorthandDefault(&decl);
	if (TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix))
		return slim_true;

 clip_parse_error:
	return slim_false;
}
#endif

/* multiple value */
slim_bool
TCSSParser_ParsePropBackgroundPosition(TCSSParser *iself, slim_int in_prop_id,
									   slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;

	/*  [ [<percentage> | <length> ]{1,2} | [ [top | center | bottom] || [left | center | right] ] ] | inherit  */
	SLIM_ENTER(TCSSPraser_ParsePropBackgroundPosition);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_background_position);
	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(SLIM_TKID_CSSP_background_position));
	TCSSRuleValue_Tidy(&value, &decl);

	/* empty string */
	if (!TCSSParser_TokenContinue(iself)) {
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}

	/* inherit */
	if (!TCSSParser_TokenInheritAndSet(iself, &value, SLIM_TKID_CSSP_background_position)) {
		if (!TCSSParser_ParseBackgroundPositionCommon(iself, &value)) {
			TCSSParser_SetParseError(iself, SLIM_T("PropBackgroundPosition"), SLIM_T("unknown token type"));
			return slim_false;
		}
	}
	TCSSRuleDecl_ClearShorthandDefault(&decl);
	return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
}

slim_bool
TCSSParser_ParsePropBorderColor(TCSSParser *iself, slim_int in_prop_id,
								slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl[4];
	TCSSRuleValue value[4];
	slim_int token[4] = {SLIM_TKID_CSSP_border_top_color, SLIM_TKID_CSSP_border_right_color,
							  SLIM_TKID_CSSP_border_bottom_color, SLIM_TKID_CSSP_border_left_color};
	slim_int i, valid_values;

	/*   <color>{1,4} | transparent | inherit */
	SLIM_ENTER(TCSSPraser_ParsePropBorderColor);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_border_color);
	for (i=0; i<4; i++) {
		TCSSRuleDecl_Tidy(&decl[i], CSSPropInfo_GetItem(token[i]));
		TCSSRuleValue_Tidy(&value[i], &decl[i]);
	}

	/* empty string */
	if (!TCSSParser_TokenContinue(iself)) {
		valid_values = 4;
	} else {
		/* inherit or 1,4 color */
		for (i=0; i<4; i++)
			TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
		valid_values = TCSSParser_ParseMax4valueAndInherit(iself, value, token, TCSSParser_ParseSingleValue);
		if (valid_values == 0)
			return slim_false;
	}

	/* important */
	return TCSSParser_ParseImportantAndAllocDecl(iself, valid_values, decl, value, inout_first_decl_pix, inout_last_decl_pix);
}

slim_bool
TCSSParser_ParsePropFontFamily(TCSSParser *iself, slim_int in_prop_id,
							   slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;

	/* [[ <family-name> | <generic-family> ],]* [<family-name> | <generic-family>] | inherit */
	SLIM_ENTER(TCSSPraser_ParsePropFontFamily);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_font_family);
	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(in_prop_id));
	TCSSRuleValue_Tidy(&value, &decl);

	if (TCSSParser_TokenContinue(iself)) {
		/* inherit */
		if (!TCSSParser_TokenInheritAndSet(iself, &value, SLIM_TKID_CSSP_font_family)) {
			/* otherwise, string value */
			if (!TCSSParser_ParseFontFamilyCommon(iself, &value)) {
				return slim_false;
			}
		}
		TCSSRuleDecl_ClearShorthandDefault(&decl);
	}
	return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
}

/* shorthand value */
slim_bool
TCSSParser_ParsePropBackground(TCSSParser *iself, slim_int in_prop_id,
							   slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	/* 0: img, 1: att, 2:col, 3:rep, 4:pos */
	TCSSRuleDecl decl[5];
	TCSSRuleValue value[5];
	slim_int prop_id[5] = {SLIM_TKID_CSSP_background_image, SLIM_TKID_CSSP_background_attachment,
						   SLIM_TKID_CSSP_background_color, SLIM_TKID_CSSP_background_repeat,
						   SLIM_TKID_CSSP_background_position};
	/* The 'background' property first sets all the individual background properties to their initial values,
	   then assigns explicit values given in the declaration. (REC-CSS2-19980512 14.2.1) */
	slim_int i;

	/* [<'background-color'> || <'background-image'> || <'background-repeat'> || <'background-attachment'> ||
	   <'background-position'>] | inherit  */
	SLIM_ENTER(TCSSPraser_ParsePropBackground);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_background);

	for (i=0; i<5; i++) {
		/* initialize */
		TCSSRuleDecl_Tidy(&decl[i], CSSPropInfo_GetItem(prop_id[i]));
		TCSSRuleValue_Tidy(&value[i], &decl[i]);
	}

	/* empty string */
	if (!TCSSParser_TokenContinue(iself)) {
		goto background_parse_important;
	}

	/* inherit */
	if (TCSSParser_TokenInherit(iself)) {
		for (i=0; i<5; i++) {
			TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
			TCSSRuleValue_SetEnum(&value[i], SLIM_TKID_CSSSV_inherit);
		}
		goto background_parse_important;
	}

	while (TCSSParser_TokenContinue(iself)) {
		slim_bool for_result;
		TCSSParser_TokenSkipSpaces(iself);
		if (slim_iscss_propval_delim(TCSSParser_TokenChar(iself)))
			break;
		/* position */
		if (TCSSRuleDecl_IsShorthandDefault(&decl[4])
			&& TCSSParser_ParseBackgroundPositionCommon(iself, &value[4])) {
			TCSSRuleDecl_ClearShorthandDefault(&decl[4]);
			continue;
		}
		/* image, attachment, color, repeat */
		for_result = slim_false;
		for (i=0; i<4; i++) {
			if (TCSSRuleDecl_IsShorthandDefault(&decl[i])
				&& TCSSParser_ParseSingleValue(iself, &value[i], prop_id[i], slim_true /* shorthand */)) {
				TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
				for_result = slim_true;
				break;
			}
		}
		if (for_result)
			continue;
		TCSSParser_SetParseError(iself, SLIM_T("PropBackground"), SLIM_T("unknown token type"));
		return slim_false;
	}
	for (i = 0; i < 5; i++){
		if (TCSSRuleDecl_IsShorthandDefault(&decl[i])){
			TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
			switch (prop_id[i]) {
			case SLIM_TKID_CSSP_background_image:
				value[i].fTuple.uEnum.fEnum = SLIM_STYLE_ENUM_NONE;
				break;
			case SLIM_TKID_CSSP_background_attachment:
				value[i].fTuple.uEnum.fEnum = SLIM_STYLE_ENUM_SCROLL;
				break;
			case SLIM_TKID_CSSP_background_color:
				value[i].fTuple.uScalar.u.Color = SLIM_COLOR_TRANSPARENT;
				value[i].fTuple.uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
				break;
			case SLIM_TKID_CSSP_background_repeat:
				value[i].fTuple.uEnum.fEnum = SLIM_STYLE_ENUM_REPEAT;
				break;
			case SLIM_TKID_CSSP_background_position:
				value[i].fTuple.uScalarPair.fX.uFloat = value[i].fTuple.uScalarPair.fY.uFloat = 0;
				value[i].fTuple.uScalarPair.fFlagX = value[i].fTuple.uScalarPair.fFlagY = SLIM_STYLE_UNIT_PERCENT|SLIM_STYLE_SCALARPAIR_FLOAT;
				break;
			}
		}
	}

 background_parse_important:
	return  TCSSParser_ParseImportantAndAllocDecl(iself, 5, decl, value, inout_first_decl_pix, inout_last_decl_pix);
}

/* border */

static slim_bool
TCSSParser_ParseBorderWidthStyleColorCommon(TCSSParser *iself, slim_int in_count,
											TCSSRuleDecl *in_decl, TCSSRuleValue *in_value)
{
	slim_int i;
	if (TCSSParser_ParseSingleValue(iself, in_value, in_decl[0].fPropId->fBase.fID, slim_true /* shorthand */)) {
		TCSSRuleDecl_ClearShorthandDefault(&in_decl[0]);
		for (i=1; i<in_count; i++) {
			in_value[i] = in_value[0];
			TCSSRuleDecl_ClearShorthandDefault(&in_decl[i]);
		}
		return slim_true;
	}
	return slim_false;
}

/* in_prop_id should be array of
   {TToken* of widh * in_count, TToken* of style * in_count, TToken* of color * in_count}
   in_decl should be array of
   {TCSSRuleDecl of widh * in_count, TCSSRuleDecl of style * in_count, TCSSRuleDecl of color * in_count} */
static slim_bool
TCSSParser_ParseBorderCommon(TCSSParser *iself, slim_int in_count, slim_int *in_prop_id,
							 TCSSRuleDecl *in_decl, TCSSRuleValue *in_value,
							 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	slim_int i;
	slim_bool width, style, color;

	/* [ <'border-top-width'> || <'border-style'> || <color> ] | inherit */
	for (i=0; i<in_count*3; i++) {
		TCSSRuleDecl_Tidy(&in_decl[i], CSSPropInfo_GetItem(in_prop_id[i]));
		TCSSRuleValue_Tidy(&in_value[i], &in_decl[i]);
	}

	/* inherit */
	if (TCSSParser_TokenInherit(iself)) {
		for (i=0; i<in_count*3; i++) {
			TCSSRuleDecl_ClearShorthandDefault(&in_decl[i]);
			TCSSRuleValue_SetEnum(&in_value[i], SLIM_TKID_CSSSV_inherit);
		}
		goto border_common_parse_important;
	}

	width = style = color = slim_false;
	TCSSParser_ParseClearError(iself);
	while (TCSSParser_TokenContinue(iself)) {
		TCSSParser_TokenSkipSpaces(iself);
		if (slim_iscss_propval_delim(TCSSParser_TokenChar(iself)))
			break;
		/* width */
		if (!width && TCSSParser_ParseBorderWidthStyleColorCommon(iself, in_count, &in_decl[0], &in_value[0])) {
			width = slim_true;
			continue;
		}
		/* style */
		if (!style && TCSSParser_ParseBorderWidthStyleColorCommon(iself, in_count, &in_decl[in_count], &in_value[in_count])) {
			style = slim_true;
			continue;
		}
		/* color */
		if (!color && TCSSParser_ParseBorderWidthStyleColorCommon(iself, in_count, &in_decl[in_count*2], &in_value[in_count*2])) {
			color = slim_true;
			continue;
		}
		TCSSParser_SetParseError(iself, SLIM_T("BorderCommon"), SLIM_T("unknown token type"));
		return slim_false;
	}
	if (TCSSParser_ParseCheckError(iself))
		return slim_false;

 border_common_parse_important:
	return TCSSParser_ParseImportantAndAllocDecl(iself, in_count*3, in_decl, in_value, inout_first_decl_pix, inout_last_decl_pix);
}

slim_bool
TCSSParser_ParsePropBorder(TCSSParser *iself, slim_int in_prop_id,
						   slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	slim_int token[4*3] = {SLIM_TKID_CSSP_border_top_width, SLIM_TKID_CSSP_border_right_width,
						   SLIM_TKID_CSSP_border_bottom_width, SLIM_TKID_CSSP_border_left_width,
						   SLIM_TKID_CSSP_border_top_style, SLIM_TKID_CSSP_border_right_style,
						   SLIM_TKID_CSSP_border_bottom_style, SLIM_TKID_CSSP_border_left_style,
						   SLIM_TKID_CSSP_border_top_color, SLIM_TKID_CSSP_border_right_color,
						   SLIM_TKID_CSSP_border_bottom_color, SLIM_TKID_CSSP_border_left_color};
	TCSSRuleDecl decl[4*3];
	TCSSRuleValue value[4*3];

	/* [ <'border-width'> || <'border-style'> || <color> ] | inherit 	*/

	/* The 'border' property is a shorthand property for setting the same width, color, and style for all four
	   borders of a box. Unlike the shorthand 'margin' and 'padding' properties, the 'border' property cannot
	   set different values on the four borders. To do so, one or more of the other border properties must be used.
	   (REC-CSS2-19980512 8.5.4) */
	SLIM_ENTER(TCSSPraser_ParsePropBorder);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_border);
	return TCSSParser_ParseBorderCommon(iself, 4, token, decl, value, inout_first_decl_pix, inout_last_decl_pix);
}

slim_bool
TCSSParser_ParsePropBorderTop(TCSSParser *iself, slim_int in_prop_id,
							  slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	slim_int token[1*3] = {SLIM_TKID_CSSP_border_top_width,
						   SLIM_TKID_CSSP_border_top_style,
						   SLIM_TKID_CSSP_border_top_color};
	TCSSRuleDecl decl[1*3];
	TCSSRuleValue value[1*3];

	SLIM_ENTER(TCSSPraser_ParsePropBorderTop);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_border_top);
	return TCSSParser_ParseBorderCommon(iself, 1, token, decl, value, inout_first_decl_pix, inout_last_decl_pix);
}

slim_bool
TCSSParser_ParsePropBorderRight(TCSSParser *iself, slim_int in_prop_id,
								slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	slim_int token[1*3] ={SLIM_TKID_CSSP_border_right_width,
						  SLIM_TKID_CSSP_border_right_style,
						  SLIM_TKID_CSSP_border_right_color};
	TCSSRuleDecl decl[1*3];
	TCSSRuleValue value[4*3];

	SLIM_ENTER(TCSSPraser_ParsePropBorderRight);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_border_right);
	return TCSSParser_ParseBorderCommon(iself, 1, token, decl, value, inout_first_decl_pix, inout_last_decl_pix);
}

slim_bool
TCSSParser_ParsePropBorderBottom(TCSSParser *iself, slim_int in_prop_id,
								 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	slim_int token[1*3] ={SLIM_TKID_CSSP_border_bottom_width,
						  SLIM_TKID_CSSP_border_bottom_style,
						  SLIM_TKID_CSSP_border_bottom_color};
	TCSSRuleDecl decl[1*3];
	TCSSRuleValue value[4*3];

	SLIM_ENTER(TCSSPraser_ParsePropBorderBottom);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_border_bottom);
	return TCSSParser_ParseBorderCommon(iself, 1, token, decl, value, inout_first_decl_pix, inout_last_decl_pix);
}

slim_bool
TCSSParser_ParsePropBorderLeft(TCSSParser *iself, slim_int in_prop_id,
							   slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	slim_int token[1*3] ={SLIM_TKID_CSSP_border_left_width,
						  SLIM_TKID_CSSP_border_left_style,
						  SLIM_TKID_CSSP_border_left_color};
	TCSSRuleDecl decl[1*3];
	TCSSRuleValue value[4*3];

	SLIM_ENTER(TCSSPraser_ParsePropBorderLeft);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_border_left);
	return TCSSParser_ParseBorderCommon(iself, 1, token, decl, value, inout_first_decl_pix, inout_last_decl_pix);
}

static slim_bool
TCSSParser_Parse4ValueAndInherit(TCSSParser *iself, slim_int in_prop_id[4],
								 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl[4];
	TCSSRuleValue value[4];
	slim_int i, valid_values;

	/* <xxxx>{1,4} | inherit */
	for (i=0; i<4; i++) {
		TCSSRuleDecl_Tidy(&decl[i], CSSPropInfo_GetItem(in_prop_id[i]));
		TCSSRuleValue_Tidy(&value[i], &decl[i]);
	}

	/* empty string */
	if (!TCSSParser_TokenContinue(iself)) {
		valid_values = 4;
	} else {
		/* xxxx{1,4} or inherit*/
		for (i=0; i<4; i++)
			TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
		valid_values = TCSSParser_ParseMax4valueAndInherit(iself, value, in_prop_id, TCSSParser_ParseSingleValue);
		if (valid_values == 0)
			return slim_false;
	}

	/* important */
	return TCSSParser_ParseImportantAndAllocDecl(iself, valid_values, decl, value, inout_first_decl_pix, inout_last_decl_pix);
}

/* 1..4 | inherit pattern */

slim_bool
TCSSParser_ParsePropBorderStyle(TCSSParser *iself, slim_int in_prop_id,
								slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	slim_int token[4] = {SLIM_TKID_CSSP_border_top_style, SLIM_TKID_CSSP_border_right_style,
						 SLIM_TKID_CSSP_border_bottom_style, SLIM_TKID_CSSP_border_left_style};

	SLIM_ENTER(TCSSPraser_ParsePropBorderStyle);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_border_style);
	return TCSSParser_Parse4ValueAndInherit(iself, token, inout_first_decl_pix, inout_last_decl_pix);
}

slim_bool
TCSSParser_ParsePropBorderWidth(TCSSParser *iself, slim_int in_prop_id,
								slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	slim_int token[4] = {SLIM_TKID_CSSP_border_top_width, SLIM_TKID_CSSP_border_right_width,
						 SLIM_TKID_CSSP_border_bottom_width, SLIM_TKID_CSSP_border_left_width};

	SLIM_ENTER(TCSSPraser_ParsePropBorderWidth);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_border_width);
	return TCSSParser_Parse4ValueAndInherit(iself, token, inout_first_decl_pix, inout_last_decl_pix);
}

slim_bool
TCSSParser_ParsePropMargin(TCSSParser *iself, slim_int in_prop_id,
						   slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	slim_int token[4] = {SLIM_TKID_CSSP_margin_top, SLIM_TKID_CSSP_margin_right,
						 SLIM_TKID_CSSP_margin_bottom, SLIM_TKID_CSSP_margin_left};

	SLIM_ENTER(TCSSPraser_ParsePropMargin);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_margin);
	return TCSSParser_Parse4ValueAndInherit(iself, token, inout_first_decl_pix, inout_last_decl_pix);
}

slim_bool
TCSSParser_ParsePropPadding(TCSSParser *iself, slim_int in_prop_id,
							slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	slim_int token[4] = {SLIM_TKID_CSSP_padding_top, SLIM_TKID_CSSP_padding_right,
						 SLIM_TKID_CSSP_padding_bottom, SLIM_TKID_CSSP_padding_left};

	SLIM_ENTER(TCSSPraser_ParsePropPadding);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_padding);
	return TCSSParser_Parse4ValueAndInherit(iself, token, inout_first_decl_pix, inout_last_decl_pix);
}

/* font */

slim_bool
TCSSParser_ParsePropFont(TCSSParser *iself, slim_int in_prop_id,
						 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl[8];
	TCSSRuleValue value[8];
	slim_int prop_id[8] = {SLIM_TKID_CSSP_font_style, SLIM_TKID_CSSP_font_variant,
						   SLIM_TKID_CSSP_font_weight, SLIM_TKID_CSSP_font_size,
						   SLIM_TKID_CSSP_line_height, SLIM_TKID_CSSP_font_family,
						   SLIM_TKID_CSSP_font_stretch, SLIM_TKID_CSSP_font_size_adjust};
	slim_int val_id, i;
	TCSSSymValInfo *val_info;
	slim_split_ss ss;
	TCSSRuleValue normal_value;
	slim_bool normal_exist;
	/*         0                 1                 2               3               4                  5		*/
	/* [[<'font-style'>||<'font-variant'>||<'font-weight'>]? <'font-size'> [/<'line-height'>]? <'font-family'> ]
	   | caption | icon | menu | message-box | small-caption | status-bar | inherit  */
	/*        6               7          */
	/* <font-stretch> <font-size-adjust> */
	/* All font-related properties are first reset to their initial values, including those listed in the
	   preceding paragraph plus 'font-stretch' and 'font-size-adjust'. Then, those properties that are given
	   explicit values in the 'font' shorthand are set to those values. */
	SLIM_ENTER(TCSSPraser_ParsePropFont);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_font);
	for (i=0; i<8; i++) {
		/* initialize */
		TCSSRuleDecl_Tidy(&decl[i], CSSPropInfo_GetItem(prop_id[i]));
		TCSSRuleValue_Tidy(&value[i], &decl[i]);
	}
	/* empty string */
	if (!TCSSParser_TokenContinue(iself)) {
		goto font_parse_important;
	}
	/* inherit */
	ss = iself->fSS; /* save start position */
	val_info = TCSSParser_TokenSymValInfo(iself);
	if (val_info)
		val_id = val_info->fBase.fID;
	else
		val_id = -1;
	if (val_id == SLIM_TKID_CSSSV_inherit) {
		for (i=0; i<8; i++) {
			TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
			TCSSRuleValue_SetEnum(&value[i], val_id);
		}
		goto font_parse_important;
	}
	/* caption | icon | menu | message-box | small-caption | status-bar */
	if ((val_id == SLIM_TKID_CSSSV_caption) || (val_id == SLIM_TKID_CSSSV_icon) ||
		(val_id == SLIM_TKID_CSSSV_menu) ||(val_id == SLIM_TKID_CSSSV_message_box) ||
		(val_id == SLIM_TKID_CSSSV_small_caption) ||(val_id == SLIM_TKID_CSSSV_status_bar)) {
		/* Ugh!: N/A */
		/* set all propety according to system font */
		/* now, use default for all symbol */
		goto font_parse_important;
	}
	/* not match, back track */
	iself->fSS = ss;

	/*         0                 1                 2               3       */
	/* [[<'font-style'>||<'font-variant'>||<'font-weight'>]? <'font-size'> */
	/* the keyword "normal" is used not only for "font-style" but also "font-variant", "font-weight" */

	/*	'font-style' normal | italic | oblique | ...
		'font-variant'  normal | small-caps ...
		'font-weight' normal | bold | bolder | lighter | 100 | 200 | 300 | 400 | 500 | 600 | 700 | 800 | 900 ... */

	normal_exist = slim_false;
	while (TCSSParser_TokenContinue(iself)) {
		slim_bool for_result;
		TCSSParser_TokenSkipSpaces(iself);
		if (slim_iscss_propval_delim(TCSSParser_TokenChar(iself)))
			break;
		/* [<'font-style'>||<'font-variant'>||<'font-weight'>]? <'font-size'> */
		for_result = slim_false;
		for (i = 0; i < 3; i++) {
			/* [<'font-style'>||<'font-variant'>||<'font-weight'>]? */
			TCSSRuleValue_Tidy(&normal_value, &decl[i]);
			if (TCSSParser_ParseSingleValue(iself, &normal_value, prop_id[i], slim_true /* shorthand */)) {
				/* if "normal" appears, mark it */
				if ((TCSSRuleValue_GetType(&normal_value) == SLIM_STYLE_TUPLE_ENUM) &&
					(TCSSRuleValue_GetEnum(&normal_value) == SLIM_STYLE_ENUM_NORMAL)) {
					normal_exist = slim_true;
				} else {
					value[i] = normal_value;
					TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
				}
				for_result = slim_true;
				break;
			}
		}
		if (for_result)
			continue;

		/* <'font-size'> */
		if (TCSSParser_ParseSingleValue(iself, &value[3], prop_id[3], slim_true /* shorthand */)) {
			TCSSRuleDecl_ClearShorthandDefault(&decl[3]);
			break;
		}
		TCSSParser_SetParseError(iself, SLIM_T("PropFont"), SLIM_T("unknown token type"));
		return slim_false;
	}
	/* supply "normal" symbol value to properties. */
	/* CSS 2.1 15.8 Shorthand font property: the 'font' property
		p { font: normal small-caps 120%/120% fantasy }
	
	  The fifth rule sets the 'font-variant' ('small-caps'), the 'font-size' (120% of the parent's font), 
	  the 'line-height' (120% times the font size) and the 'font-family' ('fantasy'). 
	  It follows that the keyword 'normal' applies to the two remaining 
	  properties: 'font-style' and 'font-weight'. 

		so , normal should be assigned for all properties to which the value is not specified */
	if (normal_exist) {
		for (i=0; i<3; i++) {
			if (TCSSRuleDecl_IsShorthandDefault(&decl[i])) {
				TCSSRuleValue_Tidy(&value[i], &decl[i]);
				/* [<'font-style'>||<'font-variant'>||<'font-weight'>]? */
				TCSSRuleValue_SetEnum(&value[i], SLIM_TKID_CSSSV_normal);
				TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
			}
		}
	}
	/*        4                  5			 */
	/* [/<'line-height'>]? <'font-family'> ] */
	TCSSParser_TokenSkipSpaces(iself);
	if (TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C('/'))) {
		TCSSParser_TokenSkipSpaces(iself);
		if (TCSSParser_ParseSingleValue(iself, &value[4], prop_id[4], slim_true /* shorthand */)) {
			TCSSRuleDecl_ClearShorthandDefault(&decl[4]);
		}
	}
	TCSSParser_TokenSkipSpaces(iself);
	if (TCSSParser_ParseFontFamilyCommon(iself, &value[5])) {
		TCSSRuleDecl_ClearShorthandDefault(&decl[5]);
	} else {
		TCSSParser_SetParseError(iself, SLIM_T("PropFont"), SLIM_T("font-family is required"));
		return slim_false;
	}

	for (i = 0; i < 8; i++){
		if (TCSSRuleDecl_IsShorthandDefault(&decl[i])){
			TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
			switch (prop_id[i]) {
			case SLIM_TKID_CSSP_font_style:
			case SLIM_TKID_CSSP_font_variant:
			case SLIM_TKID_CSSP_font_weight:
			case SLIM_TKID_CSSP_line_height:
			case SLIM_TKID_CSSP_font_stretch:
				value[i].fTuple.uEnum.fEnum = SLIM_STYLE_ENUM_NORMAL;
				break;
			case SLIM_TKID_CSSP_font_size:
				value[i].fTuple.uEnum.fEnum = SLIM_STYLE_ENUM_MEDIUM;
				break;
			case SLIM_TKID_CSSP_font_family:
				value[i].fTuple.uPointer.u.String = slim_nil;
				break;
			case SLIM_TKID_CSSP_font_size_adjust:
				value[i].fTuple.uEnum.fEnum = SLIM_STYLE_ENUM_NONE;
				break;
			}
		}
	}

 font_parse_important:
	/* important */
	return TCSSParser_ParseImportantAndAllocDecl(iself, 8, decl, value, inout_first_decl_pix, inout_last_decl_pix);
}

slim_bool
TCSSParser_ParsePropOverflow(TCSSParser *iself, slim_int in_prop_id,
							 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl[2];
	TCSSRuleValue value[2];
	slim_int prop_id[2] = {SLIM_TKID_CSSP_overflow_x, SLIM_TKID_CSSP_overflow_y};
	slim_bool result;
	slim_int i;

	SLIM_ENTER(TCSSPraser_ParsePropOverflow);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_overflow);
	for (i = 0; i < 2; i++) {
		/* initialize */
		TCSSRuleDecl_Tidy(&decl[i], CSSPropInfo_GetItem(prop_id[i]));
		TCSSRuleValue_Tidy(&value[i], &decl[i]);
	}

	/* empty string */
	if (!TCSSParser_TokenContinue(iself)) {
		return TCSSParser_ParseImportantAndAllocDecl(iself, 2, decl, value, inout_first_decl_pix, inout_last_decl_pix);
	}

	/* inherit */
	if (TCSSParser_TokenInherit(iself)) {
		for (i = 0; i < 2; i++) {
			TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
			TCSSRuleValue_SetEnum(&value[i], SLIM_TKID_CSSSV_inherit);
		}
	} else {
		/* [ visible | hidden | scroll | auto ]{1,2} */
		for (i = 0; i < 2; i++) {
			if (!TCSSParser_TokenContinue(iself))
				break;
			TCSSParser_TokenSkipSpaces(iself);
			if (slim_iscss_propval_delim(TCSSParser_TokenChar(iself)))
				break;
			result = TCSSParser_ParseSingleValue(iself, &value[i], prop_id[i], slim_true /* shorthand */);
			if (result) {
				TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
			} else {
				TCSSParser_SetParseError(iself, SLIM_T("PropOverflow"), SLIM_T("unknown token type"));
				return slim_false;
			}
		}

		switch (i) {
		case 0:
			TCSSParser_SetParseError(iself, SLIM_T("PropOverflow"), SLIM_T("no value"));
			return slim_false;
		case 1:
			TCSSRuleDecl_ClearShorthandDefault(&decl[1]);
			value[1].fTuple.uEnum.fEnum = value[0].fTuple.uEnum.fEnum;
			break;
		default:
			break;
		}
	}
	
	/* important */
	return TCSSParser_ParseImportantAndAllocDecl(iself, 2, decl, value, inout_first_decl_pix, inout_last_decl_pix);
}


slim_bool
TCSSParser_ParsePropListStyle(TCSSParser *iself, slim_int in_prop_id,
							  slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl[3];
	TCSSRuleValue value[3];
	slim_int prop_id[3] = {SLIM_TKID_CSSP_list_style_type, SLIM_TKID_CSSP_list_style_position,
						   SLIM_TKID_CSSP_list_style_image};
	slim_bool result;
	slim_int i;
	TCSSRuleValue none_value;
	slim_bool none_exist;

	SLIM_ENTER(TCSSPraser_ParsePropListStyle);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_list_style);
	for (i=0; i<3; i++) {
		/* initialize */
		TCSSRuleDecl_Tidy(&decl[i], CSSPropInfo_GetItem(prop_id[i]));
		TCSSRuleValue_Tidy(&value[i], &decl[i]);
	}

	/* empty string */
	if (!TCSSParser_TokenContinue(iself)) {
		return TCSSParser_ParseImportantAndAllocDecl(iself, 3, decl, value, inout_first_decl_pix, inout_last_decl_pix);
	}

	/* inherit */
	result = slim_false;
	none_exist = slim_false;
	if (TCSSParser_TokenInherit(iself)) {
		for (i=0; i<3; i++) {
			TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
			TCSSRuleValue_SetEnum(&value[i], SLIM_TKID_CSSSV_inherit);
		}
		result = slim_true;
	} else {
		/* [ <'list-style-type'> || <'list-style-position'> || <'list-style-image'> ] | inherit  */
		/* the keyword "none" is used not only for "list-style-type" but also "list-style-image" */
		/* 'list-style-type'  disc | circle | square | decimal | decimal-leading-zero | lower-roman | upper-roman | lower-latin | upper-latin | none | inherit  */
		/* 'list-style-image'  <uri> | none | inherit  */

		while (TCSSParser_TokenContinue(iself)) {
			slim_bool for_result;
			TCSSParser_TokenSkipSpaces(iself);
			if (slim_iscss_propval_delim(TCSSParser_TokenChar(iself)))
				break;
			for_result = slim_false;
			for (i=0; i<3; i++) {
				TCSSRuleValue_Tidy(&none_value, &decl[i]);
				if (TCSSParser_ParseSingleValue(iself, &none_value, prop_id[i], slim_true /* shorthand */)) {
					/* if "none" appears, count the number */
					if ((TCSSRuleValue_GetType(&none_value) == SLIM_STYLE_TUPLE_ENUM) &&
						(TCSSRuleValue_GetEnum(&none_value) == SLIM_STYLE_ENUM_NONE)) {
						none_exist = slim_true;
					} else {
						value[i] = none_value;
						TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
					}
					result = for_result = slim_true;
					break;
				}
			}
			if (for_result)
				continue;

			TCSSParser_SetParseError(iself, SLIM_T("PropListStyle"), SLIM_T("unknown token type"));
			return slim_false;
		}
	}
	/* CSS2.1 12.5.1 */
	/* A value of 'none' for the 'list-style' property sets both 'list-style-type' and 'list-style-image' to 'none': */
	if (none_exist) {
		TCSSRuleValue_Tidy(&value[0], &decl[0]);
		TCSSRuleValue_SetEnum(&value[0], SLIM_TKID_CSSSV_none);
		TCSSRuleDecl_ClearShorthandDefault(&decl[0]);
		TCSSRuleValue_Tidy(&value[2], &decl[2]);
		TCSSRuleValue_SetEnum(&value[2], SLIM_TKID_CSSSV_none);
		TCSSRuleDecl_ClearShorthandDefault(&decl[2]);
	}

	if (!result)
		return slim_false;

	for (i = 0; i < 3; i++){
		if (TCSSRuleDecl_IsShorthandDefault(&decl[i])){
			TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
			switch (prop_id[i]) {
			case SLIM_TKID_CSSP_list_style_type:
				value[i].fTuple.uEnum.fEnum = SLIM_STYLE_ENUM_DISC;
				break;
			case SLIM_TKID_CSSP_list_style_position:
				value[i].fTuple.uEnum.fEnum = SLIM_STYLE_ENUM_OUTSIDE;
				break;
			case SLIM_TKID_CSSP_list_style_image:
				value[i].fTuple.uEnum.fEnum = SLIM_STYLE_ENUM_NONE;
				break;
			}
		}
	}
	
	/* important */
	return TCSSParser_ParseImportantAndAllocDecl(iself, 3, decl, value, inout_first_decl_pix, inout_last_decl_pix);
}

SLIM_ROM slim_int cSlim_TextDecorationSymId[5] = {
	SLIM_TKID_CSSSV_none, SLIM_TKID_CSSSV_underline, SLIM_TKID_CSSSV_overline,
	SLIM_TKID_CSSSV_line_through, SLIM_TKID_CSSSV_blink};
SLIM_ROM slim_int cSlim_TextDecorationFlag[5] = {
	SLIM_STYLE_TEXTDECOR_NONE,	SLIM_STYLE_TEXTDECOR_UNDERLINE,	SLIM_STYLE_TEXTDECOR_OVERLINE,
	SLIM_STYLE_TEXTDECOR_LINETHROUGH, SLIM_STYLE_TEXTDECOR_BLINK};

slim_bool
TCSSParser_ParsePropTextDecoration(TCSSParser *iself, slim_int in_prop_id,
								   slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;
	TStyleTuple_Scalar *scalar;
	slim_split_ss ss;

	/* no default value */
	SLIM_ENTER(TCSSPraser_ParsePropListStyle);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_text_decoration);

	/* initialize */
	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(in_prop_id));
	TCSSRuleValue_Tidy(&value, &decl);
	scalar = &value.fTuple.uScalar;
	scalar->u.BitFlag = SLIM_STYLE_TEXTDECOR_NONE;

	if (!TCSSParser_TokenContinue(iself)) {
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}

	TCSSRuleDecl_ClearShorthandDefault(&decl);

	/* none | [ underline || overline || line-through || blink ] | inherit */
	/* inherit */
	if (!TCSSParser_TokenInheritAndSet(iself, &value, SLIM_TKID_CSSP_text_decoration)) {
		slim_int i;
		while (TCSSParser_TokenContinue(iself)) {
			slim_bool for_result;
			TCSSParser_TokenSkipSpaces(iself);
			if (!TCSSParser_TokenContinue(iself) || slim_iscss_propval_delim(TCSSParser_TokenChar(iself)))
				break;
			for_result = slim_false;
			for (i = 0; i < SLIM_ARRAYSIZE(cSlim_TextDecorationSymId); i++) {
				if (TCSSParser_TokenSpecifiedSymVal(iself, slim_nil, 0, cSlim_TextDecorationSymId[i])) {
					if (i==0) {
						/* none clears all flags */
						scalar->u.BitFlag = cSlim_TextDecorationFlag[i];
					} else {
						scalar->u.BitFlag |= cSlim_TextDecorationFlag[i];
					}
					for_result = slim_true;
					break;
				}
			}
			if (for_result) {
				continue;
			} else if (iself->fRecovery & SLIM_CSS_RECOVERY_SHORTHAND) {
				/* recover from unknown token */
				if (TCSSParser_TokenUndefIdent(iself, &ss)) {
					continue;
				}
			}
			TCSSParser_SetParseError(iself, SLIM_T("PropTextDecoration"), SLIM_T("unknown token type"));
			return slim_false;
		}
	}

	/* important */
	return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
}


slim_bool
TCSSParser_AddRule(TCSSParser *iself, TToken *in_selector_token, TCSSRulePrecSelInfo *in_sel_info,
				   TCSSPropInfo *in_prop_info, TStyleTuple *in_tuple, slim_int in_specificity)
{
	slim_pix rule_sel_pix, prec_sel_pix, sel_info_pix, rule_decl_pix; 
	TCSSRuleDecl decl, *new_decl;
	TCSSRuleValue value;
	TCSSDict *dict;
	slim_int specificity, pseudo, specificity_save;
	slim_byte sel_type;
	TCSSSelectorId sel_id;
	slim_bool result;
	SLIM_ENTER(TCSSParser_AddRule);

	/* check specificity and pseudo, sel_id, sel_type */
	specificity = SLIM_CSS_SPECIFICITY_NONE;
	pseudo = SLIM_CSS_PSEUDO_NONE;
	CSSParser_SetTypeSpecificity(&specificity, iself->fType);
	if (in_specificity >= 0) {
		specificity = in_specificity;
	} else {
		slim_int id, classe;
		id = classe = 0;
		switch (in_sel_info->fType) {
		case SLIM_CSS_PRECSEL_ID:
			id = 1;
			break;
		case SLIM_CSS_PRECSEL_CLASS:
		case SLIM_CSS_PRECSEL_ATTR:
		case SLIM_CSS_PRECSEL_ATTR_EQUAL:
		case SLIM_CSS_PRECSEL_ATTR_INCLUDES:
		case SLIM_CSS_PRECSEL_ATTR_DASHMATCH:
		case SLIM_CSS_PRECSEL_PSEUDO:
		case SLIM_CSS_PRECSEL_PSEUDO_FUNC:
#ifdef SLIM_CONFIG_CSS_LEVEL_3
		case SLIM_CSS_PRECSEL_ATTR_BEGINS:
		case SLIM_CSS_PRECSEL_ATTR_ENDS:
		case SLIM_CSS_PRECSEL_ATTR_CONTAINS:
#endif
			classe = 1;
			break;
		}
		CSSParser_IncSpecificity(&specificity, id, classe,
								 ((in_selector_token != slim_nil) ? 1 : 0)); /* selector */
	}
	if (in_sel_info->fType == SLIM_CSS_PRECSEL_PSEUDO) {
		CSSParser_SetPseudo(pseudo, in_sel_info->fVal.fPseudo.fPseudoId->fBase.fID);
		pseudo |= in_sel_info->fVal.fPseudo.fPseudoBitPattern;
	}
	if (in_selector_token != slim_nil)
		sel_id.fTK = in_selector_token;
	else
		sel_id.fTK = SLIM_CSS_SEL_ID_ASTER; /* if null treat as * */
	sel_type = SLIM_CSS_SEL_TYPE_TK;
	
	dict = &iself->fDict;
#ifdef SLIM_CONFIG_CSS_LEVEL_3
	if (in_sel_info->fType == SLIM_CSS_PRECSEL_ATTR_CONTAINS && in_sel_info->fVal.fAttr.fValStr.len > dict->fMaxContainsValueLen) {
		dict->fMaxContainsValueLen = in_sel_info->fVal.fAttr.fValStr.len;
	}
#endif
	TCSSRuleDecl_Tidy(&decl, in_prop_info);
	TCSSRuleValue_Tidy(&value, &decl);
	slim_memcpy(&value.fTuple, in_tuple, sizeof(TStyleTuple));
	TCSSRuleDecl_ClearShorthandDefault(&decl);

	rule_sel_pix = prec_sel_pix = sel_info_pix = rule_decl_pix = slim_pix_nil;
	/* set specificity and pseudo to iself for AllocDecl() */
	specificity_save = iself->fCurSpecificity;
	iself->fCurSpecificity = specificity;
	result = TCSSParser_AllocDecl(iself, &decl, &value, &rule_decl_pix, &rule_decl_pix);
	iself->fCurSpecificity = specificity_save;
	if (!result)
		return slim_false;

	new_decl = TCSSDict_LocateItem(dict, rule_decl_pix);
	/* negative serial no means Mark up language embeded style, like BODY alink, link color .... */
	new_decl->fSerialNo -= SLIM_SHORT_MAX;
	TCSSDict_UnlocateItem(dict, rule_decl_pix);
	
	rule_sel_pix = TCSSDict_NewSel(dict);
	prec_sel_pix = TCSSDict_NewPrecSel(dict);
	sel_info_pix = TCSSDict_NewPrecSelInfo(dict);
	if (rule_sel_pix != slim_pix_nil && prec_sel_pix != slim_pix_nil && sel_info_pix != slim_pix_nil) {
		TCSSRuleSel *rule_sel;
		TCSSRulePrecSel *prec_sel;
		TCSSRulePrecSelInfo *sel_info;
		slim_pix decl_list_pix;
			
		rule_sel = TCSSDict_LocateItem(dict, rule_sel_pix);
		prec_sel = TCSSDict_LocateItem(dict, prec_sel_pix);
		sel_info = TCSSDict_LocateItem(dict, sel_info_pix);
		slim_memcpy(sel_info, in_sel_info, sizeof(TCSSRulePrecSelInfo));

		/* set TCSSRulePrecSel */
		prec_sel->fSelId = sel_id;
		prec_sel->fSelType = sel_type;
		prec_sel->fCombinator = SLIM_CSS_COMBINATOR_NONE;
		prec_sel->fPrecSelInfo = sel_info_pix;
		prec_sel->fNextPrecSel = slim_pix_nil;

		/* set TCSSRuleSel */
		rule_sel->fSpecificity = specificity;
		rule_sel->fPseudo = pseudo;
		rule_sel->fFlag = SLIM_FLAG_NONE;
		rule_sel->fPedigree = SLIM_CSS_PEDIGREE_NONE;
		rule_sel->fPrecSel = prec_sel_pix;
		rule_sel->fDeclList = slim_pix_nil;
		rule_sel->fNextSel = slim_pix_nil;

		TCSSDict_UnlocateItem(dict, sel_info_pix);
		TCSSDict_UnlocateItem(dict, prec_sel_pix);
		TCSSDict_UnlocateItem(dict, rule_sel_pix);

		decl_list_pix = TCSSParser_AddSelector(iself, rule_sel_pix, rule_decl_pix, rule_decl_pix, sel_id, sel_type, slim_pix_nil);
		if (decl_list_pix == slim_pix_nil) {
			/* prec_sel_pix & rule_sel_pix are removed by TCSSDiect_DeleteSel() */
			TCSSDict_DeleteSel(dict, rule_sel_pix);
			goto error_exit;
		}
	} else {
		if (rule_sel_pix != slim_pix_nil) {
			TCSSDict_Remove(dict, rule_sel_pix);
		}
		if (prec_sel_pix != slim_pix_nil) {
			TCSSDict_Remove(dict, prec_sel_pix);
		}
		if (sel_info_pix != slim_pix_nil) {
			TCSSDict_Remove(dict, sel_info_pix);
		}
		goto error_exit;
	}
	SLIM_CSS_NTFY(iself, SLIM_CSS_PARSER_OP_FINISH_PARSING, slim_nil, slim_nil);
	return slim_true;
	
 error_exit:
	if (rule_decl_pix != slim_pix_nil) {
		TCSSDict_DeleteDecl(dict, rule_decl_pix);
	}
	return slim_false;
}

#ifdef SLIM_CONFIG_CSS_LEVEL_2
slim_bool
TCSSParser_ParsePropBorderSpacing(TCSSParser *iself, slim_int in_prop_id,
								  slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;
	TStyleTuple_Scalar scalar;
	TStyleTuple_ScalarPair *pair;
	slim_int num_int;
	slim_decimal_fixed_point num_fp;
	slim_int num_type, dim;
	
	SLIM_ENTER(TCSSParser_ParsePropBorderSpacing);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_border_spacing);

	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(SLIM_TKID_CSSP_border_spacing));
	TCSSRuleValue_Tidy(&value, &decl);
	pair = &value.fTuple.uScalarPair;

	/* empty string */
	if (!TCSSParser_TokenContinue(iself)) {
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}

	/*  <length> <length>? | inherit */
	if (TCSSParser_TokenInheritAndSet(iself, &value, SLIM_TKID_CSSP_border_spacing)) {
		TCSSRuleDecl_ClearShorthandDefault(&decl);
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}
	if (TCSSParser_TokenDimNumPct(iself, &num_type, &num_int, &num_fp, &dim)) {
		switch (num_type) {
		case SLIM_CSS_VALUE_TYPE_LENGTH:
			break;
		case SLIM_CSS_VALUE_TYPE_INTEGER:
		case SLIM_CSS_VALUE_TYPE_NUMBER:
			if ((iself->fRecovery & SLIM_CSS_RECOVERY_NOUNIT) || num_fp == 0) {
				/* take it for length px */
				num_type = SLIM_CSS_VALUE_TYPE_LENGTH;
				dim = SLIM_TKID_CSSDM_px;
				break;
			}
			return slim_false;
		default:
			return slim_false;
		}
		/* set x value */
		CSSParser_ConvertCSSValueToStyleTuple(num_type, dim, num_int, num_fp, &scalar);
		pair->fFlagX = (slim_short)scalar.fFlag;
		if (scalar.fType == SLIM_STYLE_TUPLE_INTEGER) {
			pair->fX.uInteger = scalar.u.Integer;
		} else {
			pair->fX.uFloat = scalar.u.Float;
			pair->fFlagX |= SLIM_STYLE_SCALARPAIR_FLOAT;
		}
		TCSSParser_TokenSkipSpaces(iself);
		
		/* if second value is specified, use it for y value */
		if (TCSSParser_TokenDimNumPct(iself, &num_type, &num_int, &num_fp, &dim)) {
			switch (num_type) {
			case SLIM_CSS_VALUE_TYPE_LENGTH:
				break;
			case SLIM_CSS_VALUE_TYPE_INTEGER:
			case SLIM_CSS_VALUE_TYPE_NUMBER:
				if ((iself->fRecovery & SLIM_CSS_RECOVERY_NOUNIT) || num_fp == 0) {
					/* take it for length px */
					num_type = SLIM_CSS_VALUE_TYPE_LENGTH;
					dim = SLIM_TKID_CSSDM_px;
					break;
				}
				return slim_false;
			default:
				return slim_false;
			}
			/* set y value */
			CSSParser_ConvertCSSValueToStyleTuple(num_type, dim, num_int, num_fp, &scalar);
			pair->fFlagY = (slim_short)scalar.fFlag;
			if (scalar.fType == SLIM_STYLE_TUPLE_INTEGER) {
				pair->fY.uInteger = scalar.u.Integer;
			} else {
				pair->fY.uFloat = scalar.u.Float;
				pair->fFlagY |= SLIM_STYLE_SCALARPAIR_FLOAT;
			}
		} else {
			/* if no y value, y is x */
			pair->fFlagY = pair->fFlagX;
			if (pair->fFlagY & SLIM_STYLE_SCALARPAIR_FLOAT) {
				pair->fY.uFloat = pair->fX.uFloat;
			} else {
				pair->fY.uInteger = pair->fX.uInteger;
			}
		}
		TCSSRuleDecl_ClearShorthandDefault(&decl);
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}
	TCSSParser_TokenSkipSpaces(iself);
	return slim_true;
}

slim_bool
TCSSParser_ParsePropContent(TCSSParser *iself, slim_int in_prop_id,
							slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;
	slim_split_ss ss;
	TStyleTuple_Pointer *pointer;

	SLIM_ENTER(TCSSParser_ParsePropContent);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_content);

	/* Ugh!: should support open-quote etc */
	/* Ugh!: should support arbitrary repetition of items */

	/* Ugh!: should support the empty string. */
	/*       We can support the empty string by adding the following code, but we do not so
	 *       because currently there is no means to change the `content' property dynamically.
	 *       You should enable the following code when you implement getOverrideStyle() in DOM Level2, for example. */
	/* 
	if (TCSSParser_TokenContinue(iself)) {
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}
	*/

	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(in_prop_id));
	TCSSRuleValue_Tidy(&value, &decl);

	pointer = &value.fTuple.uPointer;
	if (TCSSParser_TokenString(iself, &ss)){
		pointer->u.String = TCSSParser_NewFSProcessEscape(iself, &ss);
		if (pointer->u.String == slim_nil)
			return slim_false;
		pointer->fType = SLIM_STYLE_TUPLE_STRING;
	}

	TCSSRuleDecl_ClearShorthandDefault(&decl);
	return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
}

slim_bool
TCSSParser_ParsePropCounterIncrement(TCSSParser *iself, slim_int in_prop_id,
									 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	SLIM_ENTER(TCSSParser_ParsePropCounterIncrement);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_counter_increment);
	/* Ugh!: N/A */
	return slim_false;
}
slim_bool
TCSSParser_ParsePropCounterReset(TCSSParser *iself, slim_int in_prop_id,
								 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	SLIM_ENTER(TCSSParser_ParsePropCounterReset);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_counter_reset);
	/* Ugh!: N/A */
	return slim_false;
}
slim_bool
TCSSParser_ParsePropCursor(TCSSParser *iself, slim_int in_prop_id,
						   slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;
	slim_split_ss ss, prev_ss;
	TCSSSymValInfo *val_info;
	slim_int num_int;
	slim_decimal_fixed_point num_fp;
	slim_int num_type, dim;

	/*
		http://www.w3.org/TR/2006/WD-CSS21-20060411/ui.html#cursor-props
			[ [<uri> ,]*
			  [ auto | crosshair | default | pointer | move |
				e-resize | ne-resize | nw-resize | n-resize | se-resize | sw-resize | s-resize | w-resize |
				text | wait | help | progress ]
			] | inherit 

		http://www.w3.org/TR/2004/CR-css3-ui-20040511/#cursor
			[ [<uri> [<x> <y>]?,]* 
			  [ auto | default | none |
				context-menu | help | pointer | progress | wait | 
				cell | crosshair | text | vertical-text | 
				alias | copy | move | no-drop | not-allowed | 
				e-resize | n-resize | ne-resize | nw-resize | s-resize | se-resize | sw-resize | w-resize |
				ew-resize | ns-resize | nesw-resize | nwse-resize | col-resize | row-resize | all-scroll ]
			] | inherit  
	*/
	SLIM_ENTER(TCSSParser_ParsePropCursor);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_cursor);

	/* Ugh!: should support url() and hot-spot coordinates */

	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(in_prop_id));
	TCSSRuleValue_Tidy(&value, &decl);

	/* empty string */
	if (!TCSSParser_TokenContinue(iself)) {
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}

	prev_ss = iself->fSS;
	for (;;) {
		TCSSParser_TokenSkipSpaces(iself);
		if (!TCSSParser_TokenContinue(iself))
			goto parse_error;
		if (TCSSParser_TokenURI(iself, &ss)) {
			TCSSParser_TokenSkipSpaces(iself);
			if (TCSSParser_TokenDimNumPct(iself, &num_type, &num_int, &num_fp, &dim)) {
				if (num_type != SLIM_CSS_VALUE_TYPE_NUMBER && num_type != SLIM_CSS_VALUE_TYPE_INTEGER)
					goto parse_error;
				TCSSParser_TokenSkipSpaces(iself);
				if (TCSSParser_TokenDimNumPct(iself, &num_type, &num_int, &num_fp, &dim) &&
					num_type != SLIM_CSS_VALUE_TYPE_NUMBER && num_type != SLIM_CSS_VALUE_TYPE_INTEGER)
					goto parse_error;
			}
			if (!TCSSParser_TokenCheckAndShiftChar(iself, SLIM_C(',')))
				goto parse_error;
		} else {
			TCSSParser_TokenUndefIdent(iself, &ss);
			if (ss.len <= 0)
				goto parse_error;
			val_info = CSSSymValInfo_FindSS(ss.s, ss.len);
			if (val_info == slim_nil)
				goto parse_error;
			if (!TCSSPropID_CanAcceptSymbolValue(in_prop_id, val_info->fBase.fID))
				goto parse_error;
			value.fTuple.uEnum.fType = SLIM_STYLE_TUPLE_ENUM;
			value.fTuple.uEnum.fEnum = (slim_byte)val_info->fStyleEnum;
			break;
		}
	}

	TCSSRuleDecl_ClearShorthandDefault(&decl);
	return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);

parse_error:
 	iself->fSS = prev_ss;
	return slim_false;
}
slim_bool
TCSSParser_ParsePropMarks(TCSSParser *iself, slim_int in_prop_id,
						  slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	SLIM_ENTER(TCSSParser_ParsePropMarks);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_marks);
	/* Ugh!: N/A */
	return slim_false;
}

/* outline */

static slim_bool
TCSSParser_ParseOutlineColorStyleWidthCommon(TCSSParser *iself, TCSSRuleDecl *in_decl, TCSSRuleValue *in_value)
{
	/* empty string */
	if (!TCSSParser_TokenContinue(iself)) {
		return slim_true;
	}

	if (TCSSParser_ParseSingleValue(iself, in_value, (*in_decl).fPropId->fBase.fID, slim_true /* shorthand */)) {
		TCSSRuleDecl_ClearShorthandDefault(in_decl);
		return slim_true;
	}
	return slim_false;
}

slim_bool
TCSSParser_ParsePropOutline(TCSSParser *iself, slim_int in_prop_id,
							slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl[3];
	TCSSRuleValue value[3];
	slim_int prop_id[3] = {SLIM_TKID_CSSP_outline_color, SLIM_TKID_CSSP_outline_style, SLIM_TKID_CSSP_outline_width};
	slim_int i;
	slim_bool color, style, width;

	SLIM_ENTER(TCSSParser_ParsePropOutline);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_outline);

	/* 	 [ <'outline-color'> || <'outline-style'> || <'outline-width'> ] | inherit */
	for (i=0; i<3; i++) {
		TCSSRuleDecl_Tidy(&decl[i], CSSPropInfo_GetItem(prop_id[i]));
		TCSSRuleValue_Tidy(&value[i], &decl[i]);
	}

	/* inherit */
	if (TCSSParser_TokenInherit(iself)) {
		for (i=0; i<3; i++) {
			TCSSRuleDecl_ClearShorthandDefault(&decl[i]);
			TCSSRuleValue_SetEnum(&value[i], SLIM_TKID_CSSSV_inherit);
		}
		goto outline_common_parse_important;
	}

	color = style = width = slim_false;
	TCSSParser_ParseClearError(iself);
	while (TCSSParser_TokenContinue(iself)) {
		TCSSParser_TokenSkipSpaces(iself);
		if (slim_iscss_propval_delim(TCSSParser_TokenChar(iself)))
			break;
		/* color */
		if (!color && TCSSParser_ParseOutlineColorStyleWidthCommon(iself, &decl[0], &value[0])) {
			color = slim_true;
			continue;
		}
		/* style */
		if (!style && TCSSParser_ParseOutlineColorStyleWidthCommon(iself, &decl[1], &value[1])) {
			style = slim_true;
			continue;
		}
		/* width */
		if (!width && TCSSParser_ParseOutlineColorStyleWidthCommon(iself, &decl[2], &value[2])) {
			width = slim_true;
			continue;
		}
		TCSSParser_SetParseError(iself, SLIM_T("OutlineCommon"), SLIM_T("unknown token type"));
		return slim_false;
	}
	if (TCSSParser_ParseCheckError(iself))
		return slim_false;

 outline_common_parse_important:
	return TCSSParser_ParseImportantAndAllocDecl(iself, 3, decl, value, inout_first_decl_pix, inout_last_decl_pix);
}
slim_bool
TCSSParser_ParsePropQuotes(TCSSParser *iself, slim_int in_prop_id,
						   slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	SLIM_ENTER(TCSSParser_ParsePropQuotes);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_quotes);
	/* Ugh!: N/A */
	return slim_false;
}
slim_bool
TCSSParser_ParsePropSize(TCSSParser *iself, slim_int in_prop_id,
						 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	SLIM_ENTER(TCSSParser_ParsePropSize);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_size);
	/* Ugh!: N/A */
	return slim_false;
}
slim_bool
TCSSParser_ParsePropTextShadow(TCSSParser *iself, slim_int in_prop_id,
							   slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	SLIM_ENTER(TCSSParser_ParsePropTextShadow);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_text_shadow);
	/* Ugh!: N/A */
	return slim_false;
}
#endif

#ifdef SLIM_CONFIG_CSS_LEVEL_2_WITH_AURAL
slim_bool
TCSSParser_ParsePropAzimuth(TCSSParser *iself, slim_int in_prop_id,
							slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	SLIM_ENTER(TCSSParser_ParsePropAzimuth);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_azimuth);
	/* Ugh!: N/A */
	return slim_false;
}
slim_bool
TCSSParser_ParsePropCue(TCSSParser *iself, slim_int in_prop_id,
						slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	SLIM_ENTER(TCSSParser_ParsePropCue);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_cue);
	/* Ugh!: N/A */
	return slim_false;
}
slim_bool
TCSSParser_ParsePropPause(TCSSParser *iself, slim_int in_prop_id,
						  slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	SLIM_ENTER(TCSSParser_ParsePropPause);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_pause);
	/* Ugh!: N/A */
	return slim_false;
}
slim_bool
TCSSParser_ParsePropPlayDuring(TCSSParser *iself, slim_int in_prop_id,
							   slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	SLIM_ENTER(TCSSParser_ParsePropPlayDuring);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_play_during);
	/* Ugh!: N/A */
	return slim_false;
}
slim_bool
TCSSParser_ParsePropVoiceFamily(TCSSParser *iself, slim_int in_prop_id,
								slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	SLIM_ENTER(TCSSParser_ParsePropVoiceFamily);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP_voice_family);
	/* Ugh!: N/A */
	return slim_false;
}
#endif

slim_bool
TCSSParser_ParsePropWapAccesskey(TCSSParser *iself, slim_int in_prop_id,
								 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;

	/* none | <KeyCombination>+ */
	SLIM_ENTER(TCSSParser_ParsePropWapAccesskey);
	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP__wap_accesskey);
	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(in_prop_id));
	TCSSRuleValue_Tidy(&value, &decl);

	/* Ugh!: should support the empty string. */
	/*       We can support the empty string by adding the following code, but we do not so
	 *       because there is no means to change the `-wap-accesskey' property dynamically.
	 *       When you implement such means, you should enable the following code. */
	/* 
	if (TCSSParser_TokenContinue(iself)) {
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}
	*/

	if (!TCSSParser_TokenSpecifiedSymVal(iself, &value, SLIM_TKID_CSSP__wap_accesskey, SLIM_TKID_CSSSV_none)) {
		slim_int c;
		slim_split_ss ss;
		TStyleTuple_Pointer *pointer = &value.fTuple.uPointer;

		/* KeyCombination is not supported */
		if (!TCSSParser_TokenString(iself, &ss)) {
			TCSSParser_StartSS(iself, &ss);
			while (TCSSParser_TokenContinueChar(iself, c) && !slim_iscss_propval_delim(c))
				TCSSParser_Shift1(iself);
			TCSSParser_EndSS(iself, &ss);
		}
		if (ss.len) {
			pointer->u.String = TCSSParser_NewFSProcessEscape(iself, &ss);
			if (!pointer->u.String)
				return slim_false;
			pointer->fType = SLIM_STYLE_TUPLE_STRING;
		}
	}
	TCSSRuleDecl_ClearShorthandDefault(&decl);
	return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
}

#ifdef SLIM_CONFIG_CSS_NAV
static slim_bool
TCSSParser_ParsePropNavCommon(TCSSParser *iself, TCSSRuleValue *out_value, slim_int in_prop_id, slim_bool in_shorthand)
{
	slim_split_ss ss, prev_ss;
	TCSSFuncInfo *func_info;
	TCSSSymValInfo *val_info;	
	slim_int  c;
	TStyleTuple_Scalar *out_scalar = &out_value->fTuple.uScalar;
	TStyleTuple_PointerPair *out_pointerpair = &out_value->fTuple.uPointerPair;
	SLIM_ENTER(TCSSParser_ParsePropNavCommon);
	if (!TCSSParser_TokenContinue(iself))
		return slim_false;
	prev_ss = iself->fSS;

	/* STRING */
	if (TCSSPropID_CanAcceptParsedValue(in_prop_id, SLIM_CSS_VALUE_TYPE_STRING))
		if (TCSSParser_TokenString(iself, &ss)) {
			out_scalar->fType = SLIM_STYLE_TUPLE_STRING;
			goto parse_value_new_string;
		}
 	iself->fSS = prev_ss;

	/* get identifier */
	if ((iself->fSS.len)>0 && *(iself->fSS.s)==SLIM_C('#')) {
		TCSSParser_TokenHash(iself,&ss);
	}
	else
		TCSSParser_TokenUndefIdent(iself,&ss);
	if (ss.len) {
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
				goto parse_value_exit;
			}			
			if (TCSSPropID_CanAcceptParsedValue(in_prop_id, SLIM_CSS_VALUE_TYPE_IDENTIFIER)) {
				out_scalar->fType = SLIM_STYLE_TUPLE_STRINGPAIR;
				goto parse_value_new_string;
			}
		}
	}


	/* value type doesn't match with property */
 	iself->fSS = prev_ss;
	return slim_false;

 parse_value_new_string:
	/* if string is pre-allocated, it will be maintained by css resource */
	if (out_pointerpair->fType == SLIM_STYLE_TUPLE_STRINGPAIR) {
		if ((out_pointerpair->fX.String = TCSSParser_NewFSProcessEscape(iself, &ss)) == slim_nil) {
			TCSSParser_SetParseError(iself, SLIM_T("Value"), SLIM_T("no memory"));
		}
	}
	TCSSParser_TokenSkipSpaces(iself);	
	TCSSParser_TokenUndefIdent(iself,&ss);
	if ((ss.len)>0 ) {
		if( *(ss.s)==SLIM_C('_')) 
			return slim_false;
		if (out_pointerpair->fType == SLIM_STYLE_TUPLE_STRINGPAIR) {
			if ((out_pointerpair->fY.String = TCSSParser_NewFSProcessEscape(iself, &ss)) == slim_nil) {
				TCSSParser_SetParseError(iself, SLIM_T("Value"), SLIM_T("no memory"));
			}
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

slim_bool
TCSSParser_ParsePropNavUp(TCSSParser *iself, slim_int in_prop_id,
								 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;

	SLIM_ENTER(TCSSParser_ParsePropSingleValue);
	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(in_prop_id));
	TCSSRuleValue_Tidy(&value, &decl);

	if (TCSSParser_ParsePropNavCommon(iself, &value, in_prop_id, slim_false /* not shorthand */)) {
		TCSSRuleDecl_ClearShorthandDefault(&decl);
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}
	return slim_false;
}

slim_bool
TCSSParser_ParsePropNavDown(TCSSParser *iself, slim_int in_prop_id,
								 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;

	SLIM_ENTER(TCSSParser_ParsePropSingleValue);
	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(in_prop_id));
	TCSSRuleValue_Tidy(&value, &decl);

	if (TCSSParser_ParsePropNavCommon(iself, &value, in_prop_id, slim_false /* not shorthand */)) {
		TCSSRuleDecl_ClearShorthandDefault(&decl);
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}
	return slim_false;
}

slim_bool
TCSSParser_ParsePropNavLeft(TCSSParser *iself, slim_int in_prop_id,
								 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;

	SLIM_ENTER(TCSSParser_ParsePropSingleValue);
	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(in_prop_id));
	TCSSRuleValue_Tidy(&value, &decl);

	if (TCSSParser_ParsePropNavCommon(iself, &value, in_prop_id, slim_false /* not shorthand */)) {
		TCSSRuleDecl_ClearShorthandDefault(&decl);
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}
	return slim_false;
}

slim_bool
TCSSParser_ParsePropNavRight(TCSSParser *iself, slim_int in_prop_id,
								 slim_pix *inout_first_decl_pix, slim_pix *inout_last_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;

	SLIM_ENTER(TCSSParser_ParsePropSingleValue);
	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(in_prop_id));
	TCSSRuleValue_Tidy(&value, &decl);

	if (TCSSParser_ParsePropNavCommon(iself, &value, in_prop_id, slim_false /* not shorthand */)) {
		TCSSRuleDecl_ClearShorthandDefault(&decl);
		return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_first_decl_pix, inout_last_decl_pix);
	}
	return slim_false;
}



#endif

