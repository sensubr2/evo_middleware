/*
	wapctyp.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_WAPCTYP_H
#define SLIM_TOKEN_WAPCTYP_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/package/push/wapctypid.h>

SLIM_BEGIN_C_LINKAGE

struct TWAPContentTypeInfo_ {
	TToken fBase;	/* must be the first field */
	slim_int fId;
};
typedef struct TWAPContentTypeInfo_ TWAPContentTypeInfo;

#define SLIM_TKOFF_BASE_WAPCTYP0	(0)
#define SLIM_TKNAM_BASE_WAPCTYP0	((slim_char *)cSlim_TokenName_WAPCTYP)
#define SLIM_TKOFF_WAPCTYP_text_vnd_wap_si	(SLIM_TKOFF_BASE_WAPCTYP0 + 0)
#define SLIM_TKNAM_WAPCTYP_text_vnd_wap_si	(SLIM_TKNAM_BASE_WAPCTYP0 + 0)
#define SLIM_TKLEN_WAPCTYP_text_vnd_wap_si	(15)
#define SLIM_TOKEN_WAPCTYP_text_vnd_wap_si	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_text_vnd_wap_si))
#define SLIM_TKOFF_WAPCTYP_text_vnd_wap_sl	(SLIM_TKOFF_BASE_WAPCTYP0 + 16)
#define SLIM_TKNAM_WAPCTYP_text_vnd_wap_sl	(SLIM_TKNAM_BASE_WAPCTYP0 + 16)
#define SLIM_TKLEN_WAPCTYP_text_vnd_wap_sl	(15)
#define SLIM_TOKEN_WAPCTYP_text_vnd_wap_sl	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_text_vnd_wap_sl))
#define SLIM_TKOFF_WAPCTYP_application_vnd_wap_sic	(SLIM_TKOFF_BASE_WAPCTYP0 + 32)
#define SLIM_TKNAM_WAPCTYP_application_vnd_wap_sic	(SLIM_TKNAM_BASE_WAPCTYP0 + 32)
#define SLIM_TKLEN_WAPCTYP_application_vnd_wap_sic	(23)
#define SLIM_TOKEN_WAPCTYP_application_vnd_wap_sic	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_application_vnd_wap_sic))
#define SLIM_TKOFF_WAPCTYP_application_vnd_wap_slc	(SLIM_TKOFF_BASE_WAPCTYP0 + 56)
#define SLIM_TKNAM_WAPCTYP_application_vnd_wap_slc	(SLIM_TKNAM_BASE_WAPCTYP0 + 56)
#define SLIM_TKLEN_WAPCTYP_application_vnd_wap_slc	(23)
#define SLIM_TOKEN_WAPCTYP_application_vnd_wap_slc	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_application_vnd_wap_slc))
#define SLIM_TKOFF_WAPCTYP_text_html	(SLIM_TKOFF_BASE_WAPCTYP0 + 80)
#define SLIM_TKNAM_WAPCTYP_text_html	(SLIM_TKNAM_BASE_WAPCTYP0 + 80)
#define SLIM_TKLEN_WAPCTYP_text_html	(9)
#define SLIM_TOKEN_WAPCTYP_text_html	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_text_html))
#define SLIM_TKOFF_WAPCTYP_text_plain	(SLIM_TKOFF_BASE_WAPCTYP0 + 90)
#define SLIM_TKNAM_WAPCTYP_text_plain	(SLIM_TKNAM_BASE_WAPCTYP0 + 90)
#define SLIM_TKLEN_WAPCTYP_text_plain	(10)
#define SLIM_TOKEN_WAPCTYP_text_plain	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_text_plain))
#define SLIM_TKOFF_WAPCTYP_text_css	(SLIM_TKOFF_BASE_WAPCTYP0 + 101)
#define SLIM_TKNAM_WAPCTYP_text_css	(SLIM_TKNAM_BASE_WAPCTYP0 + 101)
#define SLIM_TKLEN_WAPCTYP_text_css	(8)
#define SLIM_TOKEN_WAPCTYP_text_css	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_text_css))
#define SLIM_TKOFF_WAPCTYP_image_gif	(SLIM_TKOFF_BASE_WAPCTYP0 + 110)
#define SLIM_TKNAM_WAPCTYP_image_gif	(SLIM_TKNAM_BASE_WAPCTYP0 + 110)
#define SLIM_TKLEN_WAPCTYP_image_gif	(9)
#define SLIM_TOKEN_WAPCTYP_image_gif	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_image_gif))
#define SLIM_TKOFF_WAPCTYP_image_jpeg	(SLIM_TKOFF_BASE_WAPCTYP0 + 120)
#define SLIM_TKNAM_WAPCTYP_image_jpeg	(SLIM_TKNAM_BASE_WAPCTYP0 + 120)
#define SLIM_TKLEN_WAPCTYP_image_jpeg	(10)
#define SLIM_TOKEN_WAPCTYP_image_jpeg	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_image_jpeg))
#define SLIM_TKOFF_WAPCTYP_image_png	(SLIM_TKOFF_BASE_WAPCTYP0 + 131)
#define SLIM_TKNAM_WAPCTYP_image_png	(SLIM_TKNAM_BASE_WAPCTYP0 + 131)
#define SLIM_TKLEN_WAPCTYP_image_png	(9)
#define SLIM_TOKEN_WAPCTYP_image_png	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_image_png))
#define SLIM_TKOFF_WAPCTYP_image_vnd_wap_wbmp	(SLIM_TKOFF_BASE_WAPCTYP0 + 141)
#define SLIM_TKNAM_WAPCTYP_image_vnd_wap_wbmp	(SLIM_TKNAM_BASE_WAPCTYP0 + 141)
#define SLIM_TKLEN_WAPCTYP_image_vnd_wap_wbmp	(18)
#define SLIM_TOKEN_WAPCTYP_image_vnd_wap_wbmp	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_image_vnd_wap_wbmp))
#define SLIM_TKOFF_WAPCTYP_image_bmp	(SLIM_TKOFF_BASE_WAPCTYP0 + 160)
#define SLIM_TKNAM_WAPCTYP_image_bmp	(SLIM_TKNAM_BASE_WAPCTYP0 + 160)
#define SLIM_TKLEN_WAPCTYP_image_bmp	(9)
#define SLIM_TOKEN_WAPCTYP_image_bmp	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_image_bmp))
#define SLIM_TKOFF_WAPCTYP_multipart_related	(SLIM_TKOFF_BASE_WAPCTYP0 + 170)
#define SLIM_TKNAM_WAPCTYP_multipart_related	(SLIM_TKNAM_BASE_WAPCTYP0 + 170)
#define SLIM_TKLEN_WAPCTYP_multipart_related	(17)
#define SLIM_TOKEN_WAPCTYP_multipart_related	(WAPContentTypeInfo_GetItem(SLIM_TKID_WAPCTYP_multipart_related))
#define SLIM_TKOFF_BASE_WAPCTYP1	(SLIM_TKOFF_BASE_WAPCTYP0 + 188)
#define SLIM_TKNAM_BASE_WAPCTYP1	(SLIM_TKNAM_BASE_WAPCTYP0 + SLIM_TKOFF_BASE_WAPCTYP1)
#define SLIM_TKLEN_TOTAL_WAPCTYP	SLIM_TKOFF_BASE_WAPCTYP1

extern SLIM_ROM slim_char cSlim_TokenName_WAPCTYP[SLIM_TKLEN_TOTAL_WAPCTYP];

extern SLIM_ROM TWAPContentTypeInfo cSlim_Token_WAPCTYP[SLIM_TOKEN_WAPCTYP_TOKENS];
#define WAPContentTypeInfo_GetItem(id)		((TWAPContentTypeInfo *)&cSlim_Token_WAPCTYP[(id)])
#define WAPContentTypeInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_WAPCTYP + ((TToken *)&cSlim_Token_WAPCTYP[(id)])->fOffset)
#define WAPContentTypeInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_WAPCTYP[(id)])->fLength)

TWAPContentTypeInfo *WAPContentTypeInfo_FindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
