/*
	slim_token_dom0m0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/token/dom0m.h>

#include <slim/private/www/dombind.h>
#include <slim/private/token/domc.h>
SLIM_ROM TDOM0IFInfo gSlim_DOM0IFInfo[] = {
    {-1, -1, {0x00000001}},	/* Bar */
    {-1, -1, {0x00000002}},	/* History */
    {-1, -1, {0x00000004}},	/* Location */
    {-1, -1, {0x00000008}},	/* MimeTypeArray */
    {-1, -1, {0x00000010}},	/* MimeType */
    {-1, -1, {0x00000020}},	/* Navigator */
    {-1, -1, {0x00000040}},	/* NetFront */
    {-1, -1, {0x00000080}},	/* PluginArray */
    {-1, -1, {0x00000100}},	/* Plugin */
    {-1, -1, {0x00000200}},	/* Screen */
    {-1, -1, {0x00000400}},	/* WindowCollection */
    {-1, -1, {0x00000800}},	/* Crypto */
    {-1, -1, {0x00001000}},	/* External */
    {-1, -1, {0x00002000}},	/* Window */
    {-1, -1, {0x00004000}},	/* Event */
    {-1, -1, {0x00008000}},	/* XMLSerializer */
    {-1, -1, {0x00010000}},	/* DOMParser */
};
slim_bool TDOM0MethodAttrInfo_CheckIF(slim_int* in_flags, slim_int in_iftype)
{
   return (in_flags[in_iftype>>5] & (1 << (in_iftype & 0x1f)));
}

