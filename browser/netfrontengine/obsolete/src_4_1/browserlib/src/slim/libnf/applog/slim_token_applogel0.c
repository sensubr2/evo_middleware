/*
	slim_token_applogel0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/nf/applog/applogel.h>

#ifdef SLIM_CONFIG_USE_APPLOG

SLIM_ROM slim_char cSlim_TokenName_APPLOGEL[] = {
	108,111,103,  0,101,110,116,114,121,  0,117,114,108,  0,109, 97,
	120,115,105,122,101,  0, 97,108,101,114,116,  0,109,105,110,116,
	104,114,101,115,104,111,108,100,  0,
};

SLIM_ROM TAppLogXMLElementInfo cSlim_Token_APPLOGEL[] = {
{ { SLIM_TKOFF_APPLOGEL_log, 41254, SLIM_TOKEN_NONEXT, SLIM_TKID_APPLOGEL_log, SLIM_TKLEN_APPLOGEL_log } },
{ { SLIM_TKOFF_APPLOGEL_entry, 15365, SLIM_TOKEN_NONEXT, SLIM_TKID_APPLOGEL_entry, SLIM_TKLEN_APPLOGEL_entry } },
{ { SLIM_TKOFF_APPLOGEL_url, 52987, SLIM_TOKEN_NONEXT, SLIM_TKID_APPLOGEL_url, SLIM_TKLEN_APPLOGEL_url } },
{ { SLIM_TKOFF_APPLOGEL_maxsize, 3732, SLIM_TOKEN_NONEXT, SLIM_TKID_APPLOGEL_maxsize, SLIM_TKLEN_APPLOGEL_maxsize } },
{ { SLIM_TKOFF_APPLOGEL_alert, 57885, SLIM_TOKEN_NONEXT, SLIM_TKID_APPLOGEL_alert, SLIM_TKLEN_APPLOGEL_alert } },
{ { SLIM_TKOFF_APPLOGEL_minthreshold, 25970, SLIM_TOKEN_NONEXT, SLIM_TKID_APPLOGEL_minthreshold, SLIM_TKLEN_APPLOGEL_minthreshold } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_APPLOGEL[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_APPLOGEL_minthreshold,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_APPLOGEL_maxsize,
	SLIM_TKID_APPLOGEL_entry,
	SLIM_TKID_APPLOGEL_log,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_APPLOGEL_url,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_APPLOGEL_alert,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_APPLOGEL = {
	sizeof(TAppLogXMLElementInfo), 16, 15
};

TAppLogXMLElementInfo *
AppLogXMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_APPLOGEL,
		(slim_char *)cSlim_TokenName_APPLOGEL, (slim_byte *)cSlim_Token_APPLOGEL,
		(slim_short *)cSlim_TokenHashTable_APPLOGEL, in_s, in_slen);
}

#endif /* SLIM_CONFIG_USE_APPLOG */
