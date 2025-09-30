/*
	loom_dom822_attr.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

#include "../dom/slim_dom_ext_framework.h"
extern SLIM_ROM TDOMExtClassEntry** cDOMExtClasses;

/* prevent a flood of DOM debug messages - enable if needed */
#ifdef SLIM_DP
#undef SLIM_DP
#endif
#define SLIM_DP(arg) ((void)0)

slim_bool OIPFApplicationPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFApplicationPrivateDataPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFApplicationManagerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFAVComponentPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFAVComponentArrayPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFChannelPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFChannelConfigPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFChannelListPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFConfigurationPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFDiscInfoPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFDownloadPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFDownloadCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFDRMControlInfoCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFDrmControlInformationPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFKeySetPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFParentalRatingPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFParentalRatingCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFParentalRatingSchemePrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFParentalRatingSchemeCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFProgrammePrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFProgrammeCollectionPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);

#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
slim_bool OIPFMetadataSearchPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFMetadataSearchEventPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFQueryPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFMetadataSearchPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFMetadataUpdateEventPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFSearchResultsPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);
slim_bool OIPFSearchManagerPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v);

#endif
#define TDOM822AttrInfo_GetItemName(self)	(DOM822AttrInfo_GetItemName((self)->fBase.fID))

static slim_int TDOM822AttrInfo_PageEventType(TDOM822AttrInfo *in_info);
static TDOMMethodInfo*
DOM822MethodInfo_FindEnum(TDOMModuleEntry *in_entry, sii_wchar *in_s, slim_int in_len, TDOMMethodProcInfo **out_proc, sii_uc_split_ss *out_name)
{
	TDOM822MethodInfo *info;
	
	if (in_s == slim_nil) {
		if (in_len < SLIM_TOKEN_DOM822M_TOKENS)
			info = (TDOM822MethodInfo *)&cSlim_Token_DOM822M[in_len];
		else
			info = slim_nil;
	} else {
		info = DOM822MethodInfo_CaseFindSS(in_s, in_len);
	}
	if (info) {
		if (out_proc) {
			*out_proc = &in_entry->fMethodProcTable[info->fBase.fID];
		}
		if (out_name) {
			SII_UC_SPLIT_SS_SET(*out_name, DOM822MethodInfo_GetItemName(info->fBase.fID),
				DOM822MethodInfo_GetItemNameLen(info->fBase.fID));
		}
	}
	return (TDOMMethodInfo *)info;
}

static TDOMAttrInfo*
DOM822AttrInfo_FindEnum(TDOMModuleEntry *in_entry, sii_wchar *in_s, slim_int in_len, TDOMAttrProc *out_proc, jsFOwnPropertyRef_vtbl **out_vtbl, sii_uc_split_ss *out_name)
{
	TDOM822AttrInfo *info;
	
	if (in_s == slim_nil) {
		if (in_len < SLIM_TOKEN_DOM822A_TOKENS)
			info = (TDOM822AttrInfo *)&cSlim_Token_DOM822A[in_len];
		else
			info = slim_nil;
	} else {
		info = DOM822AttrInfo_CaseFindSS(in_s, in_len);
	}
	if (info) {
		if (out_proc) {
			*out_proc = in_entry->fAttrProcTable[info->fBase.fID];
		}
		if (out_vtbl) {
			*out_vtbl = slim_nil;
		}
		if (out_name) {
			SII_UC_SPLIT_SS_SET(*out_name, DOM822AttrInfo_GetItemName(info->fBase.fID),
				DOM822AttrInfo_GetItemNameLen(info->fBase.fID));
		}
	}
	return (TDOMAttrInfo *)info;
}

void
DOM822_MethodPreCheck(TScriptEngine self, TDOMObj in_obj, TDOMObj in_function, TDOMArgs *in_arg, slim_opaque in_opaque)
{
	/* check this object is DOM object or not */
	TScriptEngineClass *engine_class;
	TDOMMethodInfo *method_info = (TDOMMethodInfo*)(in_opaque);
	engine_class = TScriptEngine_Class(self);
	
	SLIM_ASSERT(TDOMObj_IsDOMObj(engine_class, in_obj));
#ifdef SLIM_CONFIG_LOOM_DEBUG
	{
		slim_int iftype, module;
		iftype = TDOMObj_GetInterface(engine_class, in_obj);
		module = DOMIF_GetModuleNum(iftype);
		SLIM_ASSERT(module == 3);
	}
#endif
	if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, &method_info->fBase, SLIM_DOM_SOP_TYPE_METHOD)) {
		TScriptEngine_ThrowSOPSecurityException(self);
		return;
	}
}

