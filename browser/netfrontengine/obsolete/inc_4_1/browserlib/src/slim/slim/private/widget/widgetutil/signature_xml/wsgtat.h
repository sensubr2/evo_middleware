/*
	wsgtat.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_WSGTAT_H
#define SLIM_TOKEN_WSGTAT_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/widget/widgetutil/signature_xml/wsgtatid.h>

SLIM_BEGIN_C_LINKAGE

struct TWidgetSignatureXMLAttributeInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TWidgetSignatureXMLAttributeInfo_ TWidgetSignatureXMLAttributeInfo;

#define SLIM_TKOFF_BASE_WSGTAT0	(0)
#define SLIM_TKNAM_BASE_WSGTAT0	((slim_char *)cSlim_TokenName_WSGTAT)
#define SLIM_TKOFF_WSGTAT_Algorithm	(SLIM_TKOFF_BASE_WSGTAT0 + 0)
#define SLIM_TKNAM_WSGTAT_Algorithm	(SLIM_TKNAM_BASE_WSGTAT0 + 0)
#define SLIM_TKLEN_WSGTAT_Algorithm	(9)
#define SLIM_TOKEN_WSGTAT_Algorithm	(WidgetSignatureXMLAttributeInfo_GetItem(SLIM_TKID_WSGTAT_Algorithm))
#define SLIM_TKOFF_WSGTAT_URI	(SLIM_TKOFF_BASE_WSGTAT0 + 10)
#define SLIM_TKNAM_WSGTAT_URI	(SLIM_TKNAM_BASE_WSGTAT0 + 10)
#define SLIM_TKLEN_WSGTAT_URI	(3)
#define SLIM_TOKEN_WSGTAT_URI	(WidgetSignatureXMLAttributeInfo_GetItem(SLIM_TKID_WSGTAT_URI))
#define SLIM_TKOFF_BASE_WSGTAT1	(SLIM_TKOFF_BASE_WSGTAT0 + 14)
#define SLIM_TKNAM_BASE_WSGTAT1	(SLIM_TKNAM_BASE_WSGTAT0 + SLIM_TKOFF_BASE_WSGTAT1)
#define SLIM_TKLEN_TOTAL_WSGTAT	SLIM_TKOFF_BASE_WSGTAT1

extern SLIM_ROM slim_char cSlim_TokenName_WSGTAT[SLIM_TKLEN_TOTAL_WSGTAT];

extern SLIM_ROM TWidgetSignatureXMLAttributeInfo cSlim_Token_WSGTAT[SLIM_TOKEN_WSGTAT_TOKENS];
#define WidgetSignatureXMLAttributeInfo_GetItem(id)		((TWidgetSignatureXMLAttributeInfo *)&cSlim_Token_WSGTAT[(id)])
#define WidgetSignatureXMLAttributeInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_WSGTAT + ((TToken *)&cSlim_Token_WSGTAT[(id)])->fOffset)
#define WidgetSignatureXMLAttributeInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_WSGTAT[(id)])->fLength)

TWidgetSignatureXMLAttributeInfo *WidgetSignatureXMLAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
