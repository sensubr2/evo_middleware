/*
	slim_token_flmnsuri0.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: $ */

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/package/fl3/flmnsuri.h>

SLIM_ROM TFLMNSURIInfo cSlim_Token_FLMNSURI_UNKNOWN = {
	{ 0, 0, SLIM_TOKEN_NONEXT, -1, 0 },
	SLIM_FLMSCHEMA_UNKNOWN
};

SLIM_ROM slim_char cSlim_TokenName_FLMNSURI[] = {
	104,116,116,112, 58, 47, 47,119,119,119, 46,119, 51, 46,111,114,
	103, 47, 49, 57, 57, 57, 47, 48, 50, 47, 50, 50, 45,114,100,102,
	 45,115,121,110,116, 97,120, 45,110,115, 35,  0,104,116,116,112,
	 58, 47, 47,112,117,114,108, 46,111,114,103, 47,100, 99, 47,101,
	108,101,109,101,110,116,115, 47, 49, 46, 49, 47,  0,104,116,116,
	112, 58, 47, 47,110,115, 46, 97,100,111, 98,101, 46, 99,111,109,
	 47,115,119,102, 47, 49, 46, 48, 47,  0,104,116,116,112, 58, 47,
	 47,110,115, 46, 97,100,111, 98,101, 46, 99,111,109, 47,120, 97,
	112, 47, 49, 46, 48, 47,109,109, 47,  0,104,116,116,112, 58, 47,
	 47,110,115, 46, 97,100,111, 98,101, 46, 99,111,109, 47,120,109,
	112, 47, 49, 46, 48, 47, 68,121,110, 97,109,105, 99, 77,101,100,
	105, 97, 47,  0,104,116,116,112, 58, 47, 47,119,119,119, 46,119,
	 51, 46,111,114,103, 47, 49, 57, 57, 57, 47,120,108,105,110,107,
	  0,
};

SLIM_ROM TFLMNSURIInfo cSlim_Token_FLMNSURI[] = {
{ { SLIM_TKOFF_FLMNSURI_http___www_w3_org_1999_02_22_rdf_syntax_ns_, 21413, SLIM_TKID_FLMNSURI_http___ns_adobe_com_swf_1_0_, SLIM_TKID_FLMNSURI_http___www_w3_org_1999_02_22_rdf_syntax_ns_, SLIM_TKLEN_FLMNSURI_http___www_w3_org_1999_02_22_rdf_syntax_ns_ },
	SLIM_FLMSCHEMA_RDF },
{ { SLIM_TKOFF_FLMNSURI_http___purl_org_dc_elements_1_1_, 65306, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMNSURI_http___purl_org_dc_elements_1_1_, SLIM_TKLEN_FLMNSURI_http___purl_org_dc_elements_1_1_ },
	SLIM_FLMSCHEMA_DUBLIN_CORE },
{ { SLIM_TKOFF_FLMNSURI_http___ns_adobe_com_swf_1_0_, 26307, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMNSURI_http___ns_adobe_com_swf_1_0_, SLIM_TKLEN_FLMNSURI_http___ns_adobe_com_swf_1_0_ },
	SLIM_FLMSCHEMA_SWF },
{ { SLIM_TKOFF_FLMNSURI_http___ns_adobe_com_xap_1_0_mm_, 51553, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMNSURI_http___ns_adobe_com_xap_1_0_mm_, SLIM_TKLEN_FLMNSURI_http___ns_adobe_com_xap_1_0_mm_ },
	SLIM_FLMSCHEMA_XMPMM },
{ { SLIM_TKOFF_FLMNSURI_http___ns_adobe_com_xmp_1_0_DynamicMedia_, 50378, SLIM_TKID_FLMNSURI_http___www_w3_org_1999_xlink, SLIM_TKID_FLMNSURI_http___ns_adobe_com_xmp_1_0_DynamicMedia_, SLIM_TKLEN_FLMNSURI_http___ns_adobe_com_xmp_1_0_DynamicMedia_ },
	SLIM_FLMSCHEMA_XMPDM },
{ { SLIM_TKOFF_FLMNSURI_http___www_w3_org_1999_xlink, 27240, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMNSURI_http___www_w3_org_1999_xlink, SLIM_TKLEN_FLMNSURI_http___www_w3_org_1999_xlink },
	SLIM_FLMSCHEMA_XLINK },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_FLMNSURI[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_FLMNSURI_http___ns_adobe_com_xap_1_0_mm_,
	SLIM_TKID_FLMNSURI_http___purl_org_dc_elements_1_1_,
	SLIM_TKID_FLMNSURI_http___www_w3_org_1999_02_22_rdf_syntax_ns_,
	SLIM_TKID_FLMNSURI_http___ns_adobe_com_xmp_1_0_DynamicMedia_,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_FLMNSURI = {
	sizeof(TFLMNSURIInfo), 6, 0
};

TFLMNSURIInfo *
FLMNSURIInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_FLMNSURI,
		(slim_char *)cSlim_TokenName_FLMNSURI, (slim_byte *)cSlim_Token_FLMNSURI,
		(slim_short *)cSlim_TokenHashTable_FLMNSURI, in_s, in_slen);
}
