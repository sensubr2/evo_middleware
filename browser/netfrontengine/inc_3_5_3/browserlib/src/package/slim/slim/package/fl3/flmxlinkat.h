/*
	flmxlinkat.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: $ */

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_FLMXLINKAT_H
#define SLIM_TOKEN_FLMXLINKAT_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/package/fl3/flmxlinkatid.h>

SLIM_BEGIN_C_LINKAGE

struct TFLMXLINKAttributeInfo_ {
	TToken fBase;
};
typedef struct TFLMXLINKAttributeInfo_ TFLMXLINKAttributeInfo;

#define SLIM_TKOFF_BASE_FLMXLINKAT0	(0)
#define SLIM_TKNAM_BASE_FLMXLINKAT0	((slim_char *)cSlim_TokenName_FLMXLINKAT)
#define SLIM_TKOFF_FLMXLINKAT_href	(SLIM_TKOFF_BASE_FLMXLINKAT0 + 0)
#define SLIM_TKNAM_FLMXLINKAT_href	(SLIM_TKNAM_BASE_FLMXLINKAT0 + 0)
#define SLIM_TKLEN_FLMXLINKAT_href	(4)
#define SLIM_TOKEN_FLMXLINKAT_href	(FLMXLINKAttributeInfo_GetItem(SLIM_TKID_FLMXLINKAT_href))
#define SLIM_TKOFF_BASE_FLMXLINKAT1	(SLIM_TKOFF_BASE_FLMXLINKAT0 + 5)
#define SLIM_TKNAM_BASE_FLMXLINKAT1	(SLIM_TKNAM_BASE_FLMXLINKAT0 + SLIM_TKOFF_BASE_FLMXLINKAT1)
#define SLIM_TKLEN_TOTAL_FLMXLINKAT	SLIM_TKOFF_BASE_FLMXLINKAT1

extern SLIM_ROM slim_char cSlim_TokenName_FLMXLINKAT[SLIM_TKLEN_TOTAL_FLMXLINKAT];

extern SLIM_ROM TFLMXLINKAttributeInfo cSlim_Token_FLMXLINKAT[SLIM_TOKEN_FLMXLINKAT_TOKENS];
#define FLMXLINKAttributeInfo_GetItem(id)		((TFLMXLINKAttributeInfo *)&cSlim_Token_FLMXLINKAT[(id)])
#define FLMXLINKAttributeInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_FLMXLINKAT + ((TToken *)&cSlim_Token_FLMXLINKAT[(id)])->fOffset)
#define FLMXLINKAttributeInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_FLMXLINKAT[(id)])->fLength)

TFLMXLINKAttributeInfo *FLMXLINKAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
