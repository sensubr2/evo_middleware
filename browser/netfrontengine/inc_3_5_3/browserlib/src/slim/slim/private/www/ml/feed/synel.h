/*
	synel.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_SYNEL_H
#define SLIM_TOKEN_SYNEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/www/ml/feed/synelid.h>

SLIM_BEGIN_C_LINKAGE

#include <slim/libwww.h>
#include <slim/www/ml/feed/rss.h>


#define SLIM_TKOFF_BASE_SYNEL0	(0)
#define SLIM_TKNAM_BASE_SYNEL0	((slim_char *)cSlim_TokenName_SYNEL)
#define SLIM_TKOFF_SYNEL_updateBase	(SLIM_TKOFF_BASE_SYNEL0 + 0)
#define SLIM_TKNAM_SYNEL_updateBase	(SLIM_TKNAM_BASE_SYNEL0 + 0)
#define SLIM_TKLEN_SYNEL_updateBase	(10)
#define SLIM_TOKEN_SYNEL_updateBase	(SynElementInfo_GetItem(SLIM_TKID_SYNEL_updateBase))
#define SLIM_TKOFF_SYNEL_updateFrequency	(SLIM_TKOFF_BASE_SYNEL0 + 11)
#define SLIM_TKNAM_SYNEL_updateFrequency	(SLIM_TKNAM_BASE_SYNEL0 + 11)
#define SLIM_TKLEN_SYNEL_updateFrequency	(15)
#define SLIM_TOKEN_SYNEL_updateFrequency	(SynElementInfo_GetItem(SLIM_TKID_SYNEL_updateFrequency))
#define SLIM_TKOFF_SYNEL_updatePeriod	(SLIM_TKOFF_BASE_SYNEL0 + 27)
#define SLIM_TKNAM_SYNEL_updatePeriod	(SLIM_TKNAM_BASE_SYNEL0 + 27)
#define SLIM_TKLEN_SYNEL_updatePeriod	(12)
#define SLIM_TOKEN_SYNEL_updatePeriod	(SynElementInfo_GetItem(SLIM_TKID_SYNEL_updatePeriod))
#define SLIM_TKOFF_BASE_SYNEL1	(SLIM_TKOFF_BASE_SYNEL0 + 40)
#define SLIM_TKNAM_BASE_SYNEL1	(SLIM_TKNAM_BASE_SYNEL0 + SLIM_TKOFF_BASE_SYNEL1)
#define SLIM_TKLEN_TOTAL_SYNEL	SLIM_TKOFF_BASE_SYNEL1

extern SLIM_ROM slim_char cSlim_TokenName_SYNEL[SLIM_TKLEN_TOTAL_SYNEL];

extern SLIM_ROM TSynElementInfo cSlim_Token_SYNEL[SLIM_TOKEN_SYNEL_TOKENS];
#define SynElementInfo_GetItem(id)		((TSynElementInfo *)&cSlim_Token_SYNEL[(id)])
#define SynElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_SYNEL + ((TToken *)&cSlim_Token_SYNEL[(id)])->fOffset)
#define SynElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_SYNEL[(id)])->fLength)

TSynElementInfo *SynElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
