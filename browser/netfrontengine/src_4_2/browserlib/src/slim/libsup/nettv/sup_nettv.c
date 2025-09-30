/*
	sup_nettv.c
	Copyright(c) 2004-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
/* Use Sup Handler */
#include <slim/sup/focuscol.h>

#ifdef SDK_CONFIG_USE_NETTV
static slim_bool
TCSSParser_Sup_ParsePropString(TCSSParser *iself,
							   slim_int in_prop_id, 
							   slim_pix *inout_decl_pix)
{
	TCSSRuleDecl decl;
	TCSSRuleValue value;
	slim_split_ss ss;
	TStyleTuple_Scalar *scalar;
	TStyleTuple_Pointer *pointer;

	SLIM_ASSERT(in_prop_id == SLIM_TKID_CSSP__wap_input_format);

	TCSSRuleDecl_Tidy(&decl, CSSPropInfo_GetItem(in_prop_id));
	TCSSRuleValue_Tidy(&value, &decl);
	scalar = &value.fTuple.uScalar;
	pointer = &value.fTuple.uPointer;
	
	if (!TCSSParser_TokenContinue(iself)) return slim_false;
	TCSSParser_TokenUndefIdent(iself, &ss);
	if (ss.len == 0) return slim_false;

	scalar->fType = SLIM_STYLE_TUPLE_STRING;
	pointer->u.String = TCSSParser_NewFSProcessEscape(iself, &ss);
	if (pointer->u.String == slim_nil) {
		TCSSParser_SetParseError(iself, SLIM_T("Value"), SLIM_T("no memory"));
	}
	TCSSParser_TokenSkipSpaces(iself);

	TCSSRuleDecl_ClearShorthandDefault(&decl);
	return TCSSParser_ParseImportantAndAllocDecl(iself, 1, &decl, &value, inout_decl_pix);
}

/* Use Sup Handler*/
static const TCSSPropInfo cSup_CSSPropInfo[] = {
	{ { (int)SLIM_TKNAM_CSSP__wap_input_format, 
		14710, 
		SLIM_TOKEN_NONEXT, 
		SLIM_TKID_CSSP__wap_input_format, 
		SLIM_TKLEN_CSSP__wap_input_format },
	  SLIM_CSS_MG_INTERACTIVE, 
#if 0
	  TCSSParser_Sup_ParsePropString, 
#endif
	  SLIM_STYLE_NAME_WAP_INPUT_FORMAT, 
	  SLIM_STYLE_TUPLE_STRING, 0,
	  {0x200,0x0,0x0,0x0,0x0,0x0,0x0,0x0} }
};

static TCSSPropInfo*
TCSSParser_Sup_ParseProperty(TCSSParser *iself)
{
	slim_split_ss ss;

	if (slim_ss_prefix_cs(iself->fSS.s, iself->fSS.len, 
						  SLIM_T("character-type"))) {
		TCSSParser_TokenUndefIdent(iself, &ss); /* Proceed */		
		return (TCSSPropInfo*)&cSup_CSSPropInfo[0];
	}
	return TCSSParser_ParseProperty(iself);
}
#endif

void
TBrowser_Sup_UseNetTV(TBrowser *self)
{
#ifdef SDK_CONFIG_USE_NETTV
	self->fPageDepotClass.fCSSParserClass.fParsePropertyProc =
		TCSSParser_Sup_ParseProperty;
#endif
}
