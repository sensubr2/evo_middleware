/*
	slim_token_cssk0.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */

#include <slim/libcore.h>
#include <slim/private/token/cssk.h>

SLIM_ROM slim_char cSlim_TokenName_CSSK[] = {
	111,110,108,121,  0,110,111,116,  0, 97,110,100,  0,112,114,111,
	103,114,101,115,115,105,118,101,  0,105,110,116,101,114,108, 97,
	 99,101,  0,112,111,114,116,114, 97,105,116,  0,108, 97,110,100,
	115, 99, 97,112,101,  0,
};

SLIM_ROM TCSSKeywordInfo cSlim_Token_CSSK[] = {
{ { SLIM_TKOFF_CSSK_only, 34766, SLIM_TOKEN_NONEXT, SLIM_TKID_CSSK_only, SLIM_TKLEN_CSSK_only },
	/* media query syntax */ },
{ { SLIM_TKOFF_CSSK_not, 56043, SLIM_TOKEN_NONEXT, SLIM_TKID_CSSK_not, SLIM_TKLEN_CSSK_not },
	/* media query syntax */ },
{ { SLIM_TKOFF_CSSK_and, 55170, SLIM_TKID_CSSK_progressive, SLIM_TKID_CSSK_and, SLIM_TKLEN_CSSK_and },
	/* media query syntax */ },
{ { SLIM_TKOFF_CSSK_progressive, 35714, SLIM_TKID_CSSK_portrait, SLIM_TKID_CSSK_progressive, SLIM_TKLEN_CSSK_progressive },
	/* media feature:orientation */ },
{ { SLIM_TKOFF_CSSK_interlace, 53095, SLIM_TKID_CSSK_landscape, SLIM_TKID_CSSK_interlace, SLIM_TKLEN_CSSK_interlace },
	/* media feature:orientation */ },
{ { SLIM_TKOFF_CSSK_portrait, 52322, SLIM_TOKEN_NONEXT, SLIM_TKID_CSSK_portrait, SLIM_TKLEN_CSSK_portrait },
	/* media feature:scan */ },
{ { SLIM_TKOFF_CSSK_landscape, 10047, SLIM_TOKEN_NONEXT, SLIM_TKID_CSSK_landscape, SLIM_TKLEN_CSSK_landscape },
	/* media feature:scan */ },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_CSSK[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_CSSK_and,
	SLIM_TKID_CSSK_not,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_CSSK_only,
	SLIM_TKID_CSSK_interlace,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_CSSK = {
	sizeof(TCSSKeywordInfo), 8, 7
};

TCSSKeywordInfo *
CSSKeywordInfo_FindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_FindSS((TTokenDict *)&cSlim_TokenDict_CSSK,
		(slim_char *)cSlim_TokenName_CSSK, (slim_byte *)cSlim_Token_CSSK,
		(slim_short *)cSlim_TokenHashTable_CSSK, in_s, in_slen);
}
