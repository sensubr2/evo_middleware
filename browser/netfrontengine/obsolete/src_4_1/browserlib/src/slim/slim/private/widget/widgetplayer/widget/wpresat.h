/*
	wpresat.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_WPRESAT_H
#define SLIM_TOKEN_WPRESAT_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/widget/widgetplayer/widget/wpresatid.h>

SLIM_BEGIN_C_LINKAGE

struct TWPlayerResXMLAttributeInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TWPlayerResXMLAttributeInfo_ TWPlayerResXMLAttributeInfo;

#define SLIM_TKOFF_BASE_WPRESAT0	(0)
#define SLIM_TKNAM_BASE_WPRESAT0	((slim_char *)cSlim_TokenName_WPRESAT)
#define SLIM_TKOFF_WPRESAT_name	(SLIM_TKOFF_BASE_WPRESAT0 + 0)
#define SLIM_TKNAM_WPRESAT_name	(SLIM_TKNAM_BASE_WPRESAT0 + 0)
#define SLIM_TKLEN_WPRESAT_name	(4)
#define SLIM_TOKEN_WPRESAT_name	(WPlayerResXMLAttributeInfo_GetItem(SLIM_TKID_WPRESAT_name))
#define SLIM_TKOFF_WPRESAT_status	(SLIM_TKOFF_BASE_WPRESAT0 + 5)
#define SLIM_TKNAM_WPRESAT_status	(SLIM_TKNAM_BASE_WPRESAT0 + 5)
#define SLIM_TKLEN_WPRESAT_status	(6)
#define SLIM_TOKEN_WPRESAT_status	(WPlayerResXMLAttributeInfo_GetItem(SLIM_TKID_WPRESAT_status))
#define SLIM_TKOFF_WPRESAT_version	(SLIM_TKOFF_BASE_WPRESAT0 + 12)
#define SLIM_TKNAM_WPRESAT_version	(SLIM_TKNAM_BASE_WPRESAT0 + 12)
#define SLIM_TKLEN_WPRESAT_version	(7)
#define SLIM_TOKEN_WPRESAT_version	(WPlayerResXMLAttributeInfo_GetItem(SLIM_TKID_WPRESAT_version))
#define SLIM_TKOFF_WPRESAT_updateurl	(SLIM_TKOFF_BASE_WPRESAT0 + 20)
#define SLIM_TKNAM_WPRESAT_updateurl	(SLIM_TKNAM_BASE_WPRESAT0 + 20)
#define SLIM_TKLEN_WPRESAT_updateurl	(9)
#define SLIM_TOKEN_WPRESAT_updateurl	(WPlayerResXMLAttributeInfo_GetItem(SLIM_TKID_WPRESAT_updateurl))
#define SLIM_TKOFF_WPRESAT_hash	(SLIM_TKOFF_BASE_WPRESAT0 + 30)
#define SLIM_TKNAM_WPRESAT_hash	(SLIM_TKNAM_BASE_WPRESAT0 + 30)
#define SLIM_TKLEN_WPRESAT_hash	(4)
#define SLIM_TOKEN_WPRESAT_hash	(WPlayerResXMLAttributeInfo_GetItem(SLIM_TKID_WPRESAT_hash))
#define SLIM_TKOFF_BASE_WPRESAT1	(SLIM_TKOFF_BASE_WPRESAT0 + 35)
#define SLIM_TKNAM_BASE_WPRESAT1	(SLIM_TKNAM_BASE_WPRESAT0 + SLIM_TKOFF_BASE_WPRESAT1)
#define SLIM_TKLEN_TOTAL_WPRESAT	SLIM_TKOFF_BASE_WPRESAT1

extern SLIM_ROM slim_char cSlim_TokenName_WPRESAT[SLIM_TKLEN_TOTAL_WPRESAT];

extern SLIM_ROM TWPlayerResXMLAttributeInfo cSlim_Token_WPRESAT[SLIM_TOKEN_WPRESAT_TOKENS];
#define WPlayerResXMLAttributeInfo_GetItem(id)		((TWPlayerResXMLAttributeInfo *)&cSlim_Token_WPRESAT[(id)])
#define WPlayerResXMLAttributeInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_WPRESAT + ((TToken *)&cSlim_Token_WPRESAT[(id)])->fOffset)
#define WPlayerResXMLAttributeInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_WPRESAT[(id)])->fLength)

TWPlayerResXMLAttributeInfo *WPlayerResXMLAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
