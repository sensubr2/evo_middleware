/*
	wpresel.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_WPRESEL_H
#define SLIM_TOKEN_WPRESEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/widget/widgetplayer/widget/wpreselid.h>

SLIM_BEGIN_C_LINKAGE

struct TWPlayerResXMLElementInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TWPlayerResXMLElementInfo_ TWPlayerResXMLElementInfo;

#define SLIM_TKOFF_BASE_WPRESEL0	(0)
#define SLIM_TKNAM_BASE_WPRESEL0	((slim_char *)cSlim_TokenName_WPRESEL)
#define SLIM_TKOFF_WPRESEL_nfw	(SLIM_TKOFF_BASE_WPRESEL0 + 0)
#define SLIM_TKNAM_WPRESEL_nfw	(SLIM_TKNAM_BASE_WPRESEL0 + 0)
#define SLIM_TKLEN_WPRESEL_nfw	(3)
#define SLIM_TOKEN_WPRESEL_nfw	(WPlayerResXMLElementInfo_GetItem(SLIM_TKID_WPRESEL_nfw))
#define SLIM_TKOFF_WPRESEL_player	(SLIM_TKOFF_BASE_WPRESEL0 + 4)
#define SLIM_TKNAM_WPRESEL_player	(SLIM_TKNAM_BASE_WPRESEL0 + 4)
#define SLIM_TKLEN_WPRESEL_player	(6)
#define SLIM_TOKEN_WPRESEL_player	(WPlayerResXMLElementInfo_GetItem(SLIM_TKID_WPRESEL_player))
#define SLIM_TKOFF_BASE_WPRESEL1	(SLIM_TKOFF_BASE_WPRESEL0 + 11)
#define SLIM_TKNAM_BASE_WPRESEL1	(SLIM_TKNAM_BASE_WPRESEL0 + SLIM_TKOFF_BASE_WPRESEL1)
#define SLIM_TKLEN_TOTAL_WPRESEL	SLIM_TKOFF_BASE_WPRESEL1

extern SLIM_ROM slim_char cSlim_TokenName_WPRESEL[SLIM_TKLEN_TOTAL_WPRESEL];

extern SLIM_ROM TWPlayerResXMLElementInfo cSlim_Token_WPRESEL[SLIM_TOKEN_WPRESEL_TOKENS];
#define WPlayerResXMLElementInfo_GetItem(id)		((TWPlayerResXMLElementInfo *)&cSlim_Token_WPRESEL[(id)])
#define WPlayerResXMLElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_WPRESEL + ((TToken *)&cSlim_Token_WPRESEL[(id)])->fOffset)
#define WPlayerResXMLElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_WPRESEL[(id)])->fLength)

TWPlayerResXMLElementInfo *WPlayerResXMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
