/*
	slim_token_cnvslj0.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/token/cnvslj.h>

SLIM_ROM slim_char cSlim_TokenName_CNVSLJ[] = {
	109,105,116,101,114,  0, 98,101,118,101,108,  0,114,111,117,110,
	100,  0,
};

SLIM_ROM TCanvasLineJoinInfo cSlim_Token_CNVSLJ[] = {
{ { SLIM_TKOFF_CNVSLJ_miter, 1483, SLIM_TKID_CNVSLJ_round, SLIM_TKID_CNVSLJ_miter, SLIM_TKLEN_CNVSLJ_miter },
	SLIM_EAGLE_STROKE_JOIN_MITER
 },
{ { SLIM_TKOFF_CNVSLJ_bevel, 38945, SLIM_TOKEN_NONEXT, SLIM_TKID_CNVSLJ_bevel, SLIM_TKLEN_CNVSLJ_bevel },
	SLIM_EAGLE_STROKE_JOIN_BEVEL
 },
{ { SLIM_TKOFF_CNVSLJ_round, 5659, SLIM_TOKEN_NONEXT, SLIM_TKID_CNVSLJ_round, SLIM_TKLEN_CNVSLJ_round },
	SLIM_EAGLE_STROKE_JOIN_ROUND
 },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_CNVSLJ[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_CNVSLJ_bevel,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_CNVSLJ_miter,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_CNVSLJ = {
	sizeof(TCanvasLineJoinInfo), 4, 3
};

TCanvasLineJoinInfo *
CanvasLineJoinInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_CNVSLJ,
		(slim_char *)cSlim_TokenName_CNVSLJ, (slim_byte *)cSlim_Token_CNVSLJ,
		(slim_short *)cSlim_TokenHashTable_CNVSLJ, in_s, in_slen);
}
