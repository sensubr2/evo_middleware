/*
	slim_token_cssf0.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */

#include <slim/libcore.h>
#include <slim/private/token/cssf.h>

#include <slim/libwww.h>

SLIM_ROM slim_char cSlim_TokenName_CSSF[] = {
	114,103, 98,  0,114,101, 99,116,  0, 99,111,117,110,116,101,114,
	  0, 97,116,116,114,  0,117,114,108,  0,102,111,114,109, 97,116,
	  0,108,111, 99, 97,108,  0,
};

SLIM_ROM TCSSFuncInfo cSlim_Token_CSSF[] = {
{ { SLIM_TKOFF_CSSF_rgb, 36278, SLIM_TOKEN_NONEXT, SLIM_TKID_CSSF_rgb, SLIM_TKLEN_CSSF_rgb },
	SLIM_CSS_VALUE_TYPE_COLOR,		SLIM_CSS_FUNC_TYPE_PROP },
{ { SLIM_TKOFF_CSSF_rect, 157, SLIM_TKID_CSSF_local, SLIM_TKID_CSSF_rect, SLIM_TKLEN_CSSF_rect },
	SLIM_CSS_VALUE_TYPE_FUNC_RECT,		SLIM_CSS_FUNC_TYPE_PROP },
{ { SLIM_TKOFF_CSSF_counter, 19716, SLIM_TKID_CSSF_attr, SLIM_TKID_CSSF_counter, SLIM_TKLEN_CSSF_counter },
	SLIM_CSS_VALUE_TYPE_FUNC_COUNTER,	SLIM_CSS_FUNC_TYPE_PROP },
{ { SLIM_TKOFF_CSSF_attr, 64904, SLIM_TOKEN_NONEXT, SLIM_TKID_CSSF_attr, SLIM_TKLEN_CSSF_attr },
	SLIM_CSS_VALUE_TYPE_FUNC_ATTR,		SLIM_CSS_FUNC_TYPE_PROP },
{ { SLIM_TKOFF_CSSF_url, 52987, SLIM_TKID_CSSF_format, SLIM_TKID_CSSF_url, SLIM_TKLEN_CSSF_url },
	SLIM_CSS_VALUE_TYPE_FUNC_URL,		SLIM_CSS_FUNC_TYPE_PROP | SLIM_CSS_FUNC_TYPE_DESC },
{ { SLIM_TKOFF_CSSF_format, 49587, SLIM_TOKEN_NONEXT, SLIM_TKID_CSSF_format, SLIM_TKLEN_CSSF_format },
	0,					SLIM_CSS_FUNC_TYPE_DESC },
{ { SLIM_TKOFF_CSSF_local, 31365, SLIM_TOKEN_NONEXT, SLIM_TKID_CSSF_local, SLIM_TKLEN_CSSF_local },
	0,					SLIM_CSS_FUNC_TYPE_DESC },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_CSSF[] = {
	SLIM_TKID_CSSF_counter,
	SLIM_TKID_CSSF_rect,
	SLIM_TKID_CSSF_rgb,
	SLIM_TKID_CSSF_url,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_CSSF = {
	sizeof(TCSSFuncInfo), 4, 3
};

TCSSFuncInfo *
CSSFuncInfo_FindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_FindSS((TTokenDict *)&cSlim_TokenDict_CSSF,
		(slim_char *)cSlim_TokenName_CSSF, (slim_byte *)cSlim_Token_CSSF,
		(slim_short *)cSlim_TokenHashTable_CSSF, in_s, in_slen);
}
