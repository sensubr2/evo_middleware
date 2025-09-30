/*
	mimdsp.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_MIMDSP_H
#define SLIM_TOKEN_MIMDSP_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/package/mime/mimdspid.h>

SLIM_BEGIN_C_LINKAGE

struct TMIMEDisposition_ {
    TToken fBase;   /* must be the first field */
};
typedef struct TMIMEDisposition_ TMIMEDisposition;

#define SLIM_TKOFF_BASE_MIMDSP0	(0)
#define SLIM_TKNAM_BASE_MIMDSP0	((slim_char *)cSlim_TokenName_MIMDSP)
#define SLIM_TKOFF_MIMDSP_attachment	(SLIM_TKOFF_BASE_MIMDSP0 + 0)
#define SLIM_TKNAM_MIMDSP_attachment	(SLIM_TKNAM_BASE_MIMDSP0 + 0)
#define SLIM_TKLEN_MIMDSP_attachment	(10)
#define SLIM_TOKEN_MIMDSP_attachment	(MIMEDisposition_GetItem(SLIM_TKID_MIMDSP_attachment))
#define SLIM_TKOFF_MIMDSP_inline	(SLIM_TKOFF_BASE_MIMDSP0 + 11)
#define SLIM_TKNAM_MIMDSP_inline	(SLIM_TKNAM_BASE_MIMDSP0 + 11)
#define SLIM_TKLEN_MIMDSP_inline	(6)
#define SLIM_TOKEN_MIMDSP_inline	(MIMEDisposition_GetItem(SLIM_TKID_MIMDSP_inline))
#define SLIM_TKOFF_BASE_MIMDSP1	(SLIM_TKOFF_BASE_MIMDSP0 + 18)
#define SLIM_TKNAM_BASE_MIMDSP1	(SLIM_TKNAM_BASE_MIMDSP0 + SLIM_TKOFF_BASE_MIMDSP1)
#define SLIM_TKLEN_TOTAL_MIMDSP	SLIM_TKOFF_BASE_MIMDSP1

extern SLIM_ROM slim_char cSlim_TokenName_MIMDSP[SLIM_TKLEN_TOTAL_MIMDSP];

extern SLIM_ROM TMIMEDisposition cSlim_Token_MIMDSP[SLIM_TOKEN_MIMDSP_TOKENS];
#define MIMEDisposition_GetItem(id)		((TMIMEDisposition *)&cSlim_Token_MIMDSP[(id)])
#define MIMEDisposition_GetItemName(id)	((slim_char *)cSlim_TokenName_MIMDSP + ((TToken *)&cSlim_Token_MIMDSP[(id)])->fOffset)
#define MIMEDisposition_GetItemNameLen(id)	(((TToken *)&cSlim_Token_MIMDSP[(id)])->fLength)

TMIMEDisposition *MIMEDisposition_FindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif
