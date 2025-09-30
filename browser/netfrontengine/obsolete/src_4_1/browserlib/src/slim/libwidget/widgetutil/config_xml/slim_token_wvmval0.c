/*
	slim_token_wvmval0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/widget/widgetutil/config_xml/wvmval.h>

SLIM_ROM slim_char cSlim_TokenName_WVMVAL[] = {
	102,108,111, 97,116,105,110,103,  0, 97,108,108,  0, 97,112,112,
	108,105, 99, 97,116,105,111,110,  0,102,117,108,108,115, 99,114,
	101,101,110,  0,109,105,110,105,  0,100,111, 99,107,101,100,  0,
};

SLIM_ROM TWidgetConfigXMLViewmodesValueInfo cSlim_Token_WVMVAL[] = {
{ { SLIM_TKOFF_WVMVAL_floating, 10961, SLIM_TOKEN_NONEXT, SLIM_TKID_WVMVAL_floating, SLIM_TKLEN_WVMVAL_floating } },
{ { SLIM_TKOFF_WVMVAL_all, 39949, SLIM_TOKEN_NONEXT, SLIM_TKID_WVMVAL_all, SLIM_TKLEN_WVMVAL_all } },
{ { SLIM_TKOFF_WVMVAL_application, 18134, SLIM_TKID_WVMVAL_docked, SLIM_TKID_WVMVAL_application, SLIM_TKLEN_WVMVAL_application } },
{ { SLIM_TKOFF_WVMVAL_fullscreen, 51394, SLIM_TOKEN_NONEXT, SLIM_TKID_WVMVAL_fullscreen, SLIM_TKLEN_WVMVAL_fullscreen } },
{ { SLIM_TKOFF_WVMVAL_mini, 63147, SLIM_TOKEN_NONEXT, SLIM_TKID_WVMVAL_mini, SLIM_TKLEN_WVMVAL_mini } },
{ { SLIM_TKOFF_WVMVAL_docked, 19030, SLIM_TOKEN_NONEXT, SLIM_TKID_WVMVAL_docked, SLIM_TKLEN_WVMVAL_docked } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_WVMVAL[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WVMVAL_floating,
	SLIM_TKID_WVMVAL_fullscreen,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WVMVAL_application,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WVMVAL_mini,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WVMVAL_all,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_WVMVAL = {
	sizeof(TWidgetConfigXMLViewmodesValueInfo), 16, 15
};

TWidgetConfigXMLViewmodesValueInfo *
WidgetConfigXMLViewmodesValueInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_WVMVAL,
		(slim_char *)cSlim_TokenName_WVMVAL, (slim_byte *)cSlim_Token_WVMVAL,
		(slim_short *)cSlim_TokenHashTable_WVMVAL, in_s, in_slen);
}