SLIM_ROM slim_char cSlim_TokenName_DOM0M[] = {


#ifdef SLIM_CONFIG_USE_HBBTV
		 65,100,100, 70, 97,118,111,114,105,116,101,  0, 97,100,100, 69,
	118,101,110,116, 76,105,115,116,101,110,101,114,  0, 97,108,101,
	114,116,  0, 97,115,115,105,103,110,  0, 97,116,116, 97, 99,104,
	 69,118,101,110,116,  0, 98, 97, 99,107,  0, 98,108,117,114,  0,
	 99, 97,112,116,117,114,101, 69,118,101,110,116,115,  0, 99,108,
	101, 97,114, 73,110,116,101,114,118, 97,108,  0, 99,108,101, 97,
	114, 84,105,109,101,111,117,116,  0, 99,108,111,115,101,  0, 99,
	111,110,102,105,114,109,  0,100,101, 98,117,103,  0,100,101,116,
	 97, 99,104, 69,118,101,110,116,  0,100,105,115, 97, 98,108,101,
	 69,120,116,101,114,110, 97,108, 67, 97,112,116,117,114,101,  0,
	101,110, 97, 98,108,101, 69,120,116,101,114,110, 97,108, 67, 97,
	112,116,117,114,101,  0,102,105,110,100,  0,102,111, 99,117,115,
	  0,102,111,114,119, 97,114,100,  0,103,101,110, 69,110,114,111,
	108,108, 82,101,113,  0,103,101,116, 67,111,109,112,117,116,101,
	100, 83,116,121,108,101,  0,103,111,  0,104, 97,110,100,108,101,
	 69,118,101,110,116,  0,104,111,109,101,  0,106, 97,118, 97, 69,
	110, 97, 98,108,101,100,  0,107,101,121, 71,101,110,  0,109,111,
	118,101, 66,121,  0,109,111,118,101, 84,111,  0,111,112,101,110,
	  0,112, 97,114,115,101, 70,114,111,109, 83,116,114,105,110,103,
	  0,112,114,101,102,101,114,101,110, 99,101,  0,112,114,105,110,
	116,  0,112,114,111,109,112,116,  0,114, 97,110,100,111,109,  0,
	114,101,102,114,101,115,104,  0,114,101,108,101, 97,115,101, 69,
	118,101,110,116,  0,114,101,108,111, 97,100,  0,114,101,109,111,
	118,101, 69,118,101,110,116, 76,105,115,116,101,110,101,114,  0,
	114,101,112,108, 97, 99,101,  0,114,101,115,105,122,101, 66,121,
	  0,114,101,115,105,122,101, 84,111,  0,114,111,117,116,101, 69,
	118,101,110,116,  0,115, 97,118,101, 80,114,101,102,101,114,101,
	110, 99,101,115,  0,115, 99,114,111,108,108,  0,115, 99,114,111,
	108,108, 66,121,  0,115, 99,114,111,108,108, 84,111,  0,115,101,
	114,105, 97,108,105,122,101, 84,111, 83,116,114,105,110,103,  0,
	115,101,116, 73,110,116,101,114,118, 97,108,  0,115,101,116, 84,
	105,109,101,111,117,116,  0,115,105,103,110, 84,101,120,116,  0,
	115,116,111,112,  0,116, 97,105,110,116, 69,110, 97, 98,108,101,
	100,  0,116,111, 83,116,114,105,110,103,  0,118, 97,108,117,101,
	 79,102,  0,118,101,114,115,105,111,110,  0,

#else /*SLIM_CONFIG_USE_HBBTV*/

	 65,100,100, 70, 97,118,111,114,105,116,101,  0, 97,100,100, 69,
	118,101,110,116, 76,105,115,116,101,110,101,114,  0, 97,108,101,
	114,116,  0, 97,115,115,105,103,110,  0, 97,116,116, 97, 99,104,
	 69,118,101,110,116,  0, 98, 97, 99,107,  0, 98,108,117,114,  0,
	 99, 97,112,116,117,114,101, 69,118,101,110,116,115,  0, 99,108,
	101, 97,114, 73,110,116,101,114,118, 97,108,  0, 99,108,101, 97,
	114, 84,105,109,101,111,117,116,  0, 99,108,111,115,101,  0, 99,
	111,110,102,105,114,109,  0,100,101,116, 97, 99,104, 69,118,101,
	110,116,  0,100,105,115, 97, 98,108,101, 69,120,116,101,114,110,
	 97,108, 67, 97,112,116,117,114,101,  0,101,110, 97, 98,108,101,
	 69,120,116,101,114,110, 97,108, 67, 97,112,116,117,114,101,  0,
	102,105,110,100,  0,102,111, 99,117,115,  0,102,111,114,119, 97,
	114,100,  0,103,101,110, 69,110,114,111,108,108, 82,101,113,  0,
	103,101,116, 67,111,109,112,117,116,101,100, 83,116,121,108,101,
	  0,103,111,  0,104, 97,110,100,108,101, 69,118,101,110,116,  0,
	104,111,109,101,  0,106, 97,118, 97, 69,110, 97, 98,108,101,100,
	  0,107,101,121, 71,101,110,  0,109,111,118,101, 66,121,  0,109,
	111,118,101, 84,111,  0,111,112,101,110,  0,112, 97,114,115,101,
	 70,114,111,109, 83,116,114,105,110,103,  0,112,114,101,102,101,
	114,101,110, 99,101,  0,112,114,105,110,116,  0,112,114,111,109,
	112,116,  0,114, 97,110,100,111,109,  0,114,101,102,114,101,115,
	104,  0,114,101,108,101, 97,115,101, 69,118,101,110,116,  0,114,
	101,108,111, 97,100,  0,114,101,109,111,118,101, 69,118,101,110,
	116, 76,105,115,116,101,110,101,114,  0,114,101,112,108, 97, 99,
	101,  0,114,101,115,105,122,101, 66,121,  0,114,101,115,105,122,
	101, 84,111,  0,114,111,117,116,101, 69,118,101,110,116,  0,115,
	 97,118,101, 80,114,101,102,101,114,101,110, 99,101,115,  0,115,
	 99,114,111,108,108,  0,115, 99,114,111,108,108, 66,121,  0,115,
	 99,114,111,108,108, 84,111,  0,115,101,114,105, 97,108,105,122,
	101, 84,111, 83,116,114,105,110,103,  0,115,101,116, 73,110,116,
	101,114,118, 97,108,  0,115,101,116, 84,105,109,101,111,117,116,
	  0,115,105,103,110, 84,101,120,116,  0,115,116,111,112,  0,116,
	 97,105,110,116, 69,110, 97, 98,108,101,100,  0,116,111, 83,116,
	114,105,110,103,  0,118, 97,108,117,101, 79,102,  0,118,101,114,
	115,105,111,110,  0,
#endif /*SLIM_CONFIG_USE_HBBTV*/

};

