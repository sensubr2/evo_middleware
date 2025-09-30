/*
	xmlaittat.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_XMLAITTAT_H
#define SLIM_TOKEN_XMLAITTAT_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/token/xmlaittatid.h>

SLIM_BEGIN_C_LINKAGE

struct TAITXMLAttributeInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TAITXMLAttributeInfo_ TAITXMLAttributeInfo;

#define SLIM_TKOFF_BASE_XMLAITTAT0	(0)
#define SLIM_TKNAM_BASE_XMLAITTAT0	((slim_char *)cSlim_TokenName_XMLAITTAT)
#define SLIM_TKOFF_XMLAITTAT_Algorithm	(SLIM_TKOFF_BASE_XMLAITTAT0 + 0)
#define SLIM_TKNAM_XMLAITTAT_Algorithm	(SLIM_TKNAM_BASE_XMLAITTAT0 + 0)
#define SLIM_TKLEN_XMLAITTAT_Algorithm	(9)
#define SLIM_TOKEN_XMLAITTAT_Algorithm	(AITXMLAttributeInfo_GetItem(SLIM_TKID_XMLAITTAT_Algorithm))
#define SLIM_TKOFF_XMLAITTAT_URI	(SLIM_TKOFF_BASE_XMLAITTAT0 + 10)
#define SLIM_TKNAM_XMLAITTAT_URI	(SLIM_TKNAM_BASE_XMLAITTAT0 + 10)
#define SLIM_TKLEN_XMLAITTAT_URI	(3)
#define SLIM_TOKEN_XMLAITTAT_URI	(AITXMLAttributeInfo_GetItem(SLIM_TKID_XMLAITTAT_URI))
#define SLIM_TKOFF_BASE_XMLAITTAT1	(SLIM_TKOFF_BASE_XMLAITTAT0 + 14)
#define SLIM_TKNAM_BASE_XMLAITTAT1	(SLIM_TKNAM_BASE_XMLAITTAT0 + SLIM_TKOFF_BASE_XMLAITTAT1)
#define SLIM_TKLEN_TOTAL_XMLAITTAT	SLIM_TKOFF_BASE_XMLAITTAT1

extern SLIM_ROM slim_char cSlim_TokenName_XMLAITTAT[SLIM_TKLEN_TOTAL_XMLAITTAT];

extern SLIM_ROM TAITXMLAttributeInfo cSlim_Token_XMLAITTAT[SLIM_TOKEN_XMLAITTAT_TOKENS];
#define AITXMLAttributeInfo_GetItem(id)		((TAITXMLAttributeInfo *)&cSlim_Token_XMLAITTAT[(id)])
#define AITXMLAttributeInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_XMLAITTAT + ((TToken *)&cSlim_Token_XMLAITTAT[(id)])->fOffset)
#define AITXMLAttributeInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_XMLAITTAT[(id)])->fLength)

TAITXMLAttributeInfo *AITXMLAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
