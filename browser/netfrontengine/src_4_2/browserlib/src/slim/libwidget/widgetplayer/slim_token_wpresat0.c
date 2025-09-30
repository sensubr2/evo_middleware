/*
	slim_token_wpresat0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/widget/widgetplayer/widget/wpresat.h>

SLIM_ROM slim_char cSlim_TokenName_WPRESAT[] = {
	110, 97,109,101,  0,115,116, 97,116,117,115,  0,118,101,114,115,
	105,111,110,  0,117,112,100, 97,116,101,117,114,108,  0,104, 97,
	115,104,  0,
};

SLIM_ROM TWPlayerResXMLAttributeInfo cSlim_Token_WPRESAT[] = {
{ { SLIM_TKOFF_WPRESAT_name, 26321, SLIM_TOKEN_NONEXT, SLIM_TKID_WPRESAT_name, SLIM_TKLEN_WPRESAT_name } },
{ { SLIM_TKOFF_WPRESAT_status, 60819, SLIM_TOKEN_NONEXT, SLIM_TKID_WPRESAT_status, SLIM_TKLEN_WPRESAT_status } },
{ { SLIM_TKOFF_WPRESAT_version, 5980, SLIM_TOKEN_NONEXT, SLIM_TKID_WPRESAT_version, SLIM_TKLEN_WPRESAT_version } },
{ { SLIM_TKOFF_WPRESAT_updateurl, 50042, SLIM_TOKEN_NONEXT, SLIM_TKID_WPRESAT_updateurl, SLIM_TKLEN_WPRESAT_updateurl } },
{ { SLIM_TKOFF_WPRESAT_hash, 31271, SLIM_TOKEN_NONEXT, SLIM_TKID_WPRESAT_hash, SLIM_TKLEN_WPRESAT_hash } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_WPRESAT[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WPRESAT_name,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WPRESAT_status,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WPRESAT_hash,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WPRESAT_updateurl,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WPRESAT_version,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_WPRESAT = {
	sizeof(TWPlayerResXMLAttributeInfo), 16, 15
};

TWPlayerResXMLAttributeInfo *
WPlayerResXMLAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_WPRESAT,
		(slim_char *)cSlim_TokenName_WPRESAT, (slim_byte *)cSlim_Token_WPRESAT,
		(slim_short *)cSlim_TokenHashTable_WPRESAT, in_s, in_slen);
}
