/*
	slim_token_hpdrqst0.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/package/push/hpdrqst.h>

SLIM_ROM slim_char cSlim_TokenName_HPDRQST[] = {
	 71, 69, 84,  0, 72, 69, 65, 68,  0, 80, 79, 83, 84,  0, 79, 80,
	 84, 73, 79, 78, 83,  0,
};

SLIM_ROM THTTPDRequestInfo cSlim_Token_HPDRQST[] = {
{ { SLIM_TKOFF_HPDRQST_GET, 18486, SLIM_TOKEN_NONEXT, SLIM_TKID_HPDRQST_GET, SLIM_TKLEN_HPDRQST_GET },
	slim_false },
{ { SLIM_TKOFF_HPDRQST_HEAD, 34041, SLIM_TKID_HPDRQST_POST, SLIM_TKID_HPDRQST_HEAD, SLIM_TKLEN_HPDRQST_HEAD },
	slim_false },
{ { SLIM_TKOFF_HPDRQST_POST, 28729, SLIM_TOKEN_NONEXT, SLIM_TKID_HPDRQST_POST, SLIM_TKLEN_HPDRQST_POST },
	slim_true },
{ { SLIM_TKOFF_HPDRQST_OPTIONS, 21439, SLIM_TOKEN_NONEXT, SLIM_TKID_HPDRQST_OPTIONS, SLIM_TKLEN_HPDRQST_OPTIONS },
	slim_false },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_HPDRQST[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_HPDRQST_HEAD,
	SLIM_TKID_HPDRQST_GET,
	SLIM_TKID_HPDRQST_OPTIONS,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_HPDRQST = {
	sizeof(THTTPDRequestInfo), 4, 3
};

THTTPDRequestInfo *
HTTPDRequestInfo_FindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_FindSS((TTokenDict *)&cSlim_TokenDict_HPDRQST,
		(slim_char *)cSlim_TokenName_HPDRQST, (slim_byte *)cSlim_Token_HPDRQST,
		(slim_short *)cSlim_TokenHashTable_HPDRQST, in_s, in_slen);
}
