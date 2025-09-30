/*
	smilkw.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_SMILKW_H
#define SLIM_TOKEN_SMILKW_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/www/ml/smil/smilkwid.h>

SLIM_BEGIN_C_LINKAGE

struct TSMILKeywordInfo_ {
	TToken fBase;
};
typedef struct TSMILKeywordInfo_ TSMILKeywordInfo;

#define SLIM_TKOFF_BASE_SMILKW0	(0)
#define SLIM_TKNAM_BASE_SMILKW0	((slim_char *)cSlim_TokenName_SMILKW)
#define SLIM_TKOFF_SMILKW_caption	(SLIM_TKOFF_BASE_SMILKW0 + 0)
#define SLIM_TKNAM_SMILKW_caption	(SLIM_TKNAM_BASE_SMILKW0 + 0)
#define SLIM_TKLEN_SMILKW_caption	(7)
#define SLIM_TOKEN_SMILKW_caption	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_caption))
#define SLIM_TKOFF_SMILKW_circle	(SLIM_TKOFF_BASE_SMILKW0 + 8)
#define SLIM_TKNAM_SMILKW_circle	(SLIM_TKNAM_BASE_SMILKW0 + 8)
#define SLIM_TKLEN_SMILKW_circle	(6)
#define SLIM_TOKEN_SMILKW_circle	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_circle))
#define SLIM_TKOFF_SMILKW_default	(SLIM_TKOFF_BASE_SMILKW0 + 15)
#define SLIM_TKNAM_SMILKW_default	(SLIM_TKNAM_BASE_SMILKW0 + 15)
#define SLIM_TKLEN_SMILKW_default	(7)
#define SLIM_TOKEN_SMILKW_default	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_default))
#define SLIM_TKOFF_SMILKW_false	(SLIM_TKOFF_BASE_SMILKW0 + 23)
#define SLIM_TKNAM_SMILKW_false	(SLIM_TKNAM_BASE_SMILKW0 + 23)
#define SLIM_TKLEN_SMILKW_false	(5)
#define SLIM_TOKEN_SMILKW_false	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_false))
#define SLIM_TKOFF_SMILKW_off	(SLIM_TKOFF_BASE_SMILKW0 + 29)
#define SLIM_TKNAM_SMILKW_off	(SLIM_TKNAM_BASE_SMILKW0 + 29)
#define SLIM_TKLEN_SMILKW_off	(3)
#define SLIM_TOKEN_SMILKW_off	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_off))
#define SLIM_TKOFF_SMILKW_on	(SLIM_TKOFF_BASE_SMILKW0 + 33)
#define SLIM_TKNAM_SMILKW_on	(SLIM_TKNAM_BASE_SMILKW0 + 33)
#define SLIM_TKLEN_SMILKW_on	(2)
#define SLIM_TOKEN_SMILKW_on	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_on))
#define SLIM_TKOFF_SMILKW_onLoad	(SLIM_TKOFF_BASE_SMILKW0 + 36)
#define SLIM_TKNAM_SMILKW_onLoad	(SLIM_TKNAM_BASE_SMILKW0 + 36)
#define SLIM_TKLEN_SMILKW_onLoad	(6)
#define SLIM_TOKEN_SMILKW_onLoad	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_onLoad))
#define SLIM_TKOFF_SMILKW_onRequest	(SLIM_TKOFF_BASE_SMILKW0 + 43)
#define SLIM_TKNAM_SMILKW_onRequest	(SLIM_TKNAM_BASE_SMILKW0 + 43)
#define SLIM_TKLEN_SMILKW_onRequest	(9)
#define SLIM_TOKEN_SMILKW_onRequest	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_onRequest))
#define SLIM_TKOFF_SMILKW_overdub	(SLIM_TKOFF_BASE_SMILKW0 + 53)
#define SLIM_TKNAM_SMILKW_overdub	(SLIM_TKNAM_BASE_SMILKW0 + 53)
#define SLIM_TKLEN_SMILKW_overdub	(7)
#define SLIM_TOKEN_SMILKW_overdub	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_overdub))
#define SLIM_TKOFF_SMILKW_poly	(SLIM_TKOFF_BASE_SMILKW0 + 61)
#define SLIM_TKNAM_SMILKW_poly	(SLIM_TKNAM_BASE_SMILKW0 + 61)
#define SLIM_TKLEN_SMILKW_poly	(4)
#define SLIM_TOKEN_SMILKW_poly	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_poly))
#define SLIM_TKOFF_SMILKW_rect	(SLIM_TKOFF_BASE_SMILKW0 + 66)
#define SLIM_TKNAM_SMILKW_rect	(SLIM_TKNAM_BASE_SMILKW0 + 66)
#define SLIM_TKLEN_SMILKW_rect	(4)
#define SLIM_TOKEN_SMILKW_rect	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_rect))
#define SLIM_TKOFF_SMILKW_subtitle	(SLIM_TKOFF_BASE_SMILKW0 + 71)
#define SLIM_TKNAM_SMILKW_subtitle	(SLIM_TKNAM_BASE_SMILKW0 + 71)
#define SLIM_TKLEN_SMILKW_subtitle	(8)
#define SLIM_TOKEN_SMILKW_subtitle	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_subtitle))
#define SLIM_TKOFF_SMILKW_true	(SLIM_TKOFF_BASE_SMILKW0 + 80)
#define SLIM_TKNAM_SMILKW_true	(SLIM_TKNAM_BASE_SMILKW0 + 80)
#define SLIM_TKLEN_SMILKW_true	(4)
#define SLIM_TOKEN_SMILKW_true	(SMILKeywordInfo_GetItem(SLIM_TKID_SMILKW_true))
#define SLIM_TKOFF_BASE_SMILKW1	(SLIM_TKOFF_BASE_SMILKW0 + 85)
#define SLIM_TKNAM_BASE_SMILKW1	(SLIM_TKNAM_BASE_SMILKW0 + SLIM_TKOFF_BASE_SMILKW1)
#define SLIM_TKLEN_TOTAL_SMILKW	SLIM_TKOFF_BASE_SMILKW1

extern SLIM_ROM slim_char cSlim_TokenName_SMILKW[SLIM_TKLEN_TOTAL_SMILKW];

extern SLIM_ROM TSMILKeywordInfo cSlim_Token_SMILKW[SLIM_TOKEN_SMILKW_TOKENS];
#define SMILKeywordInfo_GetItem(id)		((TSMILKeywordInfo *)&cSlim_Token_SMILKW[(id)])
#define SMILKeywordInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_SMILKW + ((TToken *)&cSlim_Token_SMILKW[(id)])->fOffset)
#define SMILKeywordInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_SMILKW[(id)])->fLength)

TSMILKeywordInfo *SMILKeywordInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
