/*
	slim_token_contel0.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/www/ml/feed/contel.h>

#ifdef SLIM_CONFIG_USE_RSS

SLIM_ROM slim_char cSlim_TokenName_CONTEL[] = {
	101,110, 99,111,100,101,100,  0,101,110, 99,111,100,105,110,103,
	  0,102,111,114,109, 97,116,  0,105,116,101,109,  0,105,116,101,
	109,115,  0,
};

SLIM_ROM TContElementInfo cSlim_Token_CONTEL[] = {
{ { SLIM_TKOFF_CONTEL_encoded, 38518, SLIM_TKID_CONTEL_item, SLIM_TKID_CONTEL_encoded, SLIM_TKLEN_CONTEL_encoded } },
{ { SLIM_TKOFF_CONTEL_encoding, 1716, SLIM_TOKEN_NONEXT, SLIM_TKID_CONTEL_encoding, SLIM_TKLEN_CONTEL_encoding } },
{ { SLIM_TKOFF_CONTEL_format, 49587, SLIM_TKID_CONTEL_items, SLIM_TKID_CONTEL_format, SLIM_TKLEN_CONTEL_format } },
{ { SLIM_TKOFF_CONTEL_item, 65434, SLIM_TOKEN_NONEXT, SLIM_TKID_CONTEL_item, SLIM_TKLEN_CONTEL_item } },
{ { SLIM_TKOFF_CONTEL_items, 43219, SLIM_TOKEN_NONEXT, SLIM_TKID_CONTEL_items, SLIM_TKLEN_CONTEL_items } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_CONTEL[] = {
	SLIM_TKID_CONTEL_encoding,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_CONTEL_encoded,
	SLIM_TKID_CONTEL_format,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_CONTEL = {
	sizeof(TContElementInfo), 4, 3
};

TContElementInfo *
ContElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_CONTEL,
		(slim_char *)cSlim_TokenName_CONTEL, (slim_byte *)cSlim_Token_CONTEL,
		(slim_short *)cSlim_TokenHashTable_CONTEL, in_s, in_slen);
}
#endif

