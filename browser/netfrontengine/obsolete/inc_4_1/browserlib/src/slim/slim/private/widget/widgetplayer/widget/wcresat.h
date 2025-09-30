/*
	wcresat.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_WCRESAT_H
#define SLIM_TOKEN_WCRESAT_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/widget/widgetplayer/widget/wcresatid.h>

SLIM_BEGIN_C_LINKAGE

struct TWContentResXMLAttributeInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TWContentResXMLAttributeInfo_ TWContentResXMLAttributeInfo;

#define SLIM_TKOFF_BASE_WCRESAT0	(0)
#define SLIM_TKNAM_BASE_WCRESAT0	((slim_char *)cSlim_TokenName_WCRESAT)
#define SLIM_TKOFF_WCRESAT_name	(SLIM_TKOFF_BASE_WCRESAT0 + 0)
#define SLIM_TKNAM_WCRESAT_name	(SLIM_TKNAM_BASE_WCRESAT0 + 0)
#define SLIM_TKLEN_WCRESAT_name	(4)
#define SLIM_TOKEN_WCRESAT_name	(WContentResXMLAttributeInfo_GetItem(SLIM_TKID_WCRESAT_name))
#define SLIM_TKOFF_WCRESAT_id	(SLIM_TKOFF_BASE_WCRESAT0 + 5)
#define SLIM_TKNAM_WCRESAT_id	(SLIM_TKNAM_BASE_WCRESAT0 + 5)
#define SLIM_TKLEN_WCRESAT_id	(2)
#define SLIM_TOKEN_WCRESAT_id	(WContentResXMLAttributeInfo_GetItem(SLIM_TKID_WCRESAT_id))
#define SLIM_TKOFF_WCRESAT_title	(SLIM_TKOFF_BASE_WCRESAT0 + 8)
#define SLIM_TKNAM_WCRESAT_title	(SLIM_TKNAM_BASE_WCRESAT0 + 8)
#define SLIM_TKLEN_WCRESAT_title	(5)
#define SLIM_TOKEN_WCRESAT_title	(WContentResXMLAttributeInfo_GetItem(SLIM_TKID_WCRESAT_title))
#define SLIM_TKOFF_WCRESAT_version	(SLIM_TKOFF_BASE_WCRESAT0 + 14)
#define SLIM_TKNAM_WCRESAT_version	(SLIM_TKNAM_BASE_WCRESAT0 + 14)
#define SLIM_TKLEN_WCRESAT_version	(7)
#define SLIM_TOKEN_WCRESAT_version	(WContentResXMLAttributeInfo_GetItem(SLIM_TKID_WCRESAT_version))
#define SLIM_TKOFF_WCRESAT_status	(SLIM_TKOFF_BASE_WCRESAT0 + 22)
#define SLIM_TKNAM_WCRESAT_status	(SLIM_TKNAM_BASE_WCRESAT0 + 22)
#define SLIM_TKLEN_WCRESAT_status	(6)
#define SLIM_TOKEN_WCRESAT_status	(WContentResXMLAttributeInfo_GetItem(SLIM_TKID_WCRESAT_status))
#define SLIM_TKOFF_WCRESAT_updateurl	(SLIM_TKOFF_BASE_WCRESAT0 + 29)
#define SLIM_TKNAM_WCRESAT_updateurl	(SLIM_TKNAM_BASE_WCRESAT0 + 29)
#define SLIM_TKLEN_WCRESAT_updateurl	(9)
#define SLIM_TOKEN_WCRESAT_updateurl	(WContentResXMLAttributeInfo_GetItem(SLIM_TKID_WCRESAT_updateurl))
#define SLIM_TKOFF_BASE_WCRESAT1	(SLIM_TKOFF_BASE_WCRESAT0 + 39)
#define SLIM_TKNAM_BASE_WCRESAT1	(SLIM_TKNAM_BASE_WCRESAT0 + SLIM_TKOFF_BASE_WCRESAT1)
#define SLIM_TKLEN_TOTAL_WCRESAT	SLIM_TKOFF_BASE_WCRESAT1

extern SLIM_ROM slim_char cSlim_TokenName_WCRESAT[SLIM_TKLEN_TOTAL_WCRESAT];

extern SLIM_ROM TWContentResXMLAttributeInfo cSlim_Token_WCRESAT[SLIM_TOKEN_WCRESAT_TOKENS];
#define WContentResXMLAttributeInfo_GetItem(id)		((TWContentResXMLAttributeInfo *)&cSlim_Token_WCRESAT[(id)])
#define WContentResXMLAttributeInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_WCRESAT + ((TToken *)&cSlim_Token_WCRESAT[(id)])->fOffset)
#define WContentResXMLAttributeInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_WCRESAT[(id)])->fLength)

TWContentResXMLAttributeInfo *WContentResXMLAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
