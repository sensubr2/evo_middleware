/*
	slim_token_dom0m0.c
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */

#include <slim/libcore.h>
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
#ifdef SLIM_CONFIG_LOOM
#include <sii/base.h>
#include <slim/private/jsglue/wchar_token.h>
#endif /* SLIM_CONFIG_LOOM */
#include <slim/private/token/dom0m.h>

#include <slim/private/www/dombind.h>
#include <slim/private/token/domc.h>
#ifdef SLIM_CONFIG_DOM
SLIM_ROM TDOM0IFInfo gSlim_DOM0IFInfo[] = {
    {-1, -1, {0x00000001}},	/* Bar */
    {-1, -1, {0x00000002}},	/* History */
    {-1, -1, {0x00000004}},	/* Location */
    {-1, -1, {0x00000008}},	/* MimeTypeArray */
    {-1, -1, {0x00000010}},	/* MimeType */
    {-1, -1, {0x00000020}},	/* PositionError */
    {-1, -1, {0x00000040}},	/* Geolocation */
    {-1, -1, {0x00000080}},	/* Navigator */
    {-1, -1, {0x00000100}},	/* NetFront */
    {-1, -1, {0x00000200}},	/* PluginArray */
    {-1, -1, {0x00000400}},	/* Plugin */
    {-1, -1, {0x00000800}},	/* Screen */
    {-1, -1, {0x00001000}},	/* WindowCollection */
    {-1, -1, {0x00002000}},	/* Crypto */
    {-1, -1, {0x00004000}},	/* External */
    {-1, -1, {0x00008000}},	/* Storage */
    {-1, -1, {0x00010000}},	/* JSdebugerConsole */
    {-1, -1, {0x00020000}},	/* Window */
    {-1, -1, {0x00040000}},	/* Event */
    {-1, -1, {0x00080000}},	/* XMLSerializer */
    {-1, -1, {0x00100000}},	/* DOMParser */
};
slim_bool TDOM0MethodAttrInfo_CheckIF(slim_int* in_flags, slim_int in_iftype)
{
   return (in_flags[in_iftype>>5] & (1 << (in_iftype & 0x1f)));
}
#endif /* SLIM_CONFIG_DOM */

#ifdef SLIM_CONFIG_DOM

#ifdef SLIM_CONFIG_LOOM
SLIM_ROM sii_wchar cSlim_TokenName_DOM0M[] = {
	 65,100,100, 70, 97,118,111,114,105,116,101,  0, 97,100,100, 69,
	118,101,110,116, 76,105,115,116,101,110,101,114,  0, 97,108,101,
	114,116,  0, 97,115,115,101,114,116,  0, 97,115,115,105,103,110,
	  0, 97,116,116, 97, 99,104, 69,118,101,110,116,  0, 98, 97, 99,
	107,  0, 98,108,117,114,  0, 99, 97,112,116,117,114,101, 69,118,
	101,110,116,115,  0, 99,108,101, 97,114,  0, 99,108,101, 97,114,
	 73,110,116,101,114,118, 97,108,  0, 99,108,101, 97,114, 84,105,
	109,101,111,117,116,  0, 99,108,101, 97,114, 84,105,109,101,114,
	  0, 99,108,101, 97,114, 87, 97,116, 99,104,  0, 99,108,111,115,
	101,  0, 99,111,110,102,105,114,109,  0, 99,111,117,110,116,  0,
	100,101, 98,117,103,  0,100,101,116, 97, 99,104, 69,118,101,110,
	116,  0,100,105,114,  0,100,105,114,120,109,108,  0,100,105,115,
	 97, 98,108,101, 69,120,116,101,114,110, 97,108, 67, 97,112,116,
	117,114,101,  0,100,105,115,112, 97,116, 99,104, 69,118,101,110,
	116,  0,101,110, 97, 98,108,101, 69,120,116,101,114,110, 97,108,
	 67, 97,112,116,117,114,101,  0,101,114,114,111,114,  0,101,120,
	 99,101,112,116,105,111,110,  0,102,105,110,100,  0,102,111, 99,
	117,115,  0,102,111,114,119, 97,114,100,  0,103,101,110, 69,110,
	114,111,108,108, 82,101,113,  0,103,101,116, 67,111,109,112,117,
	116,101,100, 83,116,121,108,101,  0,103,101,116, 67,117,114,114,
	101,110,116, 80,111,115,105,116,105,111,110,  0,103,101,116, 73,
	116,101,109,  0,103,111,  0,103,114,111,117,112,  0,103,114,111,
	117,112, 67,111,108,108, 97,112,115,101,100,  0,103,114,111,117,
	112, 69,110,100,  0,104, 97,110,100,108,101, 69,118,101,110,116,
	  0,104,111,109,101,  0,105,110,102,111,  0,106, 97,118, 97, 69,
	110, 97, 98,108,101,100,  0,107,101,121,  0,107,101,121, 71,101,
	110,  0,108,111,103,  0,109,111,118,101, 66,121,  0,109,111,118,
	101, 84,111,  0,111,112,101,110,  0,111,112,101,110, 85, 82, 76,
	  0,112, 97,114,115,101, 70,114,111,109, 83,116,114,105,110,103,
	  0,112,111,115,116, 77,101,115,115, 97,103,101,  0,112,114,101,
	102,101,114,101,110, 99,101,  0,112,114,105,110,116,  0,112,114,
	111,102,105,108,101,  0,112,114,111,102,105,108,101, 69,110,100,
	  0,112,114,111,109,112,116,  0,112,117,115,104, 83,116, 97,116,
	101,  0,114, 97,110,100,111,109,  0,114,101,102,114,101,115,104,
	  0,114,101,108,101, 97,115,101, 69,118,101,110,116,  0,114,101,
	108,111, 97,100,  0,114,101,109,111,118,101, 69,118,101,110,116,
	 76,105,115,116,101,110,101,114,  0,114,101,109,111,118,101, 73,
	116,101,109,  0,114,101,112,108, 97, 99,101,  0,114,101,112,108,
	 97, 99,101, 83,116, 97,116,101,  0,114,101,113,117,101,115,116,
	 70,111, 99,117,115,  0,114,101,115,105,122,101, 66,121,  0,114,
	101,115,105,122,101, 84,111,  0,114,111,117,116,101, 69,118,101,
	110,116,  0,115, 97,118,101, 80,114,101,102,101,114,101,110, 99,
	101,115,  0,115, 99,114,111,108,108,  0,115, 99,114,111,108,108,
	 66,121,  0,115, 99,114,111,108,108, 84,111,  0,115,101,114,105,
	 97,108,105,122,101, 84,111, 83,116,114,105,110,103,  0,115,101,
	116, 73,110,116,101,114,118, 97,108,  0,115,101,116, 73,116,101,
	109,  0,115,101,116, 84,105,109,101,111,117,116,  0,115,101,116,
	 84,105,109,101,114,  0,115,105,103,110, 84,101,120,116,  0,115,
	116,111,112,  0,116, 97, 98,108,101,  0,116, 97,105,110,116, 69,
	110, 97, 98,108,101,100,  0,116,105,109,101,  0,116,105,109,101,
	 69,110,100,  0,116,111, 83,116,114,105,110,103,  0,116,114, 97,
	 99,101,  0,118, 97,108,117,101, 79,102,  0,118,101,114,115,105,
	111,110,  0,119, 97,114,110,  0,119, 97,116, 99,104, 80,111,115,
	105,116,105,111,110,  0,
};

