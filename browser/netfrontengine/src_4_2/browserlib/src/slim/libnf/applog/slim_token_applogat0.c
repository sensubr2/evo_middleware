/*
	slim_token_applogat0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/nf/applog/applogat.h>

#ifdef SLIM_CONFIG_USE_APPLOG

SLIM_ROM slim_char cSlim_TokenName_APPLOGAT[] = {
	105,100,  0,
};

SLIM_ROM TAppLogXMLAttributeInfo cSlim_Token_APPLOGAT[] = {
{ { SLIM_TKOFF_APPLOGAT_id, 45575, SLIM_TOKEN_NONEXT, SLIM_TKID_APPLOGAT_id, SLIM_TKLEN_APPLOGAT_id } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_APPLOGAT[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_APPLOGAT_id,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_APPLOGAT = {
	sizeof(TAppLogXMLAttributeInfo), 16, 15
};

TAppLogXMLAttributeInfo *
AppLogXMLAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_APPLOGAT,
		(slim_char *)cSlim_TokenName_APPLOGAT, (slim_byte *)cSlim_Token_APPLOGAT,
		(slim_short *)cSlim_TokenHashTable_APPLOGAT, in_s, in_slen);
}

#endif /* SLIM_CONFIG_USE_APPLOG */
