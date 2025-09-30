/*
	slim_dom0_attr_resolve.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

#include <slim/www/dom.h>
#include <slim/private/www/dom0bind.h>

typedef slim_bool (*TDOM0AttrProc)(TScriptEngine, TDOMBind*, TDOMObj, slim_int, struct TDOM0AttrInfo_ *, TDOMValue*, slim_bool);

SLIM_PRIVATE SLIM_ROM TDOM0AttrProc cSlim_DOM0Attr_Proc[SLIM_TOKEN_DOM0A_TOKENS] =
{
	DOM0_ROAttr_DOMString_cfg,	/* appCodeName */
	DOM0_ROAttr_DOMString_cfg,	/* appMinorVersion */
	DOM0_ROAttr_DOMString_cfg,	/* appName */
	DOM0_ROAttr_DOMString_cfg,	/* appVersion */
	DOM0_ROAttr_long_cfg,	/* availHeight */
	DOM0_ROAttr_long_cfg,	/* availLeft */
	DOM0_ROAttr_long_cfg,	/* availTop */
	DOM0_ROAttr_long_cfg,	/* availWidth */
	DOM0_ROAttr_DOMString_cfg,	/* browserLanguage */
	DOM0_ROAttr_boolean,	/* closed */
	DOM0_ROAttr_long_cfg,	/* colorDepth */
	DOM0_ROAttr_boolean_cfg,	/* cookieEnabled */
	DOM0_ROAttr_DOMString_cfg,	/* cpuClass */
	DOM0_RWAttr_Crypto,	/* crypto */
	DOM0_ROAttr_DOMString_history,	/* current */
	DOM0_RWAttr_DOMString,	/* defaultStatus */
	DOM0_ROAttr_DOMString,	/* description */
	DOM0_ROAttr_SimpleObj,	/* document */
	DOM0_ROAttr_Plugin,	/* enabledPlugin */
	DOM0_RWAttr_External,	/* external */
	DOM0_ROAttr_DOMString,	/* filename */
	DOM0_ROAttr_HTMLElement,	/* frameElement */
	DOM0_RWAttr_SimpleList,	/* frames */
	DOM0_ROAttr_SimpleObj,	/* geolocation */
	DOM0_RWAttr_DOMString_url,	/* hash */
	DOM0_ROAttr_long_cfg,	/* height */
	DOM0_ROAttr_SimpleObj,	/* history */
	DOM0_RWAttr_DOMString_url,	/* host */
	DOM0_RWAttr_DOMString_url,	/* hostname */
	DOM0_RWAttr_DOMString_url,	/* href */
	DOM0_RWAttr_long,	/* innerHeight */
	DOM0_RWAttr_long,	/* innerWidth */
	DOM0_ROAttr_DOMString_cfg,	/* language */
	DOM0_ROAttr_unsignedlong,	/* length */
	DOM0_ROAttr_SimpleObj,	/* localStorage */
	DOM0_RWAttr_SimpleObj,	/* location */
	DOM0_RWAttr_SimpleObj,	/* locationbar */
	DOM0_RWAttr_SimpleObj,	/* menubar */
	DOM0_ROAttr_SimpleList,	/* mimeTypes */
	DOM0_MixAttr_DOMString,	/* name */
	DOM0_ROAttr_SimpleObj,	/* navigator */
	DOM0_ROAttr_SimpleObj,	/* netfront */
	DOM0_ROAttr_DOMString_history,	/* next */
	DOM0_ROAttr_SimpleObj,	/* oipfObjectFactory */
	DOM0_ROAttr_boolean_cfg,	/* onLine */
	DOM0_RWAttr_DOMFunction_script,	/* onabort */
	DOM0_RWAttr_DOMFunction_script,	/* onblur */
	DOM0_RWAttr_DOMFunction_script,	/* oncanplay */
	DOM0_RWAttr_DOMFunction_script,	/* oncanplaythrough */
	DOM0_RWAttr_DOMFunction_script,	/* ondurationchange */
	DOM0_RWAttr_DOMFunction_script,	/* onemptied */
	DOM0_RWAttr_DOMFunction_script,	/* onended */
	DOM0_RWAttr_DOMFunction_script,	/* onfocus */
	DOM0_RWAttr_DOMFunction_script,	/* onkeypress */
	DOM0_RWAttr_DOMFunction_script,	/* onload */
	DOM0_RWAttr_DOMFunction_script,	/* onloadeddata */
	DOM0_RWAttr_DOMFunction_script,	/* onloadedmetadata */
	DOM0_RWAttr_DOMFunction_script,	/* onloadstart */
	DOM0_RWAttr_DOMFunction_script,	/* onmessage */
	DOM0_RWAttr_DOMFunction_script,	/* onpause */
	DOM0_RWAttr_DOMFunction_script,	/* onplay */
	DOM0_RWAttr_DOMFunction_script,	/* onplaying */
	DOM0_RWAttr_DOMFunction_script,	/* onpopstate */
	DOM0_RWAttr_DOMFunction_script,	/* onprogress */
	DOM0_RWAttr_DOMFunction_script,	/* onratechange */
	DOM0_RWAttr_DOMFunction_script,	/* onscroll */
	DOM0_RWAttr_DOMFunction_script,	/* onseeked */
	DOM0_RWAttr_DOMFunction_script,	/* onseeking */
	DOM0_RWAttr_DOMFunction_script,	/* onstalled */
	DOM0_RWAttr_DOMFunction_script,	/* onsuspend */
	DOM0_RWAttr_DOMFunction_script,	/* ontimeupdate */
	DOM0_RWAttr_DOMFunction_script,	/* onunload */
	DOM0_RWAttr_DOMFunction_script,	/* onvolumechange */
	DOM0_RWAttr_DOMFunction_script,	/* onwaiting */
	DOM0_RWAttr_Window,	/* opener */
	DOM0_ROAttr_DOMString_cfg,	/* oscpu */
	DOM0_RWAttr_long,	/* outerHeight */
	DOM0_RWAttr_long,	/* outerWidth */
	DOM0_ROAttr_long,	/* pageXOffset */
	DOM0_ROAttr_long,	/* pageYOffset */
	DOM0_RWAttr_Window,	/* parent */
	DOM0_RWAttr_DOMString_url,	/* pathname */
	DOM0_RWAttr_SimpleObj,	/* personalbar */
	DOM0_ROAttr_long_cfg,	/* pixelDepth */
	DOM0_ROAttr_DOMString_cfg,	/* platform */
	DOM0_ROAttr_SimpleList,	/* plugins */
	DOM0_RWAttr_DOMString_url,	/* port */
	DOM0_ROAttr_DOMString_history,	/* previous */
	DOM0_ROAttr_DOMString_cfg,	/* product */
	DOM0_ROAttr_DOMString_cfg,	/* productSub */
	DOM0_RWAttr_DOMString_url,	/* protocol */
	DOM0_ROAttr_SimpleObj,	/* screen */
	DOM0_RWAttr_long,	/* screenX */
	DOM0_RWAttr_long,	/* screenY */
	DOM0_RWAttr_long,	/* scrollX */
	DOM0_RWAttr_long,	/* scrollY */
	DOM0_RWAttr_SimpleObj,	/* scrollbars */
	DOM0_RWAttr_DOMString_url,	/* search */
	DOM0_RWAttr_Window,	/* self */
	DOM0_ROAttr_SimpleObj,	/* sessionStorage */
	DOM0_RWAttr_DOMString,	/* status */
	DOM0_RWAttr_SimpleObj,	/* statusbar */
	DOM0_ROAttr_DOMString,	/* suffixes */
	DOM0_ROAttr_DOMString_cfg,	/* systemLanguage */
	DOM0_RWAttr_SimpleObj,	/* toolbar */
	DOM0_RWAttr_Window,	/* top */
	DOM0_ROAttr_DOMString,	/* type */
	DOM0_ROAttr_DOMString,	/* userAgent */
	DOM0_ROAttr_DOMString_cfg,	/* userLanguage */
	DOM0_ROAttr_DOMString_cfg,	/* vendor */
	DOM0_ROAttr_DOMString_cfg,	/* vendorSub */
	DOM0_ROAttr_boolean,	/* visible */
	DOM0_ROAttr_long_cfg,	/* width */
	DOM0_RWAttr_Window,	/* window */
};

void
TDOMModuleEntry_SetDOM0AttrProcTable(TDOMModuleEntry *self)
{
	self->fAttrProcTable = (TDOMAttrProc *)cSlim_DOM0Attr_Proc;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* !SLIM_CONFIG_LOOM */

