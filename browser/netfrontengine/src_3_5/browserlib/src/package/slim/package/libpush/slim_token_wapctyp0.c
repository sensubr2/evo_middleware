/*
	slim_token_wapctyp0.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/package/push/wapctyp.h>

#include <slim/package/push/libpush.h>
#include <slim/private/package/push/libpush.h>

SLIM_ROM slim_char cSlim_TokenName_WAPCTYP[] = {
	116,101,120,116, 47,118,110,100, 46,119, 97,112, 46,115,105,  0,
	116,101,120,116, 47,118,110,100, 46,119, 97,112, 46,115,108,  0,
	 97,112,112,108,105, 99, 97,116,105,111,110, 47,118,110,100, 46,
	119, 97,112, 46,115,105, 99,  0, 97,112,112,108,105, 99, 97,116,
	105,111,110, 47,118,110,100, 46,119, 97,112, 46,115,108, 99,  0,
	116,101,120,116, 47,104,116,109,108,  0,116,101,120,116, 47,112,
	108, 97,105,110,  0,116,101,120,116, 47, 99,115,115,  0,105,109,
	 97,103,101, 47,103,105,102,  0,105,109, 97,103,101, 47,106,112,
	101,103,  0,105,109, 97,103,101, 47,112,110,103,  0,105,109, 97,
	103,101, 47,118,110,100, 46,119, 97,112, 46,119, 98,109,112,  0,
	105,109, 97,103,101, 47, 98,109,112,  0,109,117,108,116,105,112,
	 97,114,116, 47,114,101,108, 97,116,101,100,  0,
};

SLIM_ROM TWAPContentTypeInfo cSlim_Token_WAPCTYP[] = {
{ { SLIM_TKOFF_WAPCTYP_text_vnd_wap_si, 5830, SLIM_TOKEN_NONEXT, SLIM_TKID_WAPCTYP_text_vnd_wap_si, SLIM_TKLEN_WAPCTYP_text_vnd_wap_si },
	SLIM_E_WAP_CONTENT_TYPE_SI },
{ { SLIM_TKOFF_WAPCTYP_text_vnd_wap_sl, 30803, SLIM_TKID_WAPCTYP_image_png, SLIM_TKID_WAPCTYP_text_vnd_wap_sl, SLIM_TKLEN_WAPCTYP_text_vnd_wap_sl },
	SLIM_E_WAP_CONTENT_TYPE_SL },
{ { SLIM_TKOFF_WAPCTYP_application_vnd_wap_sic, 63655, SLIM_TKID_WAPCTYP_text_css, SLIM_TKID_WAPCTYP_application_vnd_wap_sic, SLIM_TKLEN_WAPCTYP_application_vnd_wap_sic },
	SLIM_E_WAP_CONTENT_TYPE_SIC },
{ { SLIM_TKOFF_WAPCTYP_application_vnd_wap_slc, 20401, SLIM_TOKEN_NONEXT, SLIM_TKID_WAPCTYP_application_vnd_wap_slc, SLIM_TKLEN_WAPCTYP_application_vnd_wap_slc },
	SLIM_E_WAP_CONTENT_TYPE_SLC },
{ { SLIM_TKOFF_WAPCTYP_text_html, 41869, SLIM_TOKEN_NONEXT, SLIM_TKID_WAPCTYP_text_html, SLIM_TKLEN_WAPCTYP_text_html },
	SLIM_E_WAP_CONTENT_TYPE_CUSTOM },
{ { SLIM_TKOFF_WAPCTYP_text_plain, 10971, SLIM_TOKEN_NONEXT, SLIM_TKID_WAPCTYP_text_plain, SLIM_TKLEN_WAPCTYP_text_plain },
	SLIM_E_WAP_CONTENT_TYPE_CUSTOM },
{ { SLIM_TKOFF_WAPCTYP_text_css, 37303, SLIM_TOKEN_NONEXT, SLIM_TKID_WAPCTYP_text_css, SLIM_TKLEN_WAPCTYP_text_css },
	SLIM_E_WAP_CONTENT_TYPE_CUSTOM },
{ { SLIM_TKOFF_WAPCTYP_image_gif, 19632, SLIM_TKID_WAPCTYP_image_jpeg, SLIM_TKID_WAPCTYP_image_gif, SLIM_TKLEN_WAPCTYP_image_gif },
	SLIM_E_WAP_CONTENT_TYPE_CUSTOM },
{ { SLIM_TKOFF_WAPCTYP_image_jpeg, 29008, SLIM_TOKEN_NONEXT, SLIM_TKID_WAPCTYP_image_jpeg, SLIM_TKLEN_WAPCTYP_image_jpeg },
	SLIM_E_WAP_CONTENT_TYPE_CUSTOM },
{ { SLIM_TKOFF_WAPCTYP_image_png, 33491, SLIM_TOKEN_NONEXT, SLIM_TKID_WAPCTYP_image_png, SLIM_TKLEN_WAPCTYP_image_png },
	SLIM_E_WAP_CONTENT_TYPE_CUSTOM },
{ { SLIM_TKOFF_WAPCTYP_image_vnd_wap_wbmp, 12713, SLIM_TOKEN_NONEXT, SLIM_TKID_WAPCTYP_image_vnd_wap_wbmp, SLIM_TKLEN_WAPCTYP_image_vnd_wap_wbmp },
	SLIM_E_WAP_CONTENT_TYPE_CUSTOM },
{ { SLIM_TKOFF_WAPCTYP_image_bmp, 57806, SLIM_TOKEN_NONEXT, SLIM_TKID_WAPCTYP_image_bmp, SLIM_TKLEN_WAPCTYP_image_bmp },
	SLIM_E_WAP_CONTENT_TYPE_CUSTOM },
{ { SLIM_TKOFF_WAPCTYP_multipart_related, 57698, SLIM_TOKEN_NONEXT, SLIM_TKID_WAPCTYP_multipart_related, SLIM_TKLEN_WAPCTYP_multipart_related },
	SLIM_E_WAP_CONTENT_TYPE_CUSTOM },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_WAPCTYP[] = {
	SLIM_TKID_WAPCTYP_image_gif,
	SLIM_TKID_WAPCTYP_application_vnd_wap_slc,
	SLIM_TKID_WAPCTYP_multipart_related,
	SLIM_TKID_WAPCTYP_text_vnd_wap_sl,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WAPCTYP_text_vnd_wap_si,
	SLIM_TKID_WAPCTYP_application_vnd_wap_sic,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WAPCTYP_image_vnd_wap_wbmp,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WAPCTYP_text_plain,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_WAPCTYP_text_html,
	SLIM_TKID_WAPCTYP_image_bmp,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_WAPCTYP = {
	sizeof(TWAPContentTypeInfo), 16, 15
};

TWAPContentTypeInfo *
WAPContentTypeInfo_FindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_FindSS((TTokenDict *)&cSlim_TokenDict_WAPCTYP,
		(slim_char *)cSlim_TokenName_WAPCTYP, (slim_byte *)cSlim_Token_WAPCTYP,
		(slim_short *)cSlim_TokenHashTable_WAPCTYP, in_s, in_slen);
}
