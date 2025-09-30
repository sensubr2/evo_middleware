/*
	slim_dom1_method_resolve.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/www/dom.h>
#include <slim/private/www/dom1bind.h>

#ifndef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_DOM1IFName[] =
{
	SLIM_T("DOMImplementation"),
	SLIM_T("DocumentFragment"),
	SLIM_T("Document"),
	SLIM_T("Node"),
	SLIM_T("NodeList"),
	SLIM_T("NamedNodeMap"),
	SLIM_T("CharacterData"),
	SLIM_T("Attr"),
	SLIM_T("Element"),
	SLIM_T("Text"),
	SLIM_T("Comment"),
	SLIM_T("CDATASection"),
	SLIM_T("DocumentType"),
	SLIM_T("Notation"),
	SLIM_T("Entity"),
	SLIM_T("EntityReference"),
	SLIM_T("ProcessingInstruction"),
	SLIM_T("HTMLCollection"),
	SLIM_T("HTMLOptionsCollection"),
	SLIM_T("HTMLDocument"),
	SLIM_T("HTMLElement"),
	SLIM_T("HTMLHtmlElement"),
	SLIM_T("HTMLHeadElement"),
	SLIM_T("HTMLLinkElement"),
	SLIM_T("HTMLTitleElement"),
	SLIM_T("HTMLMetaElement"),
	SLIM_T("HTMLBaseElement"),
	SLIM_T("HTMLIsIndexElement"),
	SLIM_T("HTMLStyleElement"),
	SLIM_T("HTMLBodyElement"),
	SLIM_T("HTMLFormElement"),
	SLIM_T("HTMLSelectElement"),
	SLIM_T("HTMLOptGroupElement"),
	SLIM_T("HTMLOptionElement"),
	SLIM_T("HTMLInputElement"),
	SLIM_T("HTMLTextAreaElement"),
	SLIM_T("HTMLButtonElement"),
	SLIM_T("HTMLLabelElement"),
	SLIM_T("HTMLFieldSetElement"),
	SLIM_T("HTMLLegendElement"),
	SLIM_T("HTMLUListElement"),
	SLIM_T("HTMLOListElement"),
	SLIM_T("HTMLDListElement"),
	SLIM_T("HTMLDirectoryElement"),
	SLIM_T("HTMLMenuElement"),
	SLIM_T("HTMLLIElement"),
	SLIM_T("HTMLBlockquoteElement"),
	SLIM_T("HTMLDivElement"),
	SLIM_T("HTMLParagraphElement"),
	SLIM_T("HTMLHeadingElement"),
	SLIM_T("HTMLQuoteElement"),
	SLIM_T("HTMLPreElement"),
	SLIM_T("HTMLBRElement"),
	SLIM_T("HTMLBaseFontElement"),
	SLIM_T("HTMLFontElement"),
	SLIM_T("HTMLHRElement"),
	SLIM_T("HTMLModElement"),
	SLIM_T("HTMLAnchorElement"),
	SLIM_T("HTMLImageElement"),
	SLIM_T("HTMLObjectElement"),
	SLIM_T("HTMLParamElement"),
	SLIM_T("HTMLAppletElement"),
	SLIM_T("HTMLEmbedElement"),
	SLIM_T("HTMLMapElement"),
	SLIM_T("HTMLAreaElement"),
	SLIM_T("HTMLScriptElement"),
	SLIM_T("HTMLTableElement"),
	SLIM_T("HTMLTableCaptionElement"),
	SLIM_T("HTMLTableColElement"),
	SLIM_T("HTMLTableSectionElement"),
	SLIM_T("HTMLTableRowElement"),
	SLIM_T("HTMLTableCellElement"),
	SLIM_T("HTMLFrameSetElement"),
	SLIM_T("HTMLFrameElement"),
	SLIM_T("HTMLIFrameElement"),
	SLIM_T("XMLDocument"),
	SLIM_T("HTMLCanvasElement"),
	SLIM_T("CanvasRenderingContext2D"),
	SLIM_T("CanvasGradient"),
	SLIM_T("CanvasPattern"),
	SLIM_T("ImageData"),
#ifdef SLIM_CONFIG_USE_HBBTV
	SLIM_T("ApplicationManager"),
	SLIM_T("ConfigurationPlugin"),
	SLIM_T("Capabilities"),
	SLIM_T("DownloadTrigger"),
	SLIM_T("DownloadManager"),
	SLIM_T("DrmAgent"),
	SLIM_T("ParentalControlManager"),
	SLIM_T("AVControl"),
	SLIM_T("VideoBroadcast"),
#endif
};

SLIM_PRIVATE SLIM_ROM TDOMMethodProcInfo cSlim_DOM1Method_Proc[SLIM_TOKEN_DOM1M_TOKENS] =
{
	{SLIM_TKNAM_DOM1M_add, DOM1_Method_add, 2, DOM1_MethodPreCheck},	/* add */
	{SLIM_TKNAM_DOM1M_addColorStop, DOM1_Method_addColorStop, 2, DOM1_MethodPreCheck},	/* addColorStop */
	{SLIM_TKNAM_DOM1M_addEventListener, DOM1_Method_addEventListener, 3, DOM1_MethodPreCheck},	/* addEventListener */
	{SLIM_TKNAM_DOM1M_addStreamEventListener, DOM1_Method_addStreamEventListener, 3, DOM1_MethodPreCheck},	/* addStreamEventListener */
	{SLIM_TKNAM_DOM1M_appendChild, DOM1_Method_appendChild, 1, DOM1_MethodPreCheck},	/* appendChild */
	{SLIM_TKNAM_DOM1M_appendData, DOM1_Method_appendData, 1, DOM1_MethodPreCheck},	/* appendData */
	{SLIM_TKNAM_DOM1M_arc, DOM1_Method_arc, 6, DOM1_MethodPreCheck},	/* arc */
	{SLIM_TKNAM_DOM1M_arcTo, DOM1_Method_arcTo, 5, DOM1_MethodPreCheck},	/* arcTo */
	{SLIM_TKNAM_DOM1M_attachEvent, DOM1_Method_attachEvent, 2, DOM1_MethodPreCheck},	/* attachEvent */
	{SLIM_TKNAM_DOM1M_beginPath, DOM1_Method_beginPath, 0, DOM1_MethodPreCheck},	/* beginPath */
	{SLIM_TKNAM_DOM1M_bezierCurveTo, DOM1_Method_bezierCurveTo, 6, DOM1_MethodPreCheck},	/* bezierCurveTo */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_bindToCurrentChannel, DOM1_Method_bindToCurrentChannel, 0, DOM1_MethodPreCheck},	/* bindToCurrentChannel */
