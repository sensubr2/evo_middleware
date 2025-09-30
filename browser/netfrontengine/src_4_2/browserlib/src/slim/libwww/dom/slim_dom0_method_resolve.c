/*
	slim_dom0_method_resolve.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

#include <slim/www/dom.h>
#include <slim/private/www/dom0bind.h>

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_DOM0IFName[] =
{
	SLIM_T("Bar"),
	SLIM_T("History"),
	SLIM_T("Location"),
	SLIM_T("MimeTypeArray"),
	SLIM_T("MimeType"),
	SLIM_T("PositionError"),
	SLIM_T("Navigator"),
	SLIM_T("NetFront"),
	SLIM_T("PluginArray"),
	SLIM_T("Plugin"),
	SLIM_T("Screen"),
	SLIM_T("WindowCollection"),
	SLIM_T("Crypto"),
	SLIM_T("External"),
	SLIM_T("Storage"),
	SLIM_T("Window"),
	SLIM_T("Event"),
};

SLIM_PRIVATE SLIM_ROM TDOMMethodProcInfo cSlim_DOM0Method_Proc[SLIM_TOKEN_DOM0M_TOKENS] =
{
	{SLIM_TKNAM_DOM0M_AddFavorite, DOM0_Method_AddFavorite, 1, DOM0_MethodPreCheck},	/* AddFavorite */
	{SLIM_TKNAM_DOM0M_addEventListener, DOM0_Method_addEventListener, 3, DOM0_MethodPreCheck},	/* addEventListener */
	{SLIM_TKNAM_DOM0M_alert, DOM0_Method_alert, 1, DOM0_MethodPreCheck},	/* alert */
	{SLIM_TKNAM_DOM0M_assign, DOM0_Method_assign, 1, DOM0_MethodPreCheck},	/* assign */
	{SLIM_TKNAM_DOM0M_attachEvent, DOM0_Method_attachEvent, 2, DOM0_MethodPreCheck},	/* attachEvent */
	{SLIM_TKNAM_DOM0M_back, DOM0_Method_back, 0, DOM0_MethodPreCheck},	/* back */
	{SLIM_TKNAM_DOM0M_blur, DOM0_Method_blur, 0, DOM0_MethodPreCheck},	/* blur */
	{SLIM_TKNAM_DOM0M_captureEvents, DOM0_Method_captureEvents, 0, DOM0_MethodPreCheck},	/* captureEvents */
	{SLIM_TKNAM_DOM0M_clear, DOM0_Method_clear, 0, DOM0_MethodPreCheck},	/* clear */
	{SLIM_TKNAM_DOM0M_clearInterval, DOM0_Method_clearInterval, 1, DOM0_MethodPreCheck},	/* clearInterval */
	{SLIM_TKNAM_DOM0M_clearTimeout, DOM0_Method_clearTimeout, 1, DOM0_MethodPreCheck},	/* clearTimeout */
	{SLIM_TKNAM_DOM0M_clearTimer, DOM0_Method_clearTimer, 1, DOM0_MethodPreCheck},	/* clearTimer */
	{SLIM_TKNAM_DOM0M_close, DOM0_Method_close, 0, DOM0_MethodPreCheck},	/* close */
	{SLIM_TKNAM_DOM0M_confirm, DOM0_Method_confirm, 1, DOM0_MethodPreCheck},	/* confirm */
	{SLIM_TKNAM_DOM0M_debug, DOM0_Method_debug, 1, DOM0_MethodPreCheck},	/* debug */
	{SLIM_TKNAM_DOM0M_detachEvent, DOM0_Method_detachEvent, 2, DOM0_MethodPreCheck},	/* detachEvent */
	{SLIM_TKNAM_DOM0M_disableExternalCapture, DOM0_Method_disableExternalCapture, 0, DOM0_MethodPreCheck},	/* disableExternalCapture */
	{SLIM_TKNAM_DOM0M_dispatchEvent, DOM0_Method_dispatchEvent, 1, DOM0_MethodPreCheck},	/* dispatchEvent */
	{SLIM_TKNAM_DOM0M_enableExternalCapture, DOM0_Method_enableExternalCapture, 0, DOM0_MethodPreCheck},	/* enableExternalCapture */
	{SLIM_TKNAM_DOM0M_find, DOM0_Method_find, 3, DOM0_MethodPreCheck},	/* find */
	{SLIM_TKNAM_DOM0M_focus, DOM0_Method_focus, 0, DOM0_MethodPreCheck},	/* focus */
	{SLIM_TKNAM_DOM0M_forward, DOM0_Method_forward, 0, DOM0_MethodPreCheck},	/* forward */
	{SLIM_TKNAM_DOM0M_genEnrollReq, DOM0_Method_genEnrollReq, 8, DOM0_MethodPreCheck},	/* genEnrollReq */
	{SLIM_TKNAM_DOM0M_getComputedStyle, DOM0_Method_getComputedStyle, 2, DOM0_MethodPreCheck},	/* getComputedStyle */
	{SLIM_TKNAM_DOM0M_getItem, DOM0_Method_getItem, 1, DOM0_MethodPreCheck},	/* getItem */
	{SLIM_TKNAM_DOM0M_go, DOM0_Method_go, 1, DOM0_MethodPreCheck},	/* go */
	{SLIM_TKNAM_DOM0M_handleEvent, DOM0_Method_handleEvent, 0, DOM0_MethodPreCheck},	/* handleEvent */
	{SLIM_TKNAM_DOM0M_home, DOM0_Method_home, 0, DOM0_MethodPreCheck},	/* home */
	{SLIM_TKNAM_DOM0M_javaEnabled, DOM0_Method_javaEnabled, 0, DOM0_MethodPreCheck},	/* javaEnabled */
	{SLIM_TKNAM_DOM0M_key, DOM0_Method_key, 1, DOM0_MethodPreCheck},	/* key */
	{SLIM_TKNAM_DOM0M_keyGen, DOM0_Method_keyGen, 7, DOM0_MethodPreCheck},	/* keyGen */
	{SLIM_TKNAM_DOM0M_moveBy, DOM0_Method_moveBy, 2, DOM0_MethodPreCheck},	/* moveBy */
	{SLIM_TKNAM_DOM0M_moveTo, DOM0_Method_moveTo, 2, DOM0_MethodPreCheck},	/* moveTo */
	{SLIM_TKNAM_DOM0M_open, DOM0_Method_open, 3, DOM0_MethodPreCheck},	/* open */
	{SLIM_TKNAM_DOM0M_openURL, DOM0_Method_openURL, 1, DOM0_MethodPreCheck},	/* openURL */
	{SLIM_TKNAM_DOM0M_postMessage, DOM0_Method_postMessage, 2, DOM0_MethodPreCheck},	/* postMessage */
	{SLIM_TKNAM_DOM0M_preference, DOM0_Method_preference, 1, DOM0_MethodPreCheck},	/* preference */
	{SLIM_TKNAM_DOM0M_print, DOM0_Method_print, 0, DOM0_MethodPreCheck},	/* print */
	{SLIM_TKNAM_DOM0M_prompt, DOM0_Method_prompt, 1, DOM0_MethodPreCheck},	/* prompt */
	{SLIM_TKNAM_DOM0M_pushState, DOM0_Method_pushState, 2, DOM0_MethodPreCheck},	/* pushState */
	{SLIM_TKNAM_DOM0M_random, DOM0_Method_random, 1, DOM0_MethodPreCheck},	/* random */
	{SLIM_TKNAM_DOM0M_refresh, DOM0_Method_refresh, 1, DOM0_MethodPreCheck},	/* refresh */
	{SLIM_TKNAM_DOM0M_releaseEvent, DOM0_Method_releaseEvent, 0, DOM0_MethodPreCheck},	/* releaseEvent */
	{SLIM_TKNAM_DOM0M_reload, DOM0_Method_reload, 0, DOM0_MethodPreCheck},	/* reload */
	{SLIM_TKNAM_DOM0M_removeEventListener, DOM0_Method_removeEventListener, 3, DOM0_MethodPreCheck},	/* removeEventListener */
	{SLIM_TKNAM_DOM0M_removeItem, DOM0_Method_removeItem, 1, DOM0_MethodPreCheck},	/* removeItem */
	{SLIM_TKNAM_DOM0M_replace, DOM0_Method_replace, 1, DOM0_MethodPreCheck},	/* replace */
	{SLIM_TKNAM_DOM0M_replaceState, DOM0_Method_replaceState, 2, DOM0_MethodPreCheck},	/* replaceState */
	{SLIM_TKNAM_DOM0M_requestFocus, DOM0_Method_requestFocus, 0, DOM0_MethodPreCheck},	/* requestFocus */
	{SLIM_TKNAM_DOM0M_resizeBy, DOM0_Method_resizeBy, 2, DOM0_MethodPreCheck},	/* resizeBy */
	{SLIM_TKNAM_DOM0M_resizeTo, DOM0_Method_resizeTo, 2, DOM0_MethodPreCheck},	/* resizeTo */
	{SLIM_TKNAM_DOM0M_routeEvent, DOM0_Method_routeEvent, 0, DOM0_MethodPreCheck},	/* routeEvent */
	{SLIM_TKNAM_DOM0M_savePreferences, DOM0_Method_savePreferences, 0, DOM0_MethodPreCheck},	/* savePreferences */
	{SLIM_TKNAM_DOM0M_scroll, DOM0_Method_scroll, 2, DOM0_MethodPreCheck},	/* scroll */
	{SLIM_TKNAM_DOM0M_scrollBy, DOM0_Method_scrollBy, 2, DOM0_MethodPreCheck},	/* scrollBy */
	{SLIM_TKNAM_DOM0M_scrollTo, DOM0_Method_scrollTo, 2, DOM0_MethodPreCheck},	/* scrollTo */
	{SLIM_TKNAM_DOM0M_setInterval, DOM0_Method_setInterval, 6, DOM0_MethodPreCheck},	/* setInterval */
	{SLIM_TKNAM_DOM0M_setItem, DOM0_Method_setItem, 2, DOM0_MethodPreCheck},	/* setItem */
	{SLIM_TKNAM_DOM0M_setTimeout, DOM0_Method_setTimeout, 6, DOM0_MethodPreCheck},	/* setTimeout */
	{SLIM_TKNAM_DOM0M_setTimer, DOM0_Method_setTimer, 6, DOM0_MethodPreCheck},	/* setTimer */
	{SLIM_TKNAM_DOM0M_signText, DOM0_Method_signText, 2, DOM0_MethodPreCheck},	/* signText */
	{SLIM_TKNAM_DOM0M_stop, DOM0_Method_stop, 0, DOM0_MethodPreCheck},	/* stop */
	{SLIM_TKNAM_DOM0M_taintEnabled, DOM0_Method_taintEnabled, 0, DOM0_MethodPreCheck},	/* taintEnabled */
	{SLIM_TKNAM_DOM0M_toString, DOM0_Method_toString, 0, DOM0_MethodPreCheck},	/* toString */
	{SLIM_TKNAM_DOM0M_valueOf, DOM0_Method_valueOf, 0, DOM0_MethodPreCheck},	/* valueOf */
	{SLIM_TKNAM_DOM0M_version, DOM0_Method_version, 0, DOM0_MethodPreCheck},	/* version */
};

void
TDOMModuleEntry_SetDOM0IFNameTable(TDOMModuleEntry *self)
{
	self->fIFNameTable = (slim_char **)cSlim_DOM0IFName;
}

void
TDOMModuleEntry_SetDOM0MethodProcTable(TDOMModuleEntry *self)
{
	self->fMethodProcTable = (TDOMMethodProcInfo *)cSlim_DOM0Method_Proc;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* !SLIM_CONFIG_LOOM */

