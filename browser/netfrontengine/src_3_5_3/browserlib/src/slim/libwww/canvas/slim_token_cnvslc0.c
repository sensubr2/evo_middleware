/*
	slim_token_cnvslc0.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/token/cnvslc.h>

SLIM_ROM slim_char cSlim_TokenName_CNVSLC[] = {
	 98,117,116,116,  0,115,113,117, 97,114,101,  0,114,111,117,110,
	100,  0,
};

SLIM_ROM TCanvasLineCapInfo cSlim_Token_CNVSLC[] = {
{ { SLIM_TKOFF_CNVSLC_butt, 40036, SLIM_TKID_CNVSLC_square, SLIM_TKID_CNVSLC_butt, SLIM_TKLEN_CNVSLC_butt },
	SLIM_EAGLE_STROKE_CAP_BUTT
 },
{ { SLIM_TKOFF_CNVSLC_square, 20892, SLIM_TOKEN_NONEXT, SLIM_TKID_CNVSLC_square, SLIM_TKLEN_CNVSLC_square },
	SLIM_EAGLE_STROKE_CAP_SQUARE
 },
{ { SLIM_TKOFF_CNVSLC_round, 5659, SLIM_TOKEN_NONEXT, SLIM_TKID_CNVSLC_round, SLIM_TKLEN_CNVSLC_round },
	SLIM_EAGLE_STROKE_CAP_ROUND
 },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_CNVSLC[] = {
	SLIM_TKID_CNVSLC_butt,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_CNVSLC_round,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_CNVSLC = {
	sizeof(TCanvasLineCapInfo), 4, 3
};

TCanvasLineCapInfo *
CanvasLineCapInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_CNVSLC,
		(slim_char *)cSlim_TokenName_CNVSLC, (slim_byte *)cSlim_Token_CNVSLC,
		(slim_short *)cSlim_TokenHashTable_CNVSLC, in_s, in_slen);
}