#endif
	{SLIM_TKNAM_DOM1M_blur, DOM1_Method_blur, 0, DOM1_MethodPreCheck},	/* blur */
	{SLIM_TKNAM_DOM1M_clear, DOM1_Method_clear, 0, DOM1_MethodPreCheck},	/* clear */
	{SLIM_TKNAM_DOM1M_clearRect, DOM1_Method_clearRect, 4, DOM1_MethodPreCheck},	/* clearRect */
	{SLIM_TKNAM_DOM1M_click, DOM1_Method_click, 0, DOM1_MethodPreCheck},	/* click */
	{SLIM_TKNAM_DOM1M_clip, DOM1_Method_clip, 0, DOM1_MethodPreCheck},	/* clip */
	{SLIM_TKNAM_DOM1M_cloneNode, DOM1_Method_cloneNode, 1, DOM1_MethodPreCheck},	/* cloneNode */
	{SLIM_TKNAM_DOM1M_close, DOM1_Method_close, 0, DOM1_MethodPreCheck},	/* close */
	{SLIM_TKNAM_DOM1M_closePath, DOM1_Method_closePath, 0, DOM1_MethodPreCheck},	/* closePath */
	{SLIM_TKNAM_DOM1M_contains, DOM1_Method_contains, 1, DOM1_MethodPreCheck},	/* contains */
	{SLIM_TKNAM_DOM1M_createAttribute, DOM1_Method_createAttribute, 1, DOM1_MethodPreCheck},	/* createAttribute */
	{SLIM_TKNAM_DOM1M_createAttributeNS, DOM1_Method_createAttributeNS, 2, DOM1_MethodPreCheck},	/* createAttributeNS */
	{SLIM_TKNAM_DOM1M_createCDATASection, DOM1_Method_createCDATASection, 1, DOM1_MethodPreCheck},	/* createCDATASection */
	{SLIM_TKNAM_DOM1M_createCaption, DOM1_Method_createCaption, 0, DOM1_MethodPreCheck},	/* createCaption */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_createChannelObject, DOM1_Method_createChannelObject, 6, DOM1_MethodPreCheck},	/* createChannelObject */
