/*
	slim_token_bondi_policyat0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policyat.h>

SLIM_ROM slim_char cSlim_TokenName_BONDI_POLICYAT[] = {
	105,100,  0, 99,111,109, 98,105,110,101,  0,100,101,115, 99,114,
	105,112,116,105,111,110,  0,101,102,102,101, 99,116,  0, 97,116,
	116,114,  0,109, 97,116, 99,104,  0,102,117,110, 99,  0,
};

SLIM_ROM TBONDIPolicyXMLAttributeInfo cSlim_Token_BONDI_POLICYAT[] = {
{ { SLIM_TKOFF_BONDI_POLICYAT_id, 45575, SLIM_TOKEN_NONEXT, SLIM_TKID_BONDI_POLICYAT_id, SLIM_TKLEN_BONDI_POLICYAT_id } },
{ { SLIM_TKOFF_BONDI_POLICYAT_combine, 40052, SLIM_TOKEN_NONEXT, SLIM_TKID_BONDI_POLICYAT_combine, SLIM_TKLEN_BONDI_POLICYAT_combine } },
{ { SLIM_TKOFF_BONDI_POLICYAT_description, 34133, SLIM_TOKEN_NONEXT, SLIM_TKID_BONDI_POLICYAT_description, SLIM_TKLEN_BONDI_POLICYAT_description } },
{ { SLIM_TKOFF_BONDI_POLICYAT_effect, 60233, SLIM_TOKEN_NONEXT, SLIM_TKID_BONDI_POLICYAT_effect, SLIM_TKLEN_BONDI_POLICYAT_effect } },
{ { SLIM_TKOFF_BONDI_POLICYAT_attr, 64904, SLIM_TOKEN_NONEXT, SLIM_TKID_BONDI_POLICYAT_attr, SLIM_TKLEN_BONDI_POLICYAT_attr } },
{ { SLIM_TKOFF_BONDI_POLICYAT_match, 62059, SLIM_TOKEN_NONEXT, SLIM_TKID_BONDI_POLICYAT_match, SLIM_TKLEN_BONDI_POLICYAT_match } },
{ { SLIM_TKOFF_BONDI_POLICYAT_func, 4829, SLIM_TOKEN_NONEXT, SLIM_TKID_BONDI_POLICYAT_func, SLIM_TKLEN_BONDI_POLICYAT_func } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_BONDI_POLICYAT[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_BONDI_POLICYAT_combine,
	SLIM_TKID_BONDI_POLICYAT_description,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_BONDI_POLICYAT_id,
	SLIM_TKID_BONDI_POLICYAT_attr,
	SLIM_TKID_BONDI_POLICYAT_effect,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_BONDI_POLICYAT_match,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_BONDI_POLICYAT_func,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_BONDI_POLICYAT = {
	sizeof(TBONDIPolicyXMLAttributeInfo), 16, 15
};

TBONDIPolicyXMLAttributeInfo *
BONDIPolicyXMLAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_BONDI_POLICYAT,
		(slim_char *)cSlim_TokenName_BONDI_POLICYAT, (slim_byte *)cSlim_Token_BONDI_POLICYAT,
		(slim_short *)cSlim_TokenHashTable_BONDI_POLICYAT, in_s, in_slen);
}
