/*
	loom_dom0_method_resolve.c
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom0bind.h>


#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_DOM0IFName[] =
{
	SLIM_T("Bar"),
	SLIM_T("History"),
	SLIM_T("Location"),
	SLIM_T("MimeTypeArray"),
	SLIM_T("MimeType"),
	SLIM_T("PositionError"),
	SLIM_T("Geolocation"),
	SLIM_T("Navigator"),
	SLIM_T("NetFront"),
	SLIM_T("PluginArray"),
	SLIM_T("Plugin"),
	SLIM_T("Screen"),
	SLIM_T("WindowCollection"),
	SLIM_T("Crypto"),
	SLIM_T("External"),
	SLIM_T("Storage"),
	SLIM_T("JSdebugerConsole"),
	SLIM_T("Window"),
	SLIM_T("Event"),
	SLIM_T("XMLSerializer"),
	SLIM_T("DOMParser"),
};

SLIM_PRIVATE SLIM_ROM TDOMMethodProcInfo cSlim_DOM0Method_Proc[SLIM_TOKEN_DOM0M_TOKENS] =
{
	{SLIM_TKNAM_DOM0M_AddFavorite, DOM0_Method_AddFavorite, 1, DOM0_MethodPreCheck, DOM0__method__AddFavorite__ProcArray, sii_nil},	/* AddFavorite */
	{SLIM_TKNAM_DOM0M_addEventListener, DOM0_Method_addEventListener, 3, DOM0_MethodPreCheck, DOM0__method__addEventListener__ProcArray, sii_nil},	/* addEventListener */
	{SLIM_TKNAM_DOM0M_alert, DOM0_Method_alert, 1, DOM0_MethodPreCheck, DOM0__method__alert__ProcArray, sii_nil},	/* alert */
	{SLIM_TKNAM_DOM0M_assert, DOM0_Method_assert, 1, DOM0_MethodPreCheck, DOM0__method__assert__ProcArray, sii_nil},	/* assert */
	{SLIM_TKNAM_DOM0M_assign, DOM0_Method_assign, 1, DOM0_MethodPreCheck, DOM0__method__assign__ProcArray, sii_nil},	/* assign */
	{SLIM_TKNAM_DOM0M_attachEvent, DOM0_Method_attachEvent, 2, DOM0_MethodPreCheck, DOM0__method__attachEvent__ProcArray, sii_nil},	/* attachEvent */
	{SLIM_TKNAM_DOM0M_back, DOM0_Method_back, 0, DOM0_MethodPreCheck, DOM0__method__back__ProcArray, sii_nil},	/* back */
	{SLIM_TKNAM_DOM0M_blur, DOM0_Method_blur, 0, DOM0_MethodPreCheck, DOM0__method__blur__ProcArray, sii_nil},	/* blur */
	{SLIM_TKNAM_DOM0M_captureEvents, DOM0_Method_captureEvents, 0, DOM0_MethodPreCheck, DOM0__method__captureEvents__ProcArray, sii_nil},	/* captureEvents */
	{SLIM_TKNAM_DOM0M_clear, DOM0_Method_clear, 0, DOM0_MethodPreCheck, DOM0__method__clear__ProcArray, sii_nil},	/* clear */
	{SLIM_TKNAM_DOM0M_clearInterval, DOM0_Method_clearInterval, 1, DOM0_MethodPreCheck, DOM0__method__clearInterval__ProcArray, sii_nil},	/* clearInterval */
	{SLIM_TKNAM_DOM0M_clearTimeout, DOM0_Method_clearTimeout, 1, DOM0_MethodPreCheck, DOM0__method__clearTimeout__ProcArray, sii_nil},	/* clearTimeout */
	{SLIM_TKNAM_DOM0M_clearTimer, DOM0_Method_clearTimer, 1, DOM0_MethodPreCheck, DOM0__method__clearTimer__ProcArray, sii_nil},	/* clearTimer */
	{SLIM_TKNAM_DOM0M_clearWatch, DOM0_Method_clearWatch, 1, DOM0_MethodPreCheck, DOM0__method__clearWatch__ProcArray, sii_nil},	/* clearWatch */
	{SLIM_TKNAM_DOM0M_close, DOM0_Method_close, 0, DOM0_MethodPreCheck, DOM0__method__close__ProcArray, sii_nil},	/* close */
	{SLIM_TKNAM_DOM0M_confirm, DOM0_Method_confirm, 1, DOM0_MethodPreCheck, DOM0__method__confirm__ProcArray, sii_nil},	/* confirm */
	{SLIM_TKNAM_DOM0M_count, DOM0_Method_count, 1, DOM0_MethodPreCheck, DOM0__method__count__ProcArray, sii_nil},	/* count */
	{SLIM_TKNAM_DOM0M_debug, DOM0_Method_debug, 1, DOM0_MethodPreCheck, DOM0__method__debug__ProcArray, sii_nil},	/* debug */
	{SLIM_TKNAM_DOM0M_detachEvent, DOM0_Method_detachEvent, 2, DOM0_MethodPreCheck, DOM0__method__detachEvent__ProcArray, sii_nil},	/* detachEvent */
	{SLIM_TKNAM_DOM0M_dir, DOM0_Method_dir, 0, DOM0_MethodPreCheck, DOM0__method__dir__ProcArray, sii_nil},	/* dir */
	{SLIM_TKNAM_DOM0M_dirxml, DOM0_Method_dirxml, 1, DOM0_MethodPreCheck, DOM0__method__dirxml__ProcArray, sii_nil},	/* dirxml */
	{SLIM_TKNAM_DOM0M_disableExternalCapture, DOM0_Method_disableExternalCapture, 0, DOM0_MethodPreCheck, DOM0__method__disableExternalCapture__ProcArray, sii_nil},	/* disableExternalCapture */
	{SLIM_TKNAM_DOM0M_dispatchEvent, DOM0_Method_dispatchEvent, 1, DOM0_MethodPreCheck, DOM0__method__dispatchEvent__ProcArray, sii_nil},	/* dispatchEvent */
	{SLIM_TKNAM_DOM0M_enableExternalCapture, DOM0_Method_enableExternalCapture, 0, DOM0_MethodPreCheck, DOM0__method__enableExternalCapture__ProcArray, sii_nil},	/* enableExternalCapture */
	{SLIM_TKNAM_DOM0M_error, DOM0_Method_error, 1, DOM0_MethodPreCheck, DOM0__method__error__ProcArray, sii_nil},	/* error */
	{SLIM_TKNAM_DOM0M_exception, DOM0_Method_exception, 1, DOM0_MethodPreCheck, DOM0__method__exception__ProcArray, sii_nil},	/* exception */
	{SLIM_TKNAM_DOM0M_find, DOM0_Method_find, 3, DOM0_MethodPreCheck, DOM0__method__find__ProcArray, sii_nil},	/* find */
	{SLIM_TKNAM_DOM0M_focus, DOM0_Method_focus, 0, DOM0_MethodPreCheck, DOM0__method__focus__ProcArray, sii_nil},	/* focus */
	{SLIM_TKNAM_DOM0M_forward, DOM0_Method_forward, 0, DOM0_MethodPreCheck, DOM0__method__forward__ProcArray, sii_nil},	/* forward */
	{SLIM_TKNAM_DOM0M_genEnrollReq, DOM0_Method_genEnrollReq, 8, DOM0_MethodPreCheck, DOM0__method__genEnrollReq__ProcArray, sii_nil},	/* genEnrollReq */
	{SLIM_TKNAM_DOM0M_getComputedStyle, DOM0_Method_getComputedStyle, 2, DOM0_MethodPreCheck, DOM0__method__getComputedStyle__ProcArray, sii_nil},	/* getComputedStyle */
	{SLIM_TKNAM_DOM0M_getCurrentPosition, DOM0_Method_getCurrentPosition, 3, DOM0_MethodPreCheck, DOM0__method__getCurrentPosition__ProcArray, sii_nil},	/* getCurrentPosition */
	{SLIM_TKNAM_DOM0M_getItem, DOM0_Method_getItem, 1, DOM0_MethodPreCheck, DOM0__method__getItem__ProcArray, sii_nil},	/* getItem */
	{SLIM_TKNAM_DOM0M_go, DOM0_Method_go, 1, DOM0_MethodPreCheck, DOM0__method__go__ProcArray, sii_nil},	/* go */
	{SLIM_TKNAM_DOM0M_group, DOM0_Method_group, 1, DOM0_MethodPreCheck, DOM0__method__group__ProcArray, sii_nil},	/* group */
	{SLIM_TKNAM_DOM0M_groupCollapsed, DOM0_Method_groupCollapsed, 1, DOM0_MethodPreCheck, DOM0__method__groupCollapsed__ProcArray, sii_nil},	/* groupCollapsed */
	{SLIM_TKNAM_DOM0M_groupEnd, DOM0_Method_groupEnd, 1, DOM0_MethodPreCheck, DOM0__method__groupEnd__ProcArray, sii_nil},	/* groupEnd */
	{SLIM_TKNAM_DOM0M_handleEvent, DOM0_Method_handleEvent, 0, DOM0_MethodPreCheck, DOM0__method__handleEvent__ProcArray, sii_nil},	/* handleEvent */
	{SLIM_TKNAM_DOM0M_home, DOM0_Method_home, 0, DOM0_MethodPreCheck, DOM0__method__home__ProcArray, sii_nil},	/* home */
	{SLIM_TKNAM_DOM0M_info, DOM0_Method_info, 1, DOM0_MethodPreCheck, DOM0__method__info__ProcArray, sii_nil},	/* info */
	{SLIM_TKNAM_DOM0M_javaEnabled, DOM0_Method_javaEnabled, 0, DOM0_MethodPreCheck, DOM0__method__javaEnabled__ProcArray, sii_nil},	/* javaEnabled */
	{SLIM_TKNAM_DOM0M_key, DOM0_Method_key, 1, DOM0_MethodPreCheck, DOM0__method__key__ProcArray, sii_nil},	/* key */
	{SLIM_TKNAM_DOM0M_keyGen, DOM0_Method_keyGen, 7, DOM0_MethodPreCheck, DOM0__method__keyGen__ProcArray, sii_nil},	/* keyGen */
	{SLIM_TKNAM_DOM0M_log, DOM0_Method_log, 1, DOM0_MethodPreCheck, DOM0__method__log__ProcArray, sii_nil},	/* log */
	{SLIM_TKNAM_DOM0M_moveBy, DOM0_Method_moveBy, 2, DOM0_MethodPreCheck, DOM0__method__moveBy__ProcArray, sii_nil},	/* moveBy */
	{SLIM_TKNAM_DOM0M_moveTo, DOM0_Method_moveTo, 2, DOM0_MethodPreCheck, DOM0__method__moveTo__ProcArray, sii_nil},	/* moveTo */
	{SLIM_TKNAM_DOM0M_open, DOM0_Method_open, 3, DOM0_MethodPreCheck, DOM0__method__open__ProcArray, sii_nil},	/* open */
	{SLIM_TKNAM_DOM0M_openURL, DOM0_Method_openURL, 1, DOM0_MethodPreCheck, DOM0__method__openURL__ProcArray, sii_nil},	/* openURL */
	{SLIM_TKNAM_DOM0M_parseFromString, DOM0_Method_parseFromString, 2, DOM0_MethodPreCheck, DOM0__method__parseFromString__ProcArray, sii_nil},	/* parseFromString */
	{SLIM_TKNAM_DOM0M_postMessage, DOM0_Method_postMessage, 2, DOM0_MethodPreCheck, DOM0__method__postMessage__ProcArray, sii_nil},	/* postMessage */
	{SLIM_TKNAM_DOM0M_preference, DOM0_Method_preference, 1, DOM0_MethodPreCheck, DOM0__method__preference__ProcArray, sii_nil},	/* preference */
	{SLIM_TKNAM_DOM0M_print, DOM0_Method_print, 0, DOM0_MethodPreCheck, DOM0__method__print__ProcArray, sii_nil},	/* print */
	{SLIM_TKNAM_DOM0M_profile, DOM0_Method_profile, 0, DOM0_MethodPreCheck, DOM0__method__profile__ProcArray, sii_nil},	/* profile */
	{SLIM_TKNAM_DOM0M_profileEnd, DOM0_Method_profileEnd, 0, DOM0_MethodPreCheck, DOM0__method__profileEnd__ProcArray, sii_nil},	/* profileEnd */
	{SLIM_TKNAM_DOM0M_prompt, DOM0_Method_prompt, 1, DOM0_MethodPreCheck, DOM0__method__prompt__ProcArray, sii_nil},	/* prompt */
	{SLIM_TKNAM_DOM0M_pushState, DOM0_Method_pushState, 2, DOM0_MethodPreCheck, DOM0__method__pushState__ProcArray, sii_nil},	/* pushState */
	{SLIM_TKNAM_DOM0M_random, DOM0_Method_random, 1, DOM0_MethodPreCheck, DOM0__method__random__ProcArray, sii_nil},	/* random */
	{SLIM_TKNAM_DOM0M_refresh, DOM0_Method_refresh, 1, DOM0_MethodPreCheck, DOM0__method__refresh__ProcArray, sii_nil},	/* refresh */
	{SLIM_TKNAM_DOM0M_releaseEvent, DOM0_Method_releaseEvent, 0, DOM0_MethodPreCheck, DOM0__method__releaseEvent__ProcArray, sii_nil},	/* releaseEvent */
	{SLIM_TKNAM_DOM0M_reload, DOM0_Method_reload, 0, DOM0_MethodPreCheck, DOM0__method__reload__ProcArray, sii_nil},	/* reload */
	{SLIM_TKNAM_DOM0M_removeEventListener, DOM0_Method_removeEventListener, 3, DOM0_MethodPreCheck, DOM0__method__removeEventListener__ProcArray, sii_nil},	/* removeEventListener */
	{SLIM_TKNAM_DOM0M_removeItem, DOM0_Method_removeItem, 1, DOM0_MethodPreCheck, DOM0__method__removeItem__ProcArray, sii_nil},	/* removeItem */
	{SLIM_TKNAM_DOM0M_replace, DOM0_Method_replace, 1, DOM0_MethodPreCheck, DOM0__method__replace__ProcArray, sii_nil},	/* replace */
	{SLIM_TKNAM_DOM0M_replaceState, DOM0_Method_replaceState, 2, DOM0_MethodPreCheck, DOM0__method__replaceState__ProcArray, sii_nil},	/* replaceState */
	{SLIM_TKNAM_DOM0M_requestFocus, DOM0_Method_requestFocus, 0, DOM0_MethodPreCheck, DOM0__method__requestFocus__ProcArray, sii_nil},	/* requestFocus */
	{SLIM_TKNAM_DOM0M_resizeBy, DOM0_Method_resizeBy, 2, DOM0_MethodPreCheck, DOM0__method__resizeBy__ProcArray, sii_nil},	/* resizeBy */
	{SLIM_TKNAM_DOM0M_resizeTo, DOM0_Method_resizeTo, 2, DOM0_MethodPreCheck, DOM0__method__resizeTo__ProcArray, sii_nil},	/* resizeTo */
	{SLIM_TKNAM_DOM0M_routeEvent, DOM0_Method_routeEvent, 0, DOM0_MethodPreCheck, DOM0__method__routeEvent__ProcArray, sii_nil},	/* routeEvent */
	{SLIM_TKNAM_DOM0M_savePreferences, DOM0_Method_savePreferences, 0, DOM0_MethodPreCheck, DOM0__method__savePreferences__ProcArray, sii_nil},	/* savePreferences */
	{SLIM_TKNAM_DOM0M_scroll, DOM0_Method_scroll, 2, DOM0_MethodPreCheck, DOM0__method__scroll__ProcArray, sii_nil},	/* scroll */
	{SLIM_TKNAM_DOM0M_scrollBy, DOM0_Method_scrollBy, 2, DOM0_MethodPreCheck, DOM0__method__scrollBy__ProcArray, sii_nil},	/* scrollBy */
	{SLIM_TKNAM_DOM0M_scrollTo, DOM0_Method_scrollTo, 2, DOM0_MethodPreCheck, DOM0__method__scrollTo__ProcArray, sii_nil},	/* scrollTo */
	{SLIM_TKNAM_DOM0M_serializeToString, DOM0_Method_serializeToString, 1, DOM0_MethodPreCheck, DOM0__method__serializeToString__ProcArray, sii_nil},	/* serializeToString */
	{SLIM_TKNAM_DOM0M_setInterval, DOM0_Method_setInterval, 6, DOM0_MethodPreCheck, DOM0__method__setInterval__ProcArray, sii_nil},	/* setInterval */
	{SLIM_TKNAM_DOM0M_setItem, DOM0_Method_setItem, 2, DOM0_MethodPreCheck, DOM0__method__setItem__ProcArray, sii_nil},	/* setItem */
	{SLIM_TKNAM_DOM0M_setTimeout, DOM0_Method_setTimeout, 6, DOM0_MethodPreCheck, DOM0__method__setTimeout__ProcArray, sii_nil},	/* setTimeout */
	{SLIM_TKNAM_DOM0M_setTimer, DOM0_Method_setTimer, 6, DOM0_MethodPreCheck, DOM0__method__setTimer__ProcArray, sii_nil},	/* setTimer */
	{SLIM_TKNAM_DOM0M_signText, DOM0_Method_signText, 2, DOM0_MethodPreCheck, DOM0__method__signText__ProcArray, sii_nil},	/* signText */
	{SLIM_TKNAM_DOM0M_stop, DOM0_Method_stop, 0, DOM0_MethodPreCheck, DOM0__method__stop__ProcArray, sii_nil},	/* stop */
	{SLIM_TKNAM_DOM0M_table, DOM0_Method_table, 1, DOM0_MethodPreCheck, DOM0__method__table__ProcArray, sii_nil},	/* table */
	{SLIM_TKNAM_DOM0M_taintEnabled, DOM0_Method_taintEnabled, 0, DOM0_MethodPreCheck, DOM0__method__taintEnabled__ProcArray, sii_nil},	/* taintEnabled */
	{SLIM_TKNAM_DOM0M_time, DOM0_Method_time, 1, DOM0_MethodPreCheck, DOM0__method__time__ProcArray, sii_nil},	/* time */
	{SLIM_TKNAM_DOM0M_timeEnd, DOM0_Method_timeEnd, 1, DOM0_MethodPreCheck, DOM0__method__timeEnd__ProcArray, sii_nil},	/* timeEnd */
	{SLIM_TKNAM_DOM0M_toString, DOM0_Method_toString, 0, DOM0_MethodPreCheck, DOM0__method__toString__ProcArray, sii_nil},	/* toString */
	{SLIM_TKNAM_DOM0M_trace, DOM0_Method_trace, 1, DOM0_MethodPreCheck, DOM0__method__trace__ProcArray, sii_nil},	/* trace */
	{SLIM_TKNAM_DOM0M_valueOf, DOM0_Method_valueOf, 0, DOM0_MethodPreCheck, DOM0__method__valueOf__ProcArray, sii_nil},	/* valueOf */
	{SLIM_TKNAM_DOM0M_version, DOM0_Method_version, 0, DOM0_MethodPreCheck, DOM0__method__version__ProcArray, sii_nil},	/* version */
	{SLIM_TKNAM_DOM0M_warn, DOM0_Method_warn, 1, DOM0_MethodPreCheck, DOM0__method__warn__ProcArray, sii_nil},	/* warn */
	{SLIM_TKNAM_DOM0M_watchPosition, DOM0_Method_watchPosition, 3, DOM0_MethodPreCheck, DOM0__method__watchPosition__ProcArray, sii_nil},	/* watchPosition */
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
#endif /* SLIM_CONFIG_LOOM */