#endif
	{SLIM_TKNAM_DOM1M_createComment, DOM1_Method_createComment, 1, DOM1_MethodPreCheck},	/* createComment */
	{SLIM_TKNAM_DOM1M_createDocument, DOM1_Method_createDocument, 3, DOM1_MethodPreCheck},	/* createDocument */
	{SLIM_TKNAM_DOM1M_createDocumentFragment, DOM1_Method_createDocumentFragment, 0, DOM1_MethodPreCheck},	/* createDocumentFragment */
	{SLIM_TKNAM_DOM1M_createDocumentType, DOM1_Method_createDocumentType, 3, DOM1_MethodPreCheck},	/* createDocumentType */
	{SLIM_TKNAM_DOM1M_createElement, DOM1_Method_createElement, 1, DOM1_MethodPreCheck},	/* createElement */
	{SLIM_TKNAM_DOM1M_createElementNS, DOM1_Method_createElementNS, 2, DOM1_MethodPreCheck},	/* createElementNS */
	{SLIM_TKNAM_DOM1M_createEntityReference, DOM1_Method_createEntityReference, 1, DOM1_MethodPreCheck},	/* createEntityReference */
	{SLIM_TKNAM_DOM1M_createEvent, DOM1_Method_createEvent, 1, DOM1_MethodPreCheck},	/* createEvent */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_createFilteredList, DOM1_Method_createFilteredList, 2, DOM1_MethodPreCheck},	/* createFilteredList */