void
TDOMModuleEntry_DOM822_Init(TDOMModuleEntry *self)
{
	self->fMethodFind = DOM822MethodInfo_FindEnum;
	self->fAttrFind = DOM822AttrInfo_FindEnum;
	self->fPreCheck = DOM822_MethodPreCheck;
	self->fCheckIF = TDOM822MethodAttrInfo_CheckIF;
	self->fInfo = (TDOMIFInfo *)gSlim_DOM822IFInfo;
	self->fHasInterfaceObject = TDOMModuleEntry_HasDOM822InterfaceObject;
	self->fItemSize = sizeof(gSlim_DOM822IFInfo[0]);
	
	TDOMModuleEntry_SetDOM822IFNameTable(self);
	TDOMModuleEntry_SetDOM822MethodProcTable(self);
	TDOMModuleEntry_SetDOM822AttrProcTable(self);
    TDOMModuleEntry_SetDOM822ClassTable(self);
}


slim_bool
DOM822_ROAttr_DOMString(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_ROAttr_DOMString);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_ROAttr_DOMString"));
    SLIM_DP(("DOM822_ROAttr_DOMString"));
    /* 
        Readonly attribute
        AVComponent              ::encoding, language
        Channel                  ::ccid, dsd, name
        DRMControlInformation    ::drmContentID, drmPrivateData, drmType, previewRightsURL, rightsIssuerURL,
                                   silentRightsURL
        Download                 ::contentID, contentURL, description, iconURL, id,
                                   name, originSite, originSiteName, transferType
        ParentalRating           ::id, name, region, scheme
        ParentalRatingScheme     ::name
        Programme                ::channelID, description, name
        Query                    ::field
    */
    SLIM_ASSERT(in_get);

	switch (in_objiftype) {
	case SLIM_DOM822_IF_AVComponent:
		return OIPFAVComponentPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Channel:
		return OIPFChannelPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_DRMControlInformation:
		return OIPFDrmControlInformationPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Download:
		return OIPFDownloadPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ParentalRating:
		return OIPFParentalRatingPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ParentalRatingScheme:
		return OIPFParentalRatingSchemePrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Programme:
		return OIPFProgrammePrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	case SLIM_DOM822_IF_Query:
		return OIPFQueryPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
#endif
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}

slim_bool
DOM822_ROAttr_DOMString_long(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_ROAttr_DOMString_long);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_ROAttr_DOMString_long"));
    /* 
        Readonly attribute
        Download                 ::id(DOMString)
        KeySet                   ::value(long)
        Keyset                   ::value(long)
        MetadataSearch           ::id(long)
        MetadataSearchEvent      ::id(long)
        ParentalRating           ::id(DOMString), value(long)
        Query                    ::value(DOMString)
    */
    SLIM_ASSERT(in_get);

	switch (in_objiftype) {
	case SLIM_DOM822_IF_Download:
		return OIPFDownloadPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Keyset:
		return OIPFKeySetPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	case SLIM_DOM822_IF_MetadataSearch:
		return OIPFMetadataSearchPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_MetadataSearchEvent:
		return OIPFMetadataSearchEventPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Query:
		return OIPFQueryPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
#endif
	case SLIM_DOM822_IF_ParentalRating:
		return OIPFParentalRatingPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}

slim_bool
DOM822_RWAttr_SimpleObj(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_RWAttr_SimpleObj);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_RWAttr_SimpleObj"));
    /* 
        Read & Write attribute
        MetadataSearch           ::query(Query)
    */
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	switch (in_objiftype) {
	case SLIM_DOM822_IF_MetadataSearch:
		if (in_get) {
			return OIPFMetadataSearchPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		} else {
			return OIPFMetadataSearchPrototype_Set(in_engine, in_obj, in_info->fBase.fID, out_val);
		}
		break;
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}
#endif
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}