#endif /* SLIM_CONFIG_LOOM */
#ifdef SLIM_CONFIG_LOOM
SLIM_ROM slim_char cSlim_OriginalTokenName_DOM0M[] = {
#else /* start !SLIM_CONFIG_LOOM */
SLIM_ROM slim_char cSlim_TokenName_DOM0M[] = {
#endif /* end !SLIM_CONFIG_LOOM */ 
	 65,100,100, 70, 97,118,111,114,105,116,101,  0, 97,100,100, 69,
	118,101,110,116, 76,105,115,116,101,110,101,114,  0, 97,108,101,
	114,116,  0, 97,115,115,101,114,116,  0, 97,115,115,105,103,110,
	  0, 97,116,116, 97, 99,104, 69,118,101,110,116,  0, 98, 97, 99,
	107,  0, 98,108,117,114,  0, 99, 97,112,116,117,114,101, 69,118,
	101,110,116,115,  0, 99,108,101, 97,114,  0, 99,108,101, 97,114,
	 73,110,116,101,114,118, 97,108,  0, 99,108,101, 97,114, 84,105,
	109,101,111,117,116,  0, 99,108,101, 97,114, 84,105,109,101,114,
	  0, 99,108,101, 97,114, 87, 97,116, 99,104,  0, 99,108,111,115,
	101,  0, 99,111,110,102,105,114,109,  0, 99,111,117,110,116,  0,
	100,101, 98,117,103,  0,100,101,116, 97, 99,104, 69,118,101,110,
	116,  0,100,105,114,  0,100,105,114,120,109,108,  0,100,105,115,
	 97, 98,108,101, 69,120,116,101,114,110, 97,108, 67, 97,112,116,
	117,114,101,  0,100,105,115,112, 97,116, 99,104, 69,118,101,110,
	116,  0,101,110, 97, 98,108,101, 69,120,116,101,114,110, 97,108,
	 67, 97,112,116,117,114,101,  0,101,114,114,111,114,  0,101,120,
	 99,101,112,116,105,111,110,  0,102,105,110,100,  0,102,111, 99,
	117,115,  0,102,111,114,119, 97,114,100,  0,103,101,110, 69,110,
	114,111,108,108, 82,101,113,  0,103,101,116, 67,111,109,112,117,
	116,101,100, 83,116,121,108,101,  0,103,101,116, 67,117,114,114,
	101,110,116, 80,111,115,105,116,105,111,110,  0,103,101,116, 73,
	116,101,109,  0,103,111,  0,103,114,111,117,112,  0,103,114,111,
	117,112, 67,111,108,108, 97,112,115,101,100,  0,103,114,111,117,
	112, 69,110,100,  0,104, 97,110,100,108,101, 69,118,101,110,116,
	  0,104,111,109,101,  0,105,110,102,111,  0,106, 97,118, 97, 69,
	110, 97, 98,108,101,100,  0,107,101,121,  0,107,101,121, 71,101,
	110,  0,108,111,103,  0,109,111,118,101, 66,121,  0,109,111,118,
	101, 84,111,  0,111,112,101,110,  0,111,112,101,110, 85, 82, 76,
	  0,112, 97,114,115,101, 70,114,111,109, 83,116,114,105,110,103,
	  0,112,111,115,116, 77,101,115,115, 97,103,101,  0,112,114,101,
	102,101,114,101,110, 99,101,  0,112,114,105,110,116,  0,112,114,
	111,102,105,108,101,  0,112,114,111,102,105,108,101, 69,110,100,
	  0,112,114,111,109,112,116,  0,112,117,115,104, 83,116, 97,116,
	101,  0,114, 97,110,100,111,109,  0,114,101,102,114,101,115,104,
	  0,114,101,108,101, 97,115,101, 69,118,101,110,116,  0,114,101,
	108,111, 97,100,  0,114,101,109,111,118,101, 69,118,101,110,116,
	 76,105,115,116,101,110,101,114,  0,114,101,109,111,118,101, 73,
	116,101,109,  0,114,101,112,108, 97, 99,101,  0,114,101,112,108,
	 97, 99,101, 83,116, 97,116,101,  0,114,101,113,117,101,115,116,
	 70,111, 99,117,115,  0,114,101,115,105,122,101, 66,121,  0,114,
	101,115,105,122,101, 84,111,  0,114,111,117,116,101, 69,118,101,
	110,116,  0,115, 97,118,101, 80,114,101,102,101,114,101,110, 99,
	101,115,  0,115, 99,114,111,108,108,  0,115, 99,114,111,108,108,
	 66,121,  0,115, 99,114,111,108,108, 84,111,  0,115,101,114,105,
	 97,108,105,122,101, 84,111, 83,116,114,105,110,103,  0,115,101,
	116, 73,110,116,101,114,118, 97,108,  0,115,101,116, 73,116,101,
	109,  0,115,101,116, 84,105,109,101,111,117,116,  0,115,101,116,
	 84,105,109,101,114,  0,115,105,103,110, 84,101,120,116,  0,115,
	116,111,112,  0,116, 97, 98,108,101,  0,116, 97,105,110,116, 69,
	110, 97, 98,108,101,100,  0,116,105,109,101,  0,116,105,109,101,
	 69,110,100,  0,116,111, 83,116,114,105,110,103,  0,116,114, 97,
	 99,101,  0,118, 97,108,117,101, 79,102,  0,118,101,114,115,105,
	111,110,  0,119, 97,114,110,  0,119, 97,116, 99,104, 80,111,115,
	105,116,105,111,110,  0,
};

SLIM_ROM TDOM0MethodInfo cSlim_Token_DOM0M[] = {
{ { SLIM_TKOFF_DOM0M_AddFavorite, 4442, SLIM_TKID_DOM0M_stop, SLIM_TKID_DOM0M_AddFavorite, SLIM_TKLEN_DOM0M_AddFavorite },
	1, {0x00004000} /* External */ },
{ { SLIM_TKOFF_DOM0M_addEventListener, 3324, SLIM_TKID_DOM0M_dispatchEvent, SLIM_TKID_DOM0M_addEventListener, SLIM_TKLEN_DOM0M_addEventListener },
	3, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_alert, 57885, SLIM_TKID_DOM0M_captureEvents, SLIM_TKID_DOM0M_alert, SLIM_TKLEN_DOM0M_alert },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_assert, 60133, SLIM_TKID_DOM0M_go, SLIM_TKID_DOM0M_assert, SLIM_TKLEN_DOM0M_assert },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_assign, 17047, SLIM_TKID_DOM0M_watchPosition, SLIM_TKID_DOM0M_assign, SLIM_TKLEN_DOM0M_assign },
	1, {0x00000004} /* Location */ },
{ { SLIM_TKOFF_DOM0M_attachEvent, 17306, SLIM_TKID_DOM0M_warn, SLIM_TKID_DOM0M_attachEvent, SLIM_TKLEN_DOM0M_attachEvent },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_back, 55871, SLIM_TKID_DOM0M_scroll, SLIM_TKID_DOM0M_back, SLIM_TKLEN_DOM0M_back },
	0, {0x00020002} /* History, Window */ },
{ { SLIM_TKOFF_DOM0M_blur, 47426, SLIM_TKID_DOM0M_clear, SLIM_TKID_DOM0M_blur, SLIM_TKLEN_DOM0M_blur },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_captureEvents, 19486, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_captureEvents, SLIM_TKLEN_DOM0M_captureEvents },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_clear, 38135, SLIM_TKID_DOM0M_getCurrentPosition, SLIM_TKID_DOM0M_clear, SLIM_TKLEN_DOM0M_clear },
	0, {0x00018000} /* Storage, JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_clearInterval, 15975, SLIM_TKID_DOM0M_exception, SLIM_TKID_DOM0M_clearInterval, SLIM_TKLEN_DOM0M_clearInterval },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_clearTimeout, 52660, SLIM_TKID_DOM0M_key, SLIM_TKID_DOM0M_clearTimeout, SLIM_TKLEN_DOM0M_clearTimeout },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_clearTimer, 16982, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_clearTimer, SLIM_TKLEN_DOM0M_clearTimer },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_clearWatch, 19823, SLIM_TKID_DOM0M_profileEnd, SLIM_TKID_DOM0M_clearWatch, SLIM_TKLEN_DOM0M_clearWatch },
	1, {0x00000040} /* Geolocation */ },
{ { SLIM_TKOFF_DOM0M_close, 41822, SLIM_TKID_DOM0M_group, SLIM_TKID_DOM0M_close, SLIM_TKLEN_DOM0M_close },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_confirm, 51374, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_confirm, SLIM_TKLEN_DOM0M_confirm },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_count, 53767, SLIM_TKID_DOM0M_log, SLIM_TKID_DOM0M_count, SLIM_TKLEN_DOM0M_count },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_debug, 34888, SLIM_TKID_DOM0M_enableExternalCapture, SLIM_TKID_DOM0M_debug, SLIM_TKLEN_DOM0M_debug },
	1, {0x00030000} /* JSdebugerConsole, Window */ },
{ { SLIM_TKOFF_DOM0M_detachEvent, 29234, SLIM_TKID_DOM0M_error, SLIM_TKID_DOM0M_detachEvent, SLIM_TKLEN_DOM0M_detachEvent },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_dir, 38434, SLIM_TKID_DOM0M_timeEnd, SLIM_TKID_DOM0M_dir, SLIM_TKLEN_DOM0M_dir },
	0, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_dirxml, 7493, SLIM_TKID_DOM0M_disableExternalCapture, SLIM_TKID_DOM0M_dirxml, SLIM_TKLEN_DOM0M_dirxml },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_disableExternalCapture, 32070, SLIM_TKID_DOM0M_preference, SLIM_TKID_DOM0M_disableExternalCapture, SLIM_TKLEN_DOM0M_disableExternalCapture },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_dispatchEvent, 6591, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_dispatchEvent, SLIM_TKLEN_DOM0M_dispatchEvent },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_enableExternalCapture, 4389, SLIM_TKID_DOM0M_trace, SLIM_TKID_DOM0M_enableExternalCapture, SLIM_TKLEN_DOM0M_enableExternalCapture },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_error, 45946, SLIM_TKID_DOM0M_forward, SLIM_TKID_DOM0M_error, SLIM_TKLEN_DOM0M_error },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_exception, 17292, SLIM_TKID_DOM0M_signText, SLIM_TKID_DOM0M_exception, SLIM_TKLEN_DOM0M_exception },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_find, 61247, SLIM_TKID_DOM0M_setInterval, SLIM_TKID_DOM0M_find, SLIM_TKLEN_DOM0M_find },
	3, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_focus, 48974, SLIM_TKID_DOM0M_random, SLIM_TKID_DOM0M_focus, SLIM_TKLEN_DOM0M_focus },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_forward, 45296, SLIM_TKID_DOM0M_handleEvent, SLIM_TKID_DOM0M_forward, SLIM_TKLEN_DOM0M_forward },
	0, {0x00020002} /* History, Window */ },
{ { SLIM_TKOFF_DOM0M_genEnrollReq, 14520, SLIM_TKID_DOM0M_getComputedStyle, SLIM_TKID_DOM0M_genEnrollReq, SLIM_TKLEN_DOM0M_genEnrollReq },
	8, {0x00002000} /* Crypto */ },
{ { SLIM_TKOFF_DOM0M_getComputedStyle, 21157, SLIM_TKID_DOM0M_moveBy, SLIM_TKID_DOM0M_getComputedStyle, SLIM_TKLEN_DOM0M_getComputedStyle },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_getCurrentPosition, 48943, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_getCurrentPosition, SLIM_TKLEN_DOM0M_getCurrentPosition },
	3, {0x00000040} /* Geolocation */ },
{ { SLIM_TKOFF_DOM0M_getItem, 53294, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_getItem, SLIM_TKLEN_DOM0M_getItem },
	1, {0x00008000} /* Storage */ },
{ { SLIM_TKOFF_DOM0M_go, 14695, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_go, SLIM_TKLEN_DOM0M_go },
	1, {0x00000002} /* History */ },
{ { SLIM_TKOFF_DOM0M_group, 19213, SLIM_TKID_DOM0M_serializeToString, SLIM_TKID_DOM0M_group, SLIM_TKLEN_DOM0M_group },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_groupCollapsed, 6079, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_groupCollapsed, SLIM_TKLEN_DOM0M_groupCollapsed },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_groupEnd, 21434, SLIM_TKID_DOM0M_savePreferences, SLIM_TKID_DOM0M_groupEnd, SLIM_TKLEN_DOM0M_groupEnd },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_handleEvent, 49750, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_handleEvent, SLIM_TKLEN_DOM0M_handleEvent },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_home, 51964, SLIM_TKID_DOM0M_openURL, SLIM_TKID_DOM0M_home, SLIM_TKLEN_DOM0M_home },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_info, 42330, SLIM_TKID_DOM0M_replaceState, SLIM_TKID_DOM0M_info, SLIM_TKLEN_DOM0M_info },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_javaEnabled, 27902, SLIM_TKID_DOM0M_prompt, SLIM_TKID_DOM0M_javaEnabled, SLIM_TKLEN_DOM0M_javaEnabled },
	0, {0x00000080} /* Navigator */ },
{ { SLIM_TKOFF_DOM0M_key, 9234, SLIM_TKID_DOM0M_releaseEvent, SLIM_TKID_DOM0M_key, SLIM_TKLEN_DOM0M_key },
	1, {0x00008000} /* Storage */ },
{ { SLIM_TKOFF_DOM0M_keyGen, 63892, SLIM_TKID_DOM0M_resizeBy, SLIM_TKID_DOM0M_keyGen, SLIM_TKLEN_DOM0M_keyGen },
	7, {0x00002000} /* Crypto */ },
{ { SLIM_TKOFF_DOM0M_log, 41254, SLIM_TKID_DOM0M_moveTo, SLIM_TKID_DOM0M_log, SLIM_TKLEN_DOM0M_log },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_moveBy, 61195, SLIM_TKID_DOM0M_parseFromString, SLIM_TKID_DOM0M_moveBy, SLIM_TKLEN_DOM0M_moveBy },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_moveTo, 46604, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_moveTo, SLIM_TKLEN_DOM0M_moveTo },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_open, 25194, SLIM_TKID_DOM0M_refresh, SLIM_TKID_DOM0M_open, SLIM_TKLEN_DOM0M_open },
	3, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_openURL, 35346, SLIM_TKID_DOM0M_setTimer, SLIM_TKID_DOM0M_openURL, SLIM_TKLEN_DOM0M_openURL },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_parseFromString, 14309, SLIM_TKID_DOM0M_scrollBy, SLIM_TKID_DOM0M_parseFromString, SLIM_TKLEN_DOM0M_parseFromString },
	2, {0x00100000} /* DOMParser */ },
{ { SLIM_TKOFF_DOM0M_postMessage, 33947, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_postMessage, SLIM_TKLEN_DOM0M_postMessage },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_preference, 5206, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_preference, SLIM_TKLEN_DOM0M_preference },
	1, {0x00000080} /* Navigator */ },
{ { SLIM_TKOFF_DOM0M_print, 25670, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_print, SLIM_TKLEN_DOM0M_print },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_profile, 58433, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_profile, SLIM_TKLEN_DOM0M_profile },
	0, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_profileEnd, 35528, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_profileEnd, SLIM_TKLEN_DOM0M_profileEnd },
	0, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_prompt, 29019, SLIM_TKID_DOM0M_removeEventListener, SLIM_TKID_DOM0M_prompt, SLIM_TKLEN_DOM0M_prompt },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_pushState, 25457, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_pushState, SLIM_TKLEN_DOM0M_pushState },
	2, {0x00000002} /* History */ },
{ { SLIM_TKOFF_DOM0M_random, 33601, SLIM_TKID_DOM0M_removeItem, SLIM_TKID_DOM0M_random, SLIM_TKLEN_DOM0M_random },
	1, {0x00002000} /* Crypto */ },
{ { SLIM_TKOFF_DOM0M_refresh, 57585, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_refresh, SLIM_TKLEN_DOM0M_refresh },
	1, {0x00000200} /* PluginArray */ },
{ { SLIM_TKOFF_DOM0M_releaseEvent, 53483, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_releaseEvent, SLIM_TKLEN_DOM0M_releaseEvent },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_reload, 32727, SLIM_TKID_DOM0M_routeEvent, SLIM_TKID_DOM0M_reload, SLIM_TKLEN_DOM0M_reload },
	0, {0x00020004} /* Location, Window */ },
{ { SLIM_TKOFF_DOM0M_removeEventListener, 20691, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_removeEventListener, SLIM_TKLEN_DOM0M_removeEventListener },
	3, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_removeItem, 49693, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_removeItem, SLIM_TKLEN_DOM0M_removeItem },
	1, {0x00008000} /* Storage */ },
{ { SLIM_TKOFF_DOM0M_replace, 25212, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_replace, SLIM_TKLEN_DOM0M_replace },
	1, {0x00020004} /* Location, Window */ },
{ { SLIM_TKOFF_DOM0M_replaceState, 59556, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_replaceState, SLIM_TKLEN_DOM0M_replaceState },
	2, {0x00000002} /* History */ },
{ { SLIM_TKOFF_DOM0M_requestFocus, 29094, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_requestFocus, SLIM_TKLEN_DOM0M_requestFocus },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_resizeBy, 57673, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_resizeBy, SLIM_TKLEN_DOM0M_resizeBy },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_resizeTo, 9960, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_resizeTo, SLIM_TKLEN_DOM0M_resizeTo },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_routeEvent, 34590, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_routeEvent, SLIM_TKLEN_DOM0M_routeEvent },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_savePreferences, 30571, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_savePreferences, SLIM_TKLEN_DOM0M_savePreferences },
	0, {0x00000080} /* Navigator */ },
{ { SLIM_TKOFF_DOM0M_scroll, 50183, SLIM_TKID_DOM0M_toString, SLIM_TKID_DOM0M_scroll, SLIM_TKLEN_DOM0M_scroll },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_scrollBy, 25186, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_scrollBy, SLIM_TKLEN_DOM0M_scrollBy },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_scrollTo, 45417, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_scrollTo, SLIM_TKLEN_DOM0M_scrollTo },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_serializeToString, 24343, SLIM_TKID_DOM0M_table, SLIM_TKID_DOM0M_serializeToString, SLIM_TKLEN_DOM0M_serializeToString },
	1, {0x00080000} /* XMLSerializer */ },
{ { SLIM_TKOFF_DOM0M_setInterval, 37251, SLIM_TKID_DOM0M_time, SLIM_TKID_DOM0M_setInterval, SLIM_TKLEN_DOM0M_setInterval },
	6, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_setItem, 20486, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_setItem, SLIM_TKLEN_DOM0M_setItem },
	2, {0x00008000} /* Storage */ },
{ { SLIM_TKOFF_DOM0M_setTimeout, 38065, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_setTimeout, SLIM_TKLEN_DOM0M_setTimeout },
	6, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_setTimer, 23437, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_setTimer, SLIM_TKLEN_DOM0M_setTimer },
	6, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_signText, 47164, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_signText, SLIM_TKLEN_DOM0M_signText },
	2, {0x00002000} /* Crypto */ },
{ { SLIM_TKOFF_DOM0M_stop, 41151, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_stop, SLIM_TKLEN_DOM0M_stop },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_table, 7512, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_table, SLIM_TKLEN_DOM0M_table },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_taintEnabled, 63414, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_taintEnabled, SLIM_TKLEN_DOM0M_taintEnabled },
	0, {0x00000080} /* Navigator */ },
{ { SLIM_TKOFF_DOM0M_time, 21808, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_time, SLIM_TKLEN_DOM0M_time },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_timeEnd, 64581, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_timeEnd, SLIM_TKLEN_DOM0M_timeEnd },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_toString, 54543, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_toString, SLIM_TKLEN_DOM0M_toString },
	0, {0x001fffff} /* Bar, History, Location, MimeTypeArray, MimeType, PositionError, Geolocation, Navigator, NetFront, PluginArray, Plugin, Screen, WindowCollection, Crypto, External, Storage, JSdebugerConsole, Window, Event, XMLSerializer, DOMParser */ },
{ { SLIM_TKOFF_DOM0M_trace, 3133, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_trace, SLIM_TKLEN_DOM0M_trace },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_valueOf, 39912, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_valueOf, SLIM_TKLEN_DOM0M_valueOf },
	0, {0x001fffff} /* Bar, History, Location, MimeTypeArray, MimeType, PositionError, Geolocation, Navigator, NetFront, PluginArray, Plugin, Screen, WindowCollection, Crypto, External, Storage, JSdebugerConsole, Window, Event, XMLSerializer, DOMParser */ },
{ { SLIM_TKOFF_DOM0M_version, 5980, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_version, SLIM_TKLEN_DOM0M_version },
	0, {0x00000100} /* NetFront */ },
{ { SLIM_TKOFF_DOM0M_warn, 65297, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_warn, SLIM_TKLEN_DOM0M_warn },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_watchPosition, 12231, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_watchPosition, SLIM_TKLEN_DOM0M_watchPosition },
	3, {0x00000040} /* Geolocation */ },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_DOM0M[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_getItem,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_back,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_count,
	SLIM_TKID_DOM0M_home,
	SLIM_TKID_DOM0M_dirxml,
	SLIM_TKID_DOM0M_confirm,
	SLIM_TKID_DOM0M_AddFavorite,
	SLIM_TKID_DOM0M_groupCollapsed,
	SLIM_TKID_DOM0M_resizeTo,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_clearWatch,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_requestFocus,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_profile,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_attachEvent,
	SLIM_TKID_DOM0M_valueOf,
	SLIM_TKID_DOM0M_info,
	SLIM_TKID_DOM0M_clearInterval,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_focus,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_version,
	SLIM_TKID_DOM0M_javaEnabled,
	SLIM_TKID_DOM0M_taintEnabled,
	SLIM_TKID_DOM0M_assign,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_print,
	SLIM_TKID_DOM0M_dir,
	SLIM_TKID_DOM0M_clearTimeout,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_keyGen,
	SLIM_TKID_DOM0M_scrollTo,
	SLIM_TKID_DOM0M_addEventListener,
	SLIM_TKID_DOM0M_groupEnd,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_postMessage,
	SLIM_TKID_DOM0M_assert,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_debug,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_reload,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_clearTimer,
	SLIM_TKID_DOM0M_open,
	SLIM_TKID_DOM0M_genEnrollReq,
	SLIM_TKID_DOM0M_replace,
	SLIM_TKID_DOM0M_detachEvent,
	SLIM_TKID_DOM0M_close,
	SLIM_TKID_DOM0M_find,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_setItem,
	SLIM_TKID_DOM0M_pushState,
	SLIM_TKID_DOM0M_alert,
	SLIM_TKID_DOM0M_blur,
	SLIM_TKID_DOM0M_setTimeout,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_DOM0M = {
	sizeof(TDOM0MethodInfo), 67, 0
};

#ifdef SLIM_CONFIG_LOOM
TDOM0MethodInfo *
DOM0MethodInfo_CaseFindSS(sii_wchar *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFind_UC_SS((TTokenDict *)&cSlim_TokenDict_DOM0M,
		(sii_wchar *)cSlim_TokenName_DOM0M, (slim_byte *)cSlim_Token_DOM0M,
		(slim_short *)cSlim_TokenHashTable_DOM0M, in_s, in_slen);
}

TDOM0MethodInfo *
DOM0MethodInfo_CaseFindAsciiSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_DOM0M,
		(slim_char *)cSlim_OriginalTokenName_DOM0M, (slim_byte *)cSlim_Token_DOM0M,
		(slim_short *)cSlim_TokenHashTable_DOM0M, in_s, in_slen);
}
#else /* start !SLIM_CONFIG_LOOM */
TDOM0MethodInfo *
DOM0MethodInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_DOM0M,
		(slim_char *)cSlim_TokenName_DOM0M, (slim_byte *)cSlim_Token_DOM0M,
		(slim_short *)cSlim_TokenHashTable_DOM0M, in_s, in_slen);
}
#endif /* end !SLIM_CONFIG_LOOM */

