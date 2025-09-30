/*
	slim_token_rssat0.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/www/ml/feed/rssat.h>

#ifdef SLIM_CONFIG_USE_RSS

SLIM_ROM slim_char cSlim_TokenName_RSSAT[] = {
	100,111,109, 97,105,110,  0,105,115, 80,101,114,109, 97, 76,105,
	110,107,  0,108,101,110,103,116,104,  0,112, 97,116,104,  0,112,
	111,114,116,  0,112,114,111,116,111, 99,111,108,  0,114,101,103,
	105,115,116,101,114, 80,114,111, 99,101,100,117,114,101,  0,116,
	121,112,101,  0,117,114,108,  0,118,101,114,115,105,111,110,  0,
};

SLIM_ROM TRSSAttrInfo cSlim_Token_RSSAT[] = {
{ { SLIM_TKOFF_RSSAT_domain, 58531, SLIM_TKID_RSSAT_protocol, SLIM_TKID_RSSAT_domain, SLIM_TKLEN_RSSAT_domain },
	SLIM_RSS_ELAT_FLAG_092|SLIM_RSS_ELAT_FLAG_093|SLIM_RSS_ELAT_FLAG_200 },
{ { SLIM_TKOFF_RSSAT_isPermaLink, 50985, SLIM_TOKEN_NONEXT, SLIM_TKID_RSSAT_isPermaLink, SLIM_TKLEN_RSSAT_isPermaLink },
	SLIM_RSS_ELAT_FLAG_200 },
{ { SLIM_TKOFF_RSSAT_length, 50485, SLIM_TOKEN_NONEXT, SLIM_TKID_RSSAT_length, SLIM_TKLEN_RSSAT_length },
	SLIM_RSS_ELAT_FLAG_092|SLIM_RSS_ELAT_FLAG_093|SLIM_RSS_ELAT_FLAG_200 },
{ { SLIM_TKOFF_RSSAT_path, 33855, SLIM_TKID_RSSAT_type, SLIM_TKID_RSSAT_path, SLIM_TKLEN_RSSAT_path },
	SLIM_RSS_ELAT_FLAG_092|SLIM_RSS_ELAT_FLAG_093|SLIM_RSS_ELAT_FLAG_200 },
{ { SLIM_TKOFF_RSSAT_port, 22790, SLIM_TOKEN_NONEXT, SLIM_TKID_RSSAT_port, SLIM_TKLEN_RSSAT_port },
	SLIM_RSS_ELAT_FLAG_092|SLIM_RSS_ELAT_FLAG_093|SLIM_RSS_ELAT_FLAG_200 },
{ { SLIM_TKOFF_RSSAT_protocol, 62147, SLIM_TKID_RSSAT_url, SLIM_TKID_RSSAT_protocol, SLIM_TKLEN_RSSAT_protocol },
	SLIM_RSS_ELAT_FLAG_092|SLIM_RSS_ELAT_FLAG_093|SLIM_RSS_ELAT_FLAG_200 },
{ { SLIM_TKOFF_RSSAT_registerProcedure, 8176, SLIM_TOKEN_NONEXT, SLIM_TKID_RSSAT_registerProcedure, SLIM_TKLEN_RSSAT_registerProcedure },
	SLIM_RSS_ELAT_FLAG_092|SLIM_RSS_ELAT_FLAG_093|SLIM_RSS_ELAT_FLAG_200 },
{ { SLIM_TKOFF_RSSAT_type, 54743, SLIM_TOKEN_NONEXT, SLIM_TKID_RSSAT_type, SLIM_TKLEN_RSSAT_type },
	SLIM_RSS_ELAT_FLAG_092|SLIM_RSS_ELAT_FLAG_093|SLIM_RSS_ELAT_FLAG_200 },
{ { SLIM_TKOFF_RSSAT_url, 52987, SLIM_TOKEN_NONEXT, SLIM_TKID_RSSAT_url, SLIM_TKLEN_RSSAT_url },
	SLIM_RSS_ELAT_FLAG_092|SLIM_RSS_ELAT_FLAG_093|SLIM_RSS_ELAT_FLAG_200 },
{ { SLIM_TKOFF_RSSAT_version, 5980, SLIM_TOKEN_NONEXT, SLIM_TKID_RSSAT_version, SLIM_TKLEN_RSSAT_version },
	SLIM_RSS_ELAT_MASK_NONRDF },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_RSSAT[] = {
	SLIM_TKID_RSSAT_registerProcedure,
	SLIM_TKID_RSSAT_isPermaLink,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_RSSAT_domain,
	SLIM_TKID_RSSAT_version,
	SLIM_TKID_RSSAT_length,
	SLIM_TKID_RSSAT_port,
	SLIM_TKID_RSSAT_path,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_RSSAT = {
	sizeof(TRSSAttrInfo), 8, 7
};

TRSSAttrInfo *
RSSAttrInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_RSSAT,
		(slim_char *)cSlim_TokenName_RSSAT, (slim_byte *)cSlim_Token_RSSAT,
		(slim_short *)cSlim_TokenHashTable_RSSAT, in_s, in_slen);
}
#endif

