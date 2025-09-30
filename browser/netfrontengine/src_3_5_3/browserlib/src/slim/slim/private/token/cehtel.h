/*
	cehtel.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_CEHTEL_H
#define SLIM_TOKEN_CEHTEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/token/cehtelid.h>

SLIM_BEGIN_C_LINKAGE

#include <slim/www/htmltk.h>
#include <slim/private/token/htel.h>
typedef THTMLElementInfo TCEHTMLElementInfo;

#define SLIM_TKOFF_BASE_CEHTEL0	(0)
#define SLIM_TKNAM_BASE_CEHTEL0	((slim_char *)cSlim_TokenName_CEHTEL)
#define SLIM_TKOFF_CEHTEL_op	(SLIM_TKOFF_BASE_CEHTEL0 + 0)
#define SLIM_TKNAM_CEHTEL_op	(SLIM_TKNAM_BASE_CEHTEL0 + 0)
#define SLIM_TKLEN_CEHTEL_op	(2)
#define SLIM_TOKEN_CEHTEL_op	(CEHTMLElementInfo_GetItem0(SLIM_TKID_CEHTEL_op))
#define SLIM_TKOFF_BASE_CEHTEL1	(SLIM_TKOFF_BASE_CEHTEL0 + 3)
#define SLIM_TKNAM_BASE_CEHTEL1	(SLIM_TKNAM_BASE_CEHTEL0 + SLIM_TKOFF_BASE_CEHTEL1)
#define SLIM_TKLEN_TOTAL_CEHTEL	SLIM_TKOFF_BASE_CEHTEL1

extern SLIM_ROM slim_char cSlim_TokenName_CEHTEL[SLIM_TKLEN_TOTAL_CEHTEL];

extern SLIM_ROM TCEHTMLElementInfo cSlim_Token_CEHTEL[SLIM_TOKEN_CEHTEL_TOKENS];
#define CEHTMLElementInfo_GetItem0(id)		((TCEHTMLElementInfo *)&cSlim_Token_CEHTEL[(id)])
#define CEHTMLElementInfo_GetItem(id)		CEHTMLElementInfo_GetItem0((id) - SLIM_CEHTML_TKID_OFFSET)
#define CEHTMLElementInfo_GetItem0Name(id)	((slim_char *)cSlim_TokenName_CEHTEL + ((TToken *)&cSlim_Token_CEHTEL[(id)])->fOffset)
#define CEHTMLElementInfo_GetItem0NameLen(id)	(((TToken *)&cSlim_Token_CEHTEL[(id)])->fLength)
#define CEHTMLElementInfo_GetItemName(id)	CEHTMLElementInfo_GetItem0Name((id) - SLIM_CEHTML_TKID_OFFSET)
#define CEHTMLElementInfo_GetItemNameLen(id)	CEHTMLElementInfo_GetItem0NameLen((id) - SLIM_CEHTML_TKID_OFFSET)

TCEHTMLElementInfo *CEHTMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
