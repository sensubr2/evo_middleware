/*
	loom_dom2_class.c
	Copyright(c) 2009-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/loom_vocab_dom2class.h>

SLIM_BEGIN_C_LINKAGE

extern SLIM_ROM jsFObjectClass TDOMObj_DOMObj_HTMLObjectElement_gClass;

#ifdef SLIM_CONFIG_LOOM

SII_ROM jsFObjectClass TDOMObj_DOMObj_CSS2Properties_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM2CLASS_CSS2Properties
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_CurrentStyle_gClass = {
	&TDOMObj_DOMObj_CSS2Properties_gClass,
	LOOM_VCNAM_DOM2CLASS_CurrentStyle
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ComputedStyle_gClass = {
	&TDOMObj_DOMObj_CSS2Properties_gClass,
	LOOM_VCNAM_DOM2CLASS_ComputedStyle
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_StyleSheetList_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM2CLASS_StyleSheetList
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_StyleSheet_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM2CLASS_StyleSheet
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_MediaList_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM2CLASS_MediaList
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_CSSStyleDeclaration_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM2CLASS_CSSStyleDeclaration
};


SII_PRIVATE SII_ROM jsFCellObject_vtbl TDOMObj_DOM2CLASS_gVTableArray[] = {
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
        &TDOMObj_DOMObj_CSS2Properties_gClass,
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
        &TDOMObj_DOMObj_CurrentStyle_gClass,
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
        &TDOMObj_DOMObj_ComputedStyle_gClass,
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
        &TDOMObj_DOMObj_StyleSheetList_gClass,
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
        &TDOMObj_DOMObj_StyleSheet_gClass,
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
        &TDOMObj_DOMObj_MediaList_gClass,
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
        &TDOMObj_DOMObj_CSSStyleDeclaration_gClass,
    },
};

void
TDOMModuleEntry_SetDOM2ClassTable(TDOMModuleEntry *self)
{
    self->fIFClassTable = (jsFCellObject_vtbl *)TDOMObj_DOM2CLASS_gVTableArray;
}

#endif /* SLIM_CONFIG_LOOM */

SLIM_END_C_LINKAGE

