/*
	flmxmpdmel.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: $ */

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_FLMXMPDMEL_H
#define SLIM_TOKEN_FLMXMPDMEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/package/fl3/flmxmpdmelid.h>

SLIM_BEGIN_C_LINKAGE

struct TFLMXMPDMElementInfo_ {
	TToken fBase;
};
typedef struct TFLMXMPDMElementInfo_ TFLMXMPDMElementInfo;

#define SLIM_TKOFF_BASE_FLMXMPDMEL0	(0)
#define SLIM_TKNAM_BASE_FLMXMPDMEL0	((slim_char *)cSlim_TokenName_FLMXMPDMEL)
#define SLIM_TKOFF_FLMXMPDMEL_copyright	(SLIM_TKOFF_BASE_FLMXMPDMEL0 + 0)
#define SLIM_TKNAM_FLMXMPDMEL_copyright	(SLIM_TKNAM_BASE_FLMXMPDMEL0 + 0)
#define SLIM_TKLEN_FLMXMPDMEL_copyright	(9)
#define SLIM_TOKEN_FLMXMPDMEL_copyright	(FLMXMPDMElementInfo_GetItem(SLIM_TKID_FLMXMPDMEL_copyright))
#define SLIM_TKOFF_BASE_FLMXMPDMEL1	(SLIM_TKOFF_BASE_FLMXMPDMEL0 + 10)
#define SLIM_TKNAM_BASE_FLMXMPDMEL1	(SLIM_TKNAM_BASE_FLMXMPDMEL0 + SLIM_TKOFF_BASE_FLMXMPDMEL1)
#define SLIM_TKLEN_TOTAL_FLMXMPDMEL	SLIM_TKOFF_BASE_FLMXMPDMEL1

extern SLIM_ROM slim_char cSlim_TokenName_FLMXMPDMEL[SLIM_TKLEN_TOTAL_FLMXMPDMEL];

extern SLIM_ROM TFLMXMPDMElementInfo cSlim_Token_FLMXMPDMEL[SLIM_TOKEN_FLMXMPDMEL_TOKENS];
#define FLMXMPDMElementInfo_GetItem(id)		((TFLMXMPDMElementInfo *)&cSlim_Token_FLMXMPDMEL[(id)])
#define FLMXMPDMElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_FLMXMPDMEL + ((TToken *)&cSlim_Token_FLMXMPDMEL[(id)])->fOffset)
#define FLMXMPDMElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_FLMXMPDMEL[(id)])->fLength)

TFLMXMPDMElementInfo *FLMXMPDMElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
