/*
	applogel.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_APPLOGEL_H
#define SLIM_TOKEN_APPLOGEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/nf/applog/applogelid.h>

SLIM_BEGIN_C_LINKAGE

struct TAppLogXMLElementInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TAppLogXMLElementInfo_ TAppLogXMLElementInfo;

#define SLIM_TKOFF_BASE_APPLOGEL0	(0)
#define SLIM_TKNAM_BASE_APPLOGEL0	((slim_char *)cSlim_TokenName_APPLOGEL)
#define SLIM_TKOFF_APPLOGEL_log	(SLIM_TKOFF_BASE_APPLOGEL0 + 0)
#define SLIM_TKNAM_APPLOGEL_log	(SLIM_TKNAM_BASE_APPLOGEL0 + 0)
#define SLIM_TKLEN_APPLOGEL_log	(3)
#define SLIM_TOKEN_APPLOGEL_log	(AppLogXMLElementInfo_GetItem(SLIM_TKID_APPLOGEL_log))
#define SLIM_TKOFF_APPLOGEL_entry	(SLIM_TKOFF_BASE_APPLOGEL0 + 4)
#define SLIM_TKNAM_APPLOGEL_entry	(SLIM_TKNAM_BASE_APPLOGEL0 + 4)
#define SLIM_TKLEN_APPLOGEL_entry	(5)
#define SLIM_TOKEN_APPLOGEL_entry	(AppLogXMLElementInfo_GetItem(SLIM_TKID_APPLOGEL_entry))
#define SLIM_TKOFF_APPLOGEL_url	(SLIM_TKOFF_BASE_APPLOGEL0 + 10)
#define SLIM_TKNAM_APPLOGEL_url	(SLIM_TKNAM_BASE_APPLOGEL0 + 10)
#define SLIM_TKLEN_APPLOGEL_url	(3)
#define SLIM_TOKEN_APPLOGEL_url	(AppLogXMLElementInfo_GetItem(SLIM_TKID_APPLOGEL_url))
#define SLIM_TKOFF_APPLOGEL_maxsize	(SLIM_TKOFF_BASE_APPLOGEL0 + 14)
#define SLIM_TKNAM_APPLOGEL_maxsize	(SLIM_TKNAM_BASE_APPLOGEL0 + 14)
#define SLIM_TKLEN_APPLOGEL_maxsize	(7)
#define SLIM_TOKEN_APPLOGEL_maxsize	(AppLogXMLElementInfo_GetItem(SLIM_TKID_APPLOGEL_maxsize))
#define SLIM_TKOFF_APPLOGEL_alert	(SLIM_TKOFF_BASE_APPLOGEL0 + 22)
#define SLIM_TKNAM_APPLOGEL_alert	(SLIM_TKNAM_BASE_APPLOGEL0 + 22)
#define SLIM_TKLEN_APPLOGEL_alert	(5)
#define SLIM_TOKEN_APPLOGEL_alert	(AppLogXMLElementInfo_GetItem(SLIM_TKID_APPLOGEL_alert))
#define SLIM_TKOFF_APPLOGEL_minthreshold	(SLIM_TKOFF_BASE_APPLOGEL0 + 28)
#define SLIM_TKNAM_APPLOGEL_minthreshold	(SLIM_TKNAM_BASE_APPLOGEL0 + 28)
#define SLIM_TKLEN_APPLOGEL_minthreshold	(12)
#define SLIM_TOKEN_APPLOGEL_minthreshold	(AppLogXMLElementInfo_GetItem(SLIM_TKID_APPLOGEL_minthreshold))
#define SLIM_TKOFF_BASE_APPLOGEL1	(SLIM_TKOFF_BASE_APPLOGEL0 + 41)
#define SLIM_TKNAM_BASE_APPLOGEL1	(SLIM_TKNAM_BASE_APPLOGEL0 + SLIM_TKOFF_BASE_APPLOGEL1)
#define SLIM_TKLEN_TOTAL_APPLOGEL	SLIM_TKOFF_BASE_APPLOGEL1

extern SLIM_ROM slim_char cSlim_TokenName_APPLOGEL[SLIM_TKLEN_TOTAL_APPLOGEL];

extern SLIM_ROM TAppLogXMLElementInfo cSlim_Token_APPLOGEL[SLIM_TOKEN_APPLOGEL_TOKENS];
#define AppLogXMLElementInfo_GetItem(id)		((TAppLogXMLElementInfo *)&cSlim_Token_APPLOGEL[(id)])
#define AppLogXMLElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_APPLOGEL + ((TToken *)&cSlim_Token_APPLOGEL[(id)])->fOffset)
#define AppLogXMLElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_APPLOGEL[(id)])->fLength)

TAppLogXMLElementInfo *AppLogXMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
