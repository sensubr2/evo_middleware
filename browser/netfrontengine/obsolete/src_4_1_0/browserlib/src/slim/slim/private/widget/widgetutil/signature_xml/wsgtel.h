/*
	wsgtel.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_WSGTEL_H
#define SLIM_TOKEN_WSGTEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/widget/widgetutil/signature_xml/wsgtelid.h>

SLIM_BEGIN_C_LINKAGE

struct TWidgetSignatureXMLElementInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TWidgetSignatureXMLElementInfo_ TWidgetSignatureXMLElementInfo;

#define SLIM_TKOFF_BASE_WSGTEL0	(0)
#define SLIM_TKNAM_BASE_WSGTEL0	((slim_char *)cSlim_TokenName_WSGTEL)
#define SLIM_TKOFF_WSGTEL_Signature	(SLIM_TKOFF_BASE_WSGTEL0 + 0)
#define SLIM_TKNAM_WSGTEL_Signature	(SLIM_TKNAM_BASE_WSGTEL0 + 0)
#define SLIM_TKLEN_WSGTEL_Signature	(9)
#define SLIM_TOKEN_WSGTEL_Signature	(WidgetSignatureXMLElementInfo_GetItem(SLIM_TKID_WSGTEL_Signature))
#define SLIM_TKOFF_WSGTEL_SignedInfo	(SLIM_TKOFF_BASE_WSGTEL0 + 10)
#define SLIM_TKNAM_WSGTEL_SignedInfo	(SLIM_TKNAM_BASE_WSGTEL0 + 10)
#define SLIM_TKLEN_WSGTEL_SignedInfo	(10)
#define SLIM_TOKEN_WSGTEL_SignedInfo	(WidgetSignatureXMLElementInfo_GetItem(SLIM_TKID_WSGTEL_SignedInfo))
#define SLIM_TKOFF_WSGTEL_CanonicalizationMethod	(SLIM_TKOFF_BASE_WSGTEL0 + 21)
#define SLIM_TKNAM_WSGTEL_CanonicalizationMethod	(SLIM_TKNAM_BASE_WSGTEL0 + 21)
#define SLIM_TKLEN_WSGTEL_CanonicalizationMethod	(22)
#define SLIM_TOKEN_WSGTEL_CanonicalizationMethod	(WidgetSignatureXMLElementInfo_GetItem(SLIM_TKID_WSGTEL_CanonicalizationMethod))
#define SLIM_TKOFF_WSGTEL_SignatureMethod	(SLIM_TKOFF_BASE_WSGTEL0 + 44)
#define SLIM_TKNAM_WSGTEL_SignatureMethod	(SLIM_TKNAM_BASE_WSGTEL0 + 44)
#define SLIM_TKLEN_WSGTEL_SignatureMethod	(15)
#define SLIM_TOKEN_WSGTEL_SignatureMethod	(WidgetSignatureXMLElementInfo_GetItem(SLIM_TKID_WSGTEL_SignatureMethod))
#define SLIM_TKOFF_WSGTEL_Reference	(SLIM_TKOFF_BASE_WSGTEL0 + 60)
#define SLIM_TKNAM_WSGTEL_Reference	(SLIM_TKNAM_BASE_WSGTEL0 + 60)
#define SLIM_TKLEN_WSGTEL_Reference	(9)
#define SLIM_TOKEN_WSGTEL_Reference	(WidgetSignatureXMLElementInfo_GetItem(SLIM_TKID_WSGTEL_Reference))
#define SLIM_TKOFF_WSGTEL_DigestMethod	(SLIM_TKOFF_BASE_WSGTEL0 + 70)
#define SLIM_TKNAM_WSGTEL_DigestMethod	(SLIM_TKNAM_BASE_WSGTEL0 + 70)
#define SLIM_TKLEN_WSGTEL_DigestMethod	(12)
#define SLIM_TOKEN_WSGTEL_DigestMethod	(WidgetSignatureXMLElementInfo_GetItem(SLIM_TKID_WSGTEL_DigestMethod))
#define SLIM_TKOFF_WSGTEL_DigestValue	(SLIM_TKOFF_BASE_WSGTEL0 + 83)
#define SLIM_TKNAM_WSGTEL_DigestValue	(SLIM_TKNAM_BASE_WSGTEL0 + 83)
#define SLIM_TKLEN_WSGTEL_DigestValue	(11)
#define SLIM_TOKEN_WSGTEL_DigestValue	(WidgetSignatureXMLElementInfo_GetItem(SLIM_TKID_WSGTEL_DigestValue))
#define SLIM_TKOFF_WSGTEL_SignatureValue	(SLIM_TKOFF_BASE_WSGTEL0 + 95)
#define SLIM_TKNAM_WSGTEL_SignatureValue	(SLIM_TKNAM_BASE_WSGTEL0 + 95)
#define SLIM_TKLEN_WSGTEL_SignatureValue	(14)
#define SLIM_TOKEN_WSGTEL_SignatureValue	(WidgetSignatureXMLElementInfo_GetItem(SLIM_TKID_WSGTEL_SignatureValue))
#define SLIM_TKOFF_WSGTEL_KeyInfo	(SLIM_TKOFF_BASE_WSGTEL0 + 110)
#define SLIM_TKNAM_WSGTEL_KeyInfo	(SLIM_TKNAM_BASE_WSGTEL0 + 110)
#define SLIM_TKLEN_WSGTEL_KeyInfo	(7)
#define SLIM_TOKEN_WSGTEL_KeyInfo	(WidgetSignatureXMLElementInfo_GetItem(SLIM_TKID_WSGTEL_KeyInfo))
#define SLIM_TKOFF_WSGTEL_X509Data	(SLIM_TKOFF_BASE_WSGTEL0 + 118)
#define SLIM_TKNAM_WSGTEL_X509Data	(SLIM_TKNAM_BASE_WSGTEL0 + 118)
#define SLIM_TKLEN_WSGTEL_X509Data	(8)
#define SLIM_TOKEN_WSGTEL_X509Data	(WidgetSignatureXMLElementInfo_GetItem(SLIM_TKID_WSGTEL_X509Data))
#define SLIM_TKOFF_WSGTEL_X509Certificate	(SLIM_TKOFF_BASE_WSGTEL0 + 127)
#define SLIM_TKNAM_WSGTEL_X509Certificate	(SLIM_TKNAM_BASE_WSGTEL0 + 127)
#define SLIM_TKLEN_WSGTEL_X509Certificate	(15)
#define SLIM_TOKEN_WSGTEL_X509Certificate	(WidgetSignatureXMLElementInfo_GetItem(SLIM_TKID_WSGTEL_X509Certificate))
#define SLIM_TKOFF_BASE_WSGTEL1	(SLIM_TKOFF_BASE_WSGTEL0 + 143)
#define SLIM_TKNAM_BASE_WSGTEL1	(SLIM_TKNAM_BASE_WSGTEL0 + SLIM_TKOFF_BASE_WSGTEL1)
#define SLIM_TKLEN_TOTAL_WSGTEL	SLIM_TKOFF_BASE_WSGTEL1

extern SLIM_ROM slim_char cSlim_TokenName_WSGTEL[SLIM_TKLEN_TOTAL_WSGTEL];

extern SLIM_ROM TWidgetSignatureXMLElementInfo cSlim_Token_WSGTEL[SLIM_TOKEN_WSGTEL_TOKENS];
#define WidgetSignatureXMLElementInfo_GetItem(id)		((TWidgetSignatureXMLElementInfo *)&cSlim_Token_WSGTEL[(id)])
#define WidgetSignatureXMLElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_WSGTEL + ((TToken *)&cSlim_Token_WSGTEL[(id)])->fOffset)
#define WidgetSignatureXMLElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_WSGTEL[(id)])->fLength)

TWidgetSignatureXMLElementInfo *WidgetSignatureXMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
