/*
	slim_token_hpdhead0.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/package/push/hpdhead.h>

SLIM_ROM slim_char cSlim_TokenName_HPDHEAD[] = {
	 68, 97,116,101,  0, 67,111,110,116,101,110,116, 45, 84,121,112,
	101,  0, 67,111,110,116,101,110,116, 45, 76,101,110,103,116,104,
	  0, 72,111,115,116,  0, 76, 97,115,116, 45, 77,111,100,105,102,
	105,101,100,  0, 88, 45, 87, 97,112, 45, 67, 80, 73, 84, 97,103,
	  0, 88, 45, 87, 97,112, 45, 80,117,115,104, 45, 83,116, 97,116,
	117,115,  0, 88, 45, 87, 97,112, 45, 80,117,115,104, 45, 80,114,
	111,118, 85, 82, 76,  0, 88, 45, 87, 97,112, 45, 65,117,116,104,
	101,110,116,105, 99, 97,116,101,  0, 88, 45, 87, 97,112, 45, 80,
	117,115,104, 45, 73,110,102,111,  0, 88, 45, 87, 97,112, 45, 65,
	112,112,108,105, 99, 97,116,105,111,110, 45, 73,100,  0, 88, 45,
	 87, 97,112, 45, 73,110,105,116,105, 97,116,111,114, 45, 85, 82,
	 73,  0,
};

SLIM_ROM THTTPDHeaderInfo cSlim_Token_HPDHEAD[] = {
{ { SLIM_TKOFF_HPDHEAD_Date, 24361, SLIM_TKID_HPDHEAD_X_Wap_Application_Id, SLIM_TKID_HPDHEAD_Date, SLIM_TKLEN_HPDHEAD_Date } },
{ { SLIM_TKOFF_HPDHEAD_Content_Type, 52708, SLIM_TOKEN_NONEXT, SLIM_TKID_HPDHEAD_Content_Type, SLIM_TKLEN_HPDHEAD_Content_Type } },
{ { SLIM_TKOFF_HPDHEAD_Content_Length, 51098, SLIM_TOKEN_NONEXT, SLIM_TKID_HPDHEAD_Content_Length, SLIM_TKLEN_HPDHEAD_Content_Length } },
{ { SLIM_TKOFF_HPDHEAD_Host, 38768, SLIM_TKID_HPDHEAD_Last_Modified, SLIM_TKID_HPDHEAD_Host, SLIM_TKLEN_HPDHEAD_Host } },
{ { SLIM_TKOFF_HPDHEAD_Last_Modified, 9224, SLIM_TKID_HPDHEAD_X_Wap_Authenticate, SLIM_TKID_HPDHEAD_Last_Modified, SLIM_TKLEN_HPDHEAD_Last_Modified } },
{ { SLIM_TKOFF_HPDHEAD_X_Wap_CPITag, 17782, SLIM_TOKEN_NONEXT, SLIM_TKID_HPDHEAD_X_Wap_CPITag, SLIM_TKLEN_HPDHEAD_X_Wap_CPITag } },
{ { SLIM_TKOFF_HPDHEAD_X_Wap_Push_Status, 24405, SLIM_TKID_HPDHEAD_X_Wap_Initiator_URI, SLIM_TKID_HPDHEAD_X_Wap_Push_Status, SLIM_TKLEN_HPDHEAD_X_Wap_Push_Status } },
{ { SLIM_TKOFF_HPDHEAD_X_Wap_Push_ProvURL, 43011, SLIM_TKID_HPDHEAD_X_Wap_Push_Info, SLIM_TKID_HPDHEAD_X_Wap_Push_ProvURL, SLIM_TKLEN_HPDHEAD_X_Wap_Push_ProvURL } },
{ { SLIM_TKOFF_HPDHEAD_X_Wap_Authenticate, 35088, SLIM_TOKEN_NONEXT, SLIM_TKID_HPDHEAD_X_Wap_Authenticate, SLIM_TKLEN_HPDHEAD_X_Wap_Authenticate } },
{ { SLIM_TKOFF_HPDHEAD_X_Wap_Push_Info, 25907, SLIM_TOKEN_NONEXT, SLIM_TKID_HPDHEAD_X_Wap_Push_Info, SLIM_TKLEN_HPDHEAD_X_Wap_Push_Info } },
{ { SLIM_TKOFF_HPDHEAD_X_Wap_Application_Id, 24481, SLIM_TOKEN_NONEXT, SLIM_TKID_HPDHEAD_X_Wap_Application_Id, SLIM_TKLEN_HPDHEAD_X_Wap_Application_Id } },
{ { SLIM_TKOFF_HPDHEAD_X_Wap_Initiator_URI, 10357, SLIM_TOKEN_NONEXT, SLIM_TKID_HPDHEAD_X_Wap_Initiator_URI, SLIM_TKLEN_HPDHEAD_X_Wap_Initiator_URI } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_HPDHEAD[] = {
	SLIM_TKID_HPDHEAD_Host,
	SLIM_TKID_HPDHEAD_Date,
	SLIM_TKID_HPDHEAD_Content_Length,
	SLIM_TKID_HPDHEAD_X_Wap_Push_ProvURL,
	SLIM_TKID_HPDHEAD_Content_Type,
	SLIM_TKID_HPDHEAD_X_Wap_Push_Status,
	SLIM_TKID_HPDHEAD_X_Wap_CPITag,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_HPDHEAD = {
	sizeof(THTTPDHeaderInfo), 8, 7
};

THTTPDHeaderInfo *
HTTPDHeaderInfo_FindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_FindSS((TTokenDict *)&cSlim_TokenDict_HPDHEAD,
		(slim_char *)cSlim_TokenName_HPDHEAD, (slim_byte *)cSlim_Token_HPDHEAD,
		(slim_short *)cSlim_TokenHashTable_HPDHEAD, in_s, in_slen);
}
