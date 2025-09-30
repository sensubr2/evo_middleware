/*
	slim_token_cssak0.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */

#include <slim/libcore.h>
#include <slim/private/token/cssak.h>

SLIM_ROM slim_char cSlim_TokenName_CSSAK[] = {
	105,109,112,111,114,116,  0,112, 97,103,101,  0,109,101,100,105,
	 97,  0,102,111,110,116, 45,102, 97, 99,101,  0, 99,104, 97,114,
	115,101,116,  0,
};

SLIM_ROM TCSSAtKeywordInfo cSlim_Token_CSSAK[] = {
{ { SLIM_TKOFF_CSSAK_import, 56801, SLIM_TKID_CSSAK_page, SLIM_TKID_CSSAK_import, SLIM_TKLEN_CSSAK_import } },
{ { SLIM_TKOFF_CSSAK_page, 26689, SLIM_TOKEN_NONEXT, SLIM_TKID_CSSAK_page, SLIM_TKLEN_CSSAK_page } },
{ { SLIM_TKOFF_CSSAK_media, 15070, SLIM_TOKEN_NONEXT, SLIM_TKID_CSSAK_media, SLIM_TKLEN_CSSAK_media } },
{ { SLIM_TKOFF_CSSAK_font_face, 53984, SLIM_TKID_CSSAK_charset, SLIM_TKID_CSSAK_font_face, SLIM_TKLEN_CSSAK_font_face } },
{ { SLIM_TKOFF_CSSAK_charset, 43608, SLIM_TOKEN_NONEXT, SLIM_TKID_CSSAK_charset, SLIM_TKLEN_CSSAK_charset } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_CSSAK[] = {
	SLIM_TKID_CSSAK_font_face,
	SLIM_TKID_CSSAK_import,
	SLIM_TKID_CSSAK_media,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_CSSAK = {
	sizeof(TCSSAtKeywordInfo), 4, 3
};

TCSSAtKeywordInfo *
CSSAtKeywordInfo_FindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_FindSS((TTokenDict *)&cSlim_TokenDict_CSSAK,
		(slim_char *)cSlim_TokenName_CSSAK, (slim_byte *)cSlim_Token_CSSAK,
		(slim_short *)cSlim_TokenHashTable_CSSAK, in_s, in_slen);
}
