/*
	bondi_policyat.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_BONDI_POLICYAT_H
#define SLIM_TOKEN_BONDI_POLICYAT_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policyatid.h>

SLIM_BEGIN_C_LINKAGE

struct TBONDIPolicyXMLAttributeInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TBONDIPolicyXMLAttributeInfo_ TBONDIPolicyXMLAttributeInfo;

#define SLIM_TKOFF_BASE_BONDI_POLICYAT0	(0)
#define SLIM_TKNAM_BASE_BONDI_POLICYAT0	((slim_char *)cSlim_TokenName_BONDI_POLICYAT)
#define SLIM_TKOFF_BONDI_POLICYAT_id	(SLIM_TKOFF_BASE_BONDI_POLICYAT0 + 0)
#define SLIM_TKNAM_BONDI_POLICYAT_id	(SLIM_TKNAM_BASE_BONDI_POLICYAT0 + 0)
#define SLIM_TKLEN_BONDI_POLICYAT_id	(2)
#define SLIM_TOKEN_BONDI_POLICYAT_id	(BONDIPolicyXMLAttributeInfo_GetItem(SLIM_TKID_BONDI_POLICYAT_id))
#define SLIM_TKOFF_BONDI_POLICYAT_combine	(SLIM_TKOFF_BASE_BONDI_POLICYAT0 + 3)
#define SLIM_TKNAM_BONDI_POLICYAT_combine	(SLIM_TKNAM_BASE_BONDI_POLICYAT0 + 3)
#define SLIM_TKLEN_BONDI_POLICYAT_combine	(7)
#define SLIM_TOKEN_BONDI_POLICYAT_combine	(BONDIPolicyXMLAttributeInfo_GetItem(SLIM_TKID_BONDI_POLICYAT_combine))
#define SLIM_TKOFF_BONDI_POLICYAT_description	(SLIM_TKOFF_BASE_BONDI_POLICYAT0 + 11)
#define SLIM_TKNAM_BONDI_POLICYAT_description	(SLIM_TKNAM_BASE_BONDI_POLICYAT0 + 11)
#define SLIM_TKLEN_BONDI_POLICYAT_description	(11)
#define SLIM_TOKEN_BONDI_POLICYAT_description	(BONDIPolicyXMLAttributeInfo_GetItem(SLIM_TKID_BONDI_POLICYAT_description))
#define SLIM_TKOFF_BONDI_POLICYAT_effect	(SLIM_TKOFF_BASE_BONDI_POLICYAT0 + 23)
#define SLIM_TKNAM_BONDI_POLICYAT_effect	(SLIM_TKNAM_BASE_BONDI_POLICYAT0 + 23)
#define SLIM_TKLEN_BONDI_POLICYAT_effect	(6)
#define SLIM_TOKEN_BONDI_POLICYAT_effect	(BONDIPolicyXMLAttributeInfo_GetItem(SLIM_TKID_BONDI_POLICYAT_effect))
#define SLIM_TKOFF_BONDI_POLICYAT_attr	(SLIM_TKOFF_BASE_BONDI_POLICYAT0 + 30)
#define SLIM_TKNAM_BONDI_POLICYAT_attr	(SLIM_TKNAM_BASE_BONDI_POLICYAT0 + 30)
#define SLIM_TKLEN_BONDI_POLICYAT_attr	(4)
#define SLIM_TOKEN_BONDI_POLICYAT_attr	(BONDIPolicyXMLAttributeInfo_GetItem(SLIM_TKID_BONDI_POLICYAT_attr))
#define SLIM_TKOFF_BONDI_POLICYAT_match	(SLIM_TKOFF_BASE_BONDI_POLICYAT0 + 35)
#define SLIM_TKNAM_BONDI_POLICYAT_match	(SLIM_TKNAM_BASE_BONDI_POLICYAT0 + 35)
#define SLIM_TKLEN_BONDI_POLICYAT_match	(5)
#define SLIM_TOKEN_BONDI_POLICYAT_match	(BONDIPolicyXMLAttributeInfo_GetItem(SLIM_TKID_BONDI_POLICYAT_match))
#define SLIM_TKOFF_BONDI_POLICYAT_func	(SLIM_TKOFF_BASE_BONDI_POLICYAT0 + 41)
#define SLIM_TKNAM_BONDI_POLICYAT_func	(SLIM_TKNAM_BASE_BONDI_POLICYAT0 + 41)
#define SLIM_TKLEN_BONDI_POLICYAT_func	(4)
#define SLIM_TOKEN_BONDI_POLICYAT_func	(BONDIPolicyXMLAttributeInfo_GetItem(SLIM_TKID_BONDI_POLICYAT_func))
#define SLIM_TKOFF_BASE_BONDI_POLICYAT1	(SLIM_TKOFF_BASE_BONDI_POLICYAT0 + 46)
#define SLIM_TKNAM_BASE_BONDI_POLICYAT1	(SLIM_TKNAM_BASE_BONDI_POLICYAT0 + SLIM_TKOFF_BASE_BONDI_POLICYAT1)
#define SLIM_TKLEN_TOTAL_BONDI_POLICYAT	SLIM_TKOFF_BASE_BONDI_POLICYAT1

extern SLIM_ROM slim_char cSlim_TokenName_BONDI_POLICYAT[SLIM_TKLEN_TOTAL_BONDI_POLICYAT];

extern SLIM_ROM TBONDIPolicyXMLAttributeInfo cSlim_Token_BONDI_POLICYAT[SLIM_TOKEN_BONDI_POLICYAT_TOKENS];
#define BONDIPolicyXMLAttributeInfo_GetItem(id)		((TBONDIPolicyXMLAttributeInfo *)&cSlim_Token_BONDI_POLICYAT[(id)])
#define BONDIPolicyXMLAttributeInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_BONDI_POLICYAT + ((TToken *)&cSlim_Token_BONDI_POLICYAT[(id)])->fOffset)
#define BONDIPolicyXMLAttributeInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_BONDI_POLICYAT[(id)])->fLength)

TBONDIPolicyXMLAttributeInfo *BONDIPolicyXMLAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