slim_bool
DOM822_ROAttr_long_unsignedlong(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_ROAttr_long_unsignedlong);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_ROAttr_long_unsignedlong"));
    /* 
        Readonly attribute
        AVComponentArray         ::length(unsignedlong)
        ChannelList              ::length(unsignedlong)
        DRMControlInfoCollection ::length(unsignedlong)
        DownloadCollection       ::length(unsignedlong)
        ParentalRatingCollection ::length(unsignedlong)
        ParentalRatingScheme     ::length(unsignedlong)
        ParentalRatingSchemeCollection::length(unsignedlong)
        ProgrammeCollection      ::length(unsignedlong)
        SearchResults            ::length(long)
    */
    SLIM_ASSERT(in_get);

	switch (in_objiftype) {
	case SLIM_DOM822_IF_AVComponentArray:
		return OIPFAVComponentArrayPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Channel:
		return OIPFChannelPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ChannelList:
		return OIPFChannelListPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_DRMControlInfoCollection:
		return OIPFDRMControlInfoCollectionPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_DownloadCollection:
		return OIPFDownloadCollectionPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_KeySet:
		return OIPFKeySetPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Keyset:
		return OIPFKeySetPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ParentalRatingCollection:
		return OIPFParentalRatingCollectionPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ParentalRatingScheme:
		return OIPFParentalRatingSchemePrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ParentalRatingSchemeCollection:
		return OIPFParentalRatingSchemeCollectionPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ProgrammeCollection:
		return OIPFProgrammeCollectionPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	case SLIM_DOM822_IF_SearchResults:
		return OIPFSearchResultsPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
#endif
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}

slim_bool
DOM822_ROAttr_DOMObject(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_ROAttr_DOMObject);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_ROAttr_DOMObject"));
    /* 
        Readonly attribute
        MetadataUpdateEvent      ::object
    */
    SLIM_ASSERT(in_get);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	switch (in_objiftype) {
	case SLIM_DOM822_IF_MetadataUpdateEvent:
		return OIPFMetadataUpdateEventPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}
#endif
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}

slim_bool
DOM822_ROAttr_Date_long(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_ROAttr_Date_long);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_ROAttr_Date_long"));
    SLIM_DP(("DOM822_ROAttr_Date_long"));
    /* 
        Readonly attribute
        Download                 ::startTime(Date)
        Programme                ::startTime(long)
    */
    SLIM_ASSERT(in_get);

	switch (in_objiftype) {
	case SLIM_DOM822_IF_Download:
		return OIPFDownloadPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Programme:
		return OIPFProgrammePrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}


slim_bool
DOM822_ROAttr_SimpleObj(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_ROAttr_SimpleObj);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_ROAttr_SimpleObj"));
    SLIM_DP(("DOM822_ROAttr_SimpleObj"));
    /* 
        Readonly attribute
        Application              ::private(ApplicationPrivateData), privateData(ApplicationPrivateData)
        ApplicationPrivateData   ::currentChannel(Channel), keyset(KeySet)
        ChannelConfig            ::channelList(ChannelList)
        Download                 ::drmControl(DRMControlInfoCollection), parentalRatings(ParentalRatingCollection)
		MetadataSearch           ::result(SearchResults)
        ParentalRatingScheme     ::threshold(ParentalRating)
        Programme                ::parentalRating(ParentalRatingCollection)
    */
    SLIM_ASSERT(in_get);

	switch (in_objiftype) {
	case SLIM_DOM822_IF_Application:
		return OIPFApplicationPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ApplicationPrivateData:
		return OIPFApplicationPrivateDataPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ChannelConfig:
		return OIPFChannelConfigPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Download:
		return OIPFDownloadPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ParentalRatingScheme:
		return OIPFParentalRatingSchemePrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Programme:
		return OIPFProgrammePrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	case SLIM_DOM822_IF_MetadataSearch:
		return OIPFMetadataSearchPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
#endif
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}


slim_bool
DOM822_ROAttr_boolean(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_ROAttr_boolean);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_ROAttr_boolean"));
    SLIM_DP(("DOM822_ROAttr_boolean"));
    /* 
        Readonly attribute
        AVComponent              ::audioDescription, encrypted, hearingImpaired
        Configuration            ::isPINEntryLocked
        DRMControlInformation    ::doNotRecord, doNotTimeShift
    */
    SLIM_ASSERT(in_get);

	switch (in_objiftype) {
	case SLIM_DOM822_IF_AVComponent:
		return OIPFAVComponentPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Configuration:
		return OIPFConfigurationPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_DRMControlInformation:
		return OIPFDrmControlInformationPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}


