/*
	flmdcel.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: $ */

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_FLMDCEL_H
#define SLIM_TOKEN_FLMDCEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/package/fl3/flmdcelid.h>

SLIM_BEGIN_C_LINKAGE

struct TFLMDCElementInfo_ {
	TToken fBase;
};
typedef struct TFLMDCElementInfo_ TFLMDCElementInfo;

#define SLIM_TKOFF_BASE_FLMDCEL0	(0)
#define SLIM_TKNAM_BASE_FLMDCEL0	((slim_char *)cSlim_TokenName_FLMDCEL)
#define SLIM_TKOFF_FLMDCEL_contributor	(SLIM_TKOFF_BASE_FLMDCEL0 + 0)
#define SLIM_TKNAM_FLMDCEL_contributor	(SLIM_TKNAM_BASE_FLMDCEL0 + 0)
#define SLIM_TKLEN_FLMDCEL_contributor	(11)
#define SLIM_TOKEN_FLMDCEL_contributor	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_contributor))
#define SLIM_TKOFF_FLMDCEL_coverage	(SLIM_TKOFF_BASE_FLMDCEL0 + 12)
#define SLIM_TKNAM_FLMDCEL_coverage	(SLIM_TKNAM_BASE_FLMDCEL0 + 12)
#define SLIM_TKLEN_FLMDCEL_coverage	(8)
#define SLIM_TOKEN_FLMDCEL_coverage	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_coverage))
#define SLIM_TKOFF_FLMDCEL_creator	(SLIM_TKOFF_BASE_FLMDCEL0 + 21)
#define SLIM_TKNAM_FLMDCEL_creator	(SLIM_TKNAM_BASE_FLMDCEL0 + 21)
#define SLIM_TKLEN_FLMDCEL_creator	(7)
#define SLIM_TOKEN_FLMDCEL_creator	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_creator))
#define SLIM_TKOFF_FLMDCEL_date	(SLIM_TKOFF_BASE_FLMDCEL0 + 29)
#define SLIM_TKNAM_FLMDCEL_date	(SLIM_TKNAM_BASE_FLMDCEL0 + 29)
#define SLIM_TKLEN_FLMDCEL_date	(4)
#define SLIM_TOKEN_FLMDCEL_date	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_date))
#define SLIM_TKOFF_FLMDCEL_description	(SLIM_TKOFF_BASE_FLMDCEL0 + 34)
#define SLIM_TKNAM_FLMDCEL_description	(SLIM_TKNAM_BASE_FLMDCEL0 + 34)
#define SLIM_TKLEN_FLMDCEL_description	(11)
#define SLIM_TOKEN_FLMDCEL_description	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_description))
#define SLIM_TKOFF_FLMDCEL_format	(SLIM_TKOFF_BASE_FLMDCEL0 + 46)
#define SLIM_TKNAM_FLMDCEL_format	(SLIM_TKNAM_BASE_FLMDCEL0 + 46)
#define SLIM_TKLEN_FLMDCEL_format	(6)
#define SLIM_TOKEN_FLMDCEL_format	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_format))
#define SLIM_TKOFF_FLMDCEL_identifier	(SLIM_TKOFF_BASE_FLMDCEL0 + 53)
#define SLIM_TKNAM_FLMDCEL_identifier	(SLIM_TKNAM_BASE_FLMDCEL0 + 53)
#define SLIM_TKLEN_FLMDCEL_identifier	(10)
#define SLIM_TOKEN_FLMDCEL_identifier	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_identifier))
#define SLIM_TKOFF_FLMDCEL_language	(SLIM_TKOFF_BASE_FLMDCEL0 + 64)
#define SLIM_TKNAM_FLMDCEL_language	(SLIM_TKNAM_BASE_FLMDCEL0 + 64)
#define SLIM_TKLEN_FLMDCEL_language	(8)
#define SLIM_TOKEN_FLMDCEL_language	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_language))
#define SLIM_TKOFF_FLMDCEL_publisher	(SLIM_TKOFF_BASE_FLMDCEL0 + 73)
#define SLIM_TKNAM_FLMDCEL_publisher	(SLIM_TKNAM_BASE_FLMDCEL0 + 73)
#define SLIM_TKLEN_FLMDCEL_publisher	(9)
#define SLIM_TOKEN_FLMDCEL_publisher	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_publisher))
#define SLIM_TKOFF_FLMDCEL_relation	(SLIM_TKOFF_BASE_FLMDCEL0 + 83)
#define SLIM_TKNAM_FLMDCEL_relation	(SLIM_TKNAM_BASE_FLMDCEL0 + 83)
#define SLIM_TKLEN_FLMDCEL_relation	(8)
#define SLIM_TOKEN_FLMDCEL_relation	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_relation))
#define SLIM_TKOFF_FLMDCEL_rights	(SLIM_TKOFF_BASE_FLMDCEL0 + 92)
#define SLIM_TKNAM_FLMDCEL_rights	(SLIM_TKNAM_BASE_FLMDCEL0 + 92)
#define SLIM_TKLEN_FLMDCEL_rights	(6)
#define SLIM_TOKEN_FLMDCEL_rights	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_rights))
#define SLIM_TKOFF_FLMDCEL_source	(SLIM_TKOFF_BASE_FLMDCEL0 + 99)
#define SLIM_TKNAM_FLMDCEL_source	(SLIM_TKNAM_BASE_FLMDCEL0 + 99)
#define SLIM_TKLEN_FLMDCEL_source	(6)
#define SLIM_TOKEN_FLMDCEL_source	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_source))
#define SLIM_TKOFF_FLMDCEL_subject	(SLIM_TKOFF_BASE_FLMDCEL0 + 106)
#define SLIM_TKNAM_FLMDCEL_subject	(SLIM_TKNAM_BASE_FLMDCEL0 + 106)
#define SLIM_TKLEN_FLMDCEL_subject	(7)
#define SLIM_TOKEN_FLMDCEL_subject	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_subject))
#define SLIM_TKOFF_FLMDCEL_title	(SLIM_TKOFF_BASE_FLMDCEL0 + 114)
#define SLIM_TKNAM_FLMDCEL_title	(SLIM_TKNAM_BASE_FLMDCEL0 + 114)
#define SLIM_TKLEN_FLMDCEL_title	(5)
#define SLIM_TOKEN_FLMDCEL_title	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_title))
#define SLIM_TKOFF_FLMDCEL_type	(SLIM_TKOFF_BASE_FLMDCEL0 + 120)
#define SLIM_TKNAM_FLMDCEL_type	(SLIM_TKNAM_BASE_FLMDCEL0 + 120)
#define SLIM_TKLEN_FLMDCEL_type	(4)
#define SLIM_TOKEN_FLMDCEL_type	(FLMDCElementInfo_GetItem(SLIM_TKID_FLMDCEL_type))
#define SLIM_TKOFF_BASE_FLMDCEL1	(SLIM_TKOFF_BASE_FLMDCEL0 + 125)
#define SLIM_TKNAM_BASE_FLMDCEL1	(SLIM_TKNAM_BASE_FLMDCEL0 + SLIM_TKOFF_BASE_FLMDCEL1)
#define SLIM_TKLEN_TOTAL_FLMDCEL	SLIM_TKOFF_BASE_FLMDCEL1

extern SLIM_ROM slim_char cSlim_TokenName_FLMDCEL[SLIM_TKLEN_TOTAL_FLMDCEL];

extern SLIM_ROM TFLMDCElementInfo cSlim_Token_FLMDCEL[SLIM_TOKEN_FLMDCEL_TOKENS];
#define FLMDCElementInfo_GetItem(id)		((TFLMDCElementInfo *)&cSlim_Token_FLMDCEL[(id)])
#define FLMDCElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_FLMDCEL + ((TToken *)&cSlim_Token_FLMDCEL[(id)])->fOffset)
#define FLMDCElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_FLMDCEL[(id)])->fLength)

TFLMDCElementInfo *FLMDCElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
