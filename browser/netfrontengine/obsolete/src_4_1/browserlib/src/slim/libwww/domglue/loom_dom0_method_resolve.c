/*
	slim_dom0_method_resolve.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom0bind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_DOM0IFName[] =
{
	SLIM_T("Bar"),
	SLIM_T("History"),
	SLIM_T("Location"),
	SLIM_T("MimeTypeArray"),
	SLIM_T("MimeType"),
	SLIM_T("Navigator"),
	SLIM_T("NetFront"),
	SLIM_T("PluginArray"),
	SLIM_T("Plugin"),
	SLIM_T("Screen"),
	SLIM_T("WindowCollection"),
	SLIM_T("Crypto"),
	SLIM_T("External"),
	SLIM_T("Window"),
	SLIM_T("Event"),
	SLIM_T("XMLSerializer"),
	SLIM_T("DOMParser"),
};

SLIM_PRIVATE SLIM_ROM TDOMMethodProcInfo cSlim_DOM0Method_Proc[SLIM_TOKEN_DOM0M_TOKENS] =
{
	{SLIM_TKNAM_DOM0M_AddFavorite, DOM0_Method_AddFavorite, 2, DOM0_MethodPreCheck, nivFHostWindow__method__AddFavorite__ProcArray, sii_nil },	/* AddFavorite */
	{SLIM_TKNAM_DOM0M_addEventListener, DOM0_Method_addEventListener, 3, DOM0_MethodPreCheck, DOM0__method__addEventListener__ProcArray, sii_nil},	/* addEventListener */
	{SLIM_TKNAM_DOM0M_alert, DOM0_Method_alert, 1, DOM0_MethodPreCheck, nivFHostWindow__method__alert__ProcArray, sii_nil },	/* alert */
	{SLIM_TKNAM_DOM0M_assign, DOM0_Method_assign, 1, DOM0_MethodPreCheck, nivFHostWindow__method__assign__ProcArray, sii_nil},	/* assign */
	{SLIM_TKNAM_DOM0M_attachEvent, DOM0_Method_attachEvent, 2, DOM0_MethodPreCheck, DOM0__method__attachEvent__ProcArray, sii_nil},	/* attachEvent */
	{SLIM_TKNAM_DOM0M_back, DOM0_Method_back, 0, DOM0_MethodPreCheck, nivFHostWindow__method__back__ProcArray, sii_nil },	/* back */
	{SLIM_TKNAM_DOM0M_blur, DOM0_Method_blur, 0, DOM0_MethodPreCheck, nivFHostWindow__method__blur__ProcArray, sii_nil },	/* blur */
	{SLIM_TKNAM_DOM0M_captureEvents, DOM0_Method_captureEvents, 0, DOM0_MethodPreCheck, nivFHostWindow__method__captureEvents__ProcArray, sii_nil },	/* captureEvents */
	{SLIM_TKNAM_DOM0M_clearInterval, DOM0_Method_clearInterval, 1, DOM0_MethodPreCheck, nivFHostWindow__method__clearInterval__ProcArray, sii_nil },	/* clearInterval */
	{SLIM_TKNAM_DOM0M_clearTimeout, DOM0_Method_clearTimeout, 1, DOM0_MethodPreCheck,  nivFHostWindow__method__clearTimeout__ProcArray, sii_nil },	/* clearTimeout */
	{SLIM_TKNAM_DOM0M_close, DOM0_Method_close, 0, DOM0_MethodPreCheck, nivFHostWindow__method__close__ProcArray, sii_nil},	/* close */
	{SLIM_TKNAM_DOM0M_confirm, DOM0_Method_confirm, 3, DOM0_MethodPreCheck, nivFHostWindow__method__confirm__ProcArray, sii_nil },	/* confirm */
	{SLIM_TKNAM_DOM0M_detachEvent, DOM0_Method_detachEvent, 2, DOM0_MethodPreCheck, DOM0__method__detachEvent__ProcArray, sii_nil},	/* detachEvent */
	{SLIM_TKNAM_DOM0M_disableExternalCapture, DOM0_Method_disableExternalCapture, 0, DOM0_MethodPreCheck, nivFHostWindow__method__disableExternalCapture__ProcArray, sii_nil },	/* disableExternalCapture */
	{SLIM_TKNAM_DOM0M_enableExternalCapture, DOM0_Method_enableExternalCapture, 0, DOM0_MethodPreCheck, nivFHostWindow__method__enableExternalCapture__ProcArray, sii_nil },	/* enableExternalCapture */
	{SLIM_TKNAM_DOM0M_find, DOM0_Method_find, 3, DOM0_MethodPreCheck, nivFHostWindow__method__find__ProcArray, sii_nil },	/* find */
	{SLIM_TKNAM_DOM0M_focus, DOM0_Method_focus, 0, DOM0_MethodPreCheck, nivFHostWindow__method__focus__ProcArray, sii_nil },	/* focus */
	{SLIM_TKNAM_DOM0M_forward, DOM0_Method_forward, 0, DOM0_MethodPreCheck, nivFHostWindow__method__forward__ProcArray, sii_nil },	/* forward */
	{SLIM_TKNAM_DOM0M_genEnrollReq, DOM0_Method_genEnrollReq, 8, DOM0_MethodPreCheck,  nivFHostWindow__method__genEnrollReq__ProcArray, sii_nil },	/* genEnrollReq */
	{SLIM_TKNAM_DOM0M_go, DOM0_Method_go, 1, DOM0_MethodPreCheck, nivFHostWindow__method__go__ProcArray, sii_nil },	/* go */
	{SLIM_TKNAM_DOM0M_handleEvent, DOM0_Method_handleEvent, 0, DOM0_MethodPreCheck,  nivFHostWindow__method__handleEvent__ProcArray, sii_nil },	/* handleEvent */
	{SLIM_TKNAM_DOM0M_home, DOM0_Method_home, 0, DOM0_MethodPreCheck,  nivFHostWindow__method__home__ProcArray, sii_nil },	/* home */
	{SLIM_TKNAM_DOM0M_javaEnabled, DOM0_Method_javaEnabled, 0, DOM0_MethodPreCheck, nivFHostWindow__method__javaEnabled__ProcArray, sii_nil },	/* javaEnabled */
	{SLIM_TKNAM_DOM0M_keyGen, DOM0_Method_keyGen, 7, DOM0_MethodPreCheck, nivFHostWindow__method__keyGen__ProcArray, sii_nil },	/* keyGen */
	{SLIM_TKNAM_DOM0M_moveBy, DOM0_Method_moveBy, 2, DOM0_MethodPreCheck, nivFHostWindow__method__moveBy__ProcArray, sii_nil },	/* moveBy */
	{SLIM_TKNAM_DOM0M_moveTo, DOM0_Method_moveTo, 2, DOM0_MethodPreCheck, nivFHostWindow__method__moveTo__ProcArray, sii_nil },	/* moveTo */
	{SLIM_TKNAM_DOM0M_open, DOM0_Method_open, 3, DOM0_MethodPreCheck, nivFHostWindow__method__open__ProcArray, sii_nil },	/* open */
	{SLIM_TKNAM_DOM0M_parseFromString, DOM0_Method_parseFromString, 2, DOM0_MethodPreCheck, nivFHostWindow__method__parseFromString__ProcArray, sii_nil },	/* parseFromString */
	{SLIM_TKNAM_DOM0M_preference, DOM0_Method_preference, 1, DOM0_MethodPreCheck, nivFHostWindow__method__preference__ProcArray, sii_nil },	/* preference */
	{SLIM_TKNAM_DOM0M_print, DOM0_Method_print, 0, DOM0_MethodPreCheck, nivFHostWindow__method__print__ProcArray, sii_nil },	/* print */
	{SLIM_TKNAM_DOM0M_prompt, DOM0_Method_prompt, 2, DOM0_MethodPreCheck, nivFHostWindow__method__prompt__ProcArray, sii_nil },	/* prompt */
	{SLIM_TKNAM_DOM0M_random, DOM0_Method_random, 1, DOM0_MethodPreCheck, nivFHostWindow__method__random__ProcArray, sii_nil },	/* random */
	{SLIM_TKNAM_DOM0M_refresh, DOM0_Method_refresh, 1, DOM0_MethodPreCheck, nivFHostWindow__method__refresh__ProcArray, sii_nil },	/* refresh */
	{SLIM_TKNAM_DOM0M_releaseEvent, DOM0_Method_releaseEvent, 0, DOM0_MethodPreCheck, nivFHostWindow__method__releaseEvent__ProcArray, sii_nil },	/* releaseEvent */
	{SLIM_TKNAM_DOM0M_reload, DOM0_Method_reload, 1, DOM0_MethodPreCheck, nivFHostWindow__method__reload__ProcArray, sii_nil},	/* reload */
	{SLIM_TKNAM_DOM0M_removeEventListener, DOM0_Method_removeEventListener, 3, DOM0_MethodPreCheck, DOM0__method__removeEventListener__ProcArray, sii_nil},	/* removeEventListener */
	{SLIM_TKNAM_DOM0M_replace, DOM0_Method_replace, 1, DOM0_MethodPreCheck, nivFHostWindow__method__replace__ProcArray, sii_nil},	/* replace */
	{SLIM_TKNAM_DOM0M_resizeBy, DOM0_Method_resizeBy, 2, DOM0_MethodPreCheck, nivFHostWindow__method__resizeBy__ProcArray, sii_nil},	/* resizeBy */
	{SLIM_TKNAM_DOM0M_resizeTo, DOM0_Method_resizeTo, 2, DOM0_MethodPreCheck, nivFHostWindow__method__resizeTo__ProcArray, sii_nil},	/* resizeTo */
	{SLIM_TKNAM_DOM0M_routeEvent, DOM0_Method_routeEvent, 0, DOM0_MethodPreCheck, nivFHostWindow__method__routeEvent__ProcArray, sii_nil},	/* routeEvent */
	{SLIM_TKNAM_DOM0M_savePreferences, DOM0_Method_savePreferences, 0, DOM0_MethodPreCheck, nivFHostWindow__method__savePreferences__ProcArray, sii_nil},	/* savePreferences */
	{SLIM_TKNAM_DOM0M_scroll, DOM0_Method_scroll, 2, DOM0_MethodPreCheck, nivFHostWindow__method__scroll__ProcArray, sii_nil},	/* scroll */
	{SLIM_TKNAM_DOM0M_scrollBy, DOM0_Method_scrollBy, 2, DOM0_MethodPreCheck, nivFHostWindow__method__scrollBy__ProcArray, sii_nil},	/* scrollBy */
	{SLIM_TKNAM_DOM0M_scrollTo, DOM0_Method_scrollTo, 2, DOM0_MethodPreCheck, nivFHostWindow__method__scrollTo__ProcArray, sii_nil},	/* scrollTo */
	{SLIM_TKNAM_DOM0M_serializeToString, DOM0_Method_serializeToString, 1, DOM0_MethodPreCheck, nivFHostWindow__method__serializeToString__ProcArray, sii_nil},	/* serializeToString */
	{SLIM_TKNAM_DOM0M_setInterval, DOM0_Method_setInterval, 6, DOM0_MethodPreCheck, nivFHostWindow__method__setInterval__ProcArray, sii_nil},	/* setInterval */
	{SLIM_TKNAM_DOM0M_setTimeout, DOM0_Method_setTimeout, 6, DOM0_MethodPreCheck, nivFHostWindow__method__setTimeout__ProcArray, sii_nil},	/* setTimeout */
	{SLIM_TKNAM_DOM0M_signText, DOM0_Method_signText, 2, DOM0_MethodPreCheck, nivFHostWindow__method__signText__ProcArray, sii_nil },	/* signText */
	{SLIM_TKNAM_DOM0M_stop, DOM0_Method_stop, 0, DOM0_MethodPreCheck, nivFHostWindow__method__stop__ProcArray, sii_nil},	/* stop */
	{SLIM_TKNAM_DOM0M_taintEnabled, DOM0_Method_taintEnabled, 0, DOM0_MethodPreCheck, nivFHostWindow__method__taintEnabled__ProcArray, sii_nil},	/* taintEnabled */
	{SLIM_TKNAM_DOM0M_toString, DOM0_Method_toString, 0, DOM0_MethodPreCheck, nivFHostWindow__method__toString__ProcArray, sii_nil},	/* toString */
	{SLIM_TKNAM_DOM0M_valueOf, DOM0_Method_valueOf, 0, DOM0_MethodPreCheck, nivFHostWindow__method__valueOf__ProcArray, sii_nil},	/* valueOf */
	{SLIM_TKNAM_DOM0M_version, DOM0_Method_version, 0, DOM0_MethodPreCheck, nivFHostWindow__method__version__ProcArray, sii_nil},	/* version */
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

