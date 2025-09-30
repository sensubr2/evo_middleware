/*
	slim_dom0_attr_resolve.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom0bind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

typedef slim_bool (*TDOM0AttrProc)(TScriptEngine, TDOMBind*, TDOMObj, slim_int, struct TDOM0AttrInfo_ *, TDOMValue*, slim_bool);

SLIM_PRIVATE SLIM_ROM TDOM0AttrProc cSlim_DOM0Attr_Proc[SLIM_TOKEN_DOM0A_TOKENS] =
{
#ifdef SLIM_CONFIG_USE_HBBTV	
	DOM0_RWAttr_DOMClass,	/* AVControl */
#endif
	DOM0_RWAttr_DOMClass,	/* Attr */
	DOM0_RWAttr_DOMClass,	/* Bar */
	DOM0_RWAttr_DOMClass,	/* CDATASection */
	DOM0_RWAttr_DOMClass,	/* CSS2Properties */
	DOM0_RWAttr_DOMClass,	/* CSSStyleDeclaration */
	DOM0_RWAttr_DOMClass,	/* CanvasGradient */
	DOM0_RWAttr_DOMClass,	/* CanvasPattern */
	DOM0_RWAttr_DOMClass,	/* CanvasRenderingContext2D */
#ifdef SLIM_CONFIG_USE_HBBTV
	DOM0_RWAttr_DOMClass,	/* Channel */
#endif
	DOM0_RWAttr_DOMClass,	/* CharacterData */
	DOM0_RWAttr_DOMClass,	/* Comment */
	DOM0_RWAttr_DOMClass,	/* Crypto */
	DOM0_RWAttr_DOMClass,	/* CurrentStyle */
	DOM0_RWAttr_DOMClass,	/* DOMImplementation */
	DOM0_RWAttr_DOMConstructor,	/* DOMParser */
	DOM0_RWAttr_DOMClass,	/* Document */
	DOM0_RWAttr_DOMClass,	/* DocumentFragment */
	DOM0_RWAttr_DOMClass,	/* DocumentType */
	DOM0_RWAttr_DOMClass,	/* Element */
	DOM0_RWAttr_DOMClass,	/* Entity */
	DOM0_RWAttr_DOMClass,	/* EntityReference */
	DOM0_RWAttr_DOMClass,	/* Event */
	DOM0_RWAttr_DOMClass,	/* External */
	DOM0_RWAttr_DOMClass,	/* HTMLAnchorElement */
	DOM0_RWAttr_DOMClass,	/* HTMLAppletElement */
	DOM0_RWAttr_DOMClass,	/* HTMLAreaElement */
	DOM0_RWAttr_DOMClass,	/* HTMLBRElement */
	DOM0_RWAttr_DOMClass,	/* HTMLBaseElement */
	DOM0_RWAttr_DOMClass,	/* HTMLBaseFontElement */
	DOM0_RWAttr_DOMClass,	/* HTMLBlockquoteElement */
	DOM0_RWAttr_DOMClass,	/* HTMLBodyElement */
	DOM0_RWAttr_DOMClass,	/* HTMLButtonElement */
	DOM0_RWAttr_DOMClass,	/* HTMLCanvasElement */
	DOM0_RWAttr_DOMClass,	/* HTMLCollection */
	DOM0_RWAttr_DOMClass,	/* HTMLDListElement */
	DOM0_RWAttr_DOMClass,	/* HTMLDirectoryElement */
	DOM0_RWAttr_DOMClass,	/* HTMLDivElement */
	DOM0_RWAttr_DOMClass,	/* HTMLDocument */
	DOM0_RWAttr_DOMClass,	/* HTMLElement */
	DOM0_RWAttr_DOMClass,	/* HTMLEmbedElement */
	DOM0_RWAttr_DOMClass,	/* HTMLFieldSetElement */
	DOM0_RWAttr_DOMClass,	/* HTMLFontElement */
	DOM0_RWAttr_DOMClass,	/* HTMLFormElement */
	DOM0_RWAttr_DOMClass,	/* HTMLFrameElement */
	DOM0_RWAttr_DOMClass,	/* HTMLFrameSetElement */
	DOM0_RWAttr_DOMClass,	/* HTMLHRElement */
	DOM0_RWAttr_DOMClass,	/* HTMLHeadElement */
	DOM0_RWAttr_DOMClass,	/* HTMLHeadingElement */
	DOM0_RWAttr_DOMClass,	/* HTMLHtmlElement */
	DOM0_RWAttr_DOMClass,	/* HTMLIFrameElement */
	DOM0_RWAttr_DOMClass,	/* HTMLImageElement */
	DOM0_RWAttr_DOMClass,	/* HTMLInputElement */
	DOM0_RWAttr_DOMClass,	/* HTMLIsIndexElement */
	DOM0_RWAttr_DOMClass,	/* HTMLLIElement */
	DOM0_RWAttr_DOMClass,	/* HTMLLabelElement */
	DOM0_RWAttr_DOMClass,	/* HTMLLegendElement */
	DOM0_RWAttr_DOMClass,	/* HTMLLinkElement */
	DOM0_RWAttr_DOMClass,	/* HTMLMapElement */
	DOM0_RWAttr_DOMClass,	/* HTMLMenuElement */
	DOM0_RWAttr_DOMClass,	/* HTMLMetaElement */
	DOM0_RWAttr_DOMClass,	/* HTMLModElement */
	DOM0_RWAttr_DOMClass,	/* HTMLOListElement */
	DOM0_RWAttr_DOMClass,	/* HTMLObjectElement */
	DOM0_RWAttr_DOMClass,	/* HTMLOptGroupElement */
	DOM0_RWAttr_DOMClass,	/* HTMLOptionElement */
	DOM0_RWAttr_DOMClass,	/* HTMLOptionsCollection */
	DOM0_RWAttr_DOMClass,	/* HTMLParagraphElement */
	DOM0_RWAttr_DOMClass,	/* HTMLParamElement */
	DOM0_RWAttr_DOMClass,	/* HTMLPreElement */
	DOM0_RWAttr_DOMClass,	/* HTMLQuoteElement */
	DOM0_RWAttr_DOMClass,	/* HTMLScriptElement */
	DOM0_RWAttr_DOMClass,	/* HTMLSelectElement */
	DOM0_RWAttr_DOMClass,	/* HTMLStyleElement */
	DOM0_RWAttr_DOMClass,	/* HTMLTableCaptionElement */
	DOM0_RWAttr_DOMClass,	/* HTMLTableCellElement */
	DOM0_RWAttr_DOMClass,	/* HTMLTableColElement */
	DOM0_RWAttr_DOMClass,	/* HTMLTableElement */
	DOM0_RWAttr_DOMClass,	/* HTMLTableRowElement */
	DOM0_RWAttr_DOMClass,	/* HTMLTableSectionElement */
	DOM0_RWAttr_DOMClass,	/* HTMLTextAreaElement */
	DOM0_RWAttr_DOMClass,	/* HTMLTitleElement */
	DOM0_RWAttr_DOMClass,	/* HTMLUListElement */
	DOM0_RWAttr_DOMClass,	/* History */
	DOM0_RWAttr_DOMClass,	/* ImageData */