slim_bool
DOM822_ROAttr_float(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_ROAttr_float);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_ROAttr_float"));
    SLIM_DP(("DOM822_ROAttr_float"));
    /* 
        Readonly attribute
        AVComponent              ::aspectRatio
    */
    SLIM_ASSERT(in_get);

	switch (in_objiftype) {
	case SLIM_DOM822_IF_AVComponent:
		return OIPFAVComponentPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}

slim_bool
DOM822_RWAttr_DOMFunction_script(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int event_type;

    SLIM_ENTER(DOM822_RWAttr_DOMFunction_script);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_RWAttr_DOMFunction_script"));
    /* 
		Read & Write attribute
		Application              ::onApplicationLoadError
        SearchManager            ::onMetadataSearch, onMetadataUpdate
    */
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	switch (in_objiftype) {
		case SLIM_DOM822_IF_Application:
			if(in_info==SLIM_TOKEN_DOM822A_onApplicationLoadError)
			{
				event_type=SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOAD_ERROR;
				break;
			}
		case SLIM_DOM822_IF_SearchManager:
			if(in_info==SLIM_TOKEN_DOM822A_onMetadataSearch)
			{
				event_type=SLIM_PAGEEVENT_TYPEID_ON_METADATA_SEARCH;
				break;
			}
			else if(in_info==SLIM_TOKEN_DOM822A_onMetadataUpdate)
			{
				event_type=SLIM_PAGEEVENT_TYPEID_ON_METADATA_UPDATE;
				break;
			}
		TDOMValue_SetUndefined(out_val);
		return slim_true;
	}
	return DOMUtil_GetSetEventListener(in_engine, in_obj, in_objiftype, event_type, out_val, in_get);
#else

		return slim_false;
#endif
}
slim_bool
DOM822_ROAttr_long(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_ROAttr_long);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_ROAttr_long"));
    SLIM_DP(("DOM822_ROAttr_long"));
    /* 
        Readonly attribute
        AVComponent              ::audioChannels, type
		Channel                  ::channelType, nid, onid, sid, tsid
        DiscInfo                 ::free, reserved, total
        Download                 ::amountDownloaded, state, timeElapsed, timeRemaining, totalSize
        KeySet                   ::maximumValue, value
        Keyset                   ::maximumValue, value
		MetadataSearch           ::searchTarget
		MetadataSearchEvent      ::state
		MetadataUpdateEvent      ::action, info
		ParentalRating           ::labels
        Programme                ::duration
		Query                    ::comparison
		SearchManager            ::guideDaysAvailable
        SearchResults            ::offset, totalSize
    */
    SLIM_ASSERT(in_get);

	switch (in_objiftype) {
	case SLIM_DOM822_IF_AVComponent:
		return OIPFAVComponentPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Channel:
		return OIPFChannelPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_DiscInfo:
		return OIPFDiscInfoPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Download:
		return OIPFDownloadPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_KeySet:
		return OIPFKeySetPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Keyset:
		return OIPFKeySetPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ParentalRating:
		return OIPFParentalRatingPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Programme:
		return OIPFProgrammePrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	case SLIM_DOM822_IF_MetadataSearch:
		return OIPFMetadataSearchPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_MetadataSearchEvent:
		return OIPFMetadataSearchEventPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_MetadataUpdateEvent:
		return OIPFMetadataUpdateEventPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Query:
		return OIPFQueryPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_SearchManager:
		return OIPFSearchManagerPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_SearchResults:
		return OIPFSearchResultsPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
#endif
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}


