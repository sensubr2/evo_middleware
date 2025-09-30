/*
	slim_token_flmxlinkat0.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: $ */

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/package/fl3/flmxlinkat.h>

SLIM_ROM slim_char cSlim_TokenName_FLMXLINKAT[] = {
	104,114,101,102,  0,
};

SLIM_ROM TFLMXLINKAttributeInfo cSlim_Token_FLMXLINKAT[] = {
{ { SLIM_TKOFF_FLMXLINKAT_href, 5176, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMXLINKAT_href, SLIM_TKLEN_FLMXLINKAT_href } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_FLMXLINKAT[] = {
	SLIM_TKID_FLMXLINKAT_href,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_FLMXLINKAT = {
	sizeof(TFLMXLINKAttributeInfo), 1, 0
};

TFLMXLINKAttributeInfo *
FLMXLINKAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_FLMXLINKAT,
		(slim_char *)cSlim_TokenName_FLMXLINKAT, (slim_byte *)cSlim_Token_FLMXLINKAT,
		(slim_short *)cSlim_TokenHashTable_FLMXLINKAT, in_s, in_slen);
}
