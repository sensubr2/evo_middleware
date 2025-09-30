/*
	ceadom.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_CEADOM_H
#define SLIM_TOKEN_CEADOM_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/token/ceadomid.h>

SLIM_BEGIN_C_LINKAGE

struct TCEADOMInfo_ {
	TToken fBase; /* must be first */
	slim_int fType;
};
typedef struct TCEADOMInfo_ TCEADOMInfo;

enum {
	CEA_DOM_TYPE_METHOD,
	CEA_DOM_TYPE_PROP,
	CEA_DOM_TYPES
};

#define SLIM_TKOFF_BASE_CEADOM0	(0)
#define SLIM_TKNAM_BASE_CEADOM0	((slim_char *)cSlim_TokenName_CEADOM)
#define SLIM_TKOFF_CEADOM_openURL	(SLIM_TKOFF_BASE_CEADOM0 + 0)
#define SLIM_TKNAM_CEADOM_openURL	(SLIM_TKNAM_BASE_CEADOM0 + 0)
#define SLIM_TKLEN_CEADOM_openURL	(7)
#define SLIM_TOKEN_CEADOM_openURL	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_openURL))
#define SLIM_TKOFF_CEADOM_reload	(SLIM_TKOFF_BASE_CEADOM0 + 8)
#define SLIM_TKNAM_CEADOM_reload	(SLIM_TKNAM_BASE_CEADOM0 + 8)
#define SLIM_TKLEN_CEADOM_reload	(6)
#define SLIM_TOKEN_CEADOM_reload	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_reload))
#define SLIM_TKOFF_CEADOM_replace	(SLIM_TKOFF_BASE_CEADOM0 + 15)
#define SLIM_TKNAM_CEADOM_replace	(SLIM_TKNAM_BASE_CEADOM0 + 15)
#define SLIM_TKLEN_CEADOM_replace	(7)
#define SLIM_TOKEN_CEADOM_replace	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_replace))
#define SLIM_TKOFF_CEADOM_requestFocus	(SLIM_TKOFF_BASE_CEADOM0 + 23)
#define SLIM_TKNAM_CEADOM_requestFocus	(SLIM_TKNAM_BASE_CEADOM0 + 23)
#define SLIM_TKLEN_CEADOM_requestFocus	(12)
#define SLIM_TOKEN_CEADOM_requestFocus	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_requestFocus))
#define SLIM_TKOFF_CEADOM_setTimer	(SLIM_TKOFF_BASE_CEADOM0 + 36)
#define SLIM_TKNAM_CEADOM_setTimer	(SLIM_TKNAM_BASE_CEADOM0 + 36)
#define SLIM_TKLEN_CEADOM_setTimer	(8)
#define SLIM_TOKEN_CEADOM_setTimer	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_setTimer))
#define SLIM_TKOFF_CEADOM_clearTimer	(SLIM_TKOFF_BASE_CEADOM0 + 45)
#define SLIM_TKNAM_CEADOM_clearTimer	(SLIM_TKNAM_BASE_CEADOM0 + 45)
#define SLIM_TKLEN_CEADOM_clearTimer	(10)
#define SLIM_TOKEN_CEADOM_clearTimer	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_clearTimer))
#define SLIM_TKOFF_CEADOM_subscribeToNotifications	(SLIM_TKOFF_BASE_CEADOM0 + 56)
#define SLIM_TKNAM_CEADOM_subscribeToNotifications	(SLIM_TKNAM_BASE_CEADOM0 + 56)
#define SLIM_TKLEN_CEADOM_subscribeToNotifications	(24)
#define SLIM_TOKEN_CEADOM_subscribeToNotifications	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_subscribeToNotifications))
#define SLIM_TKOFF_CEADOM_version	(SLIM_TKOFF_BASE_CEADOM0 + 81)
#define SLIM_TKNAM_CEADOM_version	(SLIM_TKNAM_BASE_CEADOM0 + 81)
#define SLIM_TKLEN_CEADOM_version	(7)
#define SLIM_TOKEN_CEADOM_version	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_version))
#define SLIM_TKOFF_CEADOM_subversionNr	(SLIM_TKOFF_BASE_CEADOM0 + 89)
#define SLIM_TKNAM_CEADOM_subversionNr	(SLIM_TKNAM_BASE_CEADOM0 + 89)
#define SLIM_TKLEN_CEADOM_subversionNr	(12)
#define SLIM_TOKEN_CEADOM_subversionNr	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_subversionNr))
#define SLIM_TKOFF_CEADOM_maxHeight	(SLIM_TKOFF_BASE_CEADOM0 + 102)
#define SLIM_TKNAM_CEADOM_maxHeight	(SLIM_TKNAM_BASE_CEADOM0 + 102)
#define SLIM_TKLEN_CEADOM_maxHeight	(9)
#define SLIM_TOKEN_CEADOM_maxHeight	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_maxHeight))
#define SLIM_TKOFF_CEADOM_maxWidth	(SLIM_TKOFF_BASE_CEADOM0 + 112)
#define SLIM_TKNAM_CEADOM_maxWidth	(SLIM_TKNAM_BASE_CEADOM0 + 112)
#define SLIM_TKLEN_CEADOM_maxWidth	(8)
#define SLIM_TOKEN_CEADOM_maxWidth	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_maxWidth))
#define SLIM_TKOFF_CEADOM_topmost	(SLIM_TKOFF_BASE_CEADOM0 + 121)
#define SLIM_TKNAM_CEADOM_topmost	(SLIM_TKNAM_BASE_CEADOM0 + 121)
#define SLIM_TKLEN_CEADOM_topmost	(7)
#define SLIM_TOKEN_CEADOM_topmost	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_topmost))
#define SLIM_TKOFF_CEADOM_height	(SLIM_TKOFF_BASE_CEADOM0 + 129)
#define SLIM_TKNAM_CEADOM_height	(SLIM_TKNAM_BASE_CEADOM0 + 129)
#define SLIM_TKLEN_CEADOM_height	(6)
#define SLIM_TOKEN_CEADOM_height	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_height))
#define SLIM_TKOFF_CEADOM_width	(SLIM_TKOFF_BASE_CEADOM0 + 136)
#define SLIM_TKNAM_CEADOM_width	(SLIM_TKNAM_BASE_CEADOM0 + 136)
#define SLIM_TKLEN_CEADOM_width	(5)
#define SLIM_TOKEN_CEADOM_width	(CEADOMInfo_GetItem(SLIM_TKID_CEADOM_width))
#define SLIM_TKOFF_BASE_CEADOM1	(SLIM_TKOFF_BASE_CEADOM0 + 142)
#define SLIM_TKNAM_BASE_CEADOM1	(SLIM_TKNAM_BASE_CEADOM0 + SLIM_TKOFF_BASE_CEADOM1)
#define SLIM_TKLEN_TOTAL_CEADOM	SLIM_TKOFF_BASE_CEADOM1

extern SLIM_ROM slim_char cSlim_TokenName_CEADOM[SLIM_TKLEN_TOTAL_CEADOM];

extern SLIM_ROM TCEADOMInfo cSlim_Token_CEADOM[SLIM_TOKEN_CEADOM_TOKENS];
#define CEADOMInfo_GetItem(id)		((TCEADOMInfo *)&cSlim_Token_CEADOM[(id)])
#define CEADOMInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_CEADOM + ((TToken *)&cSlim_Token_CEADOM[(id)])->fOffset)
#define CEADOMInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_CEADOM[(id)])->fLength)

TCEADOMInfo *CEADOMInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
