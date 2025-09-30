/*
	slim_token_wcresel0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/widget/widgetplayer/widget/wcresel.h>

SLIM_ROM slim_char cSlim_TokenName_WCRESEL[] = {
	110,102,119,  0,119,105,100,103,101,116,  0,117,112,100, 97,116,
	101,  0, 98,108, 97, 99,107,108,105,115,116,101,100,  0,102, 97,
	108,115,105,102,105,101,100,  0,
};

SLIM_ROM TWContentResXMLElementInfo cSlim_Token_WCRESEL[] = {
{ { SLIM_TKOFF_WCRESEL_nfw, 22796, SLIM_TOKEN_NONEXT, SLIM_TKID_WCRESEL_nfw, SLIM_TKLEN_WCRESEL_nfw } },
{ { SLIM_TKOFF_WCRESEL_widget, 10358, SLIM_TOKEN_NONEXT, SLIM_TKID_WCRESEL_widget, SLIM_TKLEN_WCRESEL_widget } },
{ { SLIM_TKOFF_WCRESEL_update, 65249, SLIM_TOKEN_NONEXT, SLIM_TKID_WCRESEL_update, SLIM_TKLEN_WCRESEL_update } },
{ { SLIM_TKOFF_WCRESEL_blacklisted, 42669, SLIM_TOKEN_NONEXT, SLIM_TKID_WCRESEL_blacklisted, SLIM_TKLEN_WCRESEL_blacklisted } },
{ { SLIM_TKOFF_WCRESEL_falsified, 17413, SLIM_TOKEN_NONEXT, SLIM_TKID_WCRESEL_falsified, SLIM_TKLEN_WCRESEL_falsified } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_WCRESEL[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WCRESEL_update,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WCRESEL_falsified,
	SLIM_TKID_WCRESEL_widget,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WCRESEL_nfw,
	SLIM_TKID_WCRESEL_blacklisted,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_WCRESEL = {
	sizeof(TWContentResXMLElementInfo), 16, 15
};

TWContentResXMLElementInfo *
WContentResXMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_WCRESEL,
		(slim_char *)cSlim_TokenName_WCRESEL, (slim_byte *)cSlim_Token_WCRESEL,
		(slim_short *)cSlim_TokenHashTable_WCRESEL, in_s, in_slen);
}
