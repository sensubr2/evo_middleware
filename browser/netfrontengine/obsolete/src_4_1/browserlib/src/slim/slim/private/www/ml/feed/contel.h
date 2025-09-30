/*
	contel.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_CONTEL_H
#define SLIM_TOKEN_CONTEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/www/ml/feed/contelid.h>

SLIM_BEGIN_C_LINKAGE

#include <slim/libwww.h>
#include <slim/www/ml/feed/rss.h>


#define SLIM_TKOFF_BASE_CONTEL0	(0)
#define SLIM_TKNAM_BASE_CONTEL0	((slim_char *)cSlim_TokenName_CONTEL)
#define SLIM_TKOFF_CONTEL_encoded	(SLIM_TKOFF_BASE_CONTEL0 + 0)
#define SLIM_TKNAM_CONTEL_encoded	(SLIM_TKNAM_BASE_CONTEL0 + 0)
#define SLIM_TKLEN_CONTEL_encoded	(7)
#define SLIM_TOKEN_CONTEL_encoded	(ContElementInfo_GetItem(SLIM_TKID_CONTEL_encoded))
#define SLIM_TKOFF_CONTEL_encoding	(SLIM_TKOFF_BASE_CONTEL0 + 8)
#define SLIM_TKNAM_CONTEL_encoding	(SLIM_TKNAM_BASE_CONTEL0 + 8)
#define SLIM_TKLEN_CONTEL_encoding	(8)
#define SLIM_TOKEN_CONTEL_encoding	(ContElementInfo_GetItem(SLIM_TKID_CONTEL_encoding))
#define SLIM_TKOFF_CONTEL_format	(SLIM_TKOFF_BASE_CONTEL0 + 17)
#define SLIM_TKNAM_CONTEL_format	(SLIM_TKNAM_BASE_CONTEL0 + 17)
#define SLIM_TKLEN_CONTEL_format	(6)
#define SLIM_TOKEN_CONTEL_format	(ContElementInfo_GetItem(SLIM_TKID_CONTEL_format))
#define SLIM_TKOFF_CONTEL_item	(SLIM_TKOFF_BASE_CONTEL0 + 24)
#define SLIM_TKNAM_CONTEL_item	(SLIM_TKNAM_BASE_CONTEL0 + 24)
#define SLIM_TKLEN_CONTEL_item	(4)
#define SLIM_TOKEN_CONTEL_item	(ContElementInfo_GetItem(SLIM_TKID_CONTEL_item))
#define SLIM_TKOFF_CONTEL_items	(SLIM_TKOFF_BASE_CONTEL0 + 29)
#define SLIM_TKNAM_CONTEL_items	(SLIM_TKNAM_BASE_CONTEL0 + 29)
#define SLIM_TKLEN_CONTEL_items	(5)
#define SLIM_TOKEN_CONTEL_items	(ContElementInfo_GetItem(SLIM_TKID_CONTEL_items))
#define SLIM_TKOFF_BASE_CONTEL1	(SLIM_TKOFF_BASE_CONTEL0 + 35)
#define SLIM_TKNAM_BASE_CONTEL1	(SLIM_TKNAM_BASE_CONTEL0 + SLIM_TKOFF_BASE_CONTEL1)
#define SLIM_TKLEN_TOTAL_CONTEL	SLIM_TKOFF_BASE_CONTEL1

extern SLIM_ROM slim_char cSlim_TokenName_CONTEL[SLIM_TKLEN_TOTAL_CONTEL];

extern SLIM_ROM TContElementInfo cSlim_Token_CONTEL[SLIM_TOKEN_CONTEL_TOKENS];
#define ContElementInfo_GetItem(id)		((TContElementInfo *)&cSlim_Token_CONTEL[(id)])
#define ContElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_CONTEL + ((TToken *)&cSlim_Token_CONTEL[(id)])->fOffset)
#define ContElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_CONTEL[(id)])->fLength)

TContElementInfo *ContElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