#endif
	{SLIM_TKNAM_DOM1M_createLinearGradient, DOM1_Method_createLinearGradient, 4, DOM1_MethodPreCheck},	/* createLinearGradient */
	{SLIM_TKNAM_DOM1M_createPattern, DOM1_Method_createPattern, 2, DOM1_MethodPreCheck},	/* createPattern */
	{SLIM_TKNAM_DOM1M_createProcessingInstruction, DOM1_Method_createProcessingInstruction, 2, DOM1_MethodPreCheck},	/* createProcessingInstruction */
	{SLIM_TKNAM_DOM1M_createRadialGradient, DOM1_Method_createRadialGradient, 6, DOM1_MethodPreCheck},	/* createRadialGradient */
	{SLIM_TKNAM_DOM1M_createTFoot, DOM1_Method_createTFoot, 0, DOM1_MethodPreCheck},	/* createTFoot */
	{SLIM_TKNAM_DOM1M_createTHead, DOM1_Method_createTHead, 0, DOM1_MethodPreCheck},	/* createTHead */
	{SLIM_TKNAM_DOM1M_createTextNode, DOM1_Method_createTextNode, 1, DOM1_MethodPreCheck},	/* createTextNode */
	{SLIM_TKNAM_DOM1M_deleteCaption, DOM1_Method_deleteCaption, 0, DOM1_MethodPreCheck},	/* deleteCaption */
	{SLIM_TKNAM_DOM1M_deleteCell, DOM1_Method_deleteCell, 1, DOM1_MethodPreCheck},	/* deleteCell */
	{SLIM_TKNAM_DOM1M_deleteData, DOM1_Method_deleteData, 2, DOM1_MethodPreCheck},	/* deleteData */
	{SLIM_TKNAM_DOM1M_deleteRow, DOM1_Method_deleteRow, 1, DOM1_MethodPreCheck},	/* deleteRow */
	{SLIM_TKNAM_DOM1M_deleteTFoot, DOM1_Method_deleteTFoot, 0, DOM1_MethodPreCheck},	/* deleteTFoot */
	{SLIM_TKNAM_DOM1M_deleteTHead, DOM1_Method_deleteTHead, 0, DOM1_MethodPreCheck},	/* deleteTHead */
	{SLIM_TKNAM_DOM1M_detachEvent, DOM1_Method_detachEvent, 2, DOM1_MethodPreCheck},	/* detachEvent */
	{SLIM_TKNAM_DOM1M_dispatchEvent, DOM1_Method_dispatchEvent, 1, DOM1_MethodPreCheck},	/* dispatchEvent */
	{SLIM_TKNAM_DOM1M_drawImage, DOM1_Method_drawImage, 9, DOM1_MethodPreCheck},	/* drawImage */
	{SLIM_TKNAM_DOM1M_fill, DOM1_Method_fill, 0, DOM1_MethodPreCheck},	/* fill */
	{SLIM_TKNAM_DOM1M_fillRect, DOM1_Method_fillRect, 4, DOM1_MethodPreCheck},	/* fillRect */
	{SLIM_TKNAM_DOM1M_focus, DOM1_Method_focus, 0, DOM1_MethodPreCheck},	/* focus */
	{SLIM_TKNAM_DOM1M_getAdjacentText, DOM1_Method_getAdjacentText, 1, DOM1_MethodPreCheck},	/* getAdjacentText */
	{SLIM_TKNAM_DOM1M_getAttribute, DOM1_Method_getAttribute, 1, DOM1_MethodPreCheck},	/* getAttribute */
	{SLIM_TKNAM_DOM1M_getAttributeNS, DOM1_Method_getAttributeNS, 2, DOM1_MethodPreCheck},	/* getAttributeNS */
	{SLIM_TKNAM_DOM1M_getAttributeNode, DOM1_Method_getAttributeNode, 1, DOM1_MethodPreCheck},	/* getAttributeNode */
	{SLIM_TKNAM_DOM1M_getAttributeNodeNS, DOM1_Method_getAttributeNodeNS, 2, DOM1_MethodPreCheck},	/* getAttributeNodeNS */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_getBlockUnrated, DOM1_Method_getBlockUnrated, 0, DOM1_MethodPreCheck},	/* getBlockUnrated */
#endif
	{SLIM_TKNAM_DOM1M_getBoxObjectFor, DOM1_Method_getBoxObjectFor, 1, DOM1_MethodPreCheck},	/* getBoxObjectFor */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_getChannelConfig, DOM1_Method_getChannelConfig, 0, DOM1_MethodPreCheck},	/* getChannelConfig */
	{SLIM_TKNAM_DOM1M_getComponents, DOM1_Method_getComponents, 1, DOM1_MethodPreCheck},	/* getComponents */
#endif
	{SLIM_TKNAM_DOM1M_getContext, DOM1_Method_getContext, 1, DOM1_MethodPreCheck},	/* getContext */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_getCurrentActiveComponents, DOM1_Method_getCurrentActiveComponents, 1, DOM1_MethodPreCheck},	/* getCurrentActiveComponents */
	{SLIM_TKNAM_DOM1M_getDownloads, DOM1_Method_getDownloads, 1, DOM1_MethodPreCheck},	/* getDownloads */
