/*
	slim_token_wsgtat0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/widget/widgetutil/signature_xml/wsgtat.h>

SLIM_ROM slim_char cSlim_TokenName_WSGTAT[] = {
	 65,108,103,111,114,105,116,104,109,  0, 85, 82, 73,  0,
};

SLIM_ROM TWidgetSignatureXMLAttributeInfo cSlim_Token_WSGTAT[] = {
{ { SLIM_TKOFF_WSGTAT_Algorithm, 1093, SLIM_TOKEN_NONEXT, SLIM_TKID_WSGTAT_Algorithm, SLIM_TKLEN_WSGTAT_Algorithm } },
{ { SLIM_TKOFF_WSGTAT_URI, 16294, SLIM_TOKEN_NONEXT, SLIM_TKID_WSGTAT_URI, SLIM_TKLEN_WSGTAT_URI } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_WSGTAT[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WSGTAT_Algorithm,
	SLIM_TKID_WSGTAT_URI,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_WSGTAT = {
	sizeof(TWidgetSignatureXMLAttributeInfo), 16, 15
};

TWidgetSignatureXMLAttributeInfo *
WidgetSignatureXMLAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_WSGTAT,
		(slim_char *)cSlim_TokenName_WSGTAT, (slim_byte *)cSlim_Token_WSGTAT,
		(slim_short *)cSlim_TokenHashTable_WSGTAT, in_s, in_slen);
}
