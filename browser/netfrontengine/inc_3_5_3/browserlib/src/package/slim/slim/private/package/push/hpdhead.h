/*
	hpdhead.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_HPDHEAD_H
#define SLIM_TOKEN_HPDHEAD_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/package/push/hpdheadid.h>

SLIM_BEGIN_C_LINKAGE

struct THTTPDHeaderInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct THTTPDHeaderInfo_ THTTPDHeaderInfo;

#define SLIM_TKOFF_BASE_HPDHEAD0	(0)
#define SLIM_TKNAM_BASE_HPDHEAD0	((slim_char *)cSlim_TokenName_HPDHEAD)
#define SLIM_TKOFF_HPDHEAD_Date	(SLIM_TKOFF_BASE_HPDHEAD0 + 0)
#define SLIM_TKNAM_HPDHEAD_Date	(SLIM_TKNAM_BASE_HPDHEAD0 + 0)
#define SLIM_TKLEN_HPDHEAD_Date	(4)
#define SLIM_TOKEN_HPDHEAD_Date	(HTTPDHeaderInfo_GetItem(SLIM_TKID_HPDHEAD_Date))
#define SLIM_TKOFF_HPDHEAD_Content_Type	(SLIM_TKOFF_BASE_HPDHEAD0 + 5)
#define SLIM_TKNAM_HPDHEAD_Content_Type	(SLIM_TKNAM_BASE_HPDHEAD0 + 5)
#define SLIM_TKLEN_HPDHEAD_Content_Type	(12)
#define SLIM_TOKEN_HPDHEAD_Content_Type	(HTTPDHeaderInfo_GetItem(SLIM_TKID_HPDHEAD_Content_Type))
#define SLIM_TKOFF_HPDHEAD_Content_Length	(SLIM_TKOFF_BASE_HPDHEAD0 + 18)
#define SLIM_TKNAM_HPDHEAD_Content_Length	(SLIM_TKNAM_BASE_HPDHEAD0 + 18)
#define SLIM_TKLEN_HPDHEAD_Content_Length	(14)
#define SLIM_TOKEN_HPDHEAD_Content_Length	(HTTPDHeaderInfo_GetItem(SLIM_TKID_HPDHEAD_Content_Length))
#define SLIM_TKOFF_HPDHEAD_Host	(SLIM_TKOFF_BASE_HPDHEAD0 + 33)
#define SLIM_TKNAM_HPDHEAD_Host	(SLIM_TKNAM_BASE_HPDHEAD0 + 33)
#define SLIM_TKLEN_HPDHEAD_Host	(4)
#define SLIM_TOKEN_HPDHEAD_Host	(HTTPDHeaderInfo_GetItem(SLIM_TKID_HPDHEAD_Host))
#define SLIM_TKOFF_HPDHEAD_Last_Modified	(SLIM_TKOFF_BASE_HPDHEAD0 + 38)
#define SLIM_TKNAM_HPDHEAD_Last_Modified	(SLIM_TKNAM_BASE_HPDHEAD0 + 38)
#define SLIM_TKLEN_HPDHEAD_Last_Modified	(13)
#define SLIM_TOKEN_HPDHEAD_Last_Modified	(HTTPDHeaderInfo_GetItem(SLIM_TKID_HPDHEAD_Last_Modified))
#define SLIM_TKOFF_HPDHEAD_X_Wap_CPITag	(SLIM_TKOFF_BASE_HPDHEAD0 + 52)
#define SLIM_TKNAM_HPDHEAD_X_Wap_CPITag	(SLIM_TKNAM_BASE_HPDHEAD0 + 52)
#define SLIM_TKLEN_HPDHEAD_X_Wap_CPITag	(12)
#define SLIM_TOKEN_HPDHEAD_X_Wap_CPITag	(HTTPDHeaderInfo_GetItem(SLIM_TKID_HPDHEAD_X_Wap_CPITag))
#define SLIM_TKOFF_HPDHEAD_X_Wap_Push_Status	(SLIM_TKOFF_BASE_HPDHEAD0 + 65)
#define SLIM_TKNAM_HPDHEAD_X_Wap_Push_Status	(SLIM_TKNAM_BASE_HPDHEAD0 + 65)
#define SLIM_TKLEN_HPDHEAD_X_Wap_Push_Status	(17)
#define SLIM_TOKEN_HPDHEAD_X_Wap_Push_Status	(HTTPDHeaderInfo_GetItem(SLIM_TKID_HPDHEAD_X_Wap_Push_Status))
#define SLIM_TKOFF_HPDHEAD_X_Wap_Push_ProvURL	(SLIM_TKOFF_BASE_HPDHEAD0 + 83)
#define SLIM_TKNAM_HPDHEAD_X_Wap_Push_ProvURL	(SLIM_TKNAM_BASE_HPDHEAD0 + 83)
#define SLIM_TKLEN_HPDHEAD_X_Wap_Push_ProvURL	(18)
#define SLIM_TOKEN_HPDHEAD_X_Wap_Push_ProvURL	(HTTPDHeaderInfo_GetItem(SLIM_TKID_HPDHEAD_X_Wap_Push_ProvURL))
#define SLIM_TKOFF_HPDHEAD_X_Wap_Authenticate	(SLIM_TKOFF_BASE_HPDHEAD0 + 102)
#define SLIM_TKNAM_HPDHEAD_X_Wap_Authenticate	(SLIM_TKNAM_BASE_HPDHEAD0 + 102)
#define SLIM_TKLEN_HPDHEAD_X_Wap_Authenticate	(18)
#define SLIM_TOKEN_HPDHEAD_X_Wap_Authenticate	(HTTPDHeaderInfo_GetItem(SLIM_TKID_HPDHEAD_X_Wap_Authenticate))
#define SLIM_TKOFF_HPDHEAD_X_Wap_Push_Info	(SLIM_TKOFF_BASE_HPDHEAD0 + 121)
#define SLIM_TKNAM_HPDHEAD_X_Wap_Push_Info	(SLIM_TKNAM_BASE_HPDHEAD0 + 121)
#define SLIM_TKLEN_HPDHEAD_X_Wap_Push_Info	(15)
#define SLIM_TOKEN_HPDHEAD_X_Wap_Push_Info	(HTTPDHeaderInfo_GetItem(SLIM_TKID_HPDHEAD_X_Wap_Push_Info))
#define SLIM_TKOFF_HPDHEAD_X_Wap_Application_Id	(SLIM_TKOFF_BASE_HPDHEAD0 + 137)
#define SLIM_TKNAM_HPDHEAD_X_Wap_Application_Id	(SLIM_TKNAM_BASE_HPDHEAD0 + 137)
#define SLIM_TKLEN_HPDHEAD_X_Wap_Application_Id	(20)
#define SLIM_TOKEN_HPDHEAD_X_Wap_Application_Id	(HTTPDHeaderInfo_GetItem(SLIM_TKID_HPDHEAD_X_Wap_Application_Id))
#define SLIM_TKOFF_HPDHEAD_X_Wap_Initiator_URI	(SLIM_TKOFF_BASE_HPDHEAD0 + 158)
#define SLIM_TKNAM_HPDHEAD_X_Wap_Initiator_URI	(SLIM_TKNAM_BASE_HPDHEAD0 + 158)
#define SLIM_TKLEN_HPDHEAD_X_Wap_Initiator_URI	(19)
#define SLIM_TOKEN_HPDHEAD_X_Wap_Initiator_URI	(HTTPDHeaderInfo_GetItem(SLIM_TKID_HPDHEAD_X_Wap_Initiator_URI))
#define SLIM_TKOFF_BASE_HPDHEAD1	(SLIM_TKOFF_BASE_HPDHEAD0 + 178)
#define SLIM_TKNAM_BASE_HPDHEAD1	(SLIM_TKNAM_BASE_HPDHEAD0 + SLIM_TKOFF_BASE_HPDHEAD1)
#define SLIM_TKLEN_TOTAL_HPDHEAD	SLIM_TKOFF_BASE_HPDHEAD1

extern SLIM_ROM slim_char cSlim_TokenName_HPDHEAD[SLIM_TKLEN_TOTAL_HPDHEAD];

extern SLIM_ROM THTTPDHeaderInfo cSlim_Token_HPDHEAD[SLIM_TOKEN_HPDHEAD_TOKENS];
#define HTTPDHeaderInfo_GetItem(id)		((THTTPDHeaderInfo *)&cSlim_Token_HPDHEAD[(id)])
#define HTTPDHeaderInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_HPDHEAD + ((TToken *)&cSlim_Token_HPDHEAD[(id)])->fOffset)
#define HTTPDHeaderInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_HPDHEAD[(id)])->fLength)

THTTPDHeaderInfo *HTTPDHeaderInfo_FindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