#endif
	{SLIM_TKNAM_DOM1M_getElementById, DOM1_Method_getElementById, 1, DOM1_MethodPreCheck},	/* getElementById */
	{SLIM_TKNAM_DOM1M_getElementsByName, DOM1_Method_getElementsByName, 1, DOM1_MethodPreCheck},	/* getElementsByName */
	{SLIM_TKNAM_DOM1M_getElementsByTagName, DOM1_Method_getElementsByTagName, 1, DOM1_MethodPreCheck},	/* getElementsByTagName */
	{SLIM_TKNAM_DOM1M_getElementsByTagNameNS, DOM1_Method_getElementsByTagNameNS, 2, DOM1_MethodPreCheck},	/* getElementsByTagNameNS */
	{SLIM_TKNAM_DOM1M_getImageData, DOM1_Method_getImageData, 4, DOM1_MethodPreCheck},	/* getImageData */
	{SLIM_TKNAM_DOM1M_getNamedItem, DOM1_Method_getNamedItem, 1, DOM1_MethodPreCheck},	/* getNamedItem */
	{SLIM_TKNAM_DOM1M_getNamedItemNS, DOM1_Method_getNamedItemNS, 2, DOM1_MethodPreCheck},	/* getNamedItemNS */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_getOwnerApplication, DOM1_Method_getOwnerApplication, 1, DOM1_MethodPreCheck},	/* getOwnerApplication */
	{SLIM_TKNAM_DOM1M_getSinkProtocolInfo, DOM1_Method_getSinkProtocolInfo, 0, DOM1_MethodPreCheck},	/* getSinkProtocolInfo */
	{SLIM_TKNAM_DOM1M_getTransportStateVariables, DOM1_Method_getTransportStateVariables, 1, DOM1_MethodPreCheck},	/* getTransportStateVariables */
	{SLIM_TKNAM_DOM1M_getVolume, DOM1_Method_getVolume, 0, DOM1_MethodPreCheck},	/* getVolume */
#endif
	{SLIM_TKNAM_DOM1M_hasAttribute, DOM1_Method_hasAttribute, 1, DOM1_MethodPreCheck},	/* hasAttribute */
	{SLIM_TKNAM_DOM1M_hasAttributeNS, DOM1_Method_hasAttributeNS, 2, DOM1_MethodPreCheck},	/* hasAttributeNS */
	{SLIM_TKNAM_DOM1M_hasAttributes, DOM1_Method_hasAttributes, 0, DOM1_MethodPreCheck},	/* hasAttributes */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_hasCapability, DOM1_Method_hasCapability, 1, DOM1_MethodPreCheck},	/* hasCapability */
#endif
	{SLIM_TKNAM_DOM1M_hasChildNodes, DOM1_Method_hasChildNodes, 0, DOM1_MethodPreCheck},	/* hasChildNodes */
	{SLIM_TKNAM_DOM1M_hasFeature, DOM1_Method_hasFeature, 2, DOM1_MethodPreCheck},	/* hasFeature */
	{SLIM_TKNAM_DOM1M_hasFocus, DOM1_Method_hasFocus, 0, DOM1_MethodPreCheck},	/* hasFocus */
	{SLIM_TKNAM_DOM1M_importNode, DOM1_Method_importNode, 2, DOM1_MethodPreCheck},	/* importNode */
	{SLIM_TKNAM_DOM1M_insertAdjacentElement, DOM1_Method_insertAdjacentElement, 2, DOM1_MethodPreCheck},	/* insertAdjacentElement */
	{SLIM_TKNAM_DOM1M_insertAdjacentHTML, DOM1_Method_insertAdjacentHTML, 2, DOM1_MethodPreCheck},	/* insertAdjacentHTML */
	{SLIM_TKNAM_DOM1M_insertAdjacentText, DOM1_Method_insertAdjacentText, 2, DOM1_MethodPreCheck},	/* insertAdjacentText */
	{SLIM_TKNAM_DOM1M_insertBefore, DOM1_Method_insertBefore, 2, DOM1_MethodPreCheck},	/* insertBefore */
	{SLIM_TKNAM_DOM1M_insertCell, DOM1_Method_insertCell, 1, DOM1_MethodPreCheck},	/* insertCell */
	{SLIM_TKNAM_DOM1M_insertData, DOM1_Method_insertData, 2, DOM1_MethodPreCheck},	/* insertData */
	{SLIM_TKNAM_DOM1M_insertRow, DOM1_Method_insertRow, 1, DOM1_MethodPreCheck},	/* insertRow */
	{SLIM_TKNAM_DOM1M_isPointInPath, DOM1_Method_isPointInPath, 2, DOM1_MethodPreCheck},	/* isPointInPath */
	{SLIM_TKNAM_DOM1M_isSupported, DOM1_Method_isSupported, 2, DOM1_MethodPreCheck},	/* isSupported */
	{SLIM_TKNAM_DOM1M_item, DOM1_Method_item, 1, DOM1_MethodPreCheck},	/* item */
	{SLIM_TKNAM_DOM1M_lineTo, DOM1_Method_lineTo, 2, DOM1_MethodPreCheck},	/* lineTo */
	{SLIM_TKNAM_DOM1M_moveTo, DOM1_Method_moveTo, 2, DOM1_MethodPreCheck},	/* moveTo */
	{SLIM_TKNAM_DOM1M_namedItem, DOM1_Method_namedItem, 1, DOM1_MethodPreCheck},	/* namedItem */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_next, DOM1_Method_next, 0, DOM1_MethodPreCheck},	/* next */
	{SLIM_TKNAM_DOM1M_nextChannel, DOM1_Method_nextChannel, 0, DOM1_MethodPreCheck},	/* nextChannel */
