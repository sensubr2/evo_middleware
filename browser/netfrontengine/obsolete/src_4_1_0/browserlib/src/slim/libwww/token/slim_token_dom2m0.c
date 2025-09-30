/*
	slim_token_dom2m0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#ifdef SLIM_CONFIG_LOOM	/* LOOM */
#include <sii/base.h>
#include <slim/private/jsglue/wchar_token.h>
#endif /* SLIM_CONFIG_LOOM */
#include <slim/private/token/dom2m.h>

#include <slim/private/www/dombind.h>
#include <slim/private/token/domc.h>

#ifdef SLIM_CONFIG_DOM

SLIM_ROM TDOM2IFInfo gSlim_DOM2IFInfo[] = {
    {-1, -1, {0x00000003}},	/* CSS2Properties */
    {-1, SLIM_DOM2_IF_CSS2Properties, {0x00000002}},	/* CurrentStyle */
    {-1, -1, {0x00000004}},	/* StyleSheetList */
    {-1, -1, {0x00000008}},	/* StyleSheet */
    {-1, -1, {0x00000010}},	/* MediaList */
    {-1, -1, {0x00000020}},	/* CSSStyleDeclaration */
};
slim_bool TDOM2MethodAttrInfo_CheckIF(slim_int* in_flags, slim_int in_iftype)
{
   return (in_flags[in_iftype>>5] & (1 << (in_iftype & 0x1f)));
}

#ifdef SLIM_CONFIG_LOOM	/* LOOM */
SLIM_ROM sii_wchar cSlim_TokenName_DOM2M[] = {
	 97,112,112,101,110,100,  0,100,101,108,101,116,101,  0,103,101,
	116, 80,114,111,112,101,114,116,121, 86, 97,108,117,101,  0,105,
	116,101,109,  0,115,101,116, 80,114,111,112,101,114,116,121,  0,
	116,111, 83,116,114,105,110,103,  0,118, 97,108,117,101, 79,102,
	  0,
};
#else /* SLIM_CONFIG_LOOM */
SLIM_ROM slim_char cSlim_TokenName_DOM2M[] = {
	 97,112,112,101,110,100,  0,100,101,108,101,116,101,  0,103,101,
	116, 80,114,111,112,101,114,116,121, 86, 97,108,117,101,  0,105,
	116,101,109,  0,115,101,116, 80,114,111,112,101,114,116,121,  0,
	116,111, 83,116,114,105,110,103,  0,118, 97,108,117,101, 79,102,
	  0,
};
#endif /* SLIM_CONFIG_LOOM */

SLIM_ROM TDOM2MethodInfo cSlim_Token_DOM2M[] = {
{ { SLIM_TKOFF_DOM2M_append, 61733, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM2M_append, SLIM_TKLEN_DOM2M_append },
	1, {0x00000010} /* MediaList */ },
{ { SLIM_TKOFF_DOM2M_delete, 3442, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM2M_delete, SLIM_TKLEN_DOM2M_delete },
	1, {0x00000010} /* MediaList */ },
#ifdef SLIM_CONFIG_USE_HBBTV
{ { SLIM_TKOFF_DOM2M_getPropertyValue, 36008, SLIM_TKID_DOM2M_item, SLIM_TKID_DOM2M_getPropertyValue, SLIM_TKLEN_DOM2M_getPropertyValue },
	1, {0x00000044} /* ComputedStyle, CSSStyleDeclaration */ },
{ { SLIM_TKOFF_DOM2M_item, 65434, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM2M_item, SLIM_TKLEN_DOM2M_item },
	1, {0x00000028} /* StyleSheetList, MediaList */ },
{ { SLIM_TKOFF_DOM2M_setProperty, 60797, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM2M_setProperty, SLIM_TKLEN_DOM2M_setProperty },
3, {0x00000007} /* CSS2Properties */ },
#else /* SLIM_CONFIG_USE_HBBTV */
{ { SLIM_TKOFF_DOM2M_item, 65434, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM2M_item, SLIM_TKLEN_DOM2M_item },
	1, {0x00000028} /* StyleSheetList, MediaList */ },
{ { SLIM_TKOFF_DOM2M_setProperty, 60797, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM2M_setProperty, SLIM_TKLEN_DOM2M_setProperty },
	3, {0x00000003} /* CSS2Properties */ },
#endif /* SLIM_CONFIG_USE_HBBTV */
{ { SLIM_TKOFF_DOM2M_toString, 54543, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM2M_toString, SLIM_TKLEN_DOM2M_toString },
	0, {0x0000003f} /* CSS2Properties, CurrentStyle, StyleSheetList, StyleSheet, MediaList, CSSStyleDeclaration */ },
{ { SLIM_TKOFF_DOM2M_valueOf, 39912, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM2M_valueOf, SLIM_TKLEN_DOM2M_valueOf },
	0, {0x0000003f} /* CSS2Properties, CurrentStyle, StyleSheetList, StyleSheet, MediaList, CSSStyleDeclaration */ },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_DOM2M[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM2M_toString,
#ifdef SLIM_CONFIG_USE_HBBTV
	SLIM_TKID_DOM2M_setProperty,
	SLIM_TKID_DOM2M_valueOf,
	SLIM_TKID_DOM2M_delete,
	SLIM_TKID_DOM2M_getPropertyValue,
#else /* SLIM_CONFIG_USE_HBBTV */
	SLIM_TKID_DOM2M_setProperty,
	SLIM_TKID_DOM2M_valueOf,
	SLIM_TKID_DOM2M_delete,
	SLIM_TKID_DOM2M_item,
#endif /* SLIM_CONFIG_USE_HBBTV */
	SLIM_TKID_DOM2M_append,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_DOM2M = {
	sizeof(TDOM2MethodInfo), 7, 0
};

#ifdef SLIM_CONFIG_LOOM	/* LOOM */
TDOM2MethodInfo *
DOM2MethodInfo_CaseFindSS(sii_wchar *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFind_UC_SS((TTokenDict *)&cSlim_TokenDict_DOM2M,
		(sii_wchar *)cSlim_TokenName_DOM2M, (slim_byte *)cSlim_Token_DOM2M,
		(slim_short *)cSlim_TokenHashTable_DOM2M, in_s, in_slen);
}
#else
TDOM2MethodInfo *
DOM2MethodInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_DOM2M,
		(slim_char *)cSlim_TokenName_DOM2M, (slim_byte *)cSlim_Token_DOM2M,
		(slim_short *)cSlim_TokenHashTable_DOM2M, in_s, in_slen);
}
#endif /* SLIM_CONFIG_LOOM */

#endif /* SLIM_CONFIG_DOM */
