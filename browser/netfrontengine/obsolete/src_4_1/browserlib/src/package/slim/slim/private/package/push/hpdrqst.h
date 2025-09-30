/*
	hpdrqst.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_HPDRQST_H
#define SLIM_TOKEN_HPDRQST_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/package/push/hpdrqstid.h>

SLIM_BEGIN_C_LINKAGE

#define SLIM_TKOFF_BASE_HPDRQST0	(0)
#define SLIM_TKNAM_BASE_HPDRQST0	((slim_char *)cSlim_TokenName_HPDRQST)
#define SLIM_TKOFF_HPDRQST_GET	(SLIM_TKOFF_BASE_HPDRQST0 + 0)
#define SLIM_TKNAM_HPDRQST_GET	(SLIM_TKNAM_BASE_HPDRQST0 + 0)
#define SLIM_TKLEN_HPDRQST_GET	(3)
#define SLIM_TOKEN_HPDRQST_GET	(HTTPDRequestInfo_GetItem(SLIM_TKID_HPDRQST_GET))
#define SLIM_TKOFF_HPDRQST_HEAD	(SLIM_TKOFF_BASE_HPDRQST0 + 4)
#define SLIM_TKNAM_HPDRQST_HEAD	(SLIM_TKNAM_BASE_HPDRQST0 + 4)
#define SLIM_TKLEN_HPDRQST_HEAD	(4)
#define SLIM_TOKEN_HPDRQST_HEAD	(HTTPDRequestInfo_GetItem(SLIM_TKID_HPDRQST_HEAD))
#define SLIM_TKOFF_HPDRQST_POST	(SLIM_TKOFF_BASE_HPDRQST0 + 9)
#define SLIM_TKNAM_HPDRQST_POST	(SLIM_TKNAM_BASE_HPDRQST0 + 9)
#define SLIM_TKLEN_HPDRQST_POST	(4)
#define SLIM_TOKEN_HPDRQST_POST	(HTTPDRequestInfo_GetItem(SLIM_TKID_HPDRQST_POST))
#define SLIM_TKOFF_HPDRQST_OPTIONS	(SLIM_TKOFF_BASE_HPDRQST0 + 14)
#define SLIM_TKNAM_HPDRQST_OPTIONS	(SLIM_TKNAM_BASE_HPDRQST0 + 14)
#define SLIM_TKLEN_HPDRQST_OPTIONS	(7)
#define SLIM_TOKEN_HPDRQST_OPTIONS	(HTTPDRequestInfo_GetItem(SLIM_TKID_HPDRQST_OPTIONS))
#define SLIM_TKOFF_BASE_HPDRQST1	(SLIM_TKOFF_BASE_HPDRQST0 + 22)
#define SLIM_TKNAM_BASE_HPDRQST1	(SLIM_TKNAM_BASE_HPDRQST0 + SLIM_TKOFF_BASE_HPDRQST1)
#define SLIM_TKLEN_TOTAL_HPDRQST	SLIM_TKOFF_BASE_HPDRQST1

extern SLIM_ROM slim_char cSlim_TokenName_HPDRQST[SLIM_TKLEN_TOTAL_HPDRQST];

extern SLIM_ROM THTTPDRequestInfo cSlim_Token_HPDRQST[SLIM_TOKEN_HPDRQST_TOKENS];
#define HTTPDRequestInfo_GetItem(id)		((THTTPDRequestInfo *)&cSlim_Token_HPDRQST[(id)])
#define HTTPDRequestInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_HPDRQST + ((TToken *)&cSlim_Token_HPDRQST[(id)])->fOffset)
#define HTTPDRequestInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_HPDRQST[(id)])->fLength)

THTTPDRequestInfo *HTTPDRequestInfo_FindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