#endif
	{SLIM_TKNAM_DOM1M_normalize, DOM1_Method_normalize, 0, DOM1_MethodPreCheck},	/* normalize */
	{SLIM_TKNAM_DOM1M_open, DOM1_Method_open, 0, DOM1_MethodPreCheck},	/* open */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_pause, DOM1_Method_pause, 0, DOM1_MethodPreCheck},	/* pause */
	{SLIM_TKNAM_DOM1M_play, DOM1_Method_play, 1, DOM1_MethodPreCheck},	/* play */
	{SLIM_TKNAM_DOM1M_prevChannel, DOM1_Method_prevChannel, 0, DOM1_MethodPreCheck},	/* prevChannel */
	{SLIM_TKNAM_DOM1M_previous, DOM1_Method_previous, 0, DOM1_MethodPreCheck},	/* previous */
#endif
	{SLIM_TKNAM_DOM1M_putImageData, DOM1_Method_putImageData, 3, DOM1_MethodPreCheck},	/* putImageData */
	{SLIM_TKNAM_DOM1M_quadraticCurveTo, DOM1_Method_quadraticCurveTo, 4, DOM1_MethodPreCheck},	/* quadraticCurveTo */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_queue, DOM1_Method_queue, 1, DOM1_MethodPreCheck},	/* queue */
	{SLIM_TKNAM_DOM1M_recordNow, DOM1_Method_recordNow, 1, DOM1_MethodPreCheck},	/* recordNow */
#endif
	{SLIM_TKNAM_DOM1M_rect, DOM1_Method_rect, 4, DOM1_MethodPreCheck},	/* rect */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_registerDownload, DOM1_Method_registerDownload, 2, DOM1_MethodPreCheck},	/* registerDownload */
	{SLIM_TKNAM_DOM1M_registerDownloadURL, DOM1_Method_registerDownloadURL, 3, DOM1_MethodPreCheck},	/* registerDownloadURL */
	{SLIM_TKNAM_DOM1M_release, DOM1_Method_release, 0, DOM1_MethodPreCheck},	/* release */
