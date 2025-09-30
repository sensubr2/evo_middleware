/*
	slim_token_xmlat0.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/token/xmlat.h>

SLIM_ROM slim_char cSlim_TokenName_XMLAT[] = {
	 98, 97,115,101,  0,105,100,  0,108, 97,110,103,  0,115,112, 97,
	 99,101,  0,
};

SLIM_ROM TXMLAttrInfo cSlim_Token_XMLAT[] = {
{ { SLIM_TKOFF_XMLAT_base, 58237, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAT_base, SLIM_TKLEN_XMLAT_base } },
{ { SLIM_TKOFF_XMLAT_id, 45575, SLIM_TKID_XMLAT_lang, SLIM_TKID_XMLAT_id, SLIM_TKLEN_XMLAT_id } },
{ { SLIM_TKOFF_XMLAT_lang, 12291, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAT_lang, SLIM_TKLEN_XMLAT_lang } },
{ { SLIM_TKOFF_XMLAT_space, 22754, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAT_space, SLIM_TKLEN_XMLAT_space } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_XMLAT[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_XMLAT_base,
	SLIM_TKID_XMLAT_space,
	SLIM_TKID_XMLAT_id,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_XMLAT = {
	sizeof(TXMLAttrInfo), 4, 3
};

TXMLAttrInfo *
XMLAttrInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_XMLAT,
		(slim_char *)cSlim_TokenName_XMLAT, (slim_byte *)cSlim_Token_XMLAT,
		(slim_short *)cSlim_TokenHashTable_XMLAT, in_s, in_slen);
}
