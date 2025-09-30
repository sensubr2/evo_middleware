/*
	slim_token_dcel0.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/www/ml/feed/dcel.h>

#ifdef SLIM_CONFIG_USE_RSS

SLIM_ROM slim_char cSlim_TokenName_DCEL[] = {
	 99,111,110,116,114,105, 98,117,116,111,114,  0, 99,111,118,101,
	114, 97,103,101,  0, 99,114,101, 97,116,111,114,  0,100, 97,116,
	101,  0,100,101,115, 99,114,105,112,116,105,111,110,  0,102,111,
	114,109, 97,116,  0,105,100,101,110,116,105,102,105,101,114,  0,
	108, 97,110,103,117, 97,103,101,  0,112,117, 98,108,105,115,104,
	101,114,  0,114,101,108, 97,116,105,111,110,  0,114,105,103,104,
	116,115,  0,115,111,117,114, 99,101,  0,115,117, 98,106,101, 99,
	116,  0,116,105,116,108,101,  0,116,121,112,101,  0,
};

SLIM_ROM TDCElementInfo cSlim_Token_DCEL[] = {
{ { SLIM_TKOFF_DCEL_contributor, 41724, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_contributor, SLIM_TKLEN_DCEL_contributor } },
{ { SLIM_TKOFF_DCEL_coverage, 40797, SLIM_TKID_DCEL_relation, SLIM_TKID_DCEL_coverage, SLIM_TKLEN_DCEL_coverage } },
{ { SLIM_TKOFF_DCEL_creator, 49498, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_creator, SLIM_TKLEN_DCEL_creator } },
{ { SLIM_TKOFF_DCEL_date, 24361, SLIM_TKID_DCEL_title, SLIM_TKID_DCEL_date, SLIM_TKLEN_DCEL_date } },
{ { SLIM_TKOFF_DCEL_description, 34133, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_description, SLIM_TKLEN_DCEL_description } },
{ { SLIM_TKOFF_DCEL_format, 49587, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_format, SLIM_TKLEN_DCEL_format } },
{ { SLIM_TKOFF_DCEL_identifier, 1922, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_identifier, SLIM_TKLEN_DCEL_identifier } },
{ { SLIM_TKOFF_DCEL_language, 50599, SLIM_TKID_DCEL_publisher, SLIM_TKID_DCEL_language, SLIM_TKLEN_DCEL_language } },
{ { SLIM_TKOFF_DCEL_publisher, 58167, SLIM_TKID_DCEL_type, SLIM_TKID_DCEL_publisher, SLIM_TKLEN_DCEL_publisher } },
{ { SLIM_TKOFF_DCEL_relation, 56957, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_relation, SLIM_TKLEN_DCEL_relation } },
{ { SLIM_TKOFF_DCEL_rights, 54606, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_rights, SLIM_TKLEN_DCEL_rights } },
{ { SLIM_TKOFF_DCEL_source, 25105, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_source, SLIM_TKLEN_DCEL_source } },
{ { SLIM_TKOFF_DCEL_subject, 27638, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_subject, SLIM_TKLEN_DCEL_subject } },
{ { SLIM_TKOFF_DCEL_title, 50745, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_title, SLIM_TKLEN_DCEL_title } },
{ { SLIM_TKOFF_DCEL_type, 54743, SLIM_TOKEN_NONEXT, SLIM_TKID_DCEL_type, SLIM_TKLEN_DCEL_type } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_DCEL[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DCEL_source,
	SLIM_TKID_DCEL_identifier,
	SLIM_TKID_DCEL_format,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DCEL_description,
	SLIM_TKID_DCEL_subject,
	SLIM_TKID_DCEL_language,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DCEL_date,
	SLIM_TKID_DCEL_creator,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DCEL_contributor,
	SLIM_TKID_DCEL_coverage,
	SLIM_TKID_DCEL_rights,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_DCEL = {
	sizeof(TDCElementInfo), 16, 15
};

TDCElementInfo *
DCElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_DCEL,
		(slim_char *)cSlim_TokenName_DCEL, (slim_byte *)cSlim_Token_DCEL,
		(slim_short *)cSlim_TokenHashTable_DCEL, in_s, in_slen);
}
#endif