#endif
	{SLIM_TKNAM_DOM1M_remove, DOM1_Method_remove, 1, DOM1_MethodPreCheck},	/* remove */
	{SLIM_TKNAM_DOM1M_removeAttribute, DOM1_Method_removeAttribute, 1, DOM1_MethodPreCheck},	/* removeAttribute */
	{SLIM_TKNAM_DOM1M_removeAttributeNS, DOM1_Method_removeAttributeNS, 2, DOM1_MethodPreCheck},	/* removeAttributeNS */
	{SLIM_TKNAM_DOM1M_removeAttributeNode, DOM1_Method_removeAttributeNode, 1, DOM1_MethodPreCheck},	/* removeAttributeNode */
	{SLIM_TKNAM_DOM1M_removeChild, DOM1_Method_removeChild, 1, DOM1_MethodPreCheck},	/* removeChild */
	{SLIM_TKNAM_DOM1M_removeEventListener, DOM1_Method_removeEventListener, 3, DOM1_MethodPreCheck},	/* removeEventListener */
	{SLIM_TKNAM_DOM1M_removeNamedItem, DOM1_Method_removeNamedItem, 1, DOM1_MethodPreCheck},	/* removeNamedItem */
	{SLIM_TKNAM_DOM1M_removeNamedItemNS, DOM1_Method_removeNamedItemNS, 2, DOM1_MethodPreCheck},	/* removeNamedItemNS */
	{SLIM_TKNAM_DOM1M_removeStreamEventListener, DOM1_Method_removeStreamEventListener, 3, DOM1_MethodPreCheck},	/* removeStreamEventListener */
	{SLIM_TKNAM_DOM1M_replaceAdjacentText, DOM1_Method_replaceAdjacentText, 2, DOM1_MethodPreCheck},	/* replaceAdjacentText */
	{SLIM_TKNAM_DOM1M_replaceChild, DOM1_Method_replaceChild, 2, DOM1_MethodPreCheck},	/* replaceChild */
	{SLIM_TKNAM_DOM1M_replaceData, DOM1_Method_replaceData, 3, DOM1_MethodPreCheck},	/* replaceData */
	{SLIM_TKNAM_DOM1M_reset, DOM1_Method_reset, 0, DOM1_MethodPreCheck},	/* reset */
	{SLIM_TKNAM_DOM1M_restore, DOM1_Method_restore, 0, DOM1_MethodPreCheck},	/* restore */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_resume, DOM1_Method_resume, 0, DOM1_MethodPreCheck},	/* resume */
#endif
	{SLIM_TKNAM_DOM1M_rotate, DOM1_Method_rotate, 1, DOM1_MethodPreCheck},	/* rotate */
	{SLIM_TKNAM_DOM1M_save, DOM1_Method_save, 0, DOM1_MethodPreCheck},	/* save */
	{SLIM_TKNAM_DOM1M_scale, DOM1_Method_scale, 2, DOM1_MethodPreCheck},	/* scale */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_seek, DOM1_Method_seek, 2, DOM1_MethodPreCheck},	/* seek */
#endif
	{SLIM_TKNAM_DOM1M_select, DOM1_Method_select, 0, DOM1_MethodPreCheck},	/* select */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_selectComponent, DOM1_Method_selectComponent, 1, DOM1_MethodPreCheck},	/* selectComponent */
	{SLIM_TKNAM_DOM1M_sendDRMMessage, DOM1_Method_sendDRMMessage, 3, DOM1_MethodPreCheck},	/* sendDRMMessage */
#endif
	{SLIM_TKNAM_DOM1M_setAttribute, DOM1_Method_setAttribute, 2, DOM1_MethodPreCheck},	/* setAttribute */
	{SLIM_TKNAM_DOM1M_setAttributeNS, DOM1_Method_setAttributeNS, 3, DOM1_MethodPreCheck},	/* setAttributeNS */
	{SLIM_TKNAM_DOM1M_setAttributeNode, DOM1_Method_setAttributeNode, 1, DOM1_MethodPreCheck},	/* setAttributeNode */
	{SLIM_TKNAM_DOM1M_setAttributeNodeNS, DOM1_Method_setAttributeNodeNS, 1, DOM1_MethodPreCheck},	/* setAttributeNodeNS */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_setChannel, DOM1_Method_setChannel, 4, DOM1_MethodPreCheck},	/* setChannel */
	{SLIM_TKNAM_DOM1M_setFullScreen, DOM1_Method_setFullScreen, 1, DOM1_MethodPreCheck},	/* setFullScreen */
