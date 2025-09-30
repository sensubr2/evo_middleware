/*
	flmswfel.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: $ */

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_FLMSWFEL_H
#define SLIM_TOKEN_FLMSWFEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/package/fl3/flmswfelid.h>

SLIM_BEGIN_C_LINKAGE

struct TFLMSWFElementInfo_ {
	TToken fBase;
};
typedef struct TFLMSWFElementInfo_ TFLMSWFElementInfo;

#define SLIM_TKOFF_BASE_FLMSWFEL0	(0)
#define SLIM_TKNAM_BASE_FLMSWFEL0	((slim_char *)cSlim_TokenName_FLMSWFEL)
#define SLIM_TKOFF_FLMSWFEL_bgalpha	(SLIM_TKOFF_BASE_FLMSWFEL0 + 0)
#define SLIM_TKNAM_FLMSWFEL_bgalpha	(SLIM_TKNAM_BASE_FLMSWFEL0 + 0)
#define SLIM_TKLEN_FLMSWFEL_bgalpha	(7)
#define SLIM_TOKEN_FLMSWFEL_bgalpha	(FLMSWFElementInfo_GetItem(SLIM_TKID_FLMSWFEL_bgalpha))
#define SLIM_TKOFF_FLMSWFEL_forwardlock	(SLIM_TKOFF_BASE_FLMSWFEL0 + 8)
#define SLIM_TKNAM_FLMSWFEL_forwardlock	(SLIM_TKNAM_BASE_FLMSWFEL0 + 8)
#define SLIM_TKLEN_FLMSWFEL_forwardlock	(11)
#define SLIM_TOKEN_FLMSWFEL_forwardlock	(FLMSWFElementInfo_GetItem(SLIM_TKID_FLMSWFEL_forwardlock))
#define SLIM_TKOFF_FLMSWFEL_icon	(SLIM_TKOFF_BASE_FLMSWFEL0 + 20)
#define SLIM_TKNAM_FLMSWFEL_icon	(SLIM_TKNAM_BASE_FLMSWFEL0 + 20)
#define SLIM_TKLEN_FLMSWFEL_icon	(4)
#define SLIM_TOKEN_FLMSWFEL_icon	(FLMSWFElementInfo_GetItem(SLIM_TKID_FLMSWFEL_icon))
#define SLIM_TKOFF_FLMSWFEL_maxstorage	(SLIM_TKOFF_BASE_FLMSWFEL0 + 25)
#define SLIM_TKNAM_FLMSWFEL_maxstorage	(SLIM_TKNAM_BASE_FLMSWFEL0 + 25)
#define SLIM_TKLEN_FLMSWFEL_maxstorage	(10)
#define SLIM_TOKEN_FLMSWFEL_maxstorage	(FLMSWFElementInfo_GetItem(SLIM_TKID_FLMSWFEL_maxstorage))
#define SLIM_TKOFF_FLMSWFEL_option	(SLIM_TKOFF_BASE_FLMSWFEL0 + 36)
#define SLIM_TKNAM_FLMSWFEL_option	(SLIM_TKNAM_BASE_FLMSWFEL0 + 36)
#define SLIM_TKLEN_FLMSWFEL_option	(6)
#define SLIM_TOKEN_FLMSWFEL_option	(FLMSWFElementInfo_GetItem(SLIM_TKID_FLMSWFEL_option))
#define SLIM_TKOFF_FLMSWFEL_profile	(SLIM_TKOFF_BASE_FLMSWFEL0 + 43)
#define SLIM_TKNAM_FLMSWFEL_profile	(SLIM_TKNAM_BASE_FLMSWFEL0 + 43)
#define SLIM_TKLEN_FLMSWFEL_profile	(7)
#define SLIM_TOKEN_FLMSWFEL_profile	(FLMSWFElementInfo_GetItem(SLIM_TKID_FLMSWFEL_profile))
#define SLIM_TKOFF_FLMSWFEL_resolution	(SLIM_TKOFF_BASE_FLMSWFEL0 + 51)
#define SLIM_TKNAM_FLMSWFEL_resolution	(SLIM_TKNAM_BASE_FLMSWFEL0 + 51)
#define SLIM_TKLEN_FLMSWFEL_resolution	(10)
#define SLIM_TOKEN_FLMSWFEL_resolution	(FLMSWFElementInfo_GetItem(SLIM_TKID_FLMSWFEL_resolution))
#define SLIM_TKOFF_FLMSWFEL_type	(SLIM_TKOFF_BASE_FLMSWFEL0 + 62)
#define SLIM_TKNAM_FLMSWFEL_type	(SLIM_TKNAM_BASE_FLMSWFEL0 + 62)
#define SLIM_TKLEN_FLMSWFEL_type	(4)
#define SLIM_TOKEN_FLMSWFEL_type	(FLMSWFElementInfo_GetItem(SLIM_TKID_FLMSWFEL_type))
#define SLIM_TKOFF_BASE_FLMSWFEL1	(SLIM_TKOFF_BASE_FLMSWFEL0 + 67)
#define SLIM_TKNAM_BASE_FLMSWFEL1	(SLIM_TKNAM_BASE_FLMSWFEL0 + SLIM_TKOFF_BASE_FLMSWFEL1)
#define SLIM_TKLEN_TOTAL_FLMSWFEL	SLIM_TKOFF_BASE_FLMSWFEL1

extern SLIM_ROM slim_char cSlim_TokenName_FLMSWFEL[SLIM_TKLEN_TOTAL_FLMSWFEL];

extern SLIM_ROM TFLMSWFElementInfo cSlim_Token_FLMSWFEL[SLIM_TOKEN_FLMSWFEL_TOKENS];
#define FLMSWFElementInfo_GetItem(id)		((TFLMSWFElementInfo *)&cSlim_Token_FLMSWFEL[(id)])
#define FLMSWFElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_FLMSWFEL + ((TToken *)&cSlim_Token_FLMSWFEL[(id)])->fOffset)
#define FLMSWFElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_FLMSWFEL[(id)])->fLength)

TFLMSWFElementInfo *FLMSWFElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
