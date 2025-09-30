/*
	slim_token_synel0.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/www/ml/feed/synel.h>

#ifdef SLIM_CONFIG_USE_RSS

SLIM_ROM slim_char cSlim_TokenName_SYNEL[] = {
	117,112,100, 97,116,101, 66, 97,115,101,  0,117,112,100, 97,116,
	101, 70,114,101,113,117,101,110, 99,121,  0,117,112,100, 97,116,
	101, 80,101,114,105,111,100,  0,
};

SLIM_ROM TSynElementInfo cSlim_Token_SYNEL[] = {
{ { SLIM_TKOFF_SYNEL_updateBase, 15873, SLIM_TKID_SYNEL_updateFrequency, SLIM_TKID_SYNEL_updateBase, SLIM_TKLEN_SYNEL_updateBase } },
{ { SLIM_TKOFF_SYNEL_updateFrequency, 32857, SLIM_TKID_SYNEL_updatePeriod, SLIM_TKID_SYNEL_updateFrequency, SLIM_TKLEN_SYNEL_updateFrequency } },
{ { SLIM_TKOFF_SYNEL_updatePeriod, 13989, SLIM_TOKEN_NONEXT, SLIM_TKID_SYNEL_updatePeriod, SLIM_TKLEN_SYNEL_updatePeriod } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_SYNEL[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_SYNEL_updateBase,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_SYNEL = {
	sizeof(TSynElementInfo), 2, 1
};

TSynElementInfo *
SynElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_SYNEL,
		(slim_char *)cSlim_TokenName_SYNEL, (slim_byte *)cSlim_Token_SYNEL,
		(slim_short *)cSlim_TokenHashTable_SYNEL, in_s, in_slen);
}
#endif

