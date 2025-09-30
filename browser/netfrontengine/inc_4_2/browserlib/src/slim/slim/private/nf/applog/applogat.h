/*
	applogat.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_APPLOGAT_H
#define SLIM_TOKEN_APPLOGAT_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/nf/applog/applogatid.h>

SLIM_BEGIN_C_LINKAGE

struct TAppLogXMLAttributeInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TAppLogXMLAttributeInfo_ TAppLogXMLAttributeInfo;

#define SLIM_TKOFF_BASE_APPLOGAT0	(0)
#define SLIM_TKNAM_BASE_APPLOGAT0	((slim_char *)cSlim_TokenName_APPLOGAT)
#define SLIM_TKOFF_APPLOGAT_id	(SLIM_TKOFF_BASE_APPLOGAT0 + 0)
#define SLIM_TKNAM_APPLOGAT_id	(SLIM_TKNAM_BASE_APPLOGAT0 + 0)
#define SLIM_TKLEN_APPLOGAT_id	(2)
#define SLIM_TOKEN_APPLOGAT_id	(AppLogXMLAttributeInfo_GetItem(SLIM_TKID_APPLOGAT_id))
#define SLIM_TKOFF_BASE_APPLOGAT1	(SLIM_TKOFF_BASE_APPLOGAT0 + 3)
#define SLIM_TKNAM_BASE_APPLOGAT1	(SLIM_TKNAM_BASE_APPLOGAT0 + SLIM_TKOFF_BASE_APPLOGAT1)
#define SLIM_TKLEN_TOTAL_APPLOGAT	SLIM_TKOFF_BASE_APPLOGAT1

extern SLIM_ROM slim_char cSlim_TokenName_APPLOGAT[SLIM_TKLEN_TOTAL_APPLOGAT];

extern SLIM_ROM TAppLogXMLAttributeInfo cSlim_Token_APPLOGAT[SLIM_TOKEN_APPLOGAT_TOKENS];
#define AppLogXMLAttributeInfo_GetItem(id)		((TAppLogXMLAttributeInfo *)&cSlim_Token_APPLOGAT[(id)])
#define AppLogXMLAttributeInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_APPLOGAT + ((TToken *)&cSlim_Token_APPLOGAT[(id)])->fOffset)
#define AppLogXMLAttributeInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_APPLOGAT[(id)])->fLength)

TAppLogXMLAttributeInfo *AppLogXMLAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
