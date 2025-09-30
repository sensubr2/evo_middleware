/*
	cssk.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */

#ifndef SLIM_TOKEN_CSSK_H
#define SLIM_TOKEN_CSSK_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/token/csskid.h>

SLIM_BEGIN_C_LINKAGE

struct TCSSKeywordInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TCSSKeywordInfo_ TCSSKeywordInfo;

#define SLIM_TKOFF_BASE_CSSK0	(0)
#define SLIM_TKNAM_BASE_CSSK0	((slim_char *)cSlim_TokenName_CSSK)
#define SLIM_TKOFF_CSSK_only	(SLIM_TKOFF_BASE_CSSK0 + 0)
#define SLIM_TKNAM_CSSK_only	(SLIM_TKNAM_BASE_CSSK0 + 0)
#define SLIM_TKLEN_CSSK_only	(4)
#define SLIM_TOKEN_CSSK_only	(CSSKeywordInfo_GetItem(SLIM_TKID_CSSK_only))
#define SLIM_TKOFF_CSSK_not	(SLIM_TKOFF_BASE_CSSK0 + 5)
#define SLIM_TKNAM_CSSK_not	(SLIM_TKNAM_BASE_CSSK0 + 5)
#define SLIM_TKLEN_CSSK_not	(3)
#define SLIM_TOKEN_CSSK_not	(CSSKeywordInfo_GetItem(SLIM_TKID_CSSK_not))
#define SLIM_TKOFF_CSSK_and	(SLIM_TKOFF_BASE_CSSK0 + 9)
#define SLIM_TKNAM_CSSK_and	(SLIM_TKNAM_BASE_CSSK0 + 9)
#define SLIM_TKLEN_CSSK_and	(3)
#define SLIM_TOKEN_CSSK_and	(CSSKeywordInfo_GetItem(SLIM_TKID_CSSK_and))
#define SLIM_TKOFF_CSSK_progressive	(SLIM_TKOFF_BASE_CSSK0 + 13)
#define SLIM_TKNAM_CSSK_progressive	(SLIM_TKNAM_BASE_CSSK0 + 13)
#define SLIM_TKLEN_CSSK_progressive	(11)
#define SLIM_TOKEN_CSSK_progressive	(CSSKeywordInfo_GetItem(SLIM_TKID_CSSK_progressive))
#define SLIM_TKOFF_CSSK_interlace	(SLIM_TKOFF_BASE_CSSK0 + 25)
#define SLIM_TKNAM_CSSK_interlace	(SLIM_TKNAM_BASE_CSSK0 + 25)
#define SLIM_TKLEN_CSSK_interlace	(9)
#define SLIM_TOKEN_CSSK_interlace	(CSSKeywordInfo_GetItem(SLIM_TKID_CSSK_interlace))
#define SLIM_TKOFF_CSSK_portrait	(SLIM_TKOFF_BASE_CSSK0 + 35)
#define SLIM_TKNAM_CSSK_portrait	(SLIM_TKNAM_BASE_CSSK0 + 35)
#define SLIM_TKLEN_CSSK_portrait	(8)
#define SLIM_TOKEN_CSSK_portrait	(CSSKeywordInfo_GetItem(SLIM_TKID_CSSK_portrait))
#define SLIM_TKOFF_CSSK_landscape	(SLIM_TKOFF_BASE_CSSK0 + 44)
#define SLIM_TKNAM_CSSK_landscape	(SLIM_TKNAM_BASE_CSSK0 + 44)
#define SLIM_TKLEN_CSSK_landscape	(9)
#define SLIM_TOKEN_CSSK_landscape	(CSSKeywordInfo_GetItem(SLIM_TKID_CSSK_landscape))
#define SLIM_TKOFF_BASE_CSSK1	(SLIM_TKOFF_BASE_CSSK0 + 54)
#define SLIM_TKNAM_BASE_CSSK1	(SLIM_TKNAM_BASE_CSSK0 + SLIM_TKOFF_BASE_CSSK1)
#define SLIM_TKLEN_TOTAL_CSSK	SLIM_TKOFF_BASE_CSSK1

extern SLIM_ROM slim_char cSlim_TokenName_CSSK[SLIM_TKLEN_TOTAL_CSSK];

extern SLIM_ROM TCSSKeywordInfo cSlim_Token_CSSK[SLIM_TOKEN_CSSK_TOKENS];
#define CSSKeywordInfo_GetItem(id)		((TCSSKeywordInfo *)&cSlim_Token_CSSK[(id)])
#define CSSKeywordInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_CSSK + ((TToken *)&cSlim_Token_CSSK[(id)])->fOffset)
#define CSSKeywordInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_CSSK[(id)])->fLength)

TCSSKeywordInfo *CSSKeywordInfo_FindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
