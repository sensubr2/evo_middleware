/*
	slim_token_cehtel0.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/token/cehtel.h>

#include <slim/private/www/dom1ifid.h>

SLIM_ROM slim_char cSlim_TokenName_CEHTEL[] = {
	111,112,  0,
};

SLIM_ROM TCEHTMLElementInfo cSlim_Token_CEHTEL[] = {
{ { SLIM_TKOFF_CEHTEL_op, 5058, SLIM_TOKEN_NONEXT, SLIM_TKID_CEHTEL_ID_op, SLIM_TKLEN_CEHTEL_op },
	SLIM_HTELEM_PARSER_A, 0, SLIM_DOM1_IF_HTMLAnchorElement },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_CEHTEL[] = {
	SLIM_TKID_CEHTEL_op,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_CEHTEL = {
	sizeof(TCEHTMLElementInfo), 1, 0
};

TCEHTMLElementInfo *
CEHTMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_CEHTEL,
		(slim_char *)cSlim_TokenName_CEHTEL, (slim_byte *)cSlim_Token_CEHTEL,
		(slim_short *)cSlim_TokenHashTable_CEHTEL, in_s, in_slen);
}
