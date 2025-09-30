/*
	slim_token_mimhdr0.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/package/mime/mimhdr.h>

SLIM_ROM slim_char cSlim_TokenName_MIMHDR[] = {
	 77, 73, 77, 69, 45, 86,101,114,115,105,111,110,  0, 67,111,110,
	116,101,110,116, 45, 84,121,112,101,  0, 67,111,110,116,101,110,
	116, 45, 84,114, 97,110,115,102,101,114, 45, 69,110, 99,111,100,
	105,110,103,  0, 67,111,110,116,101,110,116, 45, 76,101,110,103,
	116,104,  0, 67,111,110,116,101,110,116, 45, 76,111, 99, 97,116,
	105,111,110,  0, 67,111,110,116,101,110,116, 45, 73, 68,  0, 67,
	111,110,116,101,110,116, 45, 68,101,115, 99,114,105,112,116,105,
	111,110,  0, 67,111,110,116,101,110,116, 45, 68,105,115,112,111,
	115,105,116,105,111,110,  0, 99,104, 97,114,115,101,116,  0,116,
	121,112,101,  0,112, 97,100,100,105,110,103,  0, 98,111,117,110,
	100, 97,114,121,  0,110,117,109, 98,101,114,  0,116,111,116, 97,
	108,  0,105,100,  0, 97, 99, 99,101,115,115, 45,116,121,112,101,
	  0,101,120,112,105,114, 97,116,105,111,110,  0,115,105,122,101,
	  0,112,101,114,109,105,115,115,105,111,110,  0,110, 97,109,101,
	  0,102,105,108,101,110, 97,109,101,  0, 99,114,101, 97,116,105,
	111,110, 45,100, 97,116,101,  0,109,111,100,105,102,105, 99, 97,
	116,105,111,110, 45,100, 97,116,101,  0,114,101, 97,100, 45,100,
	 97,116,101,  0,
};

SLIM_ROM TMIMEHeaderInfo cSlim_Token_MIMHDR[] = {
{ { SLIM_TKOFF_MIMHDR_MIME_Version, 54651, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMHDR_MIME_Version, SLIM_TKLEN_MIMHDR_MIME_Version } },
{ { SLIM_TKOFF_MIMHDR_Content_Type, 52708, SLIM_TKID_MIMHDR_Content_ID, SLIM_TKID_MIMHDR_Content_Type, SLIM_TKLEN_MIMHDR_Content_Type } },
{ { SLIM_TKOFF_MIMHDR_Content_Transfer_Encoding, 5495, SLIM_TKID_MIMHDR_Content_Disposition, SLIM_TKID_MIMHDR_Content_Transfer_Encoding, SLIM_TKLEN_MIMHDR_Content_Transfer_Encoding } },
{ { SLIM_TKOFF_MIMHDR_Content_Length, 51098, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMHDR_Content_Length, SLIM_TKLEN_MIMHDR_Content_Length } },
{ { SLIM_TKOFF_MIMHDR_Content_Location, 29858, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMHDR_Content_Location, SLIM_TKLEN_MIMHDR_Content_Location } },
{ { SLIM_TKOFF_MIMHDR_Content_ID, 41892, SLIM_TKID_MIMHDR_Content_Description, SLIM_TKID_MIMHDR_Content_ID, SLIM_TKLEN_MIMHDR_Content_ID } },
{ { SLIM_TKOFF_MIMHDR_Content_Description, 14836, SLIM_TKID_MIMHDR_filename, SLIM_TKID_MIMHDR_Content_Description, SLIM_TKLEN_MIMHDR_Content_Description } },
{ { SLIM_TKOFF_MIMHDR_Content_Disposition, 8903, SLIM_TKID_MIMHDR_type, SLIM_TKID_MIMHDR_Content_Disposition, SLIM_TKLEN_MIMHDR_Content_Disposition } },
{ { SLIM_TKOFF_MIMHDR_charset, 43608, SLIM_TKID_MIMHDR_boundary, SLIM_TKID_MIMHDR_charset, SLIM_TKLEN_MIMHDR_charset } },
{ { SLIM_TKOFF_MIMHDR_type, 54743, SLIM_TKID_MIMHDR_id, SLIM_TKID_MIMHDR_type, SLIM_TKLEN_MIMHDR_type } },
{ { SLIM_TKOFF_MIMHDR_padding, 24293, SLIM_TKID_MIMHDR_permission, SLIM_TKID_MIMHDR_padding, SLIM_TKLEN_MIMHDR_padding } },
{ { SLIM_TKOFF_MIMHDR_boundary, 61144, SLIM_TKID_MIMHDR_creation_date, SLIM_TKID_MIMHDR_boundary, SLIM_TKLEN_MIMHDR_boundary } },
{ { SLIM_TKOFF_MIMHDR_number, 46109, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMHDR_number, SLIM_TKLEN_MIMHDR_number } },
{ { SLIM_TKOFF_MIMHDR_total, 18784, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMHDR_total, SLIM_TKLEN_MIMHDR_total } },
{ { SLIM_TKOFF_MIMHDR_id, 45575, SLIM_TKID_MIMHDR_modification_date, SLIM_TKID_MIMHDR_id, SLIM_TKLEN_MIMHDR_id } },
{ { SLIM_TKOFF_MIMHDR_access_type, 78, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMHDR_access_type, SLIM_TKLEN_MIMHDR_access_type } },
{ { SLIM_TKOFF_MIMHDR_expiration, 11731, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMHDR_expiration, SLIM_TKLEN_MIMHDR_expiration } },
{ { SLIM_TKOFF_MIMHDR_size, 40369, SLIM_TKID_MIMHDR_name, SLIM_TKID_MIMHDR_size, SLIM_TKLEN_MIMHDR_size } },
{ { SLIM_TKOFF_MIMHDR_permission, 3477, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMHDR_permission, SLIM_TKLEN_MIMHDR_permission } },
{ { SLIM_TKOFF_MIMHDR_name, 26321, SLIM_TKID_MIMHDR_read_date, SLIM_TKID_MIMHDR_name, SLIM_TKLEN_MIMHDR_name } },
{ { SLIM_TKOFF_MIMHDR_filename, 46020, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMHDR_filename, SLIM_TKLEN_MIMHDR_filename } },
{ { SLIM_TKOFF_MIMHDR_creation_date, 32104, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMHDR_creation_date, SLIM_TKLEN_MIMHDR_creation_date } },
{ { SLIM_TKOFF_MIMHDR_modification_date, 37975, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMHDR_modification_date, SLIM_TKLEN_MIMHDR_modification_date } },
{ { SLIM_TKOFF_MIMHDR_read_date, 33521, SLIM_TOKEN_NONEXT, SLIM_TKID_MIMHDR_read_date, SLIM_TKLEN_MIMHDR_read_date } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_MIMHDR[] = {
	SLIM_TKID_MIMHDR_total,
	SLIM_TKID_MIMHDR_size,
	SLIM_TKID_MIMHDR_Content_Location,
	SLIM_TKID_MIMHDR_expiration,
	SLIM_TKID_MIMHDR_Content_Type,
	SLIM_TKID_MIMHDR_padding,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_MIMHDR_Content_Transfer_Encoding,
	SLIM_TKID_MIMHDR_charset,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_MIMHDR_Content_Length,
	SLIM_TKID_MIMHDR_MIME_Version,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_MIMHDR_number,
	SLIM_TKID_MIMHDR_access_type,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_MIMHDR = {
	sizeof(TMIMEHeaderInfo), 16, 15
};

TMIMEHeaderInfo *
MIMEHeaderInfo_FindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_FindSS((TTokenDict *)&cSlim_TokenDict_MIMHDR,
		(slim_char *)cSlim_TokenName_MIMHDR, (slim_byte *)cSlim_Token_MIMHDR,
		(slim_short *)cSlim_TokenHashTable_MIMHDR, in_s, in_slen);
}