#endif /* SLIM_CONFIG_DOM */
#else /*SLIM_CONFIG_USE_HBBTV_ERRATA*/
#ifdef SLIM_CONFIG_LOOM	/* LOOM */
#include <sii/base.h>
#include <slim/private/jsglue/wchar_token.h>
#endif /* SLIM_CONFIG_LOOM */
#include <slim/private/token/dom0m.h>

#include <slim/private/www/dombind.h>
#include <slim/private/token/domc.h>
#ifdef SLIM_CONFIG_DOM
SLIM_ROM TDOM0IFInfo gSlim_DOM0IFInfo[] = {
    {-1, -1, {0x00000001}},	/* Bar */
    {-1, -1, {0x00000002}},	/* History */
    {-1, -1, {0x00000004}},	/* Location */
    {-1, -1, {0x00000008}},	/* MimeTypeArray */
    {-1, -1, {0x00000010}},	/* MimeType */
    {-1, -1, {0x00000020}},	/* PositionError */
    {-1, -1, {0x00000040}},	/* Geolocation */
    {-1, -1, {0x00000080}},	/* Navigator */
    {-1, -1, {0x00000100}},	/* NetFront */
    {-1, -1, {0x00000200}},	/* PluginArray */
    {-1, -1, {0x00000400}},	/* Plugin */
    {-1, -1, {0x00000800}},	/* Screen */
    {-1, -1, {0x00001000}},	/* WindowCollection */
    {-1, -1, {0x00002000}},	/* Crypto */
    {-1, -1, {0x00004000}},	/* External */
    {-1, -1, {0x00008000}},	/* Storage */
    {-1, -1, {0x00010000}},	/* JSdebugerConsole */
    {-1, -1, {0x00020000}},	/* Window */
    {-1, -1, {0x00040000}},	/* Event */
    {-1, -1, {0x00080000}},	/* XMLSerializer */
    {-1, -1, {0x00100000}},	/* DOMParser */
};
slim_bool TDOM0MethodAttrInfo_CheckIF(slim_int* in_flags, slim_int in_iftype)
{
   return (in_flags[in_iftype>>5] & (1 << (in_iftype & 0x1f)));
}
#endif /* SLIM_CONFIG_DOM */

