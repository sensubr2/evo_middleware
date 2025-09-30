/*
	loom_dom1bind.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LOOM_DOM1BIND_H_PRIVATE
#define SLIM_LOOM_DOM1BIND_H_PRIVATE

#ifdef SLIM_CONFIG_LOOM

SLIM_BEGIN_C_LINKAGE

#include <slim/private/www/dom1ifid.h>
#include <slim/private/token/dom1a.h>
#include <slim/private/token/dom1m.h>
#include <slim/private/token/loom_dom1c.h>
#include <jsb/jsbinding.h>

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
slim_bool DOM1_MixAttr_long_unsignedlong(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_DOMString(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_DOMString_attr(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_DOMString_nodeName(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_DOMString_tagName(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_DOMString_url(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_Document(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_Element(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_HTMLFormElement(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_Node(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_SimpleList(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_SimpleObj(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_Window(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_boolean(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_ROAttr_long_offset(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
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
slim_bool DOM1_RWAttr_DOMString_htmlFor(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_loc(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_long_attr(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_long_unsignedlong_attr(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_long_value(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_nodeValue(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_title(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_DOMString_uri(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_HTMLElement(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_HTMLTableCaptionElement(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
slim_bool DOM1_RWAttr_HTMLTableSectionElement(TScriptEngine, TDOMBind*, TDOMObj, slim_int, TDOM1AttrInfo*, TDOMValue*, slim_bool);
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
void DOM1_Method_clear(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_attachEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getElementsByTagNameNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createProcessingInstruction(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getContext(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_save(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getAttributeNodeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getAdjacentText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createTHead(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_namedItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getNamedItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createEntityReference(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createCDATASection(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_putImageData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_writeln(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setAttributeNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createElementNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_open(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_rotate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteCell(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_replaceAdjacentText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_translate(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createCaption(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createRadialGradient(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertBefore(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteRow(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getAttribute(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasAttributeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeNamedItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasFeature(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_dispatchEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setAttributeNodeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_clip(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_closePath(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_appendData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getImageData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_blur(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_importNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_cloneNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_bezierCurveTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_fillRect(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeAttribute(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_drawImage(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setAttributeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_transform(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_toDataURL(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getAttributeNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_appendChild(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_isSupported(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getElementsByTagName(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteCaption(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteTFoot(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getElementsByName(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeAttributeNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_click(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasFocus(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createAttribute(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_beginPath(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeAttributeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getElementById(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_remove(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_splitText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_item(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_restore(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setTransform(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getBoxObjectFor(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_addEventListener(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_arc(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_replaceChild(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setNamedItem(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getNamedItemNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_write(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_isPointInPath(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_quadraticCurveTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createDocumentType(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeChild(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_addColorStop(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createElement(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createDocument(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeEventListener(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_contains(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_normalize(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setAttribute(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertCell(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_deleteTHead(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_scale(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasAttributes(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createAttributeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertAdjacentHTML(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_add(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_lineTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_submit(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertRow(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_focus(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_toString(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_substringData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_getAttributeNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_fill(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_replaceData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_close(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_rect(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createPattern(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_reset(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertAdjacentText(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_moveTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_clearRect(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createTFoot(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasAttribute(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_select(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_removeNamedItemNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_stroke(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createComment(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createDocumentFragment(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_strokeRect(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_detachEvent(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_setNamedItemNS(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertAdjacentElement(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_valueOf(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createTextNode(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_arcTo(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_createLinearGradient(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_hasChildNodes(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);
void DOM1_Method_insertData(TScriptEngine, TDOMObj, TDOMObj, TDOMArgs*);

extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__add__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__addColorStop__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__addEventListener__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__appendChild__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__appendData__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__arc__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__arcTo__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__beginPath__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__bezierCurveTo__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__elementblur__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__clear__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__clearRect__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__clip__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__cloneNode__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__closePath__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__contains__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createAttribute__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createAttributeNS__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createCDATASection__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createCaption__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createComment__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createDocument__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createDocumentFragment__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createDocumentType__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createElement__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createElementNS__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createEntityReference__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createLinearGradient__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createPattern__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createProcessingInstruction__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createRadialGradient__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createTextNode__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createTFoot__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__createTHead__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__deleteCaption__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__deleteCell__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__deleteData__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__deleteRow__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__deleteTFoot__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__deleteTHead__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__drawImage__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__fill__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__fillRect__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__dom1_focus__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getAdjacentText__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getAttribute__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getAttributeNS__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getAttributeNode__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getAttributeNodeNS__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getBoxObjectFor__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getContext__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getElementById__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getElementsByName__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getElementsByTagName__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getElementsByTagNameNS__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__insertAdjacentElement__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__importNode__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__insertAdjacentHTML__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__insertAdjacentText__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__insertBefore__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__insertCell__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__insertData__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__isPointInPath__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__insertRow__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__isSupported__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__item__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__lineTo__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__canvas_moveTo__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__namedItem__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__normalize__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__putImageData__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__quadraticCurveTo__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__rect__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__remove__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__removeAttribute__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__removeAttributeNS__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__removeAttributeNode__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__removeChild__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__removeEventListener__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__dom1_open__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__dom1_close__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__substringData__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__toDataURL__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__DOM1toString__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__setNamedItem__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__setNamedItemNS__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__setTransform__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__stroke__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__strokeRect__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__splitText__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__submit__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__transform__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__translate__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getNamedItem__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getNamedItemNS__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__hasAttribute__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__hasAttributeNS__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__hasAttributes__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__hasChildNodes__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__hasFeature__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__hasFocus__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__getImageData__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__write__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__writeln__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__click__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__removeNamedItem__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__removeNamedItemNS__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__replaceAdjacentText__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__replaceChild__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__replaceData__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__restore__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__rotate__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__save__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__scale__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__reset__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__select__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__setAttribute__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__setAttributeNS__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__setAttributeNode__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__setAttributeNodeNS__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__DOM1valueOf__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM1__method__addEventListener__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM1__method__removeEventListener__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM1__method__attachEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM1__method__createEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM1__method__detachEvent__ProcArray[];
extern SII_ROM jsbFNativeFunctionProc DOM1__method__dispatchEvent__ProcArray[];

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE
#endif /* end SLIM_CONFIG_LOOM */
#endif

