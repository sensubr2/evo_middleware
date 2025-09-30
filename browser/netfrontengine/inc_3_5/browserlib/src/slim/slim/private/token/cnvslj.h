/*
	cnvslj.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_CNVSLJ_H
#define SLIM_TOKEN_CNVSLJ_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/token/cnvsljid.h>

SLIM_BEGIN_C_LINKAGE

#include <slim/libeagle.h>
 
typedef struct TCanvasLineJoinInfo_ TCanvasLineJoinInfo;
struct TCanvasLineJoinInfo_{
				TToken   fBase;
				slim_int fLineJoin;
};


#define SLIM_TKOFF_BASE_CNVSLJ0	(0)
#define SLIM_TKNAM_BASE_CNVSLJ0	((slim_char *)cSlim_TokenName_CNVSLJ)
#define SLIM_TKOFF_CNVSLJ_miter	(SLIM_TKOFF_BASE_CNVSLJ0 + 0)
#define SLIM_TKNAM_CNVSLJ_miter	(SLIM_TKNAM_BASE_CNVSLJ0 + 0)
#define SLIM_TKLEN_CNVSLJ_miter	(5)
#define SLIM_TOKEN_CNVSLJ_miter	(CanvasLineJoinInfo_GetItem(SLIM_TKID_CNVSLJ_miter))
#define SLIM_TKOFF_CNVSLJ_bevel	(SLIM_TKOFF_BASE_CNVSLJ0 + 6)
#define SLIM_TKNAM_CNVSLJ_bevel	(SLIM_TKNAM_BASE_CNVSLJ0 + 6)
#define SLIM_TKLEN_CNVSLJ_bevel	(5)
#define SLIM_TOKEN_CNVSLJ_bevel	(CanvasLineJoinInfo_GetItem(SLIM_TKID_CNVSLJ_bevel))
#define SLIM_TKOFF_CNVSLJ_round	(SLIM_TKOFF_BASE_CNVSLJ0 + 12)
#define SLIM_TKNAM_CNVSLJ_round	(SLIM_TKNAM_BASE_CNVSLJ0 + 12)
#define SLIM_TKLEN_CNVSLJ_round	(5)
#define SLIM_TOKEN_CNVSLJ_round	(CanvasLineJoinInfo_GetItem(SLIM_TKID_CNVSLJ_round))
#define SLIM_TKOFF_BASE_CNVSLJ1	(SLIM_TKOFF_BASE_CNVSLJ0 + 18)
#define SLIM_TKNAM_BASE_CNVSLJ1	(SLIM_TKNAM_BASE_CNVSLJ0 + SLIM_TKOFF_BASE_CNVSLJ1)
#define SLIM_TKLEN_TOTAL_CNVSLJ	SLIM_TKOFF_BASE_CNVSLJ1

extern SLIM_ROM slim_char cSlim_TokenName_CNVSLJ[SLIM_TKLEN_TOTAL_CNVSLJ];

extern SLIM_ROM TCanvasLineJoinInfo cSlim_Token_CNVSLJ[SLIM_TOKEN_CNVSLJ_TOKENS];
#define CanvasLineJoinInfo_GetItem(id)		((TCanvasLineJoinInfo *)&cSlim_Token_CNVSLJ[(id)])
#define CanvasLineJoinInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_CNVSLJ + ((TToken *)&cSlim_Token_CNVSLJ[(id)])->fOffset)
#define CanvasLineJoinInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_CNVSLJ[(id)])->fLength)

TCanvasLineJoinInfo *CanvasLineJoinInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