#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_LOOM	/* LOOM */
SLIM_ROM sii_wchar cSlim_TokenName_DOM0M[] = {
#else /* SLIM_CONFIG_LOOM */
SLIM_ROM slim_char cSlim_TokenName_DOM0M[] = {
#endif /* SLIM_CONFIG_LOOM */
	 65,100,100, 70, 97,118,111,114,105,116,101,  0, 97,100,100, 69,
	118,101,110,116, 76,105,115,116,101,110,101,114,  0, 97,108,101,
	114,116,  0, 97,115,115,101,114,116,  0, 97,115,115,105,103,110,
	  0, 97,116,116, 97, 99,104, 69,118,101,110,116,  0, 98, 97, 99,
	107,  0, 98,108,117,114,  0, 99, 97,112,116,117,114,101, 69,118,
	101,110,116,115,  0, 99,108,101, 97,114,  0, 99,108,101, 97,114,
	 73,110,116,101,114,118, 97,108,  0, 99,108,101, 97,114, 84,105,
	109,101,111,117,116,  0, 99,108,101, 97,114, 84,105,109,101,114,
	  0, 99,108,101, 97,114, 87, 97,116, 99,104,  0, 99,108,111,115,
	101,  0, 99,111,110,102,105,114,109,  0, 99,111,117,110,116,  0,
	100,101, 98,117,103,  0,100,101,116, 97, 99,104, 69,118,101,110,
	116,  0,100,105,114,  0,100,105,114,120,109,108,  0,100,105,115,
	 97, 98,108,101, 69,120,116,101,114,110, 97,108, 67, 97,112,116,
	117,114,101,  0,100,105,115,112, 97,116, 99,104, 69,118,101,110,
	116,  0,101,110, 97, 98,108,101, 69,120,116,101,114,110, 97,108,
	 67, 97,112,116,117,114,101,  0,101,114,114,111,114,  0,101,120,
	 99,101,112,116,105,111,110,  0,102,105,110,100,  0,102,111, 99,
	117,115,  0,102,111,114,119, 97,114,100,  0,103,101,110, 69,110,
	114,111,108,108, 82,101,113,  0,103,101,116, 67,111,109,112,117,
	116,101,100, 83,116,121,108,101,  0,103,101,116, 67,117,114,114,
	101,110,116, 80,111,115,105,116,105,111,110,  0,103,101,116, 73,
	116,101,109,  0,103,111,  0,103,114,111,117,112,  0,103,114,111,
	117,112, 67,111,108,108, 97,112,115,101,100,  0,103,114,111,117,
	112, 69,110,100,  0,104, 97,110,100,108,101, 69,118,101,110,116,
	  0,104,111,109,101,  0,105,110,102,111,  0,106, 97,118, 97, 69,
	110, 97, 98,108,101,100,  0,107,101,121,  0,107,101,121, 71,101,
	110,  0,108,111,103,  0,109,111,118,101, 66,121,  0,109,111,118,
	101, 84,111,  0,111,112,101,110,  0,111,112,101,110, 85, 82, 76,
	  0,112, 97,114,115,101, 70,114,111,109, 83,116,114,105,110,103,
	  0,112,111,115,116, 77,101,115,115, 97,103,101,  0,112,114,101,
	102,101,114,101,110, 99,101,  0,112,114,105,110,116,  0,112,114,
	111,102,105,108,101,  0,112,114,111,102,105,108,101, 69,110,100,
	  0,112,114,111,109,112,116,  0,112,117,115,104, 83,116, 97,116,
	101,  0,114, 97,110,100,111,109,  0,114,101,102,114,101,115,104,
	  0,114,101,108,101, 97,115,101, 69,118,101,110,116,  0,114,101,
	108,111, 97,100,  0,114,101,109,111,118,101, 69,118,101,110,116,
	 76,105,115,116,101,110,101,114,  0,114,101,109,111,118,101, 73,
	116,101,109,  0,114,101,112,108, 97, 99,101,  0,114,101,112,108,
	 97, 99,101, 83,116, 97,116,101,  0,114,101,113,117,101,115,116,
	 70,111, 99,117,115,  0,114,101,115,105,122,101, 66,121,  0,114,
	101,115,105,122,101, 84,111,  0,114,111,117,116,101, 69,118,101,
	110,116,  0,115, 97,118,101, 80,114,101,102,101,114,101,110, 99,
	101,115,  0,115, 99,114,111,108,108,  0,115, 99,114,111,108,108,
	 66,121,  0,115, 99,114,111,108,108, 84,111,  0,115,101,114,105,
	 97,108,105,122,101, 84,111, 83,116,114,105,110,103,  0,115,101,
	116, 73,110,116,101,114,118, 97,108,  0,115,101,116, 73,116,101,
	109,  0,115,101,116, 84,105,109,101,111,117,116,  0,115,101,116,
	 84,105,109,101,114,  0,115,105,103,110, 84,101,120,116,  0,115,
	116,111,112,  0,116, 97, 98,108,101,  0,116, 97,105,110,116, 69,
	110, 97, 98,108,101,100,  0,116,105,109,101,  0,116,105,109,101,
	 69,110,100,  0,116,111, 83,116,114,105,110,103,  0,116,114, 97,
	 99,101,  0,118, 97,108,117,101, 79,102,  0,118,101,114,115,105,
	111,110,  0,119, 97,114,110,  0,119, 97,116, 99,104, 80,111,115,
	105,116,105,111,110,  0,
};

SLIM_ROM TDOM0MethodInfo cSlim_Token_DOM0M[] = {
{ { SLIM_TKOFF_DOM0M_AddFavorite, 4442, SLIM_TKID_DOM0M_stop, SLIM_TKID_DOM0M_AddFavorite, SLIM_TKLEN_DOM0M_AddFavorite },
	1, {0x00004000} /* External */ },
{ { SLIM_TKOFF_DOM0M_addEventListener, 3324, SLIM_TKID_DOM0M_dispatchEvent, SLIM_TKID_DOM0M_addEventListener, SLIM_TKLEN_DOM0M_addEventListener },
	3, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_alert, 57885, SLIM_TKID_DOM0M_captureEvents, SLIM_TKID_DOM0M_alert, SLIM_TKLEN_DOM0M_alert },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_assert, 60133, SLIM_TKID_DOM0M_go, SLIM_TKID_DOM0M_assert, SLIM_TKLEN_DOM0M_assert },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_assign, 17047, SLIM_TKID_DOM0M_watchPosition, SLIM_TKID_DOM0M_assign, SLIM_TKLEN_DOM0M_assign },
	1, {0x00000004} /* Location */ },
{ { SLIM_TKOFF_DOM0M_attachEvent, 17306, SLIM_TKID_DOM0M_warn, SLIM_TKID_DOM0M_attachEvent, SLIM_TKLEN_DOM0M_attachEvent },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_back, 55871, SLIM_TKID_DOM0M_scroll, SLIM_TKID_DOM0M_back, SLIM_TKLEN_DOM0M_back },
	0, {0x00020002} /* History, Window */ },
{ { SLIM_TKOFF_DOM0M_blur, 47426, SLIM_TKID_DOM0M_clear, SLIM_TKID_DOM0M_blur, SLIM_TKLEN_DOM0M_blur },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_captureEvents, 19486, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_captureEvents, SLIM_TKLEN_DOM0M_captureEvents },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_clear, 38135, SLIM_TKID_DOM0M_getCurrentPosition, SLIM_TKID_DOM0M_clear, SLIM_TKLEN_DOM0M_clear },
	0, {0x00018000} /* Storage, JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_clearInterval, 15975, SLIM_TKID_DOM0M_exception, SLIM_TKID_DOM0M_clearInterval, SLIM_TKLEN_DOM0M_clearInterval },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_clearTimeout, 52660, SLIM_TKID_DOM0M_key, SLIM_TKID_DOM0M_clearTimeout, SLIM_TKLEN_DOM0M_clearTimeout },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_clearTimer, 16982, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_clearTimer, SLIM_TKLEN_DOM0M_clearTimer },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_clearWatch, 19823, SLIM_TKID_DOM0M_profileEnd, SLIM_TKID_DOM0M_clearWatch, SLIM_TKLEN_DOM0M_clearWatch },
	1, {0x00000040} /* Geolocation */ },
{ { SLIM_TKOFF_DOM0M_close, 41822, SLIM_TKID_DOM0M_group, SLIM_TKID_DOM0M_close, SLIM_TKLEN_DOM0M_close },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_confirm, 51374, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_confirm, SLIM_TKLEN_DOM0M_confirm },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_count, 53767, SLIM_TKID_DOM0M_log, SLIM_TKID_DOM0M_count, SLIM_TKLEN_DOM0M_count },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_debug, 34888, SLIM_TKID_DOM0M_enableExternalCapture, SLIM_TKID_DOM0M_debug, SLIM_TKLEN_DOM0M_debug },
	1, {0x00030000} /* JSdebugerConsole, Window */ },
{ { SLIM_TKOFF_DOM0M_detachEvent, 29234, SLIM_TKID_DOM0M_error, SLIM_TKID_DOM0M_detachEvent, SLIM_TKLEN_DOM0M_detachEvent },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_dir, 38434, SLIM_TKID_DOM0M_timeEnd, SLIM_TKID_DOM0M_dir, SLIM_TKLEN_DOM0M_dir },
	0, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_dirxml, 7493, SLIM_TKID_DOM0M_disableExternalCapture, SLIM_TKID_DOM0M_dirxml, SLIM_TKLEN_DOM0M_dirxml },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_disableExternalCapture, 32070, SLIM_TKID_DOM0M_preference, SLIM_TKID_DOM0M_disableExternalCapture, SLIM_TKLEN_DOM0M_disableExternalCapture },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_dispatchEvent, 6591, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_dispatchEvent, SLIM_TKLEN_DOM0M_dispatchEvent },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_enableExternalCapture, 4389, SLIM_TKID_DOM0M_trace, SLIM_TKID_DOM0M_enableExternalCapture, SLIM_TKLEN_DOM0M_enableExternalCapture },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_error, 45946, SLIM_TKID_DOM0M_forward, SLIM_TKID_DOM0M_error, SLIM_TKLEN_DOM0M_error },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_exception, 17292, SLIM_TKID_DOM0M_signText, SLIM_TKID_DOM0M_exception, SLIM_TKLEN_DOM0M_exception },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_find, 61247, SLIM_TKID_DOM0M_setInterval, SLIM_TKID_DOM0M_find, SLIM_TKLEN_DOM0M_find },
	3, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_focus, 48974, SLIM_TKID_DOM0M_random, SLIM_TKID_DOM0M_focus, SLIM_TKLEN_DOM0M_focus },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_forward, 45296, SLIM_TKID_DOM0M_handleEvent, SLIM_TKID_DOM0M_forward, SLIM_TKLEN_DOM0M_forward },
	0, {0x00020002} /* History, Window */ },
{ { SLIM_TKOFF_DOM0M_genEnrollReq, 14520, SLIM_TKID_DOM0M_getComputedStyle, SLIM_TKID_DOM0M_genEnrollReq, SLIM_TKLEN_DOM0M_genEnrollReq },
	8, {0x00002000} /* Crypto */ },
{ { SLIM_TKOFF_DOM0M_getComputedStyle, 21157, SLIM_TKID_DOM0M_moveBy, SLIM_TKID_DOM0M_getComputedStyle, SLIM_TKLEN_DOM0M_getComputedStyle },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_getCurrentPosition, 48943, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_getCurrentPosition, SLIM_TKLEN_DOM0M_getCurrentPosition },
	3, {0x00000040} /* Geolocation */ },
{ { SLIM_TKOFF_DOM0M_getItem, 53294, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_getItem, SLIM_TKLEN_DOM0M_getItem },
	1, {0x00008000} /* Storage */ },
{ { SLIM_TKOFF_DOM0M_go, 14695, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_go, SLIM_TKLEN_DOM0M_go },
	1, {0x00000002} /* History */ },
{ { SLIM_TKOFF_DOM0M_group, 19213, SLIM_TKID_DOM0M_serializeToString, SLIM_TKID_DOM0M_group, SLIM_TKLEN_DOM0M_group },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_groupCollapsed, 6079, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_groupCollapsed, SLIM_TKLEN_DOM0M_groupCollapsed },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_groupEnd, 21434, SLIM_TKID_DOM0M_savePreferences, SLIM_TKID_DOM0M_groupEnd, SLIM_TKLEN_DOM0M_groupEnd },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_handleEvent, 49750, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_handleEvent, SLIM_TKLEN_DOM0M_handleEvent },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_home, 51964, SLIM_TKID_DOM0M_openURL, SLIM_TKID_DOM0M_home, SLIM_TKLEN_DOM0M_home },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_info, 42330, SLIM_TKID_DOM0M_replaceState, SLIM_TKID_DOM0M_info, SLIM_TKLEN_DOM0M_info },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_javaEnabled, 27902, SLIM_TKID_DOM0M_prompt, SLIM_TKID_DOM0M_javaEnabled, SLIM_TKLEN_DOM0M_javaEnabled },
	0, {0x00000080} /* Navigator */ },
{ { SLIM_TKOFF_DOM0M_key, 9234, SLIM_TKID_DOM0M_releaseEvent, SLIM_TKID_DOM0M_key, SLIM_TKLEN_DOM0M_key },
	1, {0x00008000} /* Storage */ },
{ { SLIM_TKOFF_DOM0M_keyGen, 63892, SLIM_TKID_DOM0M_resizeBy, SLIM_TKID_DOM0M_keyGen, SLIM_TKLEN_DOM0M_keyGen },
	7, {0x00002000} /* Crypto */ },
{ { SLIM_TKOFF_DOM0M_log, 41254, SLIM_TKID_DOM0M_moveTo, SLIM_TKID_DOM0M_log, SLIM_TKLEN_DOM0M_log },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_moveBy, 61195, SLIM_TKID_DOM0M_parseFromString, SLIM_TKID_DOM0M_moveBy, SLIM_TKLEN_DOM0M_moveBy },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_moveTo, 46604, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_moveTo, SLIM_TKLEN_DOM0M_moveTo },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_open, 25194, SLIM_TKID_DOM0M_refresh, SLIM_TKID_DOM0M_open, SLIM_TKLEN_DOM0M_open },
	3, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_openURL, 35346, SLIM_TKID_DOM0M_setTimer, SLIM_TKID_DOM0M_openURL, SLIM_TKLEN_DOM0M_openURL },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_parseFromString, 14309, SLIM_TKID_DOM0M_scrollBy, SLIM_TKID_DOM0M_parseFromString, SLIM_TKLEN_DOM0M_parseFromString },
	2, {0x00100000} /* DOMParser */ },
{ { SLIM_TKOFF_DOM0M_postMessage, 33947, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_postMessage, SLIM_TKLEN_DOM0M_postMessage },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_preference, 5206, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_preference, SLIM_TKLEN_DOM0M_preference },
	1, {0x00000080} /* Navigator */ },
{ { SLIM_TKOFF_DOM0M_print, 25670, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_print, SLIM_TKLEN_DOM0M_print },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_profile, 58433, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_profile, SLIM_TKLEN_DOM0M_profile },
	0, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_profileEnd, 35528, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_profileEnd, SLIM_TKLEN_DOM0M_profileEnd },
	0, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_prompt, 29019, SLIM_TKID_DOM0M_removeEventListener, SLIM_TKID_DOM0M_prompt, SLIM_TKLEN_DOM0M_prompt },
	1, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_pushState, 25457, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_pushState, SLIM_TKLEN_DOM0M_pushState },
	2, {0x00000002} /* History */ },
{ { SLIM_TKOFF_DOM0M_random, 33601, SLIM_TKID_DOM0M_removeItem, SLIM_TKID_DOM0M_random, SLIM_TKLEN_DOM0M_random },
	1, {0x00002000} /* Crypto */ },
{ { SLIM_TKOFF_DOM0M_refresh, 57585, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_refresh, SLIM_TKLEN_DOM0M_refresh },
	1, {0x00000200} /* PluginArray */ },
{ { SLIM_TKOFF_DOM0M_releaseEvent, 53483, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_releaseEvent, SLIM_TKLEN_DOM0M_releaseEvent },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_reload, 32727, SLIM_TKID_DOM0M_routeEvent, SLIM_TKID_DOM0M_reload, SLIM_TKLEN_DOM0M_reload },
	0, {0x00020004} /* Location, Window */ },
{ { SLIM_TKOFF_DOM0M_removeEventListener, 20691, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_removeEventListener, SLIM_TKLEN_DOM0M_removeEventListener },
	3, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_removeItem, 49693, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_removeItem, SLIM_TKLEN_DOM0M_removeItem },
	1, {0x00008000} /* Storage */ },
{ { SLIM_TKOFF_DOM0M_replace, 25212, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_replace, SLIM_TKLEN_DOM0M_replace },
	1, {0x00020004} /* Location, Window */ },
{ { SLIM_TKOFF_DOM0M_replaceState, 59556, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_replaceState, SLIM_TKLEN_DOM0M_replaceState },
	2, {0x00000002} /* History */ },
{ { SLIM_TKOFF_DOM0M_requestFocus, 29094, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_requestFocus, SLIM_TKLEN_DOM0M_requestFocus },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_resizeBy, 57673, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_resizeBy, SLIM_TKLEN_DOM0M_resizeBy },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_resizeTo, 9960, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_resizeTo, SLIM_TKLEN_DOM0M_resizeTo },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_routeEvent, 34590, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_routeEvent, SLIM_TKLEN_DOM0M_routeEvent },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_savePreferences, 30571, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_savePreferences, SLIM_TKLEN_DOM0M_savePreferences },
	0, {0x00000080} /* Navigator */ },
{ { SLIM_TKOFF_DOM0M_scroll, 50183, SLIM_TKID_DOM0M_toString, SLIM_TKID_DOM0M_scroll, SLIM_TKLEN_DOM0M_scroll },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_scrollBy, 25186, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_scrollBy, SLIM_TKLEN_DOM0M_scrollBy },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_scrollTo, 45417, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_scrollTo, SLIM_TKLEN_DOM0M_scrollTo },
	2, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_serializeToString, 24343, SLIM_TKID_DOM0M_table, SLIM_TKID_DOM0M_serializeToString, SLIM_TKLEN_DOM0M_serializeToString },
	1, {0x00080000} /* XMLSerializer */ },
{ { SLIM_TKOFF_DOM0M_setInterval, 37251, SLIM_TKID_DOM0M_time, SLIM_TKID_DOM0M_setInterval, SLIM_TKLEN_DOM0M_setInterval },
	6, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_setItem, 20486, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_setItem, SLIM_TKLEN_DOM0M_setItem },
	2, {0x00008000} /* Storage */ },
{ { SLIM_TKOFF_DOM0M_setTimeout, 38065, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_setTimeout, SLIM_TKLEN_DOM0M_setTimeout },
	6, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_setTimer, 23437, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_setTimer, SLIM_TKLEN_DOM0M_setTimer },
	6, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_signText, 47164, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_signText, SLIM_TKLEN_DOM0M_signText },
	2, {0x00002000} /* Crypto */ },
{ { SLIM_TKOFF_DOM0M_stop, 41151, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_stop, SLIM_TKLEN_DOM0M_stop },
	0, {0x00020000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_table, 7512, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_table, SLIM_TKLEN_DOM0M_table },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_taintEnabled, 63414, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_taintEnabled, SLIM_TKLEN_DOM0M_taintEnabled },
	0, {0x00000080} /* Navigator */ },
{ { SLIM_TKOFF_DOM0M_time, 21808, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_time, SLIM_TKLEN_DOM0M_time },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_timeEnd, 64581, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_timeEnd, SLIM_TKLEN_DOM0M_timeEnd },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_toString, 54543, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_toString, SLIM_TKLEN_DOM0M_toString },
	0, {0x001fffff} /* Bar, History, Location, MimeTypeArray, MimeType, PositionError, Geolocation, Navigator, NetFront, PluginArray, Plugin, Screen, WindowCollection, Crypto, External, Storage, JSdebugerConsole, Window, Event, XMLSerializer, DOMParser */ },
{ { SLIM_TKOFF_DOM0M_trace, 3133, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_trace, SLIM_TKLEN_DOM0M_trace },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_valueOf, 39912, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_valueOf, SLIM_TKLEN_DOM0M_valueOf },
	0, {0x001fffff} /* Bar, History, Location, MimeTypeArray, MimeType, PositionError, Geolocation, Navigator, NetFront, PluginArray, Plugin, Screen, WindowCollection, Crypto, External, Storage, JSdebugerConsole, Window, Event, XMLSerializer, DOMParser */ },
{ { SLIM_TKOFF_DOM0M_version, 5980, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_version, SLIM_TKLEN_DOM0M_version },
	0, {0x00000100} /* NetFront */ },
{ { SLIM_TKOFF_DOM0M_warn, 65297, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_warn, SLIM_TKLEN_DOM0M_warn },
	1, {0x00010000} /* JSdebugerConsole */ },
{ { SLIM_TKOFF_DOM0M_watchPosition, 12231, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_watchPosition, SLIM_TKLEN_DOM0M_watchPosition },
	3, {0x00000040} /* Geolocation */ },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_DOM0M[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_getItem,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_back,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_count,
	SLIM_TKID_DOM0M_home,
	SLIM_TKID_DOM0M_dirxml,
	SLIM_TKID_DOM0M_confirm,
	SLIM_TKID_DOM0M_AddFavorite,
	SLIM_TKID_DOM0M_groupCollapsed,
	SLIM_TKID_DOM0M_resizeTo,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_clearWatch,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_requestFocus,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_profile,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_attachEvent,
	SLIM_TKID_DOM0M_valueOf,
	SLIM_TKID_DOM0M_info,
	SLIM_TKID_DOM0M_clearInterval,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_focus,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_version,
	SLIM_TKID_DOM0M_javaEnabled,
	SLIM_TKID_DOM0M_taintEnabled,
	SLIM_TKID_DOM0M_assign,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_print,
	SLIM_TKID_DOM0M_dir,
	SLIM_TKID_DOM0M_clearTimeout,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_keyGen,
	SLIM_TKID_DOM0M_scrollTo,
	SLIM_TKID_DOM0M_addEventListener,
	SLIM_TKID_DOM0M_groupEnd,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_postMessage,
	SLIM_TKID_DOM0M_assert,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_debug,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_reload,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_clearTimer,
	SLIM_TKID_DOM0M_open,
	SLIM_TKID_DOM0M_genEnrollReq,
	SLIM_TKID_DOM0M_replace,
	SLIM_TKID_DOM0M_detachEvent,
	SLIM_TKID_DOM0M_close,
	SLIM_TKID_DOM0M_find,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_setItem,
	SLIM_TKID_DOM0M_pushState,
	SLIM_TKID_DOM0M_alert,
	SLIM_TKID_DOM0M_blur,
	SLIM_TKID_DOM0M_setTimeout,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_DOM0M = {
	sizeof(TDOM0MethodInfo), 67, 0
};

#ifdef SLIM_CONFIG_LOOM	/* LOOM */
TDOM0MethodInfo *
DOM0MethodInfo_CaseFindSS(sii_wchar *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFind_UC_SS((TTokenDict *)&cSlim_TokenDict_DOM0M,
		(sii_wchar *)cSlim_TokenName_DOM0M, (slim_byte *)cSlim_Token_DOM0M,
		(slim_short *)cSlim_TokenHashTable_DOM0M, in_s, in_slen);
}

#else /* SLIM_CONFIG_LOOM */
TDOM0MethodInfo *
DOM0MethodInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_DOM0M,
		(slim_char *)cSlim_TokenName_DOM0M, (slim_byte *)cSlim_Token_DOM0M,
		(slim_short *)cSlim_TokenHashTable_DOM0M, in_s, in_slen);
}
#endif /* SLIM_CONFIG_LOOM */

#endif /* SLIM_CONFIG_DOM */
#endif /*SLIM_CONFIG_USE_HBBTV_ERRATA*/
