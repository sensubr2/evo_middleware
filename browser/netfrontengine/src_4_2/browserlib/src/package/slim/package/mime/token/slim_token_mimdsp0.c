/*
	slim_token_mimdsp0.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/package/mime/mimdsp.h>

SLIM_ROM slim_char cSlim_TokenName_MIMDSP[] = {
	 97,116,116, 97, 99,104,109,101,110,116,  0,105,110,108,105,110,
	101,  0,
};

SLIM_ROM TMIMEDisposition cSlim_Token_MIMDSP[] = {
{ { SLIM_TKOFF_MIMDSP_attachment, 50334, SLIM_TKID_MIMDSP_inline, SLIM_TKID_MIMDSP_attachment, SLIM_TKLEN_MIMDSP_attachment } },
{ { SLIM_TKOFF_MIMDSP_inline, 36382, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMDSP_inline, SLIM_TKLEN_MIMDSP_inline } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_MIMDSP[] = {
	SLIM_TKID_MIMDSP_attachment,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_MIMDSP = {
	sizeof(TMIMEDisposition), 2, 1
};

TMIMEDisposition *
MIMEDisposition_FindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_FindSS((TTokenDict *)&cSlim_TokenDict_MIMDSP,
		(slim_char *)cSlim_TokenName_MIMDSP, (slim_byte *)cSlim_Token_MIMDSP,
		(slim_short *)cSlim_TokenHashTable_MIMDSP, in_s, in_slen);
}
