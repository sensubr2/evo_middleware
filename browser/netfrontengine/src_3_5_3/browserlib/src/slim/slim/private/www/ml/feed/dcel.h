/*
	dcel.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_DCEL_H
#define SLIM_TOKEN_DCEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/www/ml/feed/dcelid.h>

SLIM_BEGIN_C_LINKAGE

#include <slim/libwww.h>
#include <slim/www/ml/feed/rss.h>


#define SLIM_TKOFF_BASE_DCEL0	(0)
#define SLIM_TKNAM_BASE_DCEL0	((slim_char *)cSlim_TokenName_DCEL)
#define SLIM_TKOFF_DCEL_contributor	(SLIM_TKOFF_BASE_DCEL0 + 0)
#define SLIM_TKNAM_DCEL_contributor	(SLIM_TKNAM_BASE_DCEL0 + 0)
#define SLIM_TKLEN_DCEL_contributor	(11)
#define SLIM_TOKEN_DCEL_contributor	(DCElementInfo_GetItem(SLIM_TKID_DCEL_contributor))
#define SLIM_TKOFF_DCEL_coverage	(SLIM_TKOFF_BASE_DCEL0 + 12)
#define SLIM_TKNAM_DCEL_coverage	(SLIM_TKNAM_BASE_DCEL0 + 12)
#define SLIM_TKLEN_DCEL_coverage	(8)
#define SLIM_TOKEN_DCEL_coverage	(DCElementInfo_GetItem(SLIM_TKID_DCEL_coverage))
#define SLIM_TKOFF_DCEL_creator	(SLIM_TKOFF_BASE_DCEL0 + 21)
#define SLIM_TKNAM_DCEL_creator	(SLIM_TKNAM_BASE_DCEL0 + 21)
#define SLIM_TKLEN_DCEL_creator	(7)
#define SLIM_TOKEN_DCEL_creator	(DCElementInfo_GetItem(SLIM_TKID_DCEL_creator))
#define SLIM_TKOFF_DCEL_date	(SLIM_TKOFF_BASE_DCEL0 + 29)
#define SLIM_TKNAM_DCEL_date	(SLIM_TKNAM_BASE_DCEL0 + 29)
#define SLIM_TKLEN_DCEL_date	(4)
#define SLIM_TOKEN_DCEL_date	(DCElementInfo_GetItem(SLIM_TKID_DCEL_date))
#define SLIM_TKOFF_DCEL_description	(SLIM_TKOFF_BASE_DCEL0 + 34)
#define SLIM_TKNAM_DCEL_description	(SLIM_TKNAM_BASE_DCEL0 + 34)
#define SLIM_TKLEN_DCEL_description	(11)
#define SLIM_TOKEN_DCEL_description	(DCElementInfo_GetItem(SLIM_TKID_DCEL_description))
#define SLIM_TKOFF_DCEL_format	(SLIM_TKOFF_BASE_DCEL0 + 46)
#define SLIM_TKNAM_DCEL_format	(SLIM_TKNAM_BASE_DCEL0 + 46)
#define SLIM_TKLEN_DCEL_format	(6)
#define SLIM_TOKEN_DCEL_format	(DCElementInfo_GetItem(SLIM_TKID_DCEL_format))
#define SLIM_TKOFF_DCEL_identifier	(SLIM_TKOFF_BASE_DCEL0 + 53)
#define SLIM_TKNAM_DCEL_identifier	(SLIM_TKNAM_BASE_DCEL0 + 53)
#define SLIM_TKLEN_DCEL_identifier	(10)
#define SLIM_TOKEN_DCEL_identifier	(DCElementInfo_GetItem(SLIM_TKID_DCEL_identifier))
#define SLIM_TKOFF_DCEL_language	(SLIM_TKOFF_BASE_DCEL0 + 64)
#define SLIM_TKNAM_DCEL_language	(SLIM_TKNAM_BASE_DCEL0 + 64)
#define SLIM_TKLEN_DCEL_language	(8)
#define SLIM_TOKEN_DCEL_language	(DCElementInfo_GetItem(SLIM_TKID_DCEL_language))
#define SLIM_TKOFF_DCEL_publisher	(SLIM_TKOFF_BASE_DCEL0 + 73)
#define SLIM_TKNAM_DCEL_publisher	(SLIM_TKNAM_BASE_DCEL0 + 73)
#define SLIM_TKLEN_DCEL_publisher	(9)
#define SLIM_TOKEN_DCEL_publisher	(DCElementInfo_GetItem(SLIM_TKID_DCEL_publisher))
#define SLIM_TKOFF_DCEL_relation	(SLIM_TKOFF_BASE_DCEL0 + 83)
#define SLIM_TKNAM_DCEL_relation	(SLIM_TKNAM_BASE_DCEL0 + 83)
#define SLIM_TKLEN_DCEL_relation	(8)
#define SLIM_TOKEN_DCEL_relation	(DCElementInfo_GetItem(SLIM_TKID_DCEL_relation))
#define SLIM_TKOFF_DCEL_rights	(SLIM_TKOFF_BASE_DCEL0 + 92)
#define SLIM_TKNAM_DCEL_rights	(SLIM_TKNAM_BASE_DCEL0 + 92)
#define SLIM_TKLEN_DCEL_rights	(6)
#define SLIM_TOKEN_DCEL_rights	(DCElementInfo_GetItem(SLIM_TKID_DCEL_rights))
#define SLIM_TKOFF_DCEL_source	(SLIM_TKOFF_BASE_DCEL0 + 99)
#define SLIM_TKNAM_DCEL_source	(SLIM_TKNAM_BASE_DCEL0 + 99)
#define SLIM_TKLEN_DCEL_source	(6)
#define SLIM_TOKEN_DCEL_source	(DCElementInfo_GetItem(SLIM_TKID_DCEL_source))
#define SLIM_TKOFF_DCEL_subject	(SLIM_TKOFF_BASE_DCEL0 + 106)
#define SLIM_TKNAM_DCEL_subject	(SLIM_TKNAM_BASE_DCEL0 + 106)
#define SLIM_TKLEN_DCEL_subject	(7)
#define SLIM_TOKEN_DCEL_subject	(DCElementInfo_GetItem(SLIM_TKID_DCEL_subject))
#define SLIM_TKOFF_DCEL_title	(SLIM_TKOFF_BASE_DCEL0 + 114)
#define SLIM_TKNAM_DCEL_title	(SLIM_TKNAM_BASE_DCEL0 + 114)
#define SLIM_TKLEN_DCEL_title	(5)
#define SLIM_TOKEN_DCEL_title	(DCElementInfo_GetItem(SLIM_TKID_DCEL_title))
#define SLIM_TKOFF_DCEL_type	(SLIM_TKOFF_BASE_DCEL0 + 120)
#define SLIM_TKNAM_DCEL_type	(SLIM_TKNAM_BASE_DCEL0 + 120)
#define SLIM_TKLEN_DCEL_type	(4)
#define SLIM_TOKEN_DCEL_type	(DCElementInfo_GetItem(SLIM_TKID_DCEL_type))
#define SLIM_TKOFF_BASE_DCEL1	(SLIM_TKOFF_BASE_DCEL0 + 125)
#define SLIM_TKNAM_BASE_DCEL1	(SLIM_TKNAM_BASE_DCEL0 + SLIM_TKOFF_BASE_DCEL1)
#define SLIM_TKLEN_TOTAL_DCEL	SLIM_TKOFF_BASE_DCEL1

extern SLIM_ROM slim_char cSlim_TokenName_DCEL[SLIM_TKLEN_TOTAL_DCEL];

extern SLIM_ROM TDCElementInfo cSlim_Token_DCEL[SLIM_TOKEN_DCEL_TOKENS];
#define DCElementInfo_GetItem(id)		((TDCElementInfo *)&cSlim_Token_DCEL[(id)])
#define DCElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_DCEL + ((TToken *)&cSlim_Token_DCEL[(id)])->fOffset)
#define DCElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_DCEL[(id)])->fLength)

TDCElementInfo *DCElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
