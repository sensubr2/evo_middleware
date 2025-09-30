/*
	loom_dom822_class.c
	Copyright(c) 2009-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/loom_vocab_dom822class.h>

SLIM_BEGIN_C_LINKAGE

extern SLIM_ROM jsFObjectClass TDOMObj_DOMObj_HTMLObjectElement_gClass;


#ifdef SLIM_CONFIG_LOOM

SII_ROM jsFObjectClass TDOMObj_DOMObj_Event_gClass;

SII_ROM jsFObjectClass TDOMObj_DOMObj_Programme_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_Programme
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ProgrammeCollection_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_ProgrammeCollection
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Channel_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_Channel
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ChannelList_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_ChannelList
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ChannelConfig_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_ChannelConfig
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ParentalRating_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_ParentalRating
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ParentalRatingCollection_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_ParentalRatingCollection
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ParentalRatingScheme_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_ParentalRatingScheme
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ParentalRatingSchemeCollection_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_ParentalRatingSchemeCollection
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Query_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_Query
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_SearchResults_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_SearchResults
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_MetadataSearch_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_MetadataSearch
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_SearchManager_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_SearchManager
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Download_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_Download
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DownloadCollection_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_DownloadCollection
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Application_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_Application
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_ApplicationPrivateData_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_ApplicationPrivateData
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_KeySet_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_KeySet
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Keyset_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_Keyset
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_Configuration_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_Configuration
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DiscInfo_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_DiscInfo
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DRMControlInformation_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_DRMControlInformation
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_DRMControlInfoCollection_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_DRMControlInfoCollection
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_AVComponent_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_AVComponent
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_AVComponentArray_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_AVComponentArray
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_OipfObjectFactory_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_OipfObjectFactory
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_KeyEvent_gClass = {
	&TDOMObj_DOMObj_gClass,
	LOOM_VCNAM_DOM822CLASS_KeyEvent
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_MetadataSearchEvent_gClass = {
	&TDOMObj_DOMObj_Event_gClass,
	LOOM_VCNAM_DOM822CLASS_MetadataSearchEvent
};

SII_ROM jsFObjectClass TDOMObj_DOMObj_MetadataUpdateEvent_gClass = {
	&TDOMObj_DOMObj_Event_gClass,
	LOOM_VCNAM_DOM822CLASS_MetadataUpdateEvent
};


SII_PRIVATE SII_ROM jsFCellObject_vtbl TDOMObj_DOM822CLASS_gVTableArray[] = {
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
        &TDOMObj_DOMObj_Programme_gClass,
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
        &TDOMObj_DOMObj_ProgrammeCollection_gClass,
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
        &TDOMObj_DOMObj_Channel_gClass,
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
        &TDOMObj_DOMObj_ChannelList_gClass,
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
        &TDOMObj_DOMObj_ChannelConfig_gClass,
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
        &TDOMObj_DOMObj_ParentalRating_gClass,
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
        &TDOMObj_DOMObj_ParentalRatingCollection_gClass,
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
        &TDOMObj_DOMObj_ParentalRatingScheme_gClass,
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
        &TDOMObj_DOMObj_ParentalRatingSchemeCollection_gClass,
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
        &TDOMObj_DOMObj_Query_gClass,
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
        &TDOMObj_DOMObj_SearchResults_gClass,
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
        &TDOMObj_DOMObj_MetadataSearch_gClass,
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
        &TDOMObj_DOMObj_SearchManager_gClass,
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
        &TDOMObj_DOMObj_Download_gClass,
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
        &TDOMObj_DOMObj_DownloadCollection_gClass,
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
        &TDOMObj_DOMObj_Application_gClass,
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
        &TDOMObj_DOMObj_ApplicationPrivateData_gClass,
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
        &TDOMObj_DOMObj_KeySet_gClass,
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
        &TDOMObj_DOMObj_Keyset_gClass,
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
        &TDOMObj_DOMObj_Configuration_gClass,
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
        &TDOMObj_DOMObj_DiscInfo_gClass,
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
        &TDOMObj_DOMObj_DRMControlInformation_gClass,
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
        &TDOMObj_DOMObj_DRMControlInfoCollection_gClass,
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
        &TDOMObj_DOMObj_AVComponent_gClass,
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
        &TDOMObj_DOMObj_AVComponentArray_gClass,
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
        &TDOMObj_DOMObj_OipfObjectFactory_gClass,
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
        &TDOMObj_DOMObj_KeyEvent_gClass,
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
        &TDOMObj_DOMObj_MetadataSearchEvent_gClass,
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
        &TDOMObj_DOMObj_MetadataUpdateEvent_gClass,
    },
};

void
TDOMModuleEntry_SetDOM822ClassTable(TDOMModuleEntry *self)
{
    self->fIFClassTable = (jsFCellObject_vtbl *)TDOMObj_DOM822CLASS_gVTableArray;
}

#endif /* SLIM_CONFIG_LOOM */


SLIM_END_C_LINKAGE

