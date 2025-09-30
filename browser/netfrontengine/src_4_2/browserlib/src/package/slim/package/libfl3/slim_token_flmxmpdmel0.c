/*
	slim_token_flmxmpdmel0.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: $ */

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/package/fl3/flmxmpdmel.h>

SLIM_ROM slim_char cSlim_TokenName_FLMXMPDMEL[] = {
	 99,111,112,121,114,105,103,104,116,  0,
};

SLIM_ROM TFLMXMPDMElementInfo cSlim_Token_FLMXMPDMEL[] = {
{ { SLIM_TKOFF_FLMXMPDMEL_copyright, 32216, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMXMPDMEL_copyright, SLIM_TKLEN_FLMXMPDMEL_copyright } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_FLMXMPDMEL[] = {
	SLIM_TKID_FLMXMPDMEL_copyright,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_FLMXMPDMEL = {
	sizeof(TFLMXMPDMElementInfo), 1, 0
};

TFLMXMPDMElementInfo *
FLMXMPDMElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_FLMXMPDMEL,
		(slim_char *)cSlim_TokenName_FLMXMPDMEL, (slim_byte *)cSlim_Token_FLMXMPDMEL,
		(slim_short *)cSlim_TokenHashTable_FLMXMPDMEL, in_s, in_slen);
}