SLIM_ROM TDOM0MethodInfo cSlim_Token_DOM0M[] = {
{ { SLIM_TKOFF_DOM0M_AddFavorite, 4442, SLIM_TKID_DOM0M_captureEvents, SLIM_TKID_DOM0M_AddFavorite, SLIM_TKLEN_DOM0M_AddFavorite },
	1, {0x00001000} /* External */ },
{ { SLIM_TKOFF_DOM0M_addEventListener, 3324, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_addEventListener, SLIM_TKLEN_DOM0M_addEventListener },
	3, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_alert, 57885, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_alert, SLIM_TKLEN_DOM0M_alert },
	1, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_assign, 17047, SLIM_TKID_DOM0M_taintEnabled, SLIM_TKID_DOM0M_assign, SLIM_TKLEN_DOM0M_assign },
	1, {0x00000004} /* Location */ },
{ { SLIM_TKOFF_DOM0M_attachEvent, 17306, SLIM_TKID_DOM0M_handleEvent, SLIM_TKID_DOM0M_attachEvent, SLIM_TKLEN_DOM0M_attachEvent },
	2, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_back, 55871, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_back, SLIM_TKLEN_DOM0M_back },
	0, {0x00002002} /* History, Window */ },
{ { SLIM_TKOFF_DOM0M_blur, 47426, SLIM_TKID_DOM0M_scrollBy, SLIM_TKID_DOM0M_blur, SLIM_TKLEN_DOM0M_blur },
	0, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_captureEvents, 19486, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_captureEvents, SLIM_TKLEN_DOM0M_captureEvents },
	0, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_clearInterval, 15975, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_clearInterval, SLIM_TKLEN_DOM0M_clearInterval },
	1, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_clearTimeout, 52660, SLIM_TKID_DOM0M_find, SLIM_TKID_DOM0M_clearTimeout, SLIM_TKLEN_DOM0M_clearTimeout },
	1, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_close, 41822, SLIM_TKID_DOM0M_removeEventListener, SLIM_TKID_DOM0M_close, SLIM_TKLEN_DOM0M_close },
	0, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_confirm, 51374, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_confirm, SLIM_TKLEN_DOM0M_confirm },
	1, {0x00002000} /* Window */ },
#ifdef SLIM_CONFIG_USE_HBBTV
{ { SLIM_TKOFF_DOM0M_debug, 34888, SLIM_TKID_DOM0M_setTimeout, SLIM_TKID_DOM0M_debug, SLIM_TKLEN_DOM0M_debug },
	1, {0x00002000} /* Window */ },
#endif /* SLIM_CONFIG_USE_HBBTV */
#ifdef SLIM_CONFIG_USE_COMPUTEDSTYLE
{ { SLIM_TKOFF_DOM0M_detachEvent, 29234, SLIM_TKID_DOM0M_getComputedStyle, SLIM_TKID_DOM0M_detachEvent, SLIM_TKLEN_DOM0M_detachEvent },
	2, {0x00002000} /* Window */ },
#endif
{ { SLIM_TKOFF_DOM0M_disableExternalCapture, 32070, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_disableExternalCapture, SLIM_TKLEN_DOM0M_disableExternalCapture },
	0, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_enableExternalCapture, 4389, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_enableExternalCapture, SLIM_TKLEN_DOM0M_enableExternalCapture },
	0, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_find, 61247, SLIM_TKID_DOM0M_releaseEvent, SLIM_TKID_DOM0M_find, SLIM_TKLEN_DOM0M_find },
	3, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_focus, 48974, SLIM_TKID_DOM0M_preference, SLIM_TKID_DOM0M_focus, SLIM_TKLEN_DOM0M_focus },
	0, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_forward, 45296, SLIM_TKID_DOM0M_random, SLIM_TKID_DOM0M_forward, SLIM_TKLEN_DOM0M_forward },
	0, {0x00002002} /* History, Window */ },
{ { SLIM_TKOFF_DOM0M_genEnrollReq, 14520, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_genEnrollReq, SLIM_TKLEN_DOM0M_genEnrollReq },
	8, {0x00000800} /* Crypto */ },
#ifdef SLIM_CONFIG_USE_COMPUTEDSTYLE
{ { SLIM_TKOFF_DOM0M_getComputedStyle, 21157, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_getComputedStyle, SLIM_TKLEN_DOM0M_getComputedStyle },
	2, {0x00002000} /* Window */ },
