/*
	slim_token_flmswfel0.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: $ */

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/package/fl3/flmswfel.h>

SLIM_ROM slim_char cSlim_TokenName_FLMSWFEL[] = {
	 98,103, 97,108,112,104, 97,  0,102,111,114,119, 97,114,100,108,
	111, 99,107,  0,105, 99,111,110,  0,109, 97,120,115,116,111,114,
	 97,103,101,  0,111,112,116,105,111,110,  0,112,114,111,102,105,
	108,101,  0,114,101,115,111,108,117,116,105,111,110,  0,116,121,
	112,101,  0,
};

SLIM_ROM TFLMSWFElementInfo cSlim_Token_FLMSWFEL[] = {
{ { SLIM_TKOFF_FLMSWFEL_bgalpha, 16408, SLIM_TKID_FLMSWFEL_resolution, SLIM_TKID_FLMSWFEL_bgalpha, SLIM_TKLEN_FLMSWFEL_bgalpha } },
{ { SLIM_TKOFF_FLMSWFEL_forwardlock, 13155, SLIM_TKID_FLMSWFEL_option, SLIM_TKID_FLMSWFEL_forwardlock, SLIM_TKLEN_FLMSWFEL_forwardlock } },
{ { SLIM_TKOFF_FLMSWFEL_icon, 49978, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMSWFEL_icon, SLIM_TKLEN_FLMSWFEL_icon } },
{ { SLIM_TKOFF_FLMSWFEL_maxstorage, 17980, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMSWFEL_maxstorage, SLIM_TKLEN_FLMSWFEL_maxstorage } },
{ { SLIM_TKOFF_FLMSWFEL_option, 4403, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMSWFEL_option, SLIM_TKLEN_FLMSWFEL_option } },
{ { SLIM_TKOFF_FLMSWFEL_profile, 58433, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMSWFEL_profile, SLIM_TKLEN_FLMSWFEL_profile } },
{ { SLIM_TKOFF_FLMSWFEL_resolution, 54552, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMSWFEL_resolution, SLIM_TKLEN_FLMSWFEL_resolution } },
{ { SLIM_TKOFF_FLMSWFEL_type, 54743, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMSWFEL_type, SLIM_TKLEN_FLMSWFEL_type } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_FLMSWFEL[] = {
	SLIM_TKID_FLMSWFEL_bgalpha,
	SLIM_TKID_FLMSWFEL_profile,
	SLIM_TKID_FLMSWFEL_icon,
	SLIM_TKID_FLMSWFEL_forwardlock,
	SLIM_TKID_FLMSWFEL_maxstorage,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_FLMSWFEL_type,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_FLMSWFEL = {
	sizeof(TFLMSWFElementInfo), 8, 7
};

TFLMSWFElementInfo *
FLMSWFElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_FLMSWFEL,
		(slim_char *)cSlim_TokenName_FLMSWFEL, (slim_byte *)cSlim_Token_FLMSWFEL,
		(slim_short *)cSlim_TokenHashTable_FLMSWFEL, in_s, in_slen);
}