#ifdef SLIM_CONFIG_USE_HBBTV
	DOM0_RWAttr_DOMClass,	/* KeyEvent */
	DOM0_RWAttr_DOMClass,	/* KeySet */
#endif
	DOM0_RWAttr_DOMClass,	/* Location */
	DOM0_RWAttr_DOMClass,	/* MediaList */
	DOM0_RWAttr_DOMClass,	/* MimeType */
	DOM0_RWAttr_DOMClass,	/* MimeTypeArray */
	DOM0_RWAttr_DOMClass,	/* NamedNodeMap */
	DOM0_RWAttr_DOMClass,	/* Navigator */
	DOM0_RWAttr_DOMClass,	/* NetFront */
	DOM0_RWAttr_DOMClass,	/* Node */
	DOM0_RWAttr_DOMClass,	/* NodeList */
	DOM0_RWAttr_DOMClass,	/* Notation */
	DOM0_RWAttr_DOMClass,	/* Plugin */
	DOM0_RWAttr_DOMClass,	/* PluginArray */
	DOM0_RWAttr_DOMClass,	/* ProcessingInstruction */
#ifdef SLIM_CONFIG_USE_HBBTV
	DOM0_RWAttr_DOMClass,	/* Programme */
#endif
	DOM0_RWAttr_DOMClass,	/* Screen */
	DOM0_RWAttr_DOMClass,	/* StyleSheet */
	DOM0_RWAttr_DOMClass,	/* StyleSheetList */
	DOM0_RWAttr_DOMClass,	/* Text */
