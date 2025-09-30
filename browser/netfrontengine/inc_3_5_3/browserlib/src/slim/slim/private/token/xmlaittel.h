/*
	xmlaittel.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_XMLAITTEL_H
#define SLIM_TOKEN_XMLAITTEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/token/xmlaittelid.h>

SLIM_BEGIN_C_LINKAGE

struct TAITXMLElementInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TAITXMLElementInfo_ TAITXMLElementInfo;

#define SLIM_TKOFF_BASE_XMLAITTEL0	(0)
#define SLIM_TKNAM_BASE_XMLAITTEL0	((slim_char *)cSlim_TokenName_XMLAITTEL)
#define SLIM_TKOFF_XMLAITTEL_appName	(SLIM_TKOFF_BASE_XMLAITTEL0 + 0)
#define SLIM_TKNAM_XMLAITTEL_appName	(SLIM_TKNAM_BASE_XMLAITTEL0 + 0)
#define SLIM_TKLEN_XMLAITTEL_appName	(7)
#define SLIM_TOKEN_XMLAITTEL_appName	(AITXMLElementInfo_GetItem(SLIM_TKID_XMLAITTEL_appName))
#define SLIM_TKOFF_XMLAITTEL_application	(SLIM_TKOFF_BASE_XMLAITTEL0 + 8)
#define SLIM_TKNAM_XMLAITTEL_application	(SLIM_TKNAM_BASE_XMLAITTEL0 + 8)
#define SLIM_TKLEN_XMLAITTEL_application	(11)
#define SLIM_TOKEN_XMLAITTEL_application	(AITXMLElementInfo_GetItem(SLIM_TKID_XMLAITTEL_application))
#define SLIM_TKOFF_XMLAITTEL_applicationBoundary	(SLIM_TKOFF_BASE_XMLAITTEL0 + 20)
#define SLIM_TKNAM_XMLAITTEL_applicationBoundary	(SLIM_TKNAM_BASE_XMLAITTEL0 + 20)
#define SLIM_TKLEN_XMLAITTEL_applicationBoundary	(19)
#define SLIM_TOKEN_XMLAITTEL_applicationBoundary	(AITXMLElementInfo_GetItem(SLIM_TKID_XMLAITTEL_applicationBoundary))
#define SLIM_TKOFF_XMLAITTEL_applicationDescriptor	(SLIM_TKOFF_BASE_XMLAITTEL0 + 40)
#define SLIM_TKNAM_XMLAITTEL_applicationDescriptor	(SLIM_TKNAM_BASE_XMLAITTEL0 + 40)
#define SLIM_TKLEN_XMLAITTEL_applicationDescriptor	(21)
#define SLIM_TOKEN_XMLAITTEL_applicationDescriptor	(AITXMLElementInfo_GetItem(SLIM_TKID_XMLAITTEL_applicationDescriptor))
#define SLIM_TKOFF_XMLAITTEL_applicationIdentifier	(SLIM_TKOFF_BASE_XMLAITTEL0 + 62)
#define SLIM_TKNAM_XMLAITTEL_applicationIdentifier	(SLIM_TKNAM_BASE_XMLAITTEL0 + 62)
#define SLIM_TKLEN_XMLAITTEL_applicationIdentifier	(21)
#define SLIM_TOKEN_XMLAITTEL_applicationIdentifier	(AITXMLElementInfo_GetItem(SLIM_TKID_XMLAITTEL_applicationIdentifier))
#define SLIM_TKOFF_XMLAITTEL_applicationList	(SLIM_TKOFF_BASE_XMLAITTEL0 + 84)
#define SLIM_TKNAM_XMLAITTEL_applicationList	(SLIM_TKNAM_BASE_XMLAITTEL0 + 84)
#define SLIM_TKLEN_XMLAITTEL_applicationList	(15)
#define SLIM_TOKEN_XMLAITTEL_applicationList	(AITXMLElementInfo_GetItem(SLIM_TKID_XMLAITTEL_applicationList))
#define SLIM_TKOFF_XMLAITTEL_applicationLocation	(SLIM_TKOFF_BASE_XMLAITTEL0 + 100)
#define SLIM_TKNAM_XMLAITTEL_applicationLocation	(SLIM_TKNAM_BASE_XMLAITTEL0 + 100)
#define SLIM_TKLEN_XMLAITTEL_applicationLocation	(19)
#define SLIM_TOKEN_XMLAITTEL_applicationLocation	(AITXMLElementInfo_GetItem(SLIM_TKID_XMLAITTEL_applicationLocation))
#define SLIM_TKOFF_XMLAITTEL_applicationSpecificDescriptor	(SLIM_TKOFF_BASE_XMLAITTEL0 + 120)
#define SLIM_TKNAM_XMLAITTEL_applicationSpecificDescriptor	(SLIM_TKNAM_BASE_XMLAITTEL0 + 120)
#define SLIM_TKLEN_XMLAITTEL_applicationSpecificDescriptor	(29)
#define SLIM_TOKEN_XMLAITTEL_applicationSpecificDescriptor	(AITXMLElementInfo_GetItem(SLIM_TKID_XMLAITTEL_applicationSpecificDescriptor))
#define SLIM_TKOFF_XMLAITTEL_applicationTransport	(SLIM_TKOFF_BASE_XMLAITTEL0 + 150)
#define SLIM_TKNAM_XMLAITTEL_applicationTransport	(SLIM_TKNAM_BASE_XMLAITTEL0 + 150)
#define SLIM_TKLEN_XMLAITTEL_applicationTransport	(20)
#define SLIM_TOKEN_XMLAITTEL_applicationTransport	(AITXMLElementInfo_GetItem(SLIM_TKID_XMLAITTEL_applicationTransport))
#define SLIM_TKOFF_XMLAITTEL_applicationUsageDescriptor	(SLIM_TKOFF_BASE_XMLAITTEL0 + 171)
#define SLIM_TKNAM_XMLAITTEL_applicationUsageDescriptor	(SLIM_TKNAM_BASE_XMLAITTEL0 + 171)
#define SLIM_TKLEN_XMLAITTEL_applicationUsageDescriptor	(26)
#define SLIM_TOKEN_XMLAITTEL_applicationUsageDescriptor	(AITXMLElementInfo_GetItem(SLIM_TKID_XMLAITTEL_applicationUsageDescriptor))
#define SLIM_TKOFF_BASE_XMLAITTEL1	(SLIM_TKOFF_BASE_XMLAITTEL0 + 198)
#define SLIM_TKNAM_BASE_XMLAITTEL1	(SLIM_TKNAM_BASE_XMLAITTEL0 + SLIM_TKOFF_BASE_XMLAITTEL1)
#define SLIM_TKLEN_TOTAL_XMLAITTEL	SLIM_TKOFF_BASE_XMLAITTEL1

extern SLIM_ROM slim_char cSlim_TokenName_XMLAITTEL[SLIM_TKLEN_TOTAL_XMLAITTEL];

extern SLIM_ROM TAITXMLElementInfo cSlim_Token_XMLAITTEL[SLIM_TOKEN_XMLAITTEL_TOKENS];
#define AITXMLElementInfo_GetItem(id)		((TAITXMLElementInfo *)&cSlim_Token_XMLAITTEL[(id)])
#define AITXMLElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_XMLAITTEL + ((TToken *)&cSlim_Token_XMLAITTEL[(id)])->fOffset)
#define AITXMLElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_XMLAITTEL[(id)])->fLength)

TAITXMLElementInfo *AITXMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
