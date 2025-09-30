/*
	loom_dom1_attr_resolve.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom1bind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

typedef slim_bool (*TDOM1AttrProc)(TScriptEngine, TDOMBind*, TDOMObj, slim_int, struct TDOM1AttrInfo_ *, TDOMValue*, slim_bool);

SLIM_PRIVATE SLIM_ROM TDOM1AttrProc cSlim_DOM1Attr_Proc[SLIM_TOKEN_DOM1A_TOKENS] =
{
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_unsignedshort,	/* COMPONENT_TYPE_AUDIO */
	DOM1_ROAttr_unsignedshort,	/* COMPONENT_TYPE_SUBTITLE */
	DOM1_ROAttr_unsignedshort,	/* COMPONENT_TYPE_VIDEO */
	DOM1_ROAttr_unsignedshort,	/* POSITION_CURRENT */
	DOM1_ROAttr_unsignedshort,	/* POSITION_END */
	DOM1_ROAttr_unsignedshort,	/* POSITION_START */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_ROAttr_DOMString_url,	/* URL */
	DOM1_RWAttr_DOMString_attr,	/* aLink */
	DOM1_RWAttr_DOMString_attr,	/* abbr */
	DOM1_RWAttr_DOMString_attr,	/* accept */
	DOM1_RWAttr_DOMString_cnAttrCharset,	/* acceptCharset */
	DOM1_RWAttr_DOMString_attr,	/* accessKey */
	DOM1_RWAttr_DOMString_uri,	/* action */
	DOM1_ROAttr_Element,	/* activeElement */
	DOM1_RWAttr_DOMString_attr_vl,	/* align */
	DOM1_RWAttr_DOMString_attr,	/* alinkColor */
	DOM1_ROAttr_SimpleList,	/* all */
	DOM1_RWAttr_DOMString_attr,	/* alt */
	DOM1_ROAttr_SimpleList,	/* anchors */
	DOM1_ROAttr_SimpleList,	/* applets */
	DOM1_RWAttr_DOMString,	/* archive */
	DOM1_ROAttr_SimpleList,	/* areas */
	DOM1_ROAttr_SimpleList,	/* attributes */
	DOM1_RWAttr_DOMString_attr,	/* axis */
	DOM1_RWAttr_DOMString_uri,	/* background */
	DOM1_RWAttr_DOMString_attr,	/* bgColor */
	DOM1_RWAttr_HTMLElement,	/* body */
	DOM1_RWAttr_DOMString_attr,	/* border */
	DOM1_ROAttr_SimpleObj,	/* canvas */
	DOM1_RWAttr_HTMLTableCaptionElement,	/* caption */
	DOM1_RWAttr_long_nth,	/* cellIndex */
	DOM1_RWAttr_DOMString_attr,	/* cellPadding */
	DOM1_RWAttr_DOMString_attr,	/* cellSpacing */
	DOM1_RWAttr_SimpleList,	/* cells */
	DOM1_RWAttr_DOMString_cnAttrCh,	/* ch */
	DOM1_RWAttr_DOMString_cnAttrChOff,	/* chOff */
	DOM1_ROAttr_DOMString,	/* characterSet */
	DOM1_RWAttr_DOMString_attr,	/* charset */
	DOM1_RWAttr_boolean,	/* checked */
	DOM1_ROAttr_SimpleList,	/* childNodes */
	DOM1_ROAttr_SimpleList,	/* children */
	DOM1_RWAttr_DOMString_attr,	/* cite */
	DOM1_RWAttr_DOMString_cnAttrClass,	/* className */
	DOM1_RWAttr_DOMString_attr_vl,	/* clear */
	DOM1_ROAttr_long_offset,	/* clientHeight */
	DOM1_ROAttr_long_offset,	/* clientLeft */
	DOM1_ROAttr_long_offset,	/* clientTop */
	DOM1_ROAttr_long_offset,	/* clientWidth */
	DOM1_RWAttr_DOMString_attr,	/* code */
	DOM1_RWAttr_DOMString_uri,	/* codeBase */
	DOM1_RWAttr_DOMString_attr,	/* codeType */
	DOM1_RWAttr_long_attr,	/* colSpan */
	DOM1_RWAttr_DOMString_attr,	/* color */
	DOM1_RWAttr_DOMString_long_attr,	/* cols */
	DOM1_RWAttr_boolean_exist,	/* compact */
	DOM1_ROAttr_DOMString,	/* compatMode */
	DOM1_ROAttr_boolean,	/* complete */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_SimpleObj,	/* configuration */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_RWAttr_DOMString_attr,	/* content */
	DOM1_ROAttr_Document,	/* contentDocument */
	DOM1_ROAttr_Window,	/* contentWindow */
	DOM1_RWAttr_DOMString,	/* cookie */
	DOM1_RWAttr_DOMString_attr,	/* coords */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_SimpleObj,	/* currentChannel */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_ROAttr_SimpleObj,	/* currentStyle */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_RWAttr_long,	/* currentTrackIndex */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_MixAttr_DOMString_int_data,	/* data */
	DOM1_RWAttr_DOMString_attr,	/* dateTime */
	DOM1_RWAttr_boolean_exist,	/* declare */
	DOM1_RWAttr_boolean,	/* defaultChecked */
	DOM1_RWAttr_boolean,	/* defaultSelected */
	DOM1_RWAttr_DOMString_defaultValue,	/* defaultValue */
	DOM1_RWAttr_boolean_exist,	/* defer */
	DOM1_RWAttr_DOMString_attr_vl,	/* dir */
	DOM1_RWAttr_boolean_disabled,	/* disabled */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_SimpleObj,	/* discInfo */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_ROAttr_SimpleObj,	/* doctype */
	DOM1_ROAttr_Document,	/* document */
	DOM1_ROAttr_Element,	/* documentElement */
	DOM1_RWAttr_DOMString,	/* domain */
	DOM1_ROAttr_SimpleList,	/* elements */
	DOM1_ROAttr_SimpleList,	/* embeds */
	DOM1_RWAttr_DOMString_attr,	/* enctype */
	DOM1_ROAttr_SimpleList,	/* entities */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_long,	/* error */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_RWAttr_DOMString,	/* event */
	DOM1_RWAttr_DOMString_attr,	/* face */
	DOM1_RWAttr_DOMString_attr,	/* fgColor */
	DOM1_RWAttr_DOMObject,	/* fillStyle */
	DOM1_ROAttr_Node,	/* firstChild */
	DOM1_ROAttr_HTMLFormElement,	/* form */
	DOM1_ROAttr_SimpleList,	/* forms */
	DOM1_RWAttr_DOMString_attr_vl,	/* frame */
	DOM1_RWAttr_DOMString_attr,	/* frameBorder */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_boolean,	/* fullScreen */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_RWAttr_float,	/* globalAlpha */
	DOM1_RWAttr_DOMString,	/* globalCompositeOperation */
	DOM1_RWAttr_DOMString_loc,	/* hash */
	DOM1_RWAttr_DOMString_attr,	/* headers */
	DOM1_MixAttr_DOMString_long_height,	/* height */
	DOM1_RWAttr_DOMString_loc,	/* host */
	DOM1_RWAttr_DOMString_loc,	/* hostname */
	DOM1_MixAttr_DOMString_href,	/* href */
	DOM1_RWAttr_DOMString_attr,	/* hreflang */
	DOM1_RWAttr_long_attr,	/* hspace */
	DOM1_RWAttr_DOMString_htmlFor,	/* htmlFor */
	DOM1_RWAttr_DOMString_cnAttrHttp,	/* httpEquiv */
	DOM1_RWAttr_DOMString_attr,	/* id */
	DOM1_ROAttr_SimpleList,	/* images */
	DOM1_ROAttr_SimpleObj,	/* implementation */
	DOM1_RWAttr_long_nth,	/* index */
	DOM1_RWAttr_DOMString_HTML,	/* innerHTML */
	DOM1_RWAttr_DOMString_HTML,	/* innerText */
	DOM1_ROAttr_DOMString,	/* internalSubset */
	DOM1_RWAttr_boolean_exist,	/* isMap */
	DOM1_RWAttr_DOMString_attr,	/* label */
	DOM1_RWAttr_DOMString_attr,	/* lang */
	DOM1_ROAttr_Node,	/* lastChild */
	DOM1_ROAttr_DOMString_attr,	/* lastModified */
	DOM1_MixAttr_long_unsignedlong,	/* length */
	DOM1_RWAttr_DOMString,	/* lineCap */
	DOM1_RWAttr_DOMString,	/* lineJoin */
	DOM1_RWAttr_float,	/* lineWidth */
	DOM1_RWAttr_DOMString_attr,	/* link */
	DOM1_RWAttr_DOMString_attr,	/* linkColor */
	DOM1_ROAttr_SimpleList,	/* links */
	DOM1_ROAttr_DOMString,	/* localName */
	DOM1_RWAttr_SimpleObj,	/* location */
	DOM1_RWAttr_DOMString_uri,	/* longDesc */
	DOM1_RWAttr_DOMString_uri,	/* lowsrc */
	DOM1_RWAttr_DOMString_attr,	/* marginHeight */
	DOM1_RWAttr_DOMString_attr,	/* marginWidth */
	DOM1_RWAttr_long_attr,	/* maxLength */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_long,	/* maxOffset */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_RWAttr_DOMString_attr,	/* media */
	DOM1_RWAttr_DOMString_attr_vl,	/* method */
	DOM1_RWAttr_float,	/* miterLimit */
	DOM1_RWAttr_boolean_exist,	/* multiple */
	DOM1_MixAttr_DOMString_name,	/* name */
	DOM1_ROAttr_DOMString,	/* namespaceURI */
	DOM1_ROAttr_Node,	/* nextSibling */
	DOM1_RWAttr_boolean_exist,	/* noHref */
	DOM1_RWAttr_boolean_exist,	/* noResize */
	DOM1_RWAttr_boolean_exist,	/* noShade */
	DOM1_RWAttr_boolean_exist,	/* noWrap */
	DOM1_ROAttr_DOMString_nodeName,	/* nodeName */
	DOM1_ROAttr_unsignedshort,	/* nodeType */
	DOM1_RWAttr_DOMString_nodeValue,	/* nodeValue */
	DOM1_ROAttr_DOMString,	/* notationName */
	DOM1_ROAttr_SimpleList,	/* notations */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_long,	/* nrTracks */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_RWAttr_DOMString_attr,	/* object */
	DOM1_ROAttr_long_offset,	/* offsetHeight */
	DOM1_ROAttr_long_offset,	/* offsetLeft */
	DOM1_ROAttr_Node,	/* offsetParent */
	DOM1_ROAttr_long_offset,	/* offsetTop */
	DOM1_ROAttr_long_offset,	/* offsetWidth */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_RWAttr_DOMFunction_script,	/* onChannelChangeError */
	DOM1_RWAttr_DOMFunction_script,	/* onChannelChangeSucceeded */
	DOM1_RWAttr_DOMFunction_script,	/* onDRMMessageResult */
	DOM1_RWAttr_DOMFunction_script,	/* onDownloadStateChange */
	DOM1_RWAttr_DOMFunction_script,	/* onFullScreenChange */
	DOM1_RWAttr_DOMFunction_script,	/* onParentalRatingChange */
	DOM1_RWAttr_DOMFunction_script,	/* onParentalRatingError */
	DOM1_RWAttr_DOMFunction_script,	/* onPlayPositionChanged */
	DOM1_RWAttr_DOMFunction_script,	/* onPlaySpeedChanged */
	DOM1_RWAttr_DOMFunction_script,	/* onPlayStateChange */
	DOM1_RWAttr_DOMFunction_script,	/* onProgrammesChanged */
	DOM1_RWAttr_DOMFunction_script,	/* onRecordingEvent */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_RWAttr_DOMFunction_script,	/* onblur */
	DOM1_RWAttr_DOMFunction_script,	/* onchange */
	DOM1_RWAttr_DOMFunction_script,	/* onclick */
	DOM1_RWAttr_DOMFunction_script,	/* oncontextmenu */
	DOM1_RWAttr_DOMFunction_script,	/* ondblclick */
	DOM1_RWAttr_DOMFunction_script,	/* onfocus */
	DOM1_RWAttr_DOMFunction_script,	/* onkeydown */
	DOM1_RWAttr_DOMFunction_script,	/* onkeypress */
	DOM1_RWAttr_DOMFunction_script,	/* onkeyup */
	DOM1_RWAttr_DOMFunction_script,	/* onload */
	DOM1_RWAttr_DOMFunction_script,	/* onmousedown */
	DOM1_RWAttr_DOMFunction_script,	/* onmousemove */
	DOM1_RWAttr_DOMFunction_script,	/* onmouseout */
	DOM1_RWAttr_DOMFunction_script,	/* onmouseover */
	DOM1_RWAttr_DOMFunction_script,	/* onmouseup */
	DOM1_RWAttr_DOMFunction_script,	/* onmousewheel */
	DOM1_RWAttr_DOMFunction_script,	/* onreset */
	DOM1_RWAttr_DOMFunction_script,	/* onselect */
	DOM1_RWAttr_DOMFunction_script,	/* onsubmit */
	DOM1_RWAttr_DOMFunction_script,	/* onunload */
	DOM1_ROAttr_SimpleList,	/* options */
	DOM1_RWAttr_DOMString_HTML,	/* outerHTML */
	DOM1_RWAttr_DOMString_HTML,	/* outerText */
	DOM1_ROAttr_Document,	/* ownerDocument */
	DOM1_ROAttr_Element,	/* ownerElement */
	DOM1_ROAttr_Node,	/* parentElement */
	DOM1_ROAttr_Node,	/* parentNode */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_SimpleObj,	/* parentalRatingSchemes */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_RWAttr_DOMString_loc,	/* pathname */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_RWAttr_boolean,	/* persist */
	DOM1_ROAttr_long,	/* playPosition */
	DOM1_ROAttr_float,	/* playSpeed */
	DOM1_ROAttr_float,	/* playSpeeds */
	DOM1_ROAttr_long,	/* playState */
	DOM1_ROAttr_long,	/* playTime */
	DOM1_ROAttr_long,	/* playbackOffset */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_ROAttr_SimpleList,	/* plugins */
	DOM1_RWAttr_DOMString_loc,	/* port */
	DOM1_RWAttr_DOMString,	/* prefix */
	DOM1_ROAttr_Node,	/* previousSibling */
	DOM1_RWAttr_DOMString_attr,	/* profile */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_SimpleObj,	/* programmes */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_RWAttr_DOMString_attr,	/* prompt */
	DOM1_RWAttr_DOMString_loc,	/* protocol */
	DOM1_ROAttr_DOMString,	/* publicId */
	DOM1_RWAttr_boolean_exist,	/* readOnly */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_long,	/* recordingState */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_ROAttr_DOMString_url,	/* referrer */
	DOM1_RWAttr_DOMString_attr,	/* rel */
	DOM1_RWAttr_DOMString_attr,	/* rev */
	DOM1_RWAttr_long_nth,	/* rowIndex */
	DOM1_RWAttr_long_attr,	/* rowSpan */
	DOM1_MixAttr_DOMString_HTMLCollection_long_rows,	/* rows */
	DOM1_RWAttr_DOMString_attr_vl,	/* rules */
	DOM1_RWAttr_DOMString_attr,	/* scheme */
	DOM1_RWAttr_DOMString_attr,	/* scope */
	DOM1_ROAttr_long_offset,	/* scrollHeight */
	DOM1_RWAttr_long_offset,	/* scrollLeft */
	DOM1_RWAttr_long_offset,	/* scrollTop */
	DOM1_ROAttr_long_offset,	/* scrollWidth */
	DOM1_RWAttr_DOMString_attr_vl,	/* scrolling */
	DOM1_RWAttr_DOMString_loc,	/* search */
	DOM1_RWAttr_long_nth,	/* sectionRowIndex */
	DOM1_RWAttr_boolean,	/* selected */
	DOM1_RWAttr_long,	/* selectedIndex */
	DOM1_RWAttr_float,	/* shadowBlur */
	DOM1_RWAttr_DOMString,	/* shadowColor */
	DOM1_RWAttr_float,	/* shadowOffsetX */
	DOM1_RWAttr_float,	/* shadowOffsetY */
	DOM1_RWAttr_DOMString_attr_vl,	/* shape */
	DOM1_RWAttr_DOMString_long_unsignedlong_attr,	/* size */
	DOM1_RWAttr_long_attr,	/* span */
	DOM1_ROAttr_boolean,	/* specified */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_float,	/* speed */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
	DOM1_RWAttr_DOMString_uri,	/* src */
	DOM1_RWAttr_DOMString_attr,	/* standby */
	DOM1_RWAttr_long_attr,	/* start */
	DOM1_RWAttr_DOMObject,	/* strokeStyle */
	DOM1_RWAttr_SimpleObj,	/* style */
	DOM1_ROAttr_SimpleObj,	/* styleSheets */
	DOM1_RWAttr_DOMString_attr,	/* summary */
	DOM1_ROAttr_DOMString,	/* systemId */
	DOM1_ROAttr_SimpleList,	/* tBodies */
	DOM1_RWAttr_HTMLTableSectionElement,	/* tFoot */
	DOM1_RWAttr_HTMLTableSectionElement,	/* tHead */
	DOM1_RWAttr_long_attr,	/* tabIndex */
	DOM1_ROAttr_DOMString_tagName,	/* tagName */
	DOM1_MixAttr_DOMString_target,	/* target */
	DOM1_MixAttr_DOMString_text,	/* text */
	DOM1_RWAttr_DOMString,	/* textContent */
	DOM1_RWAttr_DOMString_title,	/* title */
	DOM1_MixAttr_DOMString_type,	/* type */
	DOM1_RWAttr_DOMString_uri,	/* useMap */
	DOM1_RWAttr_DOMString_attr_vl,	/* vAlign */
	DOM1_RWAttr_DOMString_attr,	/* vLink */
	DOM1_RWAttr_DOMString_long_value,	/* value */
	DOM1_RWAttr_DOMString_attr_vl,	/* valueType */
	DOM1_RWAttr_DOMString_attr,	/* version */
	DOM1_RWAttr_DOMString_attr,	/* vlinkColor */
	DOM1_RWAttr_long_attr,	/* vspace */
	DOM1_MixAttr_DOMString_long_width,	/* width */
#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
	DOM1_ROAttr_Document,	/* xmlCapabilities */
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */
};

void
TDOMModuleEntry_SetDOM1AttrProcTable(TDOMModuleEntry *self)
{
	self->fAttrProcTable = (TDOMAttrProc *)cSlim_DOM1Attr_Proc;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */

