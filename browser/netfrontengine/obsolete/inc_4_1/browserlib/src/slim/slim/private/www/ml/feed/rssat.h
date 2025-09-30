/*
	rssat.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_RSSAT_H
#define SLIM_TOKEN_RSSAT_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/www/ml/feed/rssatid.h>

SLIM_BEGIN_C_LINKAGE

#include <slim/libwww.h>
#include <slim/www/ml/feed/rss.h>


#define SLIM_TKOFF_BASE_RSSAT0	(0)
#define SLIM_TKNAM_BASE_RSSAT0	((slim_char *)cSlim_TokenName_RSSAT)
#define SLIM_TKOFF_RSSAT_domain	(SLIM_TKOFF_BASE_RSSAT0 + 0)
#define SLIM_TKNAM_RSSAT_domain	(SLIM_TKNAM_BASE_RSSAT0 + 0)
#define SLIM_TKLEN_RSSAT_domain	(6)
#define SLIM_TOKEN_RSSAT_domain	(RSSAttrInfo_GetItem(SLIM_TKID_RSSAT_domain))
#define SLIM_TKOFF_RSSAT_isPermaLink	(SLIM_TKOFF_BASE_RSSAT0 + 7)
#define SLIM_TKNAM_RSSAT_isPermaLink	(SLIM_TKNAM_BASE_RSSAT0 + 7)
#define SLIM_TKLEN_RSSAT_isPermaLink	(11)
#define SLIM_TOKEN_RSSAT_isPermaLink	(RSSAttrInfo_GetItem(SLIM_TKID_RSSAT_isPermaLink))
#define SLIM_TKOFF_RSSAT_length	(SLIM_TKOFF_BASE_RSSAT0 + 19)
#define SLIM_TKNAM_RSSAT_length	(SLIM_TKNAM_BASE_RSSAT0 + 19)
#define SLIM_TKLEN_RSSAT_length	(6)
#define SLIM_TOKEN_RSSAT_length	(RSSAttrInfo_GetItem(SLIM_TKID_RSSAT_length))
#define SLIM_TKOFF_RSSAT_path	(SLIM_TKOFF_BASE_RSSAT0 + 26)
#define SLIM_TKNAM_RSSAT_path	(SLIM_TKNAM_BASE_RSSAT0 + 26)
#define SLIM_TKLEN_RSSAT_path	(4)
#define SLIM_TOKEN_RSSAT_path	(RSSAttrInfo_GetItem(SLIM_TKID_RSSAT_path))
#define SLIM_TKOFF_RSSAT_port	(SLIM_TKOFF_BASE_RSSAT0 + 31)
#define SLIM_TKNAM_RSSAT_port	(SLIM_TKNAM_BASE_RSSAT0 + 31)
#define SLIM_TKLEN_RSSAT_port	(4)
#define SLIM_TOKEN_RSSAT_port	(RSSAttrInfo_GetItem(SLIM_TKID_RSSAT_port))
#define SLIM_TKOFF_RSSAT_protocol	(SLIM_TKOFF_BASE_RSSAT0 + 36)
#define SLIM_TKNAM_RSSAT_protocol	(SLIM_TKNAM_BASE_RSSAT0 + 36)
#define SLIM_TKLEN_RSSAT_protocol	(8)
#define SLIM_TOKEN_RSSAT_protocol	(RSSAttrInfo_GetItem(SLIM_TKID_RSSAT_protocol))
#define SLIM_TKOFF_RSSAT_registerProcedure	(SLIM_TKOFF_BASE_RSSAT0 + 45)
#define SLIM_TKNAM_RSSAT_registerProcedure	(SLIM_TKNAM_BASE_RSSAT0 + 45)
#define SLIM_TKLEN_RSSAT_registerProcedure	(17)
#define SLIM_TOKEN_RSSAT_registerProcedure	(RSSAttrInfo_GetItem(SLIM_TKID_RSSAT_registerProcedure))
#define SLIM_TKOFF_RSSAT_type	(SLIM_TKOFF_BASE_RSSAT0 + 63)
#define SLIM_TKNAM_RSSAT_type	(SLIM_TKNAM_BASE_RSSAT0 + 63)
#define SLIM_TKLEN_RSSAT_type	(4)
#define SLIM_TOKEN_RSSAT_type	(RSSAttrInfo_GetItem(SLIM_TKID_RSSAT_type))
#define SLIM_TKOFF_RSSAT_url	(SLIM_TKOFF_BASE_RSSAT0 + 68)
#define SLIM_TKNAM_RSSAT_url	(SLIM_TKNAM_BASE_RSSAT0 + 68)
#define SLIM_TKLEN_RSSAT_url	(3)
#define SLIM_TOKEN_RSSAT_url	(RSSAttrInfo_GetItem(SLIM_TKID_RSSAT_url))
#define SLIM_TKOFF_RSSAT_version	(SLIM_TKOFF_BASE_RSSAT0 + 72)
#define SLIM_TKNAM_RSSAT_version	(SLIM_TKNAM_BASE_RSSAT0 + 72)
#define SLIM_TKLEN_RSSAT_version	(7)
#define SLIM_TOKEN_RSSAT_version	(RSSAttrInfo_GetItem(SLIM_TKID_RSSAT_version))
#define SLIM_TKOFF_BASE_RSSAT1	(SLIM_TKOFF_BASE_RSSAT0 + 80)
#define SLIM_TKNAM_BASE_RSSAT1	(SLIM_TKNAM_BASE_RSSAT0 + SLIM_TKOFF_BASE_RSSAT1)
#define SLIM_TKLEN_TOTAL_RSSAT	SLIM_TKOFF_BASE_RSSAT1

extern SLIM_ROM slim_char cSlim_TokenName_RSSAT[SLIM_TKLEN_TOTAL_RSSAT];

extern SLIM_ROM TRSSAttrInfo cSlim_Token_RSSAT[SLIM_TOKEN_RSSAT_TOKENS];
#define RSSAttrInfo_GetItem(id)		((TRSSAttrInfo *)&cSlim_Token_RSSAT[(id)])
#define RSSAttrInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_RSSAT + ((TToken *)&cSlim_Token_RSSAT[(id)])->fOffset)
#define RSSAttrInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_RSSAT[(id)])->fLength)

TRSSAttrInfo *RSSAttrInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