#endif
{ { SLIM_TKOFF_DOM0M_go, 14695, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_go, SLIM_TKLEN_DOM0M_go },
	1, {0x00000002} /* History */ },
{ { SLIM_TKOFF_DOM0M_handleEvent, 49750, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_handleEvent, SLIM_TKLEN_DOM0M_handleEvent },
	0, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_home, 51964, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_home, SLIM_TKLEN_DOM0M_home },
	0, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_javaEnabled, 27902, SLIM_TKID_DOM0M_scroll, SLIM_TKID_DOM0M_javaEnabled, SLIM_TKLEN_DOM0M_javaEnabled },
	0, {0x00000020} /* Navigator */ },
{ { SLIM_TKOFF_DOM0M_keyGen, 63892, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_keyGen, SLIM_TKLEN_DOM0M_keyGen },
	7, {0x00000800} /* Crypto */ },
{ { SLIM_TKOFF_DOM0M_moveBy, 61195, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_moveBy, SLIM_TKLEN_DOM0M_moveBy },
	2, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_moveTo, 46604, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_moveTo, SLIM_TKLEN_DOM0M_moveTo },
	2, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_open, 25194, SLIM_TKID_DOM0M_version, SLIM_TKID_DOM0M_open, SLIM_TKLEN_DOM0M_open },
	3, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_parseFromString, 14309, SLIM_TKID_DOM0M_savePreferences, SLIM_TKID_DOM0M_parseFromString, SLIM_TKLEN_DOM0M_parseFromString },
	2, {0x00010000} /* DOMParser */ },
{ { SLIM_TKOFF_DOM0M_preference, 5206, SLIM_TKID_DOM0M_resizeBy, SLIM_TKID_DOM0M_preference, SLIM_TKLEN_DOM0M_preference },
	1, {0x00000020} /* Navigator */ },
{ { SLIM_TKOFF_DOM0M_print, 25670, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_print, SLIM_TKLEN_DOM0M_print },
	0, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_prompt, 29019, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_prompt, SLIM_TKLEN_DOM0M_prompt },
	1, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_random, 33601, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_random, SLIM_TKLEN_DOM0M_random },
	1, {0x00000800} /* Crypto */ },
{ { SLIM_TKOFF_DOM0M_refresh, 57585, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_refresh, SLIM_TKLEN_DOM0M_refresh },
	1, {0x00000080} /* PluginArray */ },
{ { SLIM_TKOFF_DOM0M_releaseEvent, 53483, SLIM_TKID_DOM0M_resizeTo, SLIM_TKID_DOM0M_releaseEvent, SLIM_TKLEN_DOM0M_releaseEvent },
	0, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_reload, 32727, SLIM_TKID_DOM0M_routeEvent, SLIM_TKID_DOM0M_reload, SLIM_TKLEN_DOM0M_reload },
	0, {0x00000004} /* Location */ },
{ { SLIM_TKOFF_DOM0M_removeEventListener, 20691, SLIM_TKID_DOM0M_valueOf, SLIM_TKID_DOM0M_removeEventListener, SLIM_TKLEN_DOM0M_removeEventListener },
	3, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_replace, 25212, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_replace, SLIM_TKLEN_DOM0M_replace },
	1, {0x00000004} /* Location */ },
{ { SLIM_TKOFF_DOM0M_resizeBy, 57673, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_resizeBy, SLIM_TKLEN_DOM0M_resizeBy },
	2, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_resizeTo, 9960, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_resizeTo, SLIM_TKLEN_DOM0M_resizeTo },
	2, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_routeEvent, 34590, SLIM_TKID_DOM0M_setInterval, SLIM_TKID_DOM0M_routeEvent, SLIM_TKLEN_DOM0M_routeEvent },
	0, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_savePreferences, 30571, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_savePreferences, SLIM_TKLEN_DOM0M_savePreferences },
	0, {0x00000020} /* Navigator */ },
{ { SLIM_TKOFF_DOM0M_scroll, 50183, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_scroll, SLIM_TKLEN_DOM0M_scroll },
	2, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_scrollBy, 25186, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_scrollBy, SLIM_TKLEN_DOM0M_scrollBy },
	2, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_scrollTo, 45417, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_scrollTo, SLIM_TKLEN_DOM0M_scrollTo },
	2, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_serializeToString, 24343, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_serializeToString, SLIM_TKLEN_DOM0M_serializeToString },
	1, {0x00008000} /* XMLSerializer */ },
{ { SLIM_TKOFF_DOM0M_setInterval, 37251, SLIM_TKID_DOM0M_stop, SLIM_TKID_DOM0M_setInterval, SLIM_TKLEN_DOM0M_setInterval },
	6, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_setTimeout, 38065, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_setTimeout, SLIM_TKLEN_DOM0M_setTimeout },
	6, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_signText, 47164, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_signText, SLIM_TKLEN_DOM0M_signText },
	2, {0x00000800} /* Crypto */ },
{ { SLIM_TKOFF_DOM0M_stop, 41151, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_stop, SLIM_TKLEN_DOM0M_stop },
	0, {0x00002000} /* Window */ },
{ { SLIM_TKOFF_DOM0M_taintEnabled, 63414, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_taintEnabled, SLIM_TKLEN_DOM0M_taintEnabled },
	0, {0x00000020} /* Navigator */ },
{ { SLIM_TKOFF_DOM0M_toString, 54543, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_toString, SLIM_TKLEN_DOM0M_toString },
	0, {0x0001ffff} /* Bar, History, Location, MimeTypeArray, MimeType, Navigator, NetFront, PluginArray, Plugin, Screen, WindowCollection, Crypto, External, Window, Event, XMLSerializer, DOMParser */ },
{ { SLIM_TKOFF_DOM0M_valueOf, 39912, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_valueOf, SLIM_TKLEN_DOM0M_valueOf },
	0, {0x0001ffff} /* Bar, History, Location, MimeTypeArray, MimeType, Navigator, NetFront, PluginArray, Plugin, Screen, WindowCollection, Crypto, External, Window, Event, XMLSerializer, DOMParser */ },
{ { SLIM_TKOFF_DOM0M_version, 5980, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM0M_version, SLIM_TKLEN_DOM0M_version },
	0, {0x00000040} /* NetFront */ },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_DOM0M[] = {
	SLIM_TKID_DOM0M_addEventListener,
	SLIM_TKID_DOM0M_moveTo,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_back,
	SLIM_TKID_DOM0M_prompt,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_print,
	SLIM_TKID_DOM0M_serializeToString,
	SLIM_TKID_DOM0M_AddFavorite,
	SLIM_TKID_DOM0M_detachEvent,
	SLIM_TKID_DOM0M_confirm,
	SLIM_TKID_DOM0M_focus,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_keyGen,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_clearTimeout,
	SLIM_TKID_DOM0M_genEnrollReq,
	SLIM_TKID_DOM0M_javaEnabled,
	SLIM_TKID_DOM0M_blur,
	SLIM_TKID_DOM0M_scrollTo,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_toString,
	SLIM_TKID_DOM0M_close,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_attachEvent,
	SLIM_TKID_DOM0M_disableExternalCapture,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_clearInterval,
	SLIM_TKID_DOM0M_assign,
	SLIM_TKID_DOM0M_open,
	SLIM_TKID_DOM0M_replace,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_refresh,
	SLIM_TOKEN_NONEXT,
#ifdef SLIM_CONFIG_USE_HBBTV
	SLIM_TKID_DOM0M_debug,
#else
	SLIM_TKID_DOM0M_setTimeout,
#endif
	SLIM_TKID_DOM0M_home,
	SLIM_TKID_DOM0M_alert,
	SLIM_TKID_DOM0M_moveBy,
	SLIM_TKID_DOM0M_reload,
	SLIM_TKID_DOM0M_enableExternalCapture,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_signText,
	SLIM_TKID_DOM0M_forward,
	SLIM_TKID_DOM0M_parseFromString,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM0M_go,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_DOM0M = {
	sizeof(TDOM0MethodInfo), 47, 0
};

TDOM0MethodInfo *
DOM0MethodInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_DOM0M,
		(slim_char *)cSlim_TokenName_DOM0M, (slim_byte *)cSlim_Token_DOM0M,
		(slim_short *)cSlim_TokenHashTable_DOM0M, in_s, in_slen);
}
