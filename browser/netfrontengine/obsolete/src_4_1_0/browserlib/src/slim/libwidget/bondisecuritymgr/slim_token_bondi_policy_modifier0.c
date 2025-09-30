/*
	slim_token_bondi_policy_modifier0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policy_modifier.h>

SLIM_ROM slim_char cSlim_TokenName_BONDI_POLICY_MODIFIER[] = {
	115, 99,104,101,109,101,  0, 97,117,116,104,111,114,105,116,121,
	  0,115, 99,104,101,109,101, 45, 97,117,116,104,111,114,105,116,
	121,  0,104,111,115,116,  0,112, 97,116,104,  0,
};

SLIM_ROM TBONDIPolicyXMLModifierInfo cSlim_Token_BONDI_POLICY_MODIFIER[] = {
{ { SLIM_TKOFF_BONDI_POLICY_MODIFIER_scheme, 49247, SLIM_TKID_BONDI_POLICY_MODIFIER_authority, SLIM_TKID_BONDI_POLICY_MODIFIER_scheme, SLIM_TKLEN_BONDI_POLICY_MODIFIER_scheme } },
{ { SLIM_TKOFF_BONDI_POLICY_MODIFIER_authority, 7487, SLIM_TKID_BONDI_POLICY_MODIFIER_path, SLIM_TKID_BONDI_POLICY_MODIFIER_authority, SLIM_TKLEN_BONDI_POLICY_MODIFIER_authority } },
{ { SLIM_TKOFF_BONDI_POLICY_MODIFIER_scheme_authority, 55811, SLIM_TOKEN_NONEXT, SLIM_TKID_BONDI_POLICY_MODIFIER_scheme_authority, SLIM_TKLEN_BONDI_POLICY_MODIFIER_scheme_authority } },
{ { SLIM_TKOFF_BONDI_POLICY_MODIFIER_host, 38768, SLIM_TOKEN_NONEXT, SLIM_TKID_BONDI_POLICY_MODIFIER_host, SLIM_TKLEN_BONDI_POLICY_MODIFIER_host } },
{ { SLIM_TKOFF_BONDI_POLICY_MODIFIER_path, 33855, SLIM_TOKEN_NONEXT, SLIM_TKID_BONDI_POLICY_MODIFIER_path, SLIM_TKLEN_BONDI_POLICY_MODIFIER_path } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_BONDI_POLICY_MODIFIER[] = {
	SLIM_TKID_BONDI_POLICY_MODIFIER_host,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_BONDI_POLICY_MODIFIER_scheme_authority,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_BONDI_POLICY_MODIFIER_scheme,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_BONDI_POLICY_MODIFIER = {
	sizeof(TBONDIPolicyXMLModifierInfo), 16, 15
};

TBONDIPolicyXMLModifierInfo *
BONDIPolicyXMLModifierInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_BONDI_POLICY_MODIFIER,
		(slim_char *)cSlim_TokenName_BONDI_POLICY_MODIFIER, (slim_byte *)cSlim_Token_BONDI_POLICY_MODIFIER,
		(slim_short *)cSlim_TokenHashTable_BONDI_POLICY_MODIFIER, in_s, in_slen);
}