#endif
	{SLIM_TKNAM_DOM1M_setNamedItem, DOM1_Method_setNamedItem, 1, DOM1_MethodPreCheck},	/* setNamedItem */
	{SLIM_TKNAM_DOM1M_setNamedItemNS, DOM1_Method_setNamedItemNS, 1, DOM1_MethodPreCheck},	/* setNamedItemNS */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_setSource, DOM1_Method_setSource, 1, DOM1_MethodPreCheck},	/* setSource */
	{SLIM_TKNAM_DOM1M_setSpeed, DOM1_Method_setSpeed, 1, DOM1_MethodPreCheck},	/* setSpeed */
#endif
	{SLIM_TKNAM_DOM1M_setTransform, DOM1_Method_setTransform, 6, DOM1_MethodPreCheck},	/* setTransform */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_setTransportStateVariables, DOM1_Method_setTransportStateVariables, 1, DOM1_MethodPreCheck},	/* setTransportStateVariables */
	{SLIM_TKNAM_DOM1M_setVolume, DOM1_Method_setVolume, 1, DOM1_MethodPreCheck},	/* setVolume */
#endif
	{SLIM_TKNAM_DOM1M_splitText, DOM1_Method_splitText, 1, DOM1_MethodPreCheck},	/* splitText */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_stop, DOM1_Method_stop, 0, DOM1_MethodPreCheck},	/* stop */
	{SLIM_TKNAM_DOM1M_stopRecording, DOM1_Method_stopRecording, 0, DOM1_MethodPreCheck},	/* stopRecording */
	{SLIM_TKNAM_DOM1M_stopTimeshift, DOM1_Method_stopTimeshift, 0, DOM1_MethodPreCheck},	/* stopTimeshift */
#endif
	{SLIM_TKNAM_DOM1M_stroke, DOM1_Method_stroke, 0, DOM1_MethodPreCheck},	/* stroke */
	{SLIM_TKNAM_DOM1M_strokeRect, DOM1_Method_strokeRect, 4, DOM1_MethodPreCheck},	/* strokeRect */
	{SLIM_TKNAM_DOM1M_submit, DOM1_Method_submit, 0, DOM1_MethodPreCheck},	/* submit */
	{SLIM_TKNAM_DOM1M_substringData, DOM1_Method_substringData, 2, DOM1_MethodPreCheck},	/* substringData */
	{SLIM_TKNAM_DOM1M_toDataURL, DOM1_Method_toDataURL, 1, DOM1_MethodPreCheck},	/* toDataURL */
	{SLIM_TKNAM_DOM1M_toString, DOM1_Method_toString, 0, DOM1_MethodPreCheck},	/* toString */
	{SLIM_TKNAM_DOM1M_transform, DOM1_Method_transform, 6, DOM1_MethodPreCheck},	/* transform */
	{SLIM_TKNAM_DOM1M_translate, DOM1_Method_translate, 2, DOM1_MethodPreCheck},	/* translate */
#ifdef SLIM_CONFIG_USE_HBBTV
	{SLIM_TKNAM_DOM1M_unselectComponent, DOM1_Method_unselectComponent, 1, DOM1_MethodPreCheck},	/* unselectComponent */
#endif
	{SLIM_TKNAM_DOM1M_valueOf, DOM1_Method_valueOf, 0, DOM1_MethodPreCheck},	/* valueOf */
	{SLIM_TKNAM_DOM1M_write, DOM1_Method_write, 1, DOM1_MethodPreCheck},	/* write */
	{SLIM_TKNAM_DOM1M_writeln, DOM1_Method_writeln, 1, DOM1_MethodPreCheck},	/* writeln */
};

void
TDOMModuleEntry_SetDOM1IFNameTable(TDOMModuleEntry *self)
{
	self->fIFNameTable = (slim_char **)cSlim_DOM1IFName;
}

void
TDOMModuleEntry_SetDOM1MethodProcTable(TDOMModuleEntry *self)
{
	self->fMethodProcTable = (TDOMMethodProcInfo *)cSlim_DOM1Method_Proc;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* !SLIM_CONFIG_LOOM */