slim_bool
DOM822_ROAttr_unsignedlong(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_ROAttr_unsignedlong);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_ROAttr_unsignedlong"));
    SLIM_DP(("DOM822_ROAttr_unsignedlong"));
    /* 
        Readonly attribute
		AVComponentArray         ::length
        Channel                  ::ID_ANALOG, ID_ATSC_T, ID_DVB_C, ID_DVB_C2, ID_DVB_S,
                                   ID_DVB_S2, ID_DVB_SI_DIRECT, ID_DVB_T, ID_DVB_T2, ID_IPTV_SDS,
                                   ID_IPTV_URI, ID_ISDB_C, ID_ISDB_S, ID_ISDB_T, TYPE_OTHER,
                                   TYPE_RADIO, TYPE_TV
        ChannelList              ::length
        DRMControlInfoCollection ::length
        DownloadCollection       ::length
        KeySet                   ::ALPHA, BLUE, GREEN, INFO, NAVIGATION,
                                   NUMERIC, OTHER, RED, SCROLL, VCR,
                                   YELLOW
        Keyset                   ::ALPHA, BLUE, GREEN, INFO, NAVIGATION,
                                   NUMERIC, OTHER, RED, SCROLL, VCR,
                                   YELLOW
        ParentalRatingCollection ::length
        ParentalRatingScheme     ::length
        ParentalRatingSchemeCollection::length
        ProgrammeCollection      ::length
    */
    SLIM_ASSERT(in_get);

	switch (in_objiftype) {
	case SLIM_DOM822_IF_AVComponentArray:
		return OIPFAVComponentArrayPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Channel:
		return OIPFChannelPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ChannelList:
		return OIPFChannelListPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_DRMControlInfoCollection:
		return OIPFDRMControlInfoCollectionPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_DownloadCollection:
		return OIPFDownloadCollectionPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_KeySet:
		return OIPFKeySetPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_Keyset:
		return OIPFKeySetPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ParentalRatingCollection:
		return OIPFParentalRatingCollectionPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ParentalRatingScheme:
		return OIPFParentalRatingSchemePrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ParentalRatingSchemeCollection:
		return OIPFParentalRatingSchemeCollectionPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	case SLIM_DOM822_IF_ProgrammeCollection:
		return OIPFProgrammeCollectionPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}


slim_bool
DOM822_ROAttr_unsignedshort(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_ROAttr_unsignedshort);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_ROAttr_unsignedshort"));
    SLIM_DP(("DOM822_ROAttr_unsignedshort"));
    /* 
        Readonly attribute
        Programme                ::ID_DVB_EVENT, ID_TVA_CRID
    */
    SLIM_ASSERT(in_get);

	switch (in_objiftype) {
	case SLIM_DOM822_IF_Programme:
		return OIPFProgrammePrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}


slim_bool
DOM822_RWAttr_DOMString(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM822AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM822_RWAttr_DOMString);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM822_RWAttr_DOMString"));
    SLIM_DP(("DOM822_RWAttr_DOMString"));
    /* 
        Readonly attribute
        Configuration            ::countryId, preferredAudioLanguage, preferredSubtitleLanguage
    */
    SLIM_ASSERT(in_get);

	switch (in_objiftype) {
	case SLIM_DOM822_IF_Configuration:
		return OIPFConfigurationPrototype_Get(in_engine, in_obj, in_info->fBase.fID, out_val);
		break;
	default:
		/* this case must not occur */
		SLIM_ASSERT(slim_false);
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, in_info);
    return slim_false;
}
struct TDOM822EventBindEntry_ {
	slim_int fPageEventType;
	slim_int fTokenID;
};
typedef struct TDOM822EventBindEntry_ TDOM822EventBindEntry;

SLIM_ROM TDOM822EventBindEntry cSlim_DOM822_EventBindTable[] = { 0 };
static slim_int TDOM822AttrInfo_PageEventType(TDOM822AttrInfo *in_info)
{
	slim_int i;
	for(i = 0; i < SLIM_ARRAYSIZE(cSlim_DOM822_EventBindTable); i++) {
		if (DOM822AttrInfo_GetItem(cSlim_DOM822_EventBindTable[i].fTokenID) == in_info)
			return cSlim_DOM822_EventBindTable[i].fPageEventType;
	}
	return -1;
}
slim_int DOM822EventInfo_GetItemID(slim_int event_id)	
{
	slim_int token_id = -1;
	slim_int i;
	for(i = 0; i < SLIM_ARRAYSIZE(cSlim_DOM822_EventBindTable); i++) 
	{
		if ((cSlim_DOM822_EventBindTable[i].fPageEventType) == event_id)
		{
			token_id = cSlim_DOM822_EventBindTable[i].fTokenID;
		}
	}
	return token_id;
}
slim_int DOM822EventInfo_EventType(slim_int item_id)
{
	slim_int event_id = -1;
	slim_int i;
	for(i = 0; i < SLIM_ARRAYSIZE(cSlim_DOM822_EventBindTable); i++) 
	{
		if ((cSlim_DOM822_EventBindTable[i].fTokenID) == item_id)
		{
			event_id = cSlim_DOM822_EventBindTable[i].fPageEventType;
		}
	}
	return event_id;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */
#endif /* SLIM_CONFIG_USE_HBBTV */