#ifdef SLIM_CONFIG_USE_HBBTV
	DOM0_RWAttr_DOMClass,	/* VideoBroadcast */
#endif
	DOM0_RWAttr_DOMClass,	/* Window */
	DOM0_RWAttr_DOMClass,	/* WindowCollection */
	DOM0_RWAttr_DOMClass,	/* XMLDocument */
	DOM0_RWAttr_DOMConstructor,	/* XMLSerializer */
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
	DOM0_ROAttr_SimpleList,	/* frames */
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
	DOM0_RWAttr_SimpleObj,	/* location */
#ifndef SLIM_CONFIG_USE_HBBTV
	DOM0_RWAttr_SimpleObj,	/* locationbar */
	DOM0_RWAttr_SimpleObj,	/* menubar */
#else
	DOM0_ROAttr_SimpleObj,	/* locationbar */
	DOM0_ROAttr_SimpleObj,	/* menubar */
#endif
	DOM0_ROAttr_SimpleList,	/* mimeTypes */
	DOM0_MixAttr_DOMString,	/* name */
	DOM0_ROAttr_SimpleObj,	/* navigator */
	DOM0_ROAttr_SimpleObj,	/* netfront */
	DOM0_ROAttr_DOMString_history,	/* next */
#ifdef SLIM_CONFIG_USE_HBBTV
	DOM0_ROAttr_SimpleObj,	/* oipfObjectFactory */
#endif
	DOM0_ROAttr_boolean_cfg,	/* onLine */
	DOM0_RWAttr_DOMFunction_script,	/* onblur */
	DOM0_RWAttr_DOMFunction_script,	/* onfocus */
	DOM0_RWAttr_DOMFunction_script,	/* onload */
	DOM0_RWAttr_DOMFunction_script,	/* onunload */
	DOM0_RWAttr_Window,	/* opener */
	DOM0_ROAttr_DOMString_cfg,	/* oscpu */
	DOM0_RWAttr_long,	/* outerHeight */
	DOM0_RWAttr_long,	/* outerWidth */
	DOM0_ROAttr_long,	/* pageXOffset */
	DOM0_ROAttr_long,	/* pageYOffset */
	DOM0_ROAttr_Window,	/* parent */
	DOM0_RWAttr_DOMString_url,	/* pathname */
#ifdef SLIM_CONFIG_USE_HBBTV
	DOM0_ROAttr_SimpleObj,	/* personalbar */
#else
	DOM0_RWAttr_SimpleObj,	/* personalbar */
#endif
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
#ifdef SLIM_CONFIG_USE_HBBTV
	DOM0_ROAttr_SimpleObj,	/* scrollbars */
#else
	DOM0_RWAttr_SimpleObj,	/* scrollbars */
#endif
	DOM0_RWAttr_DOMString_url,	/* search */
	DOM0_ROAttr_Window,	/* self */
	DOM0_RWAttr_DOMString,	/* status */
#ifdef SLIM_CONFIG_USE_HBBTV
	DOM0_ROAttr_SimpleObj,	/* statusbar */
#else
	DOM0_RWAttr_SimpleObj,	/* statusbar */
#endif
	DOM0_ROAttr_DOMString,	/* suffixes */
	DOM0_ROAttr_DOMString_cfg,	/* systemLanguage */
#ifdef SLIM_CONFIG_USE_HBBTV
	DOM0_ROAttr_SimpleObj,	/* toolbar */
#else
	DOM0_RWAttr_SimpleObj,	/* toolbar */
#endif
	DOM0_ROAttr_Window,	/* top */
	DOM0_ROAttr_DOMString,	/* type */
	DOM0_ROAttr_DOMString,	/* userAgent */
	DOM0_ROAttr_DOMString_cfg,	/* userLanguage */
	DOM0_ROAttr_DOMString_cfg,	/* vendor */
	DOM0_ROAttr_DOMString_cfg,	/* vendorSub */
	DOM0_ROAttr_boolean,	/* visible */
	DOM0_ROAttr_long_cfg,	/* width */
	DOM0_ROAttr_Window,	/* window */
};

void
TDOMModuleEntry_SetDOM0AttrProcTable(TDOMModuleEntry *self)
{
	self->fAttrProcTable = (TDOMAttrProc *)cSlim_DOM0Attr_Proc;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */

