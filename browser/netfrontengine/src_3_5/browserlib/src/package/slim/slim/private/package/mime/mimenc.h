/*
	mimenc.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_MIMENC_H
#define SLIM_TOKEN_MIMENC_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/package/mime/mimencid.h>

SLIM_BEGIN_C_LINKAGE

struct TMIMEEncoding_ {
    TToken fBase;   /* must be the first field */
};
typedef struct TMIMEEncoding_ TMIMEEncoding;

#define SLIM_TKOFF_BASE_MIMENC0	(0)
#define SLIM_TKNAM_BASE_MIMENC0	((slim_char *)cSlim_TokenName_MIMENC)
#define SLIM_TKOFF_MIMENC_7bit	(SLIM_TKOFF_BASE_MIMENC0 + 0)
#define SLIM_TKNAM_MIMENC_7bit	(SLIM_TKNAM_BASE_MIMENC0 + 0)
#define SLIM_TKLEN_MIMENC_7bit	(4)
#define SLIM_TOKEN_MIMENC_7bit	(MIMEEncoding_GetItem(SLIM_TKID_MIMENC_7bit))
#define SLIM_TKOFF_MIMENC_8bit	(SLIM_TKOFF_BASE_MIMENC0 + 5)
#define SLIM_TKNAM_MIMENC_8bit	(SLIM_TKNAM_BASE_MIMENC0 + 5)
#define SLIM_TKLEN_MIMENC_8bit	(4)
#define SLIM_TOKEN_MIMENC_8bit	(MIMEEncoding_GetItem(SLIM_TKID_MIMENC_8bit))
#define SLIM_TKOFF_MIMENC_binary	(SLIM_TKOFF_BASE_MIMENC0 + 10)
#define SLIM_TKNAM_MIMENC_binary	(SLIM_TKNAM_BASE_MIMENC0 + 10)
#define SLIM_TKLEN_MIMENC_binary	(6)
#define SLIM_TOKEN_MIMENC_binary	(MIMEEncoding_GetItem(SLIM_TKID_MIMENC_binary))
#define SLIM_TKOFF_MIMENC_quoted_printable	(SLIM_TKOFF_BASE_MIMENC0 + 17)
#define SLIM_TKNAM_MIMENC_quoted_printable	(SLIM_TKNAM_BASE_MIMENC0 + 17)
#define SLIM_TKLEN_MIMENC_quoted_printable	(16)
#define SLIM_TOKEN_MIMENC_quoted_printable	(MIMEEncoding_GetItem(SLIM_TKID_MIMENC_quoted_printable))
#define SLIM_TKOFF_MIMENC_base64	(SLIM_TKOFF_BASE_MIMENC0 + 34)
#define SLIM_TKNAM_MIMENC_base64	(SLIM_TKNAM_BASE_MIMENC0 + 34)
#define SLIM_TKLEN_MIMENC_base64	(6)
#define SLIM_TOKEN_MIMENC_base64	(MIMEEncoding_GetItem(SLIM_TKID_MIMENC_base64))
#define SLIM_TKOFF_BASE_MIMENC1	(SLIM_TKOFF_BASE_MIMENC0 + 41)
#define SLIM_TKNAM_BASE_MIMENC1	(SLIM_TKNAM_BASE_MIMENC0 + SLIM_TKOFF_BASE_MIMENC1)
#define SLIM_TKLEN_TOTAL_MIMENC	SLIM_TKOFF_BASE_MIMENC1

extern SLIM_ROM slim_char cSlim_TokenName_MIMENC[SLIM_TKLEN_TOTAL_MIMENC];

extern SLIM_ROM TMIMEEncoding cSlim_Token_MIMENC[SLIM_TOKEN_MIMENC_TOKENS];
#define MIMEEncoding_GetItem(id)		((TMIMEEncoding *)&cSlim_Token_MIMENC[(id)])
#define MIMEEncoding_GetItemName(id)	((slim_char *)cSlim_TokenName_MIMENC + ((TToken *)&cSlim_Token_MIMENC[(id)])->fOffset)
#define MIMEEncoding_GetItemNameLen(id)	(((TToken *)&cSlim_Token_MIMENC[(id)])->fLength)

TMIMEEncoding *MIMEEncoding_FindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
