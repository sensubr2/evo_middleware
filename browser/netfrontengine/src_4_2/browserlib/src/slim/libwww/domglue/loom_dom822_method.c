/*
	loom_dom822_method.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

/* prevent a flood of DOM debug messages - enable if needed */
#ifdef SLIM_DP
#undef SLIM_DP
#endif
#define SLIM_DP(arg) ((void)0)

slim_bool OIPFAVComponentArray_NewAVComponentInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_bool OIPFChannelList_NewChannelInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_bool OIPFDRMControlInfoCollection_NewDRMControlInformationInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_bool OIPFDownloadCollection_NewDownloadInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_bool OIPFParentalRatingCollection_NewParentalRatingInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_bool OIPFParentalRatingSchemeCollection_NewParentalRatingSchemeInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_bool OIPFProgrammeCollection_NewProgrammeInstance(TScriptEngine self, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
void OIPFAVComponentPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVComponentPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFApplicationPrivateDataPrototype_getFreeMem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFApplicationPrivateDataPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFApplicationPrivateDataPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFApplicationPrototype_createApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFApplicationPrototype_destroyApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFApplicationPrototype_hide(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFApplicationPrototype_show(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFApplicationPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFApplicationPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFChannelConfigPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFChannelConfigPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFChannelListPrototype_getChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFChannelListPrototype_getChannelBy(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFChannelListPrototype_getChannelByTriplet(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFChannelListPrototype_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFChannelListPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFChannelListPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFChannelPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFChannelPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFConfigurationPrototype_getText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFConfigurationPrototype_setText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFConfigurationPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFConfigurationPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDRMControlInfoCollectionPrototype_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDRMControlInfoCollectionPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDRMControlInfoCollectionPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDRMControlInformationPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDRMControlInformationPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDiscInfoPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDiscInfoPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadCollectionPrototype_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadCollectionPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadCollectionPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFKeySetPrototype_setValue(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFKeySetPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFKeySetPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_createApplicationManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_createCapabilitiesObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_createConfigurationObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_createDRMAgentObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_createDownloadManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_createDownloadTriggerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_createDrmAgentObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_createParentalControlManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_createVideoBroadcastObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_createVideoMpegObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_isObjectSupported(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingCollectionPrototype_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingCollectionPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingCollectionPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingSchemeCollectionPrototype_getParentalRatingScheme(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingSchemeCollectionPrototype_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingSchemeCollectionPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingSchemeCollectionPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingSchemePrototype_iconUri(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingSchemePrototype_indexOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingSchemePrototype_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingSchemePrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFParentalRatingSchemePrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFProgrammeCollectionPrototype_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFProgrammeCollectionPrototype_itemv(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFProgrammeCollectionPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFProgrammeCollectionPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFProgrammePrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFProgrammePrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
void OIPFSearchResultsPrototype_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFMetadataSearchPrototype_findProgrammesFromStream(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFMetadataSearchPrototype_createQuery(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFMetadataSearchPrototype_orderBy(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFMetadataSearchPrototype_addChannelConstraint(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFMetadataSearchPrototype_addCurrentRatingConstraint(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFMetadataSearchPrototype_addRatingConstraint(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFSearchResultsPrototype_getResults(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFSearchResultsPrototype_abort(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFSearchResultsPrototype_update(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFQueryPrototype_and(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFQueryPrototype_or(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFQueryPrototype_not(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFSearchManagerPrototype_createSearch(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFSearchManagerPrototype_getChannelConfig(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void OIPFOipfObjectFactoryPrototype_createSearchManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
#endif

void
DOM822_Method_activate(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{	
	/* dummy implementation for application.activate() */
	/* previously a exception was generated by calls to activate which made problems on some sites */
    SLIM_ENTER(DOM822_Method_activate);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method activate()"));
    SLIM_DP(("DOM822_Method_activate"));
    /*
      Application               retval = void, args = {}, exceptions = {}
    */

    /*SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "activate()");*/
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM822_Method_createApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createApplication);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createApplication()"));
    SLIM_DP(("DOM822_Method_createApplication"));
    /*
      Application               retval = Application, args = {in DOMString uri,  in boolean createChild}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createApplication->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createApplication()");
    }

	OIPFApplicationPrototype_createApplication(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createApplication()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_createApplicationManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createApplicationManagerObject);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createApplicationManagerObject()"));
    SLIM_DP(("DOM822_Method_createApplicationManagerObject"));
    /*
      OipfObjectFactory         retval = ApplicationManager, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createApplicationManagerObject->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createApplicationManagerObject()");
    }

	OIPFOipfObjectFactoryPrototype_createApplicationManagerObject(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createApplicationManagerObject()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_createCapabilitiesObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createCapabilitiesObject);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createCapabilitiesObject()"));
    SLIM_DP(("DOM822_Method_createCapabilitiesObject"));
    /*
      OipfObjectFactory         retval = Capabilities, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createCapabilitiesObject->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createCapabilitiesObject()");
    }

	OIPFOipfObjectFactoryPrototype_createCapabilitiesObject(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createCapabilitiesObject()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_createConfigurationObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createConfigurationObject);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createConfigurationObject()"));
    SLIM_DP(("DOM822_Method_createConfigurationObject"));
    /*
      OipfObjectFactory         retval = ConfigurationPlugIn, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createConfigurationObject->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createConfigurationObject()");
    }

	OIPFOipfObjectFactoryPrototype_createConfigurationObject(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createConfigurationObject()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_createDownloadManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createDownloadManagerObject);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createDownloadManagerObject()"));
    SLIM_DP(("DOM822_Method_createDownloadManagerObject"));
    /*
      OipfObjectFactory         retval = DownloadManager, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createDownloadManagerObject->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createDownloadManagerObject()");
    }

	OIPFOipfObjectFactoryPrototype_createDownloadManagerObject(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createDownloadManagerObject()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_createDownloadTriggerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createDownloadTriggerObject);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createDownloadTriggerObject()"));
    SLIM_DP(("DOM822_Method_createDownloadTriggerObject"));
    /*
      OipfObjectFactory         retval = DownloadTrigger, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createDownloadTriggerObject->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createDownloadTriggerObject()");
    }

	OIPFOipfObjectFactoryPrototype_createDownloadTriggerObject(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createDownloadTriggerObject()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_createDrmAgentObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createDrmAgentObject);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createDrmAgentObject()"));
    SLIM_DP(("DOM822_Method_createDrmAgentObject"));
    /*
      OipfObjectFactory         retval = DRMAgent, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createDrmAgentObject->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createDrmAgentObject()");
    }

	OIPFOipfObjectFactoryPrototype_createDrmAgentObject(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createDrmAgentObject()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_createParentalControlManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createParentalControlManagerObject);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createParentalControlManagerObject()"));
    SLIM_DP(("DOM822_Method_createParentalControlManagerObject"));
    /*
      OipfObjectFactory         retval = ParentalControlManager, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createParentalControlManagerObject->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createParentalControlManagerObject()");
    }

	OIPFOipfObjectFactoryPrototype_createParentalControlManagerObject(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createParentalControlManagerObject()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_createVideoBroadcastObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createVideoBroadcastObject);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createVideoBroadcastObject()"));
    SLIM_DP(("DOM822_Method_createVideoBroadcastObject"));
    /*
      OipfObjectFactory         retval = VideoBroadcast, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createVideoBroadcastObject->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createVideoBroadcastObject()");
    }

	OIPFOipfObjectFactoryPrototype_createVideoBroadcastObject(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createVideoBroadcastObject()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_createVideoMpegObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createVideoMpegObject);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createVideoMpegObject()"));
    SLIM_DP(("DOM822_Method_createVideoMpegObject"));
    /*
      OipfObjectFactory         retval = AVControl, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createVideoMpegObject->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createVideoMpegObject()");
    }

	OIPFOipfObjectFactoryPrototype_createVideoMpegObject(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createVideoMpegObject()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_deactivate(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	/* dummy implementation for application.deactivate() */
    SLIM_ENTER(DOM822_Method_deactivate);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deactivate()"));
    SLIM_DP(("DOM822_Method_deactivate"));
    /*
      Application               retval = void, args = {}, exceptions = {}
    */

    /*SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "deactivate()");*/
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM822_Method_destroyApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_destroyApplication);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method destroyApplication()"));
    SLIM_DP(("DOM822_Method_destroyApplication"));
    /*
      Application               retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_destroyApplication->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "destroyApplication()");
    }

	OIPFApplicationPrototype_destroyApplication(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "destroyApplication()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM822_Method_getChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_getChannel);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getChannel()"));
    SLIM_DP(("DOM822_Method_getChannel"));
    /*
      ChannelList               retval = Channel, args = {in DOMString channelID}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_getChannel->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getChannel()");
    }

	OIPFChannelListPrototype_getChannel(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getChannel()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_getChannelByTriplet(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_getChannelByTriplet);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getChannelByTriplet()"));
    SLIM_DP(("DOM822_Method_getChannelByTriplet"));
    /*
      ChannelList               retval = Channel, args = {in unsigned long onid,  in unsigned long tsid,  in unsigned long sid}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_getChannelByTriplet->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getChannelByTriplet()");
    }

	OIPFChannelListPrototype_getChannelByTriplet(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getChannelByTriplet()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_getFreeMem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_getFreeMem);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getFreeMem()"));
    SLIM_DP(("DOM822_Method_getFreeMem"));
    /*
      ApplicationPrivateData    retval = long, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_getFreeMem->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getFreeMem()");
    }

	OIPFApplicationPrivateDataPrototype_getFreeMem(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getFreeMem()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_getParentalRatingScheme(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_getParentalRatingScheme);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getParentalRatingScheme()"));
    SLIM_DP(("DOM822_Method_getParentalRatingScheme"));
    /*
      ParentalRatingSchemeCollection retval = ParentalRatingScheme, args = {in DOMString name}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_getParentalRatingScheme->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getParentalRatingScheme()");
    }

	OIPFParentalRatingSchemeCollectionPrototype_getParentalRatingScheme(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getParentalRatingScheme()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_getText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_getText);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getText()"));
    SLIM_DP(("DOM822_Method_getText"));
    /*
      Configuration             retval = DOMString, args = {in DOMString key}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_getText->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getText()");
    }

	OIPFConfigurationPrototype_getText(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getText()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM822_Method_hide(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_hide);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hide()"));
    SLIM_DP(("DOM822_Method_hide"));
    /*
      Application               retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_hide->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "hide()");
    }

	OIPFApplicationPrototype_hide(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "hide()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM822_Method_iconUri(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_iconUri);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method iconUri()"));
    SLIM_DP(("DOM822_Method_iconUri"));
    /*
      ParentalRatingScheme      retval = DOMString, args = {in unsigned long index}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_iconUri->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "iconUri()");
    }

	OIPFParentalRatingSchemePrototype_iconUri(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "iconUri()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM822_Method_indexOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_indexOf);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method indexOf()"));
    SLIM_DP(("DOM822_Method_indexOf"));
    /*
      ParentalRatingScheme      retval = unsignedlong, args = {in DOMString ratingValue}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_indexOf->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "indexOf()");
    }

	OIPFParentalRatingSchemePrototype_indexOf(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "indexOf()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_isObjectSupported(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_isObjectSupported);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isObjectSupported()"));
    SLIM_DP(("DOM822_Method_isObjectSupported"));
    /*
      OipfObjectFactory         retval = boolean, args = {in DOMString mimeType}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_isObjectSupported->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isObjectSupported()");
    }

	OIPFOipfObjectFactoryPrototype_isObjectSupported(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "isObjectSupported()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
}


void
DOM822_Method_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
	TDOMValue v;
	TDOMObj ret_obj = slim_nil;
	slim_int index = -1;
    SLIM_ENTER(DOM822_Method_item);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method item()"));
    SLIM_DP(("DOM822_Method_item"));
    /*
      ProgrammeCollection       retval = Programme, args = {in unsigned long index}, exceptions = {}
      ChannelList               retval = Channel, args = {in unsigned long index}, exceptions = {}
      ParentalRatingCollection  retval = ParentalRating, args = {in unsigned long index}, exceptions = {}
      ParentalRatingScheme      retval = DOMString, args = {in unsigned long index}, exceptions = {}
      ParentalRatingSchemeCollection retval = ParentalRatingScheme, args = {in unsigned long index}, exceptions = {}
		SearchResults             retval = DOMObject, args = { in long index }, exceptions = {}
      DownloadCollection        retval = Download, args = {in unsigned long index}, exceptions = {}
      DRMControlInfoCollection  retval = DRMControlInformation, args = {in unsigned long index}, exceptions = {}
	  AVComponentArray          retval = AVComponent, args = {in unsigned long index}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_item->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "item()");
    }

	TDOMArgs_GetItem(in_argv, 0, &v);
	index = TDOMValue_GetInt(&v);

		switch (interfaceType) {
		case SLIM_DOM822_IF_ProgrammeCollection:
			OIPFProgrammeCollection_NewProgrammeInstance(in_engine, in_obj, index, &ret_obj);
			break;
		case SLIM_DOM822_IF_ChannelList:
			OIPFChannelList_NewChannelInstance(in_engine, in_obj, index, &ret_obj);
			break;
		case SLIM_DOM822_IF_ParentalRatingCollection:
			OIPFParentalRatingCollection_NewParentalRatingInstance(in_engine, in_obj, index, &ret_obj);
			break;
		case SLIM_DOM822_IF_ParentalRatingScheme:
			OIPFParentalRatingSchemePrototype_item(in_engine, in_obj, in_function, in_argv);
			return;
			break;
		case SLIM_DOM822_IF_ParentalRatingSchemeCollection:
			OIPFParentalRatingSchemeCollection_NewParentalRatingSchemeInstance(in_engine, in_obj, index, &ret_obj);
			break;
		case SLIM_DOM822_IF_DownloadCollection:
			OIPFDownloadCollection_NewDownloadInstance(in_engine, in_obj, index, &ret_obj);
			break;
		case SLIM_DOM822_IF_DRMControlInfoCollection:
			OIPFDRMControlInfoCollection_NewDRMControlInformationInstance(in_engine, in_obj, index, &ret_obj);
			break;
		case SLIM_DOM822_IF_AVComponentArray:
			OIPFAVComponentArray_NewAVComponentInstance(in_engine, in_obj, index, &ret_obj);
			break;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
		case SLIM_DOM822_IF_SearchResults:
			OIPFSearchResultsPrototype_item(in_engine, in_obj, in_function, in_argv);
			return;
			break;
#endif /* SLIM_CONFIG_USE_HBBTV_ERRATA */
		default:
			SLIM_ASSERT(slim_false);

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "item()");
		ret_obj = slim_nil;
	}
	if (ret_obj) {
		TScriptEngine_SetReturn_obj(in_engine, ret_obj);
		return;
	} else {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
}


void
DOM822_Method_setText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_setText);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setText()"));
    SLIM_DP(("DOM822_Method_setText"));
    /*
      Configuration             retval = void, args = {in DOMString key,  in DOMString value}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_setText->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setText()");
    }

	OIPFConfigurationPrototype_setText(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setText()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM822_Method_setValue(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_setValue);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setValue()"));
    SLIM_DP(("DOM822_Method_setValue"));
    /*
      KeySet                    retval = long, args = {in long value,  in Array otherKeys}, exceptions = {}
      Keyset                    retval = long, args = {in long value,  in Array otherKeys}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_setValue->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setValue()");
    }

	OIPFKeySetPrototype_setValue(in_engine, in_obj, in_function, in_argv);
	return;
/*
	{
		TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
		slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);

		switch (interfaceType) {
		case SLIM_DOM822_IF_KeySet:
			OIPFKeySetPrototype_setValue(in_engine, in_obj, in_function, in_argv);
			return;
			break;
		case SLIM_DOM822_IF_Keyset:
			OIPFKeysetPrototype_setValue(in_engine, in_obj, in_function, in_argv);
			return;
			break;
		default:*/
			/* this case must not occur */
/*			SLIM_ASSERT(slim_false);
		}
	}
*/
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setValue()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM822_Method_show(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_show);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method show()"));
    SLIM_DP(("DOM822_Method_show"));
    /*
      Application               retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_show->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "show()");
    }

	OIPFApplicationPrototype_show(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "show()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM822_Method_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_toString);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method toString()"));
    SLIM_DP(("DOM822_Method_toString"));
    /*
      Programme                 retval = DOMString, args = {}, exceptions = {}
      ProgrammeCollection       retval = DOMString, args = {}, exceptions = {}
      Channel                   retval = DOMString, args = {}, exceptions = {}
      ChannelList               retval = DOMString, args = {}, exceptions = {}
      ChannelConfig             retval = DOMString, args = {}, exceptions = {}
      ParentalRating            retval = DOMString, args = {}, exceptions = {}
      ParentalRatingCollection  retval = DOMString, args = {}, exceptions = {}
      ParentalRatingScheme      retval = DOMString, args = {}, exceptions = {}
      ParentalRatingSchemeCollection retval = DOMString, args = {}, exceptions = {}
      Download                  retval = DOMString, args = {}, exceptions = {}
      DownloadCollection        retval = DOMString, args = {}, exceptions = {}
      Application               retval = DOMString, args = {}, exceptions = {}
      ApplicationPrivateData    retval = DOMString, args = {}, exceptions = {}
      KeySet                    retval = DOMString, args = {}, exceptions = {}
      Keyset                    retval = DOMString, args = {}, exceptions = {}
      Configuration             retval = DOMString, args = {}, exceptions = {}
      DiscInfo                  retval = DOMString, args = {}, exceptions = {}
      DRMControlInformation     retval = DOMString, args = {}, exceptions = {}
      DRMControlInfoCollection  retval = DOMString, args = {}, exceptions = {}
      AVComponent               retval = DOMString, args = {}, exceptions = {}
	  AVComponentArray          retval = DOMString, args = {}, exceptions = {}
      OipfObjectFactory         retval = DOMString, args = {}, exceptions = {}
      KeyEvent                  retval = DOMString, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_toString->fArgs) {
		DOM0_Method_toString(in_engine, in_obj, in_function, in_argv);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "toString()");
    }



    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "toString()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM822_Method_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_valueOf);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method valueOf()"));
    SLIM_DP(("DOM822_Method_valueOf"));
    /*
      Programme                 retval = DOMString, args = {}, exceptions = {}
      ProgrammeCollection       retval = DOMString, args = {}, exceptions = {}
      Channel                   retval = DOMString, args = {}, exceptions = {}
      ChannelList               retval = DOMString, args = {}, exceptions = {}
      ChannelConfig             retval = DOMString, args = {}, exceptions = {}
      ParentalRating            retval = DOMString, args = {}, exceptions = {}
      ParentalRatingCollection  retval = DOMString, args = {}, exceptions = {}
      ParentalRatingScheme      retval = DOMString, args = {}, exceptions = {}
      ParentalRatingSchemeCollection retval = DOMString, args = {}, exceptions = {}
      Download                  retval = DOMString, args = {}, exceptions = {}
      DownloadCollection        retval = DOMString, args = {}, exceptions = {}
      Application               retval = DOMString, args = {}, exceptions = {}
      ApplicationPrivateData    retval = DOMString, args = {}, exceptions = {}
      KeySet                    retval = DOMString, args = {}, exceptions = {}
      Keyset                    retval = DOMString, args = {}, exceptions = {}
      Configuration             retval = DOMString, args = {}, exceptions = {}
      DiscInfo                  retval = DOMString, args = {}, exceptions = {}
      DRMControlInformation     retval = DOMString, args = {}, exceptions = {}
      DRMControlInfoCollection  retval = DOMString, args = {}, exceptions = {}
      AVComponent               retval = DOMString, args = {}, exceptions = {}
	  AVComponentArray          retval = DOMString, args = {}, exceptions = {}
      OipfObjectFactory         retval = DOMString, args = {}, exceptions = {}
      KeyEvent                  retval = DOMString, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_valueOf->fArgs) {
		DOM0_Method_toString(in_engine, in_obj, in_function, in_argv);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "valueOf()");
    }



    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "valueOf()");
    TScriptEngine_SetReturn_void(in_engine);
}



void
DOM822_Method_findProgrammesFromStream(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_findProgrammesFromStream);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method findProgrammesFromStream()"));
    /*
      MetadataSearch            retval = boolean, args = { in Channel channel,  in long startTime,  in long count }, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_findProgrammesFromStream->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "findProgrammesFromStream()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFMetadataSearchPrototype_findProgrammesFromStream(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "findProgrammesFromStream()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
#endif
}

void
DOM822_Method_createQuery(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createQuery);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createQuery()"));
    /*
      MetadataSearch            retval = Query, args = { in DOMString field,  in long comparison,  in DOMString value }, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createQuery->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createQuery()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFMetadataSearchPrototype_createQuery(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createQuery()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}

void
DOM822_Method_orderBy(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_orderBy);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method orderBy()"));
    /*
      MetadataSearch            retval = void, args = { in DOMString field,  in boolean ascending }, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_orderBy->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "orderBy()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFMetadataSearchPrototype_orderBy(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "orderBy()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
DOM822_Method_addChannelConstraint(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_addChannelConstraint);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method addChannelConstraint()"));
    /*
      MetadataSearch            retval = void, args = { in Channel channel }, exceptions = {}
      MetadataSearch            retval = void, args = { in Channel channel }, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_addChannelConstraint->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "addChannelConstraint()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFMetadataSearchPrototype_addChannelConstraint(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "addChannelConstraint()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
DOM822_Method_addCurrentRatingConstraint(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_addCurrentRatingConstraint);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method addCurrentRatingConstraint()"));
    /*
      MetadataSearch            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_addCurrentRatingConstraint->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "addCurrentRatingConstraint()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFMetadataSearchPrototype_addCurrentRatingConstraint(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "addCurrentRatingConstraint()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
DOM822_Method_addRatingConstraint(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_addRatingConstraint);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method addRatingConstraint()"));
    /*
      MetadataSearch            retval = void, args = { in ParentalRatingScheme scheme,  in long threshold }, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_addRatingConstraint->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "addRatingConstraint()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFMetadataSearchPrototype_addRatingConstraint(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "addRatingConstraint()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
DOM822_Method_getResults(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_getResults);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getResults()"));
    /*
      SearchResults             retval = boolean, args = { in long offset,  in long count }, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_getResults->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getResults()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFSearchResultsPrototype_getResults(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getResults()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
#endif
}

void
DOM822_Method_abort(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_abort);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method abort()"));
    /*
      SearchResults             retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_abort->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "abort()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFSearchResultsPrototype_abort(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "abort()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
DOM822_Method_update(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_update);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method update()"));
    /*
      SearchResults             retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_update->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "update()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFSearchResultsPrototype_update(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "update()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
DOM822_Method_and(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_and);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method and()"));
    /*
      Query                     retval = Query, args = { in Query query }, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_and->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "and()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFQueryPrototype_and(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "and()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}

void
DOM822_Method_or(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_or);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method or()"));
    /*
      Query                     retval = Query, args = { in Query query }, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_or->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "or()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFQueryPrototype_or(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "or()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}

void
DOM822_Method_not(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_not);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method not()"));
    /*
      Query                     retval = Query, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_not->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "not()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFQueryPrototype_not(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "not()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}

void
DOM822_Method_createSearch(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createSearch);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createSearch()"));
    /*
      SearchManager             retval = MetadataSearch, args = { in long searchTarget }, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createSearch->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createSearch()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFSearchManagerPrototype_createSearch(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createSearch()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}

void
DOM822_Method_getChannelConfig(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_getChannelConfig);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getChannelConfig()"));
    /*
      SearchManager             retval = ChannelConfig, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_getChannelConfig->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getChannelConfig()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFSearchManagerPrototype_getChannelConfig(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getChannelConfig()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}

void
DOM822_Method_createSearchManagerObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM822_Method_createSearchManagerObject);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createSearchManagerObject()"));
    /*
      OipfObjectFactory         retval = SearchManager, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM822M_createSearchManagerObject->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createSearchManagerObject()");
    }
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	OIPFOipfObjectFactoryPrototype_createSearchManagerObject(in_engine, in_obj, in_function, in_argv);
	return;
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createSearchManagerObject()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}


SII_ROM jsbFNativeFunctionProc DOM822__method__createApplication__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToBooleanProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__createApplicationManagerObject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__createCapabilitiesObject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__createConfigurationObject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__createDownloadManagerObject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__createDownloadTriggerObject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__createDrmAgentObject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__createParentalControlManagerObject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__createVideoBroadcastObject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__createVideoMpegObject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__destroyApplication__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__getChannel__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__getChannelByTriplet__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__getFreeMem__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__getParentalRatingScheme__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__getText__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__hide__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__iconUri__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__indexOf__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__isObjectSupported__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__item__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

















SII_ROM jsbFNativeFunctionProc DOM822__method__setText__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__setValue__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};


SII_ROM jsbFNativeFunctionProc DOM822__method__show__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__toString__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__valueOf__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__activate__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__deactivate__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};


SII_ROM jsbFNativeFunctionProc DOM822__method__update__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__orderBy__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToBooleanProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__not__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__or__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__getResults__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__getChannelConfig__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__findProgrammesFromStream__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__createSearchManagerObject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__createQuery__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__createSearch__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__and__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__addRatingConstraint__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__addCurrentRatingConstraint__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__addChannelConstraint__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

SII_ROM jsbFNativeFunctionProc DOM822__method__abort__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM822_Call,
};

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */
#endif /* SLIM_CONFIG_USE_HBBTV */
