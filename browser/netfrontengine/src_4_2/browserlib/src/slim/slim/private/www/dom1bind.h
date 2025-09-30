/*
	dom1bind.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DOM1BIND_H_PRIVATE
#define SLIM_DOM1BIND_H_PRIVATE

#ifdef SLIM_CONFIG_LOOM
#include <slim/private/www/loom_dom1bind.h>
#else /* start !SLIM_CONFIG_LOOM */
SLIM_BEGIN_C_LINKAGE

#include <slim/private/www/dom1ifid.h>
#include <slim/private/token/dom1a.h>
#include <slim/private/token/dom1m.h>

#ifdef SLIM_CONFIG_DOM

void DOM1_MethodPreCheck(TScriptEngine self, TDOMObj in_obj, TDOMObj in_function, TDOMArgs *in_arg, slim_opaque in_opaque);
void TDOMModuleEntry_DOM1_Init(TDOMModuleEntry *self);

/*             */
/* DOM binding */
/*             */
slim_bool DOM1_MixAttr_DOMString_HTMLCollection_long_rows(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_MixAttr_DOMString_href(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_MixAttr_DOMString_int_data(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_MixAttr_DOMString_long_height(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_MixAttr_DOMString_long_width(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_MixAttr_DOMString_name(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_MixAttr_DOMString_target(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_MixAttr_DOMString_text(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_MixAttr_DOMString_type(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_MixAttr_DOMString_unsignedshort_code(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_MixAttr_long_unsignedlong(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_DOMFunction_script(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_DOMObject(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_DOMString_attr(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_DOMString_nodeName(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_DOMString_tagName(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_DOMString_url(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_Document(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_Element(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_HTMLCollection_HTMLOptionsCollection(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_HTMLElement(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_HTMLFormElement(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_MediaError_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_Node(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_SimpleList(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_Window(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_boolean(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_float(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_long_offset(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_unsignedlong(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_unsignedshort(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMFunction_script(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMObject(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_HTML(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_attr(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_attr_vl(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_cnAttrCh(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_cnAttrChOff(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_cnAttrCharset(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_cnAttrClass(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_cnAttrHttp(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_defaultValue(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_float_long_value(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_float_max(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_htmlFor(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_loc(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_long_attr(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_long_unsignedlong_attr(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_nodeValue(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_title(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_uri(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_HTMLElement(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_HTMLTableCaptionElement(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_HTMLTableSectionElement(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_Node(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_SimpleList(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_boolean(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_boolean_disabled(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_boolean_exist(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_float(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_long(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_long_attr(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_long_nth(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_long_offset(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
void DOM1_Method_setStartBefore(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getElementsByTagNameNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getContext(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_save(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getAttributeNodeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getAdjacentText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getComponents(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_load(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createCDATASection(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_recordNow(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_open(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_rotate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_nextSibling(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_translate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createCaption(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createRadialGradient(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_start(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setEndBefore(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setSpeed(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_scrollIntoView(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getAttribute(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasAttributeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeNamedItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_dispatchEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasFeature(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeStreamEventListener(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_previous(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_clip(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_nextChannel(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getOwnerApplication(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_selectNodeContents(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_importNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_cloneNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_fillRect(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeAttribute(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setAttributeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_transform(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_appendChild(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getElementsByTagName(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_cloneRange(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteCaption(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_sendDRMMessage(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteTFoot(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getElementsByName(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeAttributeNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_click(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getTransportStateVariables(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_checkValidity(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_beginPath(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeAttributeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_next(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_remove(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_splitText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_restore(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setTransform(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_addEventListener(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_arc(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_unselectComponent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_replaceChild(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_write(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setNamedItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeChild(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createDocument(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_contains(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setAttribute(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setEndAfter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertCell(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteTHead(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasAttributes(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createTreeWalker(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createAttributeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertAdjacentHTML(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_previousSibling(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_registerDownloadURL(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_add(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setSource(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_selectNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_submit(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertRow(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getAttributeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_stopRecording(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_fill(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_close(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_lastChild(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertAdjacentText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_clearRect(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasAttribute(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_select(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_resume(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeNamedItemNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createRange(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createComment(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getVolume(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setNamedItemNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertAdjacentElement(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createNodeIterator(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_arcTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createLinearGradient(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasChildNodes(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_attachEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_clear(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createProcessingInstruction(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createTHead(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setFullScreen(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createEntityReference(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getNamedItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_namedItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_registerDownload(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_cloneContents(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_stopTimeshift(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_putImageData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createElementNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setAttributeNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_writeln(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteContents(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteCell(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_replaceAdjacentText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_queue(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertBefore(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_selectComponent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteRow(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setAttributeNodeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_compareBoundaryPoints(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_closePath(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_nextNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_appendData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getImageData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_blur(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_bezierCurveTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_previousNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_drawImage(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getAttributeNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_toDataURL(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_isSupported(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_release(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_tags(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_acceptNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createAttribute(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasFocus(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_firstChild(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getElementById(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasCapability(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setStart(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_item(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_prevChannel(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_parentNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_pause(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getDownloads(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getBoxObjectFor(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getNamedItemNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setVolume(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_isPointInPath(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createDocumentType(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_quadraticCurveTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_addColorStop(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createElement(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setEnd(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_end(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setStartAfter(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeEventListener(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getChannelConfig(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_compareDocumentPosition(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_extractContents(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_normalize(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_fillText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_scale(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getBlockUnrated(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_sendContentPurchaseMessage(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_lineTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_detach(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_focus(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_toString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_substringData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createFilteredList(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_replaceData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setTransportStateVariables(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getElementsByClassName(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_reset(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createPattern(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_rect(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createChannelObject(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_collapse(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_moveTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setChannel(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createTFoot(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_stop(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_stroke(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createDocumentFragment(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_play(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_strokeRect(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_canPlayType(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_detachEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_addStreamEventListener(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_surroundContents(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getSinkProtocolInfo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getCurrentActiveComponents(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_valueOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createTextNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_bindToCurrentChannel(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_seek(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE

#endif /* end !SLIM_CONFIG_LOOM */
#endif
