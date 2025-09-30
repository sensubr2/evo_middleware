/*
	slim_token_wsgtel0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/widget/widgetutil/signature_xml/wsgtel.h>

SLIM_ROM slim_char cSlim_TokenName_WSGTEL[] = {
	 83,105,103,110, 97,116,117,114,101,  0, 83,105,103,110,101,100,
	 73,110,102,111,  0, 67, 97,110,111,110,105, 99, 97,108,105,122,
	 97,116,105,111,110, 77,101,116,104,111,100,  0, 83,105,103,110,
	 97,116,117,114,101, 77,101,116,104,111,100,  0, 82,101,102,101,
	114,101,110, 99,101,  0, 68,105,103,101,115,116, 77,101,116,104,
	111,100,  0, 68,105,103,101,115,116, 86, 97,108,117,101,  0, 83,
	105,103,110, 97,116,117,114,101, 86, 97,108,117,101,  0, 75,101,
	121, 73,110,102,111,  0, 88, 53, 48, 57, 68, 97,116, 97,  0, 88,
	 53, 48, 57, 67,101,114,116,105,102,105, 99, 97,116,101,  0,
};

SLIM_ROM TWidgetSignatureXMLElementInfo cSlim_Token_WSGTEL[] = {
{ { SLIM_TKOFF_WSGTEL_Signature, 53628, SLIM_TOKEN_NONEXT, SLIM_TKID_WSGTEL_Signature, SLIM_TKLEN_WSGTEL_Signature } },
{ { SLIM_TKOFF_WSGTEL_SignedInfo, 59011, SLIM_TKID_WSGTEL_DigestMethod, SLIM_TKID_WSGTEL_SignedInfo, SLIM_TKLEN_WSGTEL_SignedInfo } },
{ { SLIM_TKOFF_WSGTEL_CanonicalizationMethod, 2544, SLIM_TOKEN_NONEXT, SLIM_TKID_WSGTEL_CanonicalizationMethod, SLIM_TKLEN_WSGTEL_CanonicalizationMethod } },
{ { SLIM_TKOFF_WSGTEL_SignatureMethod, 17781, SLIM_TKID_WSGTEL_SignatureValue, SLIM_TKID_WSGTEL_SignatureMethod, SLIM_TKLEN_WSGTEL_SignatureMethod } },
{ { SLIM_TKOFF_WSGTEL_Reference, 47087, SLIM_TKID_WSGTEL_X509Certificate, SLIM_TKID_WSGTEL_Reference, SLIM_TKLEN_WSGTEL_Reference } },
{ { SLIM_TKOFF_WSGTEL_DigestMethod, 56883, SLIM_TOKEN_NONEXT, SLIM_TKID_WSGTEL_DigestMethod, SLIM_TKLEN_WSGTEL_DigestMethod } },
{ { SLIM_TKOFF_WSGTEL_DigestValue, 26706, SLIM_TOKEN_NONEXT, SLIM_TKID_WSGTEL_DigestValue, SLIM_TKLEN_WSGTEL_DigestValue } },
{ { SLIM_TKOFF_WSGTEL_SignatureValue, 61685, SLIM_TOKEN_NONEXT, SLIM_TKID_WSGTEL_SignatureValue, SLIM_TKLEN_WSGTEL_SignatureValue } },
{ { SLIM_TKOFF_WSGTEL_KeyInfo, 32698, SLIM_TOKEN_NONEXT, SLIM_TKID_WSGTEL_KeyInfo, SLIM_TKLEN_WSGTEL_KeyInfo } },
{ { SLIM_TKOFF_WSGTEL_X509Data, 29176, SLIM_TOKEN_NONEXT, SLIM_TKID_WSGTEL_X509Data, SLIM_TKLEN_WSGTEL_X509Data } },
{ { SLIM_TKOFF_WSGTEL_X509Certificate, 62703, SLIM_TOKEN_NONEXT, SLIM_TKID_WSGTEL_X509Certificate, SLIM_TKLEN_WSGTEL_X509Certificate } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_WSGTEL[] = {
	SLIM_TKID_WSGTEL_CanonicalizationMethod,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WSGTEL_DigestValue,
	SLIM_TKID_WSGTEL_SignedInfo,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WSGTEL_SignatureMethod,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WSGTEL_X509Data,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WSGTEL_KeyInfo,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WSGTEL_Signature,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WSGTEL_Reference,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_WSGTEL = {
	sizeof(TWidgetSignatureXMLElementInfo), 16, 15
};

TWidgetSignatureXMLElementInfo *
WidgetSignatureXMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_WSGTEL,
		(slim_char *)cSlim_TokenName_WSGTEL, (slim_byte *)cSlim_Token_WSGTEL,
		(slim_short *)cSlim_TokenHashTable_WSGTEL, in_s, in_slen);
}
