/*
	slim_token_flmxmpmmel0.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: $ */

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/package/fl3/flmxmpmmel.h>

SLIM_ROM slim_char cSlim_TokenName_FLMXMPMMEL[] = {
	 86,101,114,115,105,111,110, 73, 68,  0,
};

SLIM_ROM TFLMXMPMMElementInfo cSlim_Token_FLMXMPMMEL[] = {
{ { SLIM_TKOFF_FLMXMPMMEL_VersionID, 54319, SLIM_TOKEN_NONEXT, SLIM_TKID_FLMXMPMMEL_VersionID, SLIM_TKLEN_FLMXMPMMEL_VersionID } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_FLMXMPMMEL[] = {
	SLIM_TKID_FLMXMPMMEL_VersionID,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_FLMXMPMMEL = {
	sizeof(TFLMXMPMMElementInfo), 1, 0
};

TFLMXMPMMElementInfo *
FLMXMPMMElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_FLMXMPMMEL,
		(slim_char *)cSlim_TokenName_FLMXMPMMEL, (slim_byte *)cSlim_Token_FLMXMPMMEL,
		(slim_short *)cSlim_TokenHashTable_FLMXMPMMEL, in_s, in_slen);
}
