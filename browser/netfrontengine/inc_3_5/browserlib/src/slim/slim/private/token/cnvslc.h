/*
	cnvslc.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_CNVSLC_H
#define SLIM_TOKEN_CNVSLC_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/token/cnvslcid.h>

SLIM_BEGIN_C_LINKAGE

#include <slim/libeagle.h>
 
typedef struct TCanvasLineCapInfo_ TCanvasLineCapInfo;
struct TCanvasLineCapInfo_{
				TToken   fBase;
				slim_int fLineCap;
};


#define SLIM_TKOFF_BASE_CNVSLC0	(0)
#define SLIM_TKNAM_BASE_CNVSLC0	((slim_char *)cSlim_TokenName_CNVSLC)
#define SLIM_TKOFF_CNVSLC_butt	(SLIM_TKOFF_BASE_CNVSLC0 + 0)
#define SLIM_TKNAM_CNVSLC_butt	(SLIM_TKNAM_BASE_CNVSLC0 + 0)
#define SLIM_TKLEN_CNVSLC_butt	(4)
#define SLIM_TOKEN_CNVSLC_butt	(CanvasLineCapInfo_GetItem(SLIM_TKID_CNVSLC_butt))
#define SLIM_TKOFF_CNVSLC_square	(SLIM_TKOFF_BASE_CNVSLC0 + 5)
#define SLIM_TKNAM_CNVSLC_square	(SLIM_TKNAM_BASE_CNVSLC0 + 5)
#define SLIM_TKLEN_CNVSLC_square	(6)
#define SLIM_TOKEN_CNVSLC_square	(CanvasLineCapInfo_GetItem(SLIM_TKID_CNVSLC_square))
#define SLIM_TKOFF_CNVSLC_round	(SLIM_TKOFF_BASE_CNVSLC0 + 12)
#define SLIM_TKNAM_CNVSLC_round	(SLIM_TKNAM_BASE_CNVSLC0 + 12)
#define SLIM_TKLEN_CNVSLC_round	(5)
#define SLIM_TOKEN_CNVSLC_round	(CanvasLineCapInfo_GetItem(SLIM_TKID_CNVSLC_round))
#define SLIM_TKOFF_BASE_CNVSLC1	(SLIM_TKOFF_BASE_CNVSLC0 + 18)
#define SLIM_TKNAM_BASE_CNVSLC1	(SLIM_TKNAM_BASE_CNVSLC0 + SLIM_TKOFF_BASE_CNVSLC1)
#define SLIM_TKLEN_TOTAL_CNVSLC	SLIM_TKOFF_BASE_CNVSLC1

extern SLIM_ROM slim_char cSlim_TokenName_CNVSLC[SLIM_TKLEN_TOTAL_CNVSLC];

extern SLIM_ROM TCanvasLineCapInfo cSlim_Token_CNVSLC[SLIM_TOKEN_CNVSLC_TOKENS];
#define CanvasLineCapInfo_GetItem(id)		((TCanvasLineCapInfo *)&cSlim_Token_CNVSLC[(id)])
#define CanvasLineCapInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_CNVSLC + ((TToken *)&cSlim_Token_CNVSLC[(id)])->fOffset)
#define CanvasLineCapInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_CNVSLC[(id)])->fLength)

TCanvasLineCapInfo *CanvasLineCapInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
