/*
	slim_token_wpresel0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/widget/widgetplayer/widget/wpresel.h>

SLIM_ROM slim_char cSlim_TokenName_WPRESEL[] = {
	110,102,119,  0,112,108, 97,121,101,114,  0,
};

SLIM_ROM TWPlayerResXMLElementInfo cSlim_Token_WPRESEL[] = {
{ { SLIM_TKOFF_WPRESEL_nfw, 22796, SLIM_TOKEN_NONEXT, SLIM_TKID_WPRESEL_nfw, SLIM_TKLEN_WPRESEL_nfw } },
{ { SLIM_TKOFF_WPRESEL_player, 23938, SLIM_TOKEN_NONEXT, SLIM_TKID_WPRESEL_player, SLIM_TKLEN_WPRESEL_player } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_WPRESEL[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WPRESEL_player,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WPRESEL_nfw,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_WPRESEL = {
	sizeof(TWPlayerResXMLElementInfo), 16, 15
};

TWPlayerResXMLElementInfo *
WPlayerResXMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_WPRESEL,
		(slim_char *)cSlim_TokenName_WPRESEL, (slim_byte *)cSlim_Token_WPRESEL,
		(slim_short *)cSlim_TokenHashTable_WPRESEL, in_s, in_slen);
}
