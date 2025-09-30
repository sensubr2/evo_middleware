/*
	mimhdr.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_MIMHDR_H
#define SLIM_TOKEN_MIMHDR_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/package/mime/mimhdrid.h>

SLIM_BEGIN_C_LINKAGE

struct TMIMEHeaderInfo_ {
    TToken fBase;   /* must be the first field */
};
typedef struct TMIMEHeaderInfo_ TMIMEHeaderInfo;

#define SLIM_TKOFF_BASE_MIMHDR0	(0)
#define SLIM_TKNAM_BASE_MIMHDR0	((slim_char *)cSlim_TokenName_MIMHDR)
#define SLIM_TKOFF_MIMHDR_MIME_Version	(SLIM_TKOFF_BASE_MIMHDR0 + 0)
#define SLIM_TKNAM_MIMHDR_MIME_Version	(SLIM_TKNAM_BASE_MIMHDR0 + 0)
#define SLIM_TKLEN_MIMHDR_MIME_Version	(12)
#define SLIM_TOKEN_MIMHDR_MIME_Version	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_MIME_Version))
#define SLIM_TKOFF_MIMHDR_Content_Type	(SLIM_TKOFF_BASE_MIMHDR0 + 13)
#define SLIM_TKNAM_MIMHDR_Content_Type	(SLIM_TKNAM_BASE_MIMHDR0 + 13)
#define SLIM_TKLEN_MIMHDR_Content_Type	(12)
#define SLIM_TOKEN_MIMHDR_Content_Type	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_Content_Type))
#define SLIM_TKOFF_MIMHDR_Content_Transfer_Encoding	(SLIM_TKOFF_BASE_MIMHDR0 + 26)
#define SLIM_TKNAM_MIMHDR_Content_Transfer_Encoding	(SLIM_TKNAM_BASE_MIMHDR0 + 26)
#define SLIM_TKLEN_MIMHDR_Content_Transfer_Encoding	(25)
#define SLIM_TOKEN_MIMHDR_Content_Transfer_Encoding	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_Content_Transfer_Encoding))
#define SLIM_TKOFF_MIMHDR_Content_Length	(SLIM_TKOFF_BASE_MIMHDR0 + 52)
#define SLIM_TKNAM_MIMHDR_Content_Length	(SLIM_TKNAM_BASE_MIMHDR0 + 52)
#define SLIM_TKLEN_MIMHDR_Content_Length	(14)
#define SLIM_TOKEN_MIMHDR_Content_Length	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_Content_Length))
#define SLIM_TKOFF_MIMHDR_Content_Location	(SLIM_TKOFF_BASE_MIMHDR0 + 67)
#define SLIM_TKNAM_MIMHDR_Content_Location	(SLIM_TKNAM_BASE_MIMHDR0 + 67)
#define SLIM_TKLEN_MIMHDR_Content_Location	(16)
#define SLIM_TOKEN_MIMHDR_Content_Location	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_Content_Location))
#define SLIM_TKOFF_MIMHDR_Content_ID	(SLIM_TKOFF_BASE_MIMHDR0 + 84)
#define SLIM_TKNAM_MIMHDR_Content_ID	(SLIM_TKNAM_BASE_MIMHDR0 + 84)
#define SLIM_TKLEN_MIMHDR_Content_ID	(10)
#define SLIM_TOKEN_MIMHDR_Content_ID	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_Content_ID))
#define SLIM_TKOFF_MIMHDR_Content_Description	(SLIM_TKOFF_BASE_MIMHDR0 + 95)
#define SLIM_TKNAM_MIMHDR_Content_Description	(SLIM_TKNAM_BASE_MIMHDR0 + 95)
#define SLIM_TKLEN_MIMHDR_Content_Description	(19)
#define SLIM_TOKEN_MIMHDR_Content_Description	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_Content_Description))
#define SLIM_TKOFF_MIMHDR_Content_Disposition	(SLIM_TKOFF_BASE_MIMHDR0 + 115)
#define SLIM_TKNAM_MIMHDR_Content_Disposition	(SLIM_TKNAM_BASE_MIMHDR0 + 115)
#define SLIM_TKLEN_MIMHDR_Content_Disposition	(19)
#define SLIM_TOKEN_MIMHDR_Content_Disposition	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_Content_Disposition))
#define SLIM_TKOFF_MIMHDR_charset	(SLIM_TKOFF_BASE_MIMHDR0 + 135)
#define SLIM_TKNAM_MIMHDR_charset	(SLIM_TKNAM_BASE_MIMHDR0 + 135)
#define SLIM_TKLEN_MIMHDR_charset	(7)
#define SLIM_TOKEN_MIMHDR_charset	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_charset))
#define SLIM_TKOFF_MIMHDR_type	(SLIM_TKOFF_BASE_MIMHDR0 + 143)
#define SLIM_TKNAM_MIMHDR_type	(SLIM_TKNAM_BASE_MIMHDR0 + 143)
#define SLIM_TKLEN_MIMHDR_type	(4)
#define SLIM_TOKEN_MIMHDR_type	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_type))
#define SLIM_TKOFF_MIMHDR_padding	(SLIM_TKOFF_BASE_MIMHDR0 + 148)
#define SLIM_TKNAM_MIMHDR_padding	(SLIM_TKNAM_BASE_MIMHDR0 + 148)
#define SLIM_TKLEN_MIMHDR_padding	(7)
#define SLIM_TOKEN_MIMHDR_padding	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_padding))
#define SLIM_TKOFF_MIMHDR_boundary	(SLIM_TKOFF_BASE_MIMHDR0 + 156)
#define SLIM_TKNAM_MIMHDR_boundary	(SLIM_TKNAM_BASE_MIMHDR0 + 156)
#define SLIM_TKLEN_MIMHDR_boundary	(8)
#define SLIM_TOKEN_MIMHDR_boundary	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_boundary))
#define SLIM_TKOFF_MIMHDR_number	(SLIM_TKOFF_BASE_MIMHDR0 + 165)
#define SLIM_TKNAM_MIMHDR_number	(SLIM_TKNAM_BASE_MIMHDR0 + 165)
#define SLIM_TKLEN_MIMHDR_number	(6)
#define SLIM_TOKEN_MIMHDR_number	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_number))
#define SLIM_TKOFF_MIMHDR_total	(SLIM_TKOFF_BASE_MIMHDR0 + 172)
#define SLIM_TKNAM_MIMHDR_total	(SLIM_TKNAM_BASE_MIMHDR0 + 172)
#define SLIM_TKLEN_MIMHDR_total	(5)
#define SLIM_TOKEN_MIMHDR_total	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_total))
#define SLIM_TKOFF_MIMHDR_id	(SLIM_TKOFF_BASE_MIMHDR0 + 178)
#define SLIM_TKNAM_MIMHDR_id	(SLIM_TKNAM_BASE_MIMHDR0 + 178)
#define SLIM_TKLEN_MIMHDR_id	(2)
#define SLIM_TOKEN_MIMHDR_id	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_id))
#define SLIM_TKOFF_MIMHDR_access_type	(SLIM_TKOFF_BASE_MIMHDR0 + 181)
#define SLIM_TKNAM_MIMHDR_access_type	(SLIM_TKNAM_BASE_MIMHDR0 + 181)
#define SLIM_TKLEN_MIMHDR_access_type	(11)
#define SLIM_TOKEN_MIMHDR_access_type	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_access_type))
#define SLIM_TKOFF_MIMHDR_expiration	(SLIM_TKOFF_BASE_MIMHDR0 + 193)
#define SLIM_TKNAM_MIMHDR_expiration	(SLIM_TKNAM_BASE_MIMHDR0 + 193)
#define SLIM_TKLEN_MIMHDR_expiration	(10)
#define SLIM_TOKEN_MIMHDR_expiration	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_expiration))
#define SLIM_TKOFF_MIMHDR_size	(SLIM_TKOFF_BASE_MIMHDR0 + 204)
#define SLIM_TKNAM_MIMHDR_size	(SLIM_TKNAM_BASE_MIMHDR0 + 204)
#define SLIM_TKLEN_MIMHDR_size	(4)
#define SLIM_TOKEN_MIMHDR_size	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_size))
#define SLIM_TKOFF_MIMHDR_permission	(SLIM_TKOFF_BASE_MIMHDR0 + 209)
#define SLIM_TKNAM_MIMHDR_permission	(SLIM_TKNAM_BASE_MIMHDR0 + 209)
#define SLIM_TKLEN_MIMHDR_permission	(10)
#define SLIM_TOKEN_MIMHDR_permission	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_permission))
#define SLIM_TKOFF_MIMHDR_name	(SLIM_TKOFF_BASE_MIMHDR0 + 220)
#define SLIM_TKNAM_MIMHDR_name	(SLIM_TKNAM_BASE_MIMHDR0 + 220)
#define SLIM_TKLEN_MIMHDR_name	(4)
#define SLIM_TOKEN_MIMHDR_name	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_name))
#define SLIM_TKOFF_MIMHDR_filename	(SLIM_TKOFF_BASE_MIMHDR0 + 225)
#define SLIM_TKNAM_MIMHDR_filename	(SLIM_TKNAM_BASE_MIMHDR0 + 225)
#define SLIM_TKLEN_MIMHDR_filename	(8)
#define SLIM_TOKEN_MIMHDR_filename	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_filename))
#define SLIM_TKOFF_MIMHDR_creation_date	(SLIM_TKOFF_BASE_MIMHDR0 + 234)
#define SLIM_TKNAM_MIMHDR_creation_date	(SLIM_TKNAM_BASE_MIMHDR0 + 234)
#define SLIM_TKLEN_MIMHDR_creation_date	(13)
#define SLIM_TOKEN_MIMHDR_creation_date	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_creation_date))
#define SLIM_TKOFF_MIMHDR_modification_date	(SLIM_TKOFF_BASE_MIMHDR0 + 248)
#define SLIM_TKNAM_MIMHDR_modification_date	(SLIM_TKNAM_BASE_MIMHDR0 + 248)
#define SLIM_TKLEN_MIMHDR_modification_date	(17)
#define SLIM_TOKEN_MIMHDR_modification_date	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_modification_date))
#define SLIM_TKOFF_MIMHDR_read_date	(SLIM_TKOFF_BASE_MIMHDR0 + 266)
#define SLIM_TKNAM_MIMHDR_read_date	(SLIM_TKNAM_BASE_MIMHDR0 + 266)
#define SLIM_TKLEN_MIMHDR_read_date	(9)
#define SLIM_TOKEN_MIMHDR_read_date	(MIMEHeaderInfo_GetItem(SLIM_TKID_MIMHDR_read_date))
#define SLIM_TKOFF_BASE_MIMHDR1	(SLIM_TKOFF_BASE_MIMHDR0 + 276)
#define SLIM_TKNAM_BASE_MIMHDR1	(SLIM_TKNAM_BASE_MIMHDR0 + SLIM_TKOFF_BASE_MIMHDR1)
#define SLIM_TKLEN_TOTAL_MIMHDR	SLIM_TKOFF_BASE_MIMHDR1

extern SLIM_ROM slim_char cSlim_TokenName_MIMHDR[SLIM_TKLEN_TOTAL_MIMHDR];

extern SLIM_ROM TMIMEHeaderInfo cSlim_Token_MIMHDR[SLIM_TOKEN_MIMHDR_TOKENS];
#define MIMEHeaderInfo_GetItem(id)		((TMIMEHeaderInfo *)&cSlim_Token_MIMHDR[(id)])
#define MIMEHeaderInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_MIMHDR + ((TToken *)&cSlim_Token_MIMHDR[(id)])->fOffset)
#define MIMEHeaderInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_MIMHDR[(id)])->fLength)

TMIMEHeaderInfo *MIMEHeaderInfo_FindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
