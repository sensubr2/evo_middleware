/*
	slim_token_wcresat0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/widget/widgetplayer/widget/wcresat.h>

SLIM_ROM slim_char cSlim_TokenName_WCRESAT[] = {
	110, 97,109,101,  0,105,100,  0,116,105,116,108,101,  0,118,101,
	114,115,105,111,110,  0,115,116, 97,116,117,115,  0,117,112,100,
	 97,116,101,117,114,108,  0,
};

SLIM_ROM TWContentResXMLAttributeInfo cSlim_Token_WCRESAT[] = {
{ { SLIM_TKOFF_WCRESAT_name, 26321, SLIM_TOKEN_NONEXT, SLIM_TKID_WCRESAT_name, SLIM_TKLEN_WCRESAT_name } },
{ { SLIM_TKOFF_WCRESAT_id, 45575, SLIM_TOKEN_NONEXT, SLIM_TKID_WCRESAT_id, SLIM_TKLEN_WCRESAT_id } },
{ { SLIM_TKOFF_WCRESAT_title, 50745, SLIM_TOKEN_NONEXT, SLIM_TKID_WCRESAT_title, SLIM_TKLEN_WCRESAT_title } },
{ { SLIM_TKOFF_WCRESAT_version, 5980, SLIM_TOKEN_NONEXT, SLIM_TKID_WCRESAT_version, SLIM_TKLEN_WCRESAT_version } },
{ { SLIM_TKOFF_WCRESAT_status, 60819, SLIM_TOKEN_NONEXT, SLIM_TKID_WCRESAT_status, SLIM_TKLEN_WCRESAT_status } },
{ { SLIM_TKOFF_WCRESAT_updateurl, 50042, SLIM_TOKEN_NONEXT, SLIM_TKID_WCRESAT_updateurl, SLIM_TKLEN_WCRESAT_updateurl } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_WCRESAT[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WCRESAT_name,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WCRESAT_status,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WCRESAT_id,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WCRESAT_title,
	SLIM_TKID_WCRESAT_updateurl,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WCRESAT_version,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_WCRESAT = {
	sizeof(TWContentResXMLAttributeInfo), 16, 15
};

TWContentResXMLAttributeInfo *
WContentResXMLAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_WCRESAT,
		(slim_char *)cSlim_TokenName_WCRESAT, (slim_byte *)cSlim_Token_WCRESAT,
		(slim_short *)cSlim_TokenHashTable_WCRESAT, in_s, in_slen);
}
