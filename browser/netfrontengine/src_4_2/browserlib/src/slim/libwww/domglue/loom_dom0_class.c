/*
	loom_dom0_class.c
	Copyright(c) 2009-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/loom_vocab_dom0class.h>

SLIM_BEGIN_C_LINKAGE

extern SLIM_ROM jsFObjectClass TDOMObj_DOMObj_HTMLObjectElement_gClass;


#ifdef SLIM_CONFIG_LOOM

SII_ROM jsFObjectClass TDOMObj_DOMObj_Bar_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_Bar
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_History_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_History
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Location_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_Location
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_MimeTypeArray_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_MimeTypeArray
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_MimeType_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_MimeType
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_PositionError_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_PositionError
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Geolocation_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_Geolocation
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Navigator_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_Navigator
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_NetFront_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_NetFront
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_PluginArray_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_PluginArray
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Plugin_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_Plugin
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Screen_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_Screen
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_WindowCollection_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_WindowCollection
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Crypto_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_Crypto
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_External_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_External
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Storage_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_Storage
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_JSdebugerConsole_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_JSdebugerConsole
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Window_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_Window
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Event_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_Event
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_XMLSerializer_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_XMLSerializer
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DOMParser_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM0CLASS_DOMParser
};


SII_PRIVATE SII_ROM jsFCellObject_vtbl TDOMObj_DOM0CLASS_gVTableArray[] = {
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
        &TDOMObj_DOMObj_Bar_gClass,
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
        &TDOMObj_DOMObj_History_gClass,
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
        &TDOMObj_DOMObj_Location_gClass,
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
        &TDOMObj_DOMObj_MimeTypeArray_gClass,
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
        &TDOMObj_DOMObj_MimeType_gClass,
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
        &TDOMObj_DOMObj_PositionError_gClass,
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
        &TDOMObj_DOMObj_Geolocation_gClass,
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
        &TDOMObj_DOMObj_Navigator_gClass,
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
        &TDOMObj_DOMObj_NetFront_gClass,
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
        &TDOMObj_DOMObj_PluginArray_gClass,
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
        &TDOMObj_DOMObj_Plugin_gClass,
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
        &TDOMObj_DOMObj_Screen_gClass,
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
        &TDOMObj_DOMObj_WindowCollection_gClass,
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
        &TDOMObj_DOMObj_Crypto_gClass,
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
        &TDOMObj_DOMObj_External_gClass,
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
        &TDOMObj_DOMObj_Storage_gClass,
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
        &TDOMObj_DOMObj_JSdebugerConsole_gClass,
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
        &TDOMObj_DOMObj_Window_gClass,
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
        &TDOMObj_DOMObj_Event_gClass,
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
        &TDOMObj_DOMObj_XMLSerializer_gClass,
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
        &TDOMObj_DOMObj_DOMParser_gClass,
    },
};

void
TDOMModuleEntry_SetDOM0ClassTable(TDOMModuleEntry *self)
{
    self->fIFClassTable = (jsFCellObject_vtbl *)TDOMObj_DOM0CLASS_gVTableArray;
}

#endif /* SLIM_CONFIG_LOOM */


SLIM_END_C_LINKAGE

