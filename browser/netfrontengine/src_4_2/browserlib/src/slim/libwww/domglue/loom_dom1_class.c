/*
	loom_dom1_class.c
	Copyright(c) 2009-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/loom_vocab_dom1class.h>

SLIM_BEGIN_C_LINKAGE

extern SLIM_ROM jsFObjectClass TDOMObj_DOMObj_HTMLObjectElement_gClass;


#ifdef SLIM_CONFIG_LOOM

SII_ROM jsFObjectClass TDOMObj_DOMObj_DOMException_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_DOMException
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DOMImplementation_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_DOMImplementation
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Node_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_Node
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DocumentFragment_gClass = {
	&TDOMObj_DOMObj_Node_gClass,
	LOOM_VCNAM_DOM1CLASS_DocumentFragment
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Document_gClass = {
	&TDOMObj_DOMObj_Node_gClass,
	LOOM_VCNAM_DOM1CLASS_Document
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_NodeList_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_NodeList
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_NamedNodeMap_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_NamedNodeMap
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_CharacterData_gClass = {
	&TDOMObj_DOMObj_Node_gClass,
	LOOM_VCNAM_DOM1CLASS_CharacterData
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Attr_gClass = {
	&TDOMObj_DOMObj_Node_gClass,
	LOOM_VCNAM_DOM1CLASS_Attr
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Element_gClass = {
	&TDOMObj_DOMObj_Node_gClass,
	LOOM_VCNAM_DOM1CLASS_Element
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Text_gClass = {
	&TDOMObj_DOMObj_CharacterData_gClass,
	LOOM_VCNAM_DOM1CLASS_Text
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Comment_gClass = {
	&TDOMObj_DOMObj_CharacterData_gClass,
	LOOM_VCNAM_DOM1CLASS_Comment
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_CDATASection_gClass = {
	&TDOMObj_DOMObj_Text_gClass,
	LOOM_VCNAM_DOM1CLASS_CDATASection
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DocumentType_gClass = {
	&TDOMObj_DOMObj_Node_gClass,
	LOOM_VCNAM_DOM1CLASS_DocumentType
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Notation_gClass = {
	&TDOMObj_DOMObj_Node_gClass,
	LOOM_VCNAM_DOM1CLASS_Notation
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Entity_gClass = {
	&TDOMObj_DOMObj_Node_gClass,
	LOOM_VCNAM_DOM1CLASS_Entity
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_EntityReference_gClass = {
	&TDOMObj_DOMObj_Node_gClass,
	LOOM_VCNAM_DOM1CLASS_EntityReference
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ProcessingInstruction_gClass = {
	&TDOMObj_DOMObj_Node_gClass,
	LOOM_VCNAM_DOM1CLASS_ProcessingInstruction
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLCollection_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLCollection
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLOptionsCollection_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLOptionsCollection
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLDocument_gClass = {
	&TDOMObj_DOMObj_Document_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLDocument
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLElement_gClass = {
	&TDOMObj_DOMObj_Element_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLHtmlElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLHtmlElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLHeadElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLHeadElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLLinkElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLLinkElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLTitleElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLTitleElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLMetaElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLMetaElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLBaseElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLBaseElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLIsIndexElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLIsIndexElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLStyleElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLStyleElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLBodyElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLBodyElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLFormElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLFormElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLSelectElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLSelectElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLOptGroupElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLOptGroupElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLOptionElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLOptionElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLInputElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLInputElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLTextAreaElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLTextAreaElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLProgressElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLProgressElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLButtonElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLButtonElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLLabelElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLLabelElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLFieldSetElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLFieldSetElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLLegendElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLLegendElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLUListElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLUListElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLOListElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLOListElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLDListElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLDListElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLDirectoryElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLDirectoryElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLMenuElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLMenuElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLLIElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLLIElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLBlockquoteElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLBlockquoteElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLDivElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLDivElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLParagraphElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLParagraphElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLHeadingElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLHeadingElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLQuoteElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLQuoteElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLPreElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLPreElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLBRElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLBRElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLBaseFontElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLBaseFontElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLFontElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLFontElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLHRElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLHRElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLModElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLModElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLAnchorElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLAnchorElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLImageElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLImageElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLObjectElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLObjectElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLParamElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLParamElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLAppletElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLAppletElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLEmbedElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLEmbedElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLMapElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLMapElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLAreaElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLAreaElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLScriptElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLScriptElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLTableElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLTableElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLTableCaptionElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLTableCaptionElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLTableColElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLTableColElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLTableSectionElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLTableSectionElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLTableRowElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLTableRowElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLTableCellElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLTableCellElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLFrameSetElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLFrameSetElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLFrameElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLFrameElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLIFrameElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLIFrameElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLOutputElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLOutputElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_XMLDocument_gClass = {
	&TDOMObj_DOMObj_Document_gClass,
	LOOM_VCNAM_DOM1CLASS_XMLDocument
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLCanvasElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLCanvasElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_CanvasRenderingContext2D_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_CanvasRenderingContext2D
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_CanvasGradient_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_CanvasGradient
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_CanvasPattern_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_CanvasPattern
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ImageData_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_ImageData
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLMediaElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLMediaElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLVideoElement_gClass = {
	&TDOMObj_DOMObj_HTMLMediaElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLVideoElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLAudioElement_gClass = {
	&TDOMObj_DOMObj_HTMLMediaElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLAudioElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLSourceElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLSourceElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_MediaError_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_MediaError
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_TimeRanges_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_TimeRanges
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_NodeIterator_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_NodeIterator
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_NodeFilter_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_NodeFilter
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_TreeWalker_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_TreeWalker
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DocumentTraversal_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_DocumentTraversal
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLDataListElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLDataListElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ValidityState_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_ValidityState
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_HTMLTimeElement_gClass = {
	&TDOMObj_DOMObj_HTMLElement_gClass,
	LOOM_VCNAM_DOM1CLASS_HTMLTimeElement
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Range_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_Range
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DocumentRange_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_DocumentRange
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_RangeException_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM1CLASS_RangeException
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ApplicationManager_gClass = {
	&TDOMObj_DOMObj_HTMLObjectElement_gClass,
	LOOM_VCNAM_DOM1CLASS_ApplicationManager
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ConfigurationPlugin_gClass = {
	&TDOMObj_DOMObj_HTMLObjectElement_gClass,
	LOOM_VCNAM_DOM1CLASS_ConfigurationPlugin
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Capabilities_gClass = {
	&TDOMObj_DOMObj_HTMLObjectElement_gClass,
	LOOM_VCNAM_DOM1CLASS_Capabilities
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DownloadTrigger_gClass = {
	&TDOMObj_DOMObj_HTMLObjectElement_gClass,
	LOOM_VCNAM_DOM1CLASS_DownloadTrigger
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DownloadManager_gClass = {
	&TDOMObj_DOMObj_HTMLObjectElement_gClass,
	LOOM_VCNAM_DOM1CLASS_DownloadManager
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DrmAgent_gClass = {
	&TDOMObj_DOMObj_HTMLObjectElement_gClass,
	LOOM_VCNAM_DOM1CLASS_DrmAgent
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ParentalControlManager_gClass = {
	&TDOMObj_DOMObj_HTMLObjectElement_gClass,
	LOOM_VCNAM_DOM1CLASS_ParentalControlManager
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_AVControl_gClass = {
	&TDOMObj_DOMObj_HTMLObjectElement_gClass,
	LOOM_VCNAM_DOM1CLASS_AVControl
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_VideoBroadcast_gClass = {
	&TDOMObj_DOMObj_HTMLObjectElement_gClass,
	LOOM_VCNAM_DOM1CLASS_VideoBroadcast
};


SII_PRIVATE SII_ROM jsFCellObject_vtbl TDOMObj_DOM1CLASS_gVTableArray[] = {
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_DOMException_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_DOMImplementation_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_DocumentFragment_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Document_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Node_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_NodeList_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_NamedNodeMap_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_CharacterData_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Attr_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Element_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Text_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Comment_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_CDATASection_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_DocumentType_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Notation_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Entity_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_EntityReference_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_ProcessingInstruction_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLCollection_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLOptionsCollection_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLDocument_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLHtmlElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLHeadElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLLinkElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLTitleElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLMetaElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLBaseElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLIsIndexElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLStyleElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLBodyElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLFormElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLSelectElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLOptGroupElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLOptionElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLInputElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLTextAreaElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLProgressElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLButtonElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLLabelElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLFieldSetElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLLegendElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLUListElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLOListElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLDListElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLDirectoryElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLMenuElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLLIElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLBlockquoteElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLDivElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLParagraphElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLHeadingElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLQuoteElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLPreElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLBRElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLBaseFontElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLFontElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLHRElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLModElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLAnchorElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLImageElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLObjectElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLParamElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLAppletElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLEmbedElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLMapElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLAreaElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLScriptElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLTableElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLTableCaptionElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLTableColElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLTableSectionElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLTableRowElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLTableCellElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLFrameSetElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLFrameElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLIFrameElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLOutputElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_XMLDocument_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLCanvasElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_CanvasRenderingContext2D_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_CanvasGradient_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_CanvasPattern_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_ImageData_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLMediaElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLVideoElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLAudioElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLSourceElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_MediaError_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_TimeRanges_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_NodeIterator_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_NodeFilter_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_TreeWalker_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_DocumentTraversal_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLDataListElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_ValidityState_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_HTMLTimeElement_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Range_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_DocumentRange_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_RangeException_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_ApplicationManager_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_ConfigurationPlugin_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_Capabilities_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_DownloadTrigger_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_DownloadManager_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_DrmAgent_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_ParentalControlManager_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_AVControl_gClass,
    },
    {   
        { TDOMObj_DOMObj__ValueVTable, TDOMObj_DOMObj__Tidy, TDOMObj_DOMObj__CountChildCells, TDOMObj_DOMObj__GetNthField, sii_nil, },
        TDOMObj_DOMObj__GetOwnRef,
        TDOMObj_DOMObj__GetOwnRefK,
        TDOMObj_DOMObj__DefaultValue,
        TDOMObj_DOMObj__Construct,
        TDOMObj_DOMObj__Call,
        TDOMObj_DOMObj__ExecProgress,
        TDOMObj_DOMObj__InitialPrototype,
        TDOMObj_DOMObj__EnumeratePropertyName,
        TDOMObj_DOMObj__HasInstance,
        TDOMObj_DOMObj__GetEqValue,
        &TDOMObj_DOMObj_VideoBroadcast_gClass,
    },
};

void
TDOMModuleEntry_SetDOM1ClassTable(TDOMModuleEntry *self)
{
    self->fIFClassTable = (jsFCellObject_vtbl *)TDOMObj_DOM1CLASS_gVTableArray;
}

#endif /* SLIM_CONFIG_LOOM */


SLIM_END_C_LINKAGE

