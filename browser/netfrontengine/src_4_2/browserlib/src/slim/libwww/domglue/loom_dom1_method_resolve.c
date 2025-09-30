/*
	loom_dom1_method_resolve.c
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom1bind.h>


#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_DOM1IFName[] =
{
	SLIM_T("DOMException"),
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
	SLIM_T("HTMLProgressElement"),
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
	SLIM_T("HTMLOutputElement"),
	SLIM_T("XMLDocument"),
	SLIM_T("HTMLCanvasElement"),
	SLIM_T("CanvasRenderingContext2D"),
	SLIM_T("CanvasGradient"),
	SLIM_T("CanvasPattern"),
	SLIM_T("ImageData"),
	SLIM_T("HTMLMediaElement"),
	SLIM_T("HTMLVideoElement"),
	SLIM_T("HTMLAudioElement"),
	SLIM_T("HTMLSourceElement"),
	SLIM_T("MediaError"),
	SLIM_T("TimeRanges"),
	SLIM_T("NodeIterator"),
	SLIM_T("NodeFilter"),
	SLIM_T("TreeWalker"),
	SLIM_T("DocumentTraversal"),
	SLIM_T("HTMLDataListElement"),
	SLIM_T("ValidityState"),
	SLIM_T("HTMLTimeElement"),
	SLIM_T("Range"),
	SLIM_T("DocumentRange"),
	SLIM_T("RangeException"),
	SLIM_T("ApplicationManager"),
	SLIM_T("ConfigurationPlugin"),
	SLIM_T("Capabilities"),
	SLIM_T("DownloadTrigger"),
	SLIM_T("DownloadManager"),
	SLIM_T("DrmAgent"),
	SLIM_T("ParentalControlManager"),
	SLIM_T("AVControl"),
	SLIM_T("VideoBroadcast"),
};

SLIM_PRIVATE SLIM_ROM TDOMMethodProcInfo cSlim_DOM1Method_Proc[SLIM_TOKEN_DOM1M_TOKENS] =
{
	{SLIM_TKNAM_DOM1M_acceptNode, DOM1_Method_acceptNode, 1, DOM1_MethodPreCheck, DOM1__method__acceptNode__ProcArray, sii_nil},	/* acceptNode */
	{SLIM_TKNAM_DOM1M_add, DOM1_Method_add, 2, DOM1_MethodPreCheck, DOM1__method__add__ProcArray, sii_nil},	/* add */
	{SLIM_TKNAM_DOM1M_addColorStop, DOM1_Method_addColorStop, 2, DOM1_MethodPreCheck, DOM1__method__addColorStop__ProcArray, sii_nil},	/* addColorStop */
	{SLIM_TKNAM_DOM1M_addEventListener, DOM1_Method_addEventListener, 3, DOM1_MethodPreCheck, DOM1__method__addEventListener__ProcArray, sii_nil},	/* addEventListener */
	{SLIM_TKNAM_DOM1M_addStreamEventListener, DOM1_Method_addStreamEventListener, 3, DOM1_MethodPreCheck, DOM1__method__addStreamEventListener__ProcArray, sii_nil},	/* addStreamEventListener */
	{SLIM_TKNAM_DOM1M_appendChild, DOM1_Method_appendChild, 1, DOM1_MethodPreCheck, DOM1__method__appendChild__ProcArray, sii_nil},	/* appendChild */
	{SLIM_TKNAM_DOM1M_appendData, DOM1_Method_appendData, 1, DOM1_MethodPreCheck, DOM1__method__appendData__ProcArray, sii_nil},	/* appendData */
	{SLIM_TKNAM_DOM1M_arc, DOM1_Method_arc, 6, DOM1_MethodPreCheck, DOM1__method__arc__ProcArray, sii_nil},	/* arc */
	{SLIM_TKNAM_DOM1M_arcTo, DOM1_Method_arcTo, 5, DOM1_MethodPreCheck, DOM1__method__arcTo__ProcArray, sii_nil},	/* arcTo */
	{SLIM_TKNAM_DOM1M_attachEvent, DOM1_Method_attachEvent, 2, DOM1_MethodPreCheck, DOM1__method__attachEvent__ProcArray, sii_nil},	/* attachEvent */
	{SLIM_TKNAM_DOM1M_beginPath, DOM1_Method_beginPath, 0, DOM1_MethodPreCheck, DOM1__method__beginPath__ProcArray, sii_nil},	/* beginPath */
	{SLIM_TKNAM_DOM1M_bezierCurveTo, DOM1_Method_bezierCurveTo, 6, DOM1_MethodPreCheck, DOM1__method__bezierCurveTo__ProcArray, sii_nil},	/* bezierCurveTo */
	{SLIM_TKNAM_DOM1M_bindToCurrentChannel, DOM1_Method_bindToCurrentChannel, 0, DOM1_MethodPreCheck, DOM1__method__bindToCurrentChannel__ProcArray, sii_nil},	/* bindToCurrentChannel */
	{SLIM_TKNAM_DOM1M_blur, DOM1_Method_blur, 0, DOM1_MethodPreCheck, DOM1__method__blur__ProcArray, sii_nil},	/* blur */
	{SLIM_TKNAM_DOM1M_canPlayType, DOM1_Method_canPlayType, 1, DOM1_MethodPreCheck, DOM1__method__canPlayType__ProcArray, sii_nil},	/* canPlayType */
	{SLIM_TKNAM_DOM1M_checkValidity, DOM1_Method_checkValidity, 0, DOM1_MethodPreCheck, DOM1__method__checkValidity__ProcArray, sii_nil},	/* checkValidity */
	{SLIM_TKNAM_DOM1M_clear, DOM1_Method_clear, 0, DOM1_MethodPreCheck, DOM1__method__clear__ProcArray, sii_nil},	/* clear */
	{SLIM_TKNAM_DOM1M_clearRect, DOM1_Method_clearRect, 4, DOM1_MethodPreCheck, DOM1__method__clearRect__ProcArray, sii_nil},	/* clearRect */
	{SLIM_TKNAM_DOM1M_click, DOM1_Method_click, 0, DOM1_MethodPreCheck, DOM1__method__click__ProcArray, sii_nil},	/* click */
	{SLIM_TKNAM_DOM1M_clip, DOM1_Method_clip, 0, DOM1_MethodPreCheck, DOM1__method__clip__ProcArray, sii_nil},	/* clip */
	{SLIM_TKNAM_DOM1M_cloneContents, DOM1_Method_cloneContents, 0, DOM1_MethodPreCheck, DOM1__method__cloneContents__ProcArray, sii_nil},	/* cloneContents */
	{SLIM_TKNAM_DOM1M_cloneNode, DOM1_Method_cloneNode, 1, DOM1_MethodPreCheck, DOM1__method__cloneNode__ProcArray, sii_nil},	/* cloneNode */
	{SLIM_TKNAM_DOM1M_cloneRange, DOM1_Method_cloneRange, 0, DOM1_MethodPreCheck, DOM1__method__cloneRange__ProcArray, sii_nil},	/* cloneRange */
	{SLIM_TKNAM_DOM1M_close, DOM1_Method_close, 0, DOM1_MethodPreCheck, DOM1__method__close__ProcArray, sii_nil},	/* close */
	{SLIM_TKNAM_DOM1M_closePath, DOM1_Method_closePath, 0, DOM1_MethodPreCheck, DOM1__method__closePath__ProcArray, sii_nil},	/* closePath */
	{SLIM_TKNAM_DOM1M_collapse, DOM1_Method_collapse, 1, DOM1_MethodPreCheck, DOM1__method__collapse__ProcArray, sii_nil},	/* collapse */
	{SLIM_TKNAM_DOM1M_compareBoundaryPoints, DOM1_Method_compareBoundaryPoints, 2, DOM1_MethodPreCheck, DOM1__method__compareBoundaryPoints__ProcArray, sii_nil},	/* compareBoundaryPoints */
	{SLIM_TKNAM_DOM1M_compareDocumentPosition, DOM1_Method_compareDocumentPosition, 1, DOM1_MethodPreCheck, DOM1__method__compareDocumentPosition__ProcArray, sii_nil},	/* compareDocumentPosition */
	{SLIM_TKNAM_DOM1M_contains, DOM1_Method_contains, 1, DOM1_MethodPreCheck, DOM1__method__contains__ProcArray, sii_nil},	/* contains */
	{SLIM_TKNAM_DOM1M_createAttribute, DOM1_Method_createAttribute, 1, DOM1_MethodPreCheck, DOM1__method__createAttribute__ProcArray, sii_nil},	/* createAttribute */
	{SLIM_TKNAM_DOM1M_createAttributeNS, DOM1_Method_createAttributeNS, 2, DOM1_MethodPreCheck, DOM1__method__createAttributeNS__ProcArray, sii_nil},	/* createAttributeNS */
	{SLIM_TKNAM_DOM1M_createCDATASection, DOM1_Method_createCDATASection, 1, DOM1_MethodPreCheck, DOM1__method__createCDATASection__ProcArray, sii_nil},	/* createCDATASection */
	{SLIM_TKNAM_DOM1M_createCaption, DOM1_Method_createCaption, 0, DOM1_MethodPreCheck, DOM1__method__createCaption__ProcArray, sii_nil},	/* createCaption */
	{SLIM_TKNAM_DOM1M_createChannelObject, DOM1_Method_createChannelObject, 6, DOM1_MethodPreCheck, DOM1__method__createChannelObject__ProcArray, sii_nil},	/* createChannelObject */
	{SLIM_TKNAM_DOM1M_createComment, DOM1_Method_createComment, 1, DOM1_MethodPreCheck, DOM1__method__createComment__ProcArray, sii_nil},	/* createComment */
	{SLIM_TKNAM_DOM1M_createDocument, DOM1_Method_createDocument, 3, DOM1_MethodPreCheck, DOM1__method__createDocument__ProcArray, sii_nil},	/* createDocument */
	{SLIM_TKNAM_DOM1M_createDocumentFragment, DOM1_Method_createDocumentFragment, 0, DOM1_MethodPreCheck, DOM1__method__createDocumentFragment__ProcArray, sii_nil},	/* createDocumentFragment */
	{SLIM_TKNAM_DOM1M_createDocumentType, DOM1_Method_createDocumentType, 3, DOM1_MethodPreCheck, DOM1__method__createDocumentType__ProcArray, sii_nil},	/* createDocumentType */
	{SLIM_TKNAM_DOM1M_createElement, DOM1_Method_createElement, 1, DOM1_MethodPreCheck, DOM1__method__createElement__ProcArray, sii_nil},	/* createElement */
	{SLIM_TKNAM_DOM1M_createElementNS, DOM1_Method_createElementNS, 2, DOM1_MethodPreCheck, DOM1__method__createElementNS__ProcArray, sii_nil},	/* createElementNS */
	{SLIM_TKNAM_DOM1M_createEntityReference, DOM1_Method_createEntityReference, 1, DOM1_MethodPreCheck, DOM1__method__createEntityReference__ProcArray, sii_nil},	/* createEntityReference */
	{SLIM_TKNAM_DOM1M_createEvent, DOM1_Method_createEvent, 1, DOM1_MethodPreCheck, DOM1__method__createEvent__ProcArray, sii_nil},	/* createEvent */
	{SLIM_TKNAM_DOM1M_createFilteredList, DOM1_Method_createFilteredList, 2, DOM1_MethodPreCheck, DOM1__method__createFilteredList__ProcArray, sii_nil},	/* createFilteredList */
	{SLIM_TKNAM_DOM1M_createLinearGradient, DOM1_Method_createLinearGradient, 4, DOM1_MethodPreCheck, DOM1__method__createLinearGradient__ProcArray, sii_nil},	/* createLinearGradient */
	{SLIM_TKNAM_DOM1M_createNodeIterator, DOM1_Method_createNodeIterator, 4, DOM1_MethodPreCheck, DOM1__method__createNodeIterator__ProcArray, sii_nil},	/* createNodeIterator */
	{SLIM_TKNAM_DOM1M_createPattern, DOM1_Method_createPattern, 2, DOM1_MethodPreCheck, DOM1__method__createPattern__ProcArray, sii_nil},	/* createPattern */
	{SLIM_TKNAM_DOM1M_createProcessingInstruction, DOM1_Method_createProcessingInstruction, 2, DOM1_MethodPreCheck, DOM1__method__createProcessingInstruction__ProcArray, sii_nil},	/* createProcessingInstruction */
	{SLIM_TKNAM_DOM1M_createRadialGradient, DOM1_Method_createRadialGradient, 6, DOM1_MethodPreCheck, DOM1__method__createRadialGradient__ProcArray, sii_nil},	/* createRadialGradient */
	{SLIM_TKNAM_DOM1M_createRange, DOM1_Method_createRange, 0, DOM1_MethodPreCheck, DOM1__method__createRange__ProcArray, sii_nil},	/* createRange */
	{SLIM_TKNAM_DOM1M_createTFoot, DOM1_Method_createTFoot, 0, DOM1_MethodPreCheck, DOM1__method__createTFoot__ProcArray, sii_nil},	/* createTFoot */
	{SLIM_TKNAM_DOM1M_createTHead, DOM1_Method_createTHead, 0, DOM1_MethodPreCheck, DOM1__method__createTHead__ProcArray, sii_nil},	/* createTHead */
	{SLIM_TKNAM_DOM1M_createTextNode, DOM1_Method_createTextNode, 1, DOM1_MethodPreCheck, DOM1__method__createTextNode__ProcArray, sii_nil},	/* createTextNode */
	{SLIM_TKNAM_DOM1M_createTreeWalker, DOM1_Method_createTreeWalker, 4, DOM1_MethodPreCheck, DOM1__method__createTreeWalker__ProcArray, sii_nil},	/* createTreeWalker */
	{SLIM_TKNAM_DOM1M_deleteCaption, DOM1_Method_deleteCaption, 0, DOM1_MethodPreCheck, DOM1__method__deleteCaption__ProcArray, sii_nil},	/* deleteCaption */
	{SLIM_TKNAM_DOM1M_deleteCell, DOM1_Method_deleteCell, 1, DOM1_MethodPreCheck, DOM1__method__deleteCell__ProcArray, sii_nil},	/* deleteCell */
	{SLIM_TKNAM_DOM1M_deleteContents, DOM1_Method_deleteContents, 0, DOM1_MethodPreCheck, DOM1__method__deleteContents__ProcArray, sii_nil},	/* deleteContents */
	{SLIM_TKNAM_DOM1M_deleteData, DOM1_Method_deleteData, 2, DOM1_MethodPreCheck, DOM1__method__deleteData__ProcArray, sii_nil},	/* deleteData */
	{SLIM_TKNAM_DOM1M_deleteRow, DOM1_Method_deleteRow, 1, DOM1_MethodPreCheck, DOM1__method__deleteRow__ProcArray, sii_nil},	/* deleteRow */
	{SLIM_TKNAM_DOM1M_deleteTFoot, DOM1_Method_deleteTFoot, 0, DOM1_MethodPreCheck, DOM1__method__deleteTFoot__ProcArray, sii_nil},	/* deleteTFoot */
	{SLIM_TKNAM_DOM1M_deleteTHead, DOM1_Method_deleteTHead, 0, DOM1_MethodPreCheck, DOM1__method__deleteTHead__ProcArray, sii_nil},	/* deleteTHead */
	{SLIM_TKNAM_DOM1M_detach, DOM1_Method_detach, 0, DOM1_MethodPreCheck, DOM1__method__detach__ProcArray, sii_nil},	/* detach */
	{SLIM_TKNAM_DOM1M_detachEvent, DOM1_Method_detachEvent, 2, DOM1_MethodPreCheck, DOM1__method__detachEvent__ProcArray, sii_nil},	/* detachEvent */
	{SLIM_TKNAM_DOM1M_dispatchEvent, DOM1_Method_dispatchEvent, 1, DOM1_MethodPreCheck, DOM1__method__dispatchEvent__ProcArray, sii_nil},	/* dispatchEvent */
	{SLIM_TKNAM_DOM1M_drawImage, DOM1_Method_drawImage, 9, DOM1_MethodPreCheck, DOM1__method__drawImage__ProcArray, sii_nil},	/* drawImage */
	{SLIM_TKNAM_DOM1M_end, DOM1_Method_end, 1, DOM1_MethodPreCheck, DOM1__method__end__ProcArray, sii_nil},	/* end */
	{SLIM_TKNAM_DOM1M_extractContents, DOM1_Method_extractContents, 0, DOM1_MethodPreCheck, DOM1__method__extractContents__ProcArray, sii_nil},	/* extractContents */
	{SLIM_TKNAM_DOM1M_fill, DOM1_Method_fill, 0, DOM1_MethodPreCheck, DOM1__method__fill__ProcArray, sii_nil},	/* fill */
	{SLIM_TKNAM_DOM1M_fillRect, DOM1_Method_fillRect, 4, DOM1_MethodPreCheck, DOM1__method__fillRect__ProcArray, sii_nil},	/* fillRect */
	{SLIM_TKNAM_DOM1M_fillText, DOM1_Method_fillText, 4, DOM1_MethodPreCheck, DOM1__method__fillText__ProcArray, sii_nil},	/* fillText */
	{SLIM_TKNAM_DOM1M_firstChild, DOM1_Method_firstChild, 0, DOM1_MethodPreCheck, DOM1__method__firstChild__ProcArray, sii_nil},	/* firstChild */
	{SLIM_TKNAM_DOM1M_focus, DOM1_Method_focus, 0, DOM1_MethodPreCheck, DOM1__method__focus__ProcArray, sii_nil},	/* focus */
	{SLIM_TKNAM_DOM1M_getAdjacentText, DOM1_Method_getAdjacentText, 1, DOM1_MethodPreCheck, DOM1__method__getAdjacentText__ProcArray, sii_nil},	/* getAdjacentText */
	{SLIM_TKNAM_DOM1M_getAttribute, DOM1_Method_getAttribute, 1, DOM1_MethodPreCheck, DOM1__method__getAttribute__ProcArray, sii_nil},	/* getAttribute */
	{SLIM_TKNAM_DOM1M_getAttributeNS, DOM1_Method_getAttributeNS, 2, DOM1_MethodPreCheck, DOM1__method__getAttributeNS__ProcArray, sii_nil},	/* getAttributeNS */
	{SLIM_TKNAM_DOM1M_getAttributeNode, DOM1_Method_getAttributeNode, 1, DOM1_MethodPreCheck, DOM1__method__getAttributeNode__ProcArray, sii_nil},	/* getAttributeNode */
	{SLIM_TKNAM_DOM1M_getAttributeNodeNS, DOM1_Method_getAttributeNodeNS, 2, DOM1_MethodPreCheck, DOM1__method__getAttributeNodeNS__ProcArray, sii_nil},	/* getAttributeNodeNS */
	{SLIM_TKNAM_DOM1M_getBlockUnrated, DOM1_Method_getBlockUnrated, 0, DOM1_MethodPreCheck, DOM1__method__getBlockUnrated__ProcArray, sii_nil},	/* getBlockUnrated */
	{SLIM_TKNAM_DOM1M_getBoxObjectFor, DOM1_Method_getBoxObjectFor, 1, DOM1_MethodPreCheck, DOM1__method__getBoxObjectFor__ProcArray, sii_nil},	/* getBoxObjectFor */
	{SLIM_TKNAM_DOM1M_getChannelConfig, DOM1_Method_getChannelConfig, 0, DOM1_MethodPreCheck, DOM1__method__getChannelConfig__ProcArray, sii_nil},	/* getChannelConfig */
	{SLIM_TKNAM_DOM1M_getComponents, DOM1_Method_getComponents, 1, DOM1_MethodPreCheck, DOM1__method__getComponents__ProcArray, sii_nil},	/* getComponents */
	{SLIM_TKNAM_DOM1M_getContext, DOM1_Method_getContext, 1, DOM1_MethodPreCheck, DOM1__method__getContext__ProcArray, sii_nil},	/* getContext */
	{SLIM_TKNAM_DOM1M_getCurrentActiveComponents, DOM1_Method_getCurrentActiveComponents, 1, DOM1_MethodPreCheck, DOM1__method__getCurrentActiveComponents__ProcArray, sii_nil},	/* getCurrentActiveComponents */
	{SLIM_TKNAM_DOM1M_getDownloads, DOM1_Method_getDownloads, 1, DOM1_MethodPreCheck, DOM1__method__getDownloads__ProcArray, sii_nil},	/* getDownloads */
	{SLIM_TKNAM_DOM1M_getElementById, DOM1_Method_getElementById, 1, DOM1_MethodPreCheck, DOM1__method__getElementById__ProcArray, sii_nil},	/* getElementById */
	{SLIM_TKNAM_DOM1M_getElementsByClassName, DOM1_Method_getElementsByClassName, 1, DOM1_MethodPreCheck, DOM1__method__getElementsByClassName__ProcArray, sii_nil},	/* getElementsByClassName */
	{SLIM_TKNAM_DOM1M_getElementsByName, DOM1_Method_getElementsByName, 1, DOM1_MethodPreCheck, DOM1__method__getElementsByName__ProcArray, sii_nil},	/* getElementsByName */
	{SLIM_TKNAM_DOM1M_getElementsByTagName, DOM1_Method_getElementsByTagName, 1, DOM1_MethodPreCheck, DOM1__method__getElementsByTagName__ProcArray, sii_nil},	/* getElementsByTagName */
	{SLIM_TKNAM_DOM1M_getElementsByTagNameNS, DOM1_Method_getElementsByTagNameNS, 2, DOM1_MethodPreCheck, DOM1__method__getElementsByTagNameNS__ProcArray, sii_nil},	/* getElementsByTagNameNS */
	{SLIM_TKNAM_DOM1M_getImageData, DOM1_Method_getImageData, 4, DOM1_MethodPreCheck, DOM1__method__getImageData__ProcArray, sii_nil},	/* getImageData */
	{SLIM_TKNAM_DOM1M_getNamedItem, DOM1_Method_getNamedItem, 1, DOM1_MethodPreCheck, DOM1__method__getNamedItem__ProcArray, sii_nil},	/* getNamedItem */
	{SLIM_TKNAM_DOM1M_getNamedItemNS, DOM1_Method_getNamedItemNS, 2, DOM1_MethodPreCheck, DOM1__method__getNamedItemNS__ProcArray, sii_nil},	/* getNamedItemNS */
	{SLIM_TKNAM_DOM1M_getOwnerApplication, DOM1_Method_getOwnerApplication, 1, DOM1_MethodPreCheck, DOM1__method__getOwnerApplication__ProcArray, sii_nil},	/* getOwnerApplication */
	{SLIM_TKNAM_DOM1M_getSinkProtocolInfo, DOM1_Method_getSinkProtocolInfo, 0, DOM1_MethodPreCheck, DOM1__method__getSinkProtocolInfo__ProcArray, sii_nil},	/* getSinkProtocolInfo */
	{SLIM_TKNAM_DOM1M_getTransportStateVariables, DOM1_Method_getTransportStateVariables, 1, DOM1_MethodPreCheck, DOM1__method__getTransportStateVariables__ProcArray, sii_nil},	/* getTransportStateVariables */
	{SLIM_TKNAM_DOM1M_getVolume, DOM1_Method_getVolume, 0, DOM1_MethodPreCheck, DOM1__method__getVolume__ProcArray, sii_nil},	/* getVolume */
	{SLIM_TKNAM_DOM1M_hasAttribute, DOM1_Method_hasAttribute, 1, DOM1_MethodPreCheck, DOM1__method__hasAttribute__ProcArray, sii_nil},	/* hasAttribute */
	{SLIM_TKNAM_DOM1M_hasAttributeNS, DOM1_Method_hasAttributeNS, 2, DOM1_MethodPreCheck, DOM1__method__hasAttributeNS__ProcArray, sii_nil},	/* hasAttributeNS */
	{SLIM_TKNAM_DOM1M_hasAttributes, DOM1_Method_hasAttributes, 0, DOM1_MethodPreCheck, DOM1__method__hasAttributes__ProcArray, sii_nil},	/* hasAttributes */
	{SLIM_TKNAM_DOM1M_hasCapability, DOM1_Method_hasCapability, 1, DOM1_MethodPreCheck, DOM1__method__hasCapability__ProcArray, sii_nil},	/* hasCapability */
	{SLIM_TKNAM_DOM1M_hasChildNodes, DOM1_Method_hasChildNodes, 0, DOM1_MethodPreCheck, DOM1__method__hasChildNodes__ProcArray, sii_nil},	/* hasChildNodes */
	{SLIM_TKNAM_DOM1M_hasFeature, DOM1_Method_hasFeature, 2, DOM1_MethodPreCheck, DOM1__method__hasFeature__ProcArray, sii_nil},	/* hasFeature */
	{SLIM_TKNAM_DOM1M_hasFocus, DOM1_Method_hasFocus, 0, DOM1_MethodPreCheck, DOM1__method__hasFocus__ProcArray, sii_nil},	/* hasFocus */
	{SLIM_TKNAM_DOM1M_importNode, DOM1_Method_importNode, 2, DOM1_MethodPreCheck, DOM1__method__importNode__ProcArray, sii_nil},	/* importNode */
	{SLIM_TKNAM_DOM1M_insertAdjacentElement, DOM1_Method_insertAdjacentElement, 2, DOM1_MethodPreCheck, DOM1__method__insertAdjacentElement__ProcArray, sii_nil},	/* insertAdjacentElement */
	{SLIM_TKNAM_DOM1M_insertAdjacentHTML, DOM1_Method_insertAdjacentHTML, 2, DOM1_MethodPreCheck, DOM1__method__insertAdjacentHTML__ProcArray, sii_nil},	/* insertAdjacentHTML */
	{SLIM_TKNAM_DOM1M_insertAdjacentText, DOM1_Method_insertAdjacentText, 2, DOM1_MethodPreCheck, DOM1__method__insertAdjacentText__ProcArray, sii_nil},	/* insertAdjacentText */
	{SLIM_TKNAM_DOM1M_insertBefore, DOM1_Method_insertBefore, 2, DOM1_MethodPreCheck, DOM1__method__insertBefore__ProcArray, sii_nil},	/* insertBefore */
	{SLIM_TKNAM_DOM1M_insertCell, DOM1_Method_insertCell, 1, DOM1_MethodPreCheck, DOM1__method__insertCell__ProcArray, sii_nil},	/* insertCell */
	{SLIM_TKNAM_DOM1M_insertData, DOM1_Method_insertData, 2, DOM1_MethodPreCheck, DOM1__method__insertData__ProcArray, sii_nil},	/* insertData */
	{SLIM_TKNAM_DOM1M_insertNode, DOM1_Method_insertNode, 1, DOM1_MethodPreCheck, DOM1__method__insertNode__ProcArray, sii_nil},	/* insertNode */
	{SLIM_TKNAM_DOM1M_insertRow, DOM1_Method_insertRow, 1, DOM1_MethodPreCheck, DOM1__method__insertRow__ProcArray, sii_nil},	/* insertRow */
	{SLIM_TKNAM_DOM1M_isPointInPath, DOM1_Method_isPointInPath, 2, DOM1_MethodPreCheck, DOM1__method__isPointInPath__ProcArray, sii_nil},	/* isPointInPath */
	{SLIM_TKNAM_DOM1M_isSupported, DOM1_Method_isSupported, 2, DOM1_MethodPreCheck, DOM1__method__isSupported__ProcArray, sii_nil},	/* isSupported */
	{SLIM_TKNAM_DOM1M_item, DOM1_Method_item, 1, DOM1_MethodPreCheck, DOM1__method__item__ProcArray, sii_nil},	/* item */
	{SLIM_TKNAM_DOM1M_lastChild, DOM1_Method_lastChild, 0, DOM1_MethodPreCheck, DOM1__method__lastChild__ProcArray, sii_nil},	/* lastChild */
	{SLIM_TKNAM_DOM1M_lineTo, DOM1_Method_lineTo, 2, DOM1_MethodPreCheck, DOM1__method__lineTo__ProcArray, sii_nil},	/* lineTo */
	{SLIM_TKNAM_DOM1M_load, DOM1_Method_load, 0, DOM1_MethodPreCheck, DOM1__method__load__ProcArray, sii_nil},	/* load */
	{SLIM_TKNAM_DOM1M_moveTo, DOM1_Method_moveTo, 2, DOM1_MethodPreCheck, DOM1__method__moveTo__ProcArray, sii_nil},	/* moveTo */
	{SLIM_TKNAM_DOM1M_namedItem, DOM1_Method_namedItem, 1, DOM1_MethodPreCheck, DOM1__method__namedItem__ProcArray, sii_nil},	/* namedItem */
	{SLIM_TKNAM_DOM1M_next, DOM1_Method_next, 0, DOM1_MethodPreCheck, DOM1__method__next__ProcArray, sii_nil},	/* next */
	{SLIM_TKNAM_DOM1M_nextChannel, DOM1_Method_nextChannel, 0, DOM1_MethodPreCheck, DOM1__method__nextChannel__ProcArray, sii_nil},	/* nextChannel */
	{SLIM_TKNAM_DOM1M_nextNode, DOM1_Method_nextNode, 0, DOM1_MethodPreCheck, DOM1__method__nextNode__ProcArray, sii_nil},	/* nextNode */
	{SLIM_TKNAM_DOM1M_nextSibling, DOM1_Method_nextSibling, 0, DOM1_MethodPreCheck, DOM1__method__nextSibling__ProcArray, sii_nil},	/* nextSibling */
	{SLIM_TKNAM_DOM1M_normalize, DOM1_Method_normalize, 0, DOM1_MethodPreCheck, DOM1__method__normalize__ProcArray, sii_nil},	/* normalize */
	{SLIM_TKNAM_DOM1M_open, DOM1_Method_open, 0, DOM1_MethodPreCheck, DOM1__method__open__ProcArray, sii_nil},	/* open */
	{SLIM_TKNAM_DOM1M_parentNode, DOM1_Method_parentNode, 0, DOM1_MethodPreCheck, DOM1__method__parentNode__ProcArray, sii_nil},	/* parentNode */
	{SLIM_TKNAM_DOM1M_pause, DOM1_Method_pause, 0, DOM1_MethodPreCheck, DOM1__method__pause__ProcArray, sii_nil},	/* pause */
	{SLIM_TKNAM_DOM1M_play, DOM1_Method_play, 1, DOM1_MethodPreCheck, DOM1__method__play__ProcArray, sii_nil},	/* play */
	{SLIM_TKNAM_DOM1M_prevChannel, DOM1_Method_prevChannel, 0, DOM1_MethodPreCheck, DOM1__method__prevChannel__ProcArray, sii_nil},	/* prevChannel */
	{SLIM_TKNAM_DOM1M_previous, DOM1_Method_previous, 0, DOM1_MethodPreCheck, DOM1__method__previous__ProcArray, sii_nil},	/* previous */
	{SLIM_TKNAM_DOM1M_previousNode, DOM1_Method_previousNode, 0, DOM1_MethodPreCheck, DOM1__method__previousNode__ProcArray, sii_nil},	/* previousNode */
	{SLIM_TKNAM_DOM1M_previousSibling, DOM1_Method_previousSibling, 0, DOM1_MethodPreCheck, DOM1__method__previousSibling__ProcArray, sii_nil},	/* previousSibling */
	{SLIM_TKNAM_DOM1M_putImageData, DOM1_Method_putImageData, 3, DOM1_MethodPreCheck, DOM1__method__putImageData__ProcArray, sii_nil},	/* putImageData */
	{SLIM_TKNAM_DOM1M_quadraticCurveTo, DOM1_Method_quadraticCurveTo, 4, DOM1_MethodPreCheck, DOM1__method__quadraticCurveTo__ProcArray, sii_nil},	/* quadraticCurveTo */
	{SLIM_TKNAM_DOM1M_queue, DOM1_Method_queue, 1, DOM1_MethodPreCheck, DOM1__method__queue__ProcArray, sii_nil},	/* queue */
	{SLIM_TKNAM_DOM1M_recordNow, DOM1_Method_recordNow, 1, DOM1_MethodPreCheck, DOM1__method__recordNow__ProcArray, sii_nil},	/* recordNow */
	{SLIM_TKNAM_DOM1M_rect, DOM1_Method_rect, 4, DOM1_MethodPreCheck, DOM1__method__rect__ProcArray, sii_nil},	/* rect */
	{SLIM_TKNAM_DOM1M_registerDownload, DOM1_Method_registerDownload, 2, DOM1_MethodPreCheck, DOM1__method__registerDownload__ProcArray, sii_nil},	/* registerDownload */
	{SLIM_TKNAM_DOM1M_registerDownloadURL, DOM1_Method_registerDownloadURL, 3, DOM1_MethodPreCheck, DOM1__method__registerDownloadURL__ProcArray, sii_nil},	/* registerDownloadURL */
	{SLIM_TKNAM_DOM1M_release, DOM1_Method_release, 0, DOM1_MethodPreCheck, DOM1__method__release__ProcArray, sii_nil},	/* release */
	{SLIM_TKNAM_DOM1M_remove, DOM1_Method_remove, 1, DOM1_MethodPreCheck, DOM1__method__remove__ProcArray, sii_nil},	/* remove */
	{SLIM_TKNAM_DOM1M_removeAttribute, DOM1_Method_removeAttribute, 1, DOM1_MethodPreCheck, DOM1__method__removeAttribute__ProcArray, sii_nil},	/* removeAttribute */
	{SLIM_TKNAM_DOM1M_removeAttributeNS, DOM1_Method_removeAttributeNS, 2, DOM1_MethodPreCheck, DOM1__method__removeAttributeNS__ProcArray, sii_nil},	/* removeAttributeNS */
	{SLIM_TKNAM_DOM1M_removeAttributeNode, DOM1_Method_removeAttributeNode, 1, DOM1_MethodPreCheck, DOM1__method__removeAttributeNode__ProcArray, sii_nil},	/* removeAttributeNode */
	{SLIM_TKNAM_DOM1M_removeChild, DOM1_Method_removeChild, 1, DOM1_MethodPreCheck, DOM1__method__removeChild__ProcArray, sii_nil},	/* removeChild */
	{SLIM_TKNAM_DOM1M_removeEventListener, DOM1_Method_removeEventListener, 3, DOM1_MethodPreCheck, DOM1__method__removeEventListener__ProcArray, sii_nil},	/* removeEventListener */
	{SLIM_TKNAM_DOM1M_removeNamedItem, DOM1_Method_removeNamedItem, 1, DOM1_MethodPreCheck, DOM1__method__removeNamedItem__ProcArray, sii_nil},	/* removeNamedItem */
	{SLIM_TKNAM_DOM1M_removeNamedItemNS, DOM1_Method_removeNamedItemNS, 2, DOM1_MethodPreCheck, DOM1__method__removeNamedItemNS__ProcArray, sii_nil},	/* removeNamedItemNS */
	{SLIM_TKNAM_DOM1M_removeStreamEventListener, DOM1_Method_removeStreamEventListener, 3, DOM1_MethodPreCheck, DOM1__method__removeStreamEventListener__ProcArray, sii_nil},	/* removeStreamEventListener */
	{SLIM_TKNAM_DOM1M_replaceAdjacentText, DOM1_Method_replaceAdjacentText, 2, DOM1_MethodPreCheck, DOM1__method__replaceAdjacentText__ProcArray, sii_nil},	/* replaceAdjacentText */
	{SLIM_TKNAM_DOM1M_replaceChild, DOM1_Method_replaceChild, 2, DOM1_MethodPreCheck, DOM1__method__replaceChild__ProcArray, sii_nil},	/* replaceChild */
	{SLIM_TKNAM_DOM1M_replaceData, DOM1_Method_replaceData, 3, DOM1_MethodPreCheck, DOM1__method__replaceData__ProcArray, sii_nil},	/* replaceData */
	{SLIM_TKNAM_DOM1M_reset, DOM1_Method_reset, 0, DOM1_MethodPreCheck, DOM1__method__reset__ProcArray, sii_nil},	/* reset */
	{SLIM_TKNAM_DOM1M_restore, DOM1_Method_restore, 0, DOM1_MethodPreCheck, DOM1__method__restore__ProcArray, sii_nil},	/* restore */
	{SLIM_TKNAM_DOM1M_resume, DOM1_Method_resume, 0, DOM1_MethodPreCheck, DOM1__method__resume__ProcArray, sii_nil},	/* resume */
	{SLIM_TKNAM_DOM1M_rotate, DOM1_Method_rotate, 1, DOM1_MethodPreCheck, DOM1__method__rotate__ProcArray, sii_nil},	/* rotate */
	{SLIM_TKNAM_DOM1M_save, DOM1_Method_save, 0, DOM1_MethodPreCheck, DOM1__method__save__ProcArray, sii_nil},	/* save */
	{SLIM_TKNAM_DOM1M_scale, DOM1_Method_scale, 2, DOM1_MethodPreCheck, DOM1__method__scale__ProcArray, sii_nil},	/* scale */
	{SLIM_TKNAM_DOM1M_scrollIntoView, DOM1_Method_scrollIntoView, 1, DOM1_MethodPreCheck, DOM1__method__scrollIntoView__ProcArray, sii_nil},	/* scrollIntoView */
	{SLIM_TKNAM_DOM1M_seek, DOM1_Method_seek, 2, DOM1_MethodPreCheck, DOM1__method__seek__ProcArray, sii_nil},	/* seek */
	{SLIM_TKNAM_DOM1M_select, DOM1_Method_select, 0, DOM1_MethodPreCheck, DOM1__method__select__ProcArray, sii_nil},	/* select */
	{SLIM_TKNAM_DOM1M_selectComponent, DOM1_Method_selectComponent, 1, DOM1_MethodPreCheck, DOM1__method__selectComponent__ProcArray, sii_nil},	/* selectComponent */
	{SLIM_TKNAM_DOM1M_selectNode, DOM1_Method_selectNode, 1, DOM1_MethodPreCheck, DOM1__method__selectNode__ProcArray, sii_nil},	/* selectNode */
	{SLIM_TKNAM_DOM1M_selectNodeContents, DOM1_Method_selectNodeContents, 1, DOM1_MethodPreCheck, DOM1__method__selectNodeContents__ProcArray, sii_nil},	/* selectNodeContents */
	{SLIM_TKNAM_DOM1M_sendContentPurchaseMessage, DOM1_Method_sendContentPurchaseMessage, 3, DOM1_MethodPreCheck, DOM1__method__sendContentPurchaseMessage__ProcArray, sii_nil},	/* sendContentPurchaseMessage */
	{SLIM_TKNAM_DOM1M_sendDRMMessage, DOM1_Method_sendDRMMessage, 3, DOM1_MethodPreCheck, DOM1__method__sendDRMMessage__ProcArray, sii_nil},	/* sendDRMMessage */
	{SLIM_TKNAM_DOM1M_setAttribute, DOM1_Method_setAttribute, 2, DOM1_MethodPreCheck, DOM1__method__setAttribute__ProcArray, sii_nil},	/* setAttribute */
	{SLIM_TKNAM_DOM1M_setAttributeNS, DOM1_Method_setAttributeNS, 3, DOM1_MethodPreCheck, DOM1__method__setAttributeNS__ProcArray, sii_nil},	/* setAttributeNS */
	{SLIM_TKNAM_DOM1M_setAttributeNode, DOM1_Method_setAttributeNode, 1, DOM1_MethodPreCheck, DOM1__method__setAttributeNode__ProcArray, sii_nil},	/* setAttributeNode */
	{SLIM_TKNAM_DOM1M_setAttributeNodeNS, DOM1_Method_setAttributeNodeNS, 1, DOM1_MethodPreCheck, DOM1__method__setAttributeNodeNS__ProcArray, sii_nil},	/* setAttributeNodeNS */
	{SLIM_TKNAM_DOM1M_setChannel, DOM1_Method_setChannel, 4, DOM1_MethodPreCheck, DOM1__method__setChannel__ProcArray, sii_nil},	/* setChannel */
	{SLIM_TKNAM_DOM1M_setEnd, DOM1_Method_setEnd, 2, DOM1_MethodPreCheck, DOM1__method__setEnd__ProcArray, sii_nil},	/* setEnd */
	{SLIM_TKNAM_DOM1M_setEndAfter, DOM1_Method_setEndAfter, 1, DOM1_MethodPreCheck, DOM1__method__setEndAfter__ProcArray, sii_nil},	/* setEndAfter */
	{SLIM_TKNAM_DOM1M_setEndBefore, DOM1_Method_setEndBefore, 1, DOM1_MethodPreCheck, DOM1__method__setEndBefore__ProcArray, sii_nil},	/* setEndBefore */
	{SLIM_TKNAM_DOM1M_setFullScreen, DOM1_Method_setFullScreen, 1, DOM1_MethodPreCheck, DOM1__method__setFullScreen__ProcArray, sii_nil},	/* setFullScreen */
	{SLIM_TKNAM_DOM1M_setNamedItem, DOM1_Method_setNamedItem, 1, DOM1_MethodPreCheck, DOM1__method__setNamedItem__ProcArray, sii_nil},	/* setNamedItem */
	{SLIM_TKNAM_DOM1M_setNamedItemNS, DOM1_Method_setNamedItemNS, 1, DOM1_MethodPreCheck, DOM1__method__setNamedItemNS__ProcArray, sii_nil},	/* setNamedItemNS */
	{SLIM_TKNAM_DOM1M_setSource, DOM1_Method_setSource, 1, DOM1_MethodPreCheck, DOM1__method__setSource__ProcArray, sii_nil},	/* setSource */
	{SLIM_TKNAM_DOM1M_setSpeed, DOM1_Method_setSpeed, 1, DOM1_MethodPreCheck, DOM1__method__setSpeed__ProcArray, sii_nil},	/* setSpeed */
	{SLIM_TKNAM_DOM1M_setStart, DOM1_Method_setStart, 2, DOM1_MethodPreCheck, DOM1__method__setStart__ProcArray, sii_nil},	/* setStart */
	{SLIM_TKNAM_DOM1M_setStartAfter, DOM1_Method_setStartAfter, 1, DOM1_MethodPreCheck, DOM1__method__setStartAfter__ProcArray, sii_nil},	/* setStartAfter */
	{SLIM_TKNAM_DOM1M_setStartBefore, DOM1_Method_setStartBefore, 1, DOM1_MethodPreCheck, DOM1__method__setStartBefore__ProcArray, sii_nil},	/* setStartBefore */
	{SLIM_TKNAM_DOM1M_setTransform, DOM1_Method_setTransform, 6, DOM1_MethodPreCheck, DOM1__method__setTransform__ProcArray, sii_nil},	/* setTransform */
	{SLIM_TKNAM_DOM1M_setTransportStateVariables, DOM1_Method_setTransportStateVariables, 1, DOM1_MethodPreCheck, DOM1__method__setTransportStateVariables__ProcArray, sii_nil},	/* setTransportStateVariables */
	{SLIM_TKNAM_DOM1M_setVolume, DOM1_Method_setVolume, 1, DOM1_MethodPreCheck, DOM1__method__setVolume__ProcArray, sii_nil},	/* setVolume */
	{SLIM_TKNAM_DOM1M_splitText, DOM1_Method_splitText, 1, DOM1_MethodPreCheck, DOM1__method__splitText__ProcArray, sii_nil},	/* splitText */
	{SLIM_TKNAM_DOM1M_start, DOM1_Method_start, 1, DOM1_MethodPreCheck, DOM1__method__start__ProcArray, sii_nil},	/* start */
	{SLIM_TKNAM_DOM1M_stop, DOM1_Method_stop, 0, DOM1_MethodPreCheck, DOM1__method__stop__ProcArray, sii_nil},	/* stop */
	{SLIM_TKNAM_DOM1M_stopRecording, DOM1_Method_stopRecording, 0, DOM1_MethodPreCheck, DOM1__method__stopRecording__ProcArray, sii_nil},	/* stopRecording */
	{SLIM_TKNAM_DOM1M_stopTimeshift, DOM1_Method_stopTimeshift, 0, DOM1_MethodPreCheck, DOM1__method__stopTimeshift__ProcArray, sii_nil},	/* stopTimeshift */
	{SLIM_TKNAM_DOM1M_stroke, DOM1_Method_stroke, 0, DOM1_MethodPreCheck, DOM1__method__stroke__ProcArray, sii_nil},	/* stroke */
	{SLIM_TKNAM_DOM1M_strokeRect, DOM1_Method_strokeRect, 4, DOM1_MethodPreCheck, DOM1__method__strokeRect__ProcArray, sii_nil},	/* strokeRect */
	{SLIM_TKNAM_DOM1M_submit, DOM1_Method_submit, 0, DOM1_MethodPreCheck, DOM1__method__submit__ProcArray, sii_nil},	/* submit */
	{SLIM_TKNAM_DOM1M_substringData, DOM1_Method_substringData, 2, DOM1_MethodPreCheck, DOM1__method__substringData__ProcArray, sii_nil},	/* substringData */
	{SLIM_TKNAM_DOM1M_surroundContents, DOM1_Method_surroundContents, 1, DOM1_MethodPreCheck, DOM1__method__surroundContents__ProcArray, sii_nil},	/* surroundContents */
	{SLIM_TKNAM_DOM1M_tags, DOM1_Method_tags, 1, DOM1_MethodPreCheck, DOM1__method__tags__ProcArray, sii_nil},	/* tags */
	{SLIM_TKNAM_DOM1M_toDataURL, DOM1_Method_toDataURL, 1, DOM1_MethodPreCheck, DOM1__method__toDataURL__ProcArray, sii_nil},	/* toDataURL */
	{SLIM_TKNAM_DOM1M_toString, DOM1_Method_toString, 0, DOM1_MethodPreCheck, DOM1__method__toString__ProcArray, sii_nil},	/* toString */
	{SLIM_TKNAM_DOM1M_transform, DOM1_Method_transform, 6, DOM1_MethodPreCheck, DOM1__method__transform__ProcArray, sii_nil},	/* transform */
	{SLIM_TKNAM_DOM1M_translate, DOM1_Method_translate, 2, DOM1_MethodPreCheck, DOM1__method__translate__ProcArray, sii_nil},	/* translate */
	{SLIM_TKNAM_DOM1M_unselectComponent, DOM1_Method_unselectComponent, 1, DOM1_MethodPreCheck, DOM1__method__unselectComponent__ProcArray, sii_nil},	/* unselectComponent */
	{SLIM_TKNAM_DOM1M_valueOf, DOM1_Method_valueOf, 0, DOM1_MethodPreCheck, DOM1__method__valueOf__ProcArray, sii_nil},	/* valueOf */
	{SLIM_TKNAM_DOM1M_write, DOM1_Method_write, 1, DOM1_MethodPreCheck, DOM1__method__write__ProcArray, sii_nil},	/* write */
	{SLIM_TKNAM_DOM1M_writeln, DOM1_Method_writeln, 1, DOM1_MethodPreCheck, DOM1__method__writeln__ProcArray, sii_nil},	/* writeln */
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
#endif /* SLIM_CONFIG_LOOM */


