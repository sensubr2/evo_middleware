/*
	flmxmpmmel.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: $ */

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_FLMXMPMMEL_H
#define SLIM_TOKEN_FLMXMPMMEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/package/fl3/flmxmpmmelid.h>

SLIM_BEGIN_C_LINKAGE

struct TFLMXMPMMElementInfo_ {
	TToken fBase;
};
typedef struct TFLMXMPMMElementInfo_ TFLMXMPMMElementInfo;

#define SLIM_TKOFF_BASE_FLMXMPMMEL0	(0)
#define SLIM_TKNAM_BASE_FLMXMPMMEL0	((slim_char *)cSlim_TokenName_FLMXMPMMEL)
#define SLIM_TKOFF_FLMXMPMMEL_VersionID	(SLIM_TKOFF_BASE_FLMXMPMMEL0 + 0)
#define SLIM_TKNAM_FLMXMPMMEL_VersionID	(SLIM_TKNAM_BASE_FLMXMPMMEL0 + 0)
#define SLIM_TKLEN_FLMXMPMMEL_VersionID	(9)
#define SLIM_TOKEN_FLMXMPMMEL_VersionID	(FLMXMPMMElementInfo_GetItem(SLIM_TKID_FLMXMPMMEL_VersionID))
#define SLIM_TKOFF_BASE_FLMXMPMMEL1	(SLIM_TKOFF_BASE_FLMXMPMMEL0 + 10)
#define SLIM_TKNAM_BASE_FLMXMPMMEL1	(SLIM_TKNAM_BASE_FLMXMPMMEL0 + SLIM_TKOFF_BASE_FLMXMPMMEL1)
#define SLIM_TKLEN_TOTAL_FLMXMPMMEL	SLIM_TKOFF_BASE_FLMXMPMMEL1

extern SLIM_ROM slim_char cSlim_TokenName_FLMXMPMMEL[SLIM_TKLEN_TOTAL_FLMXMPMMEL];

extern SLIM_ROM TFLMXMPMMElementInfo cSlim_Token_FLMXMPMMEL[SLIM_TOKEN_FLMXMPMMEL_TOKENS];
#define FLMXMPMMElementInfo_GetItem(id)		((TFLMXMPMMElementInfo *)&cSlim_Token_FLMXMPMMEL[(id)])
#define FLMXMPMMElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_FLMXMPMMEL + ((TToken *)&cSlim_Token_FLMXMPMMEL[(id)])->fOffset)
#define FLMXMPMMElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_FLMXMPMMEL[(id)])->fLength)

TFLMXMPMMElementInfo *FLMXMPMMElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
