/*
	slim_token_mimenc0.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/package/mime/mimenc.h>

SLIM_ROM slim_char cSlim_TokenName_MIMENC[] = {
	 55, 98,105,116,  0, 56, 98,105,116,  0, 98,105,110, 97,114,121,
	  0,113,117,111,116,101,100, 45,112,114,105,110,116, 97, 98,108,
	101,  0, 98, 97,115,101, 54, 52,  0,
};

SLIM_ROM TMIMEEncoding cSlim_Token_MIMENC[] = {
{ { SLIM_TKOFF_MIMENC_7bit, 51220, SLIM_TKID_MIMENC_base64, SLIM_TKID_MIMENC_7bit, SLIM_TKLEN_MIMENC_7bit } },
{ { SLIM_TKOFF_MIMENC_8bit, 42886, SLIM_TKID_MIMENC_quoted_printable, SLIM_TKID_MIMENC_8bit, SLIM_TKLEN_MIMENC_8bit } },
{ { SLIM_TKOFF_MIMENC_binary, 56481, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMENC_binary, SLIM_TKLEN_MIMENC_binary } },
{ { SLIM_TKOFF_MIMENC_quoted_printable, 57494, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMENC_quoted_printable, SLIM_TKLEN_MIMENC_quoted_printable } },
{ { SLIM_TKOFF_MIMENC_base64, 19416, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMENC_base64, SLIM_TKLEN_MIMENC_base64 } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_MIMENC[] = {
	SLIM_TKID_MIMENC_7bit,
	SLIM_TKID_MIMENC_binary,
	SLIM_TKID_MIMENC_8bit,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_MIMENC = {
	sizeof(TMIMEEncoding), 4, 3
};

TMIMEEncoding *
MIMEEncoding_FindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_FindSS((TTokenDict *)&cSlim_TokenDict_MIMENC,
		(slim_char *)cSlim_TokenName_MIMENC, (slim_byte *)cSlim_Token_MIMENC,
		(slim_short *)cSlim_TokenHashTable_MIMENC, in_s, in_slen);
}
