/*
	loom_dom822_method_resolve.c
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom822bind.h>


#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_DOM822IFName[] =
{
	SLIM_T("Programme"),
	SLIM_T("ProgrammeCollection"),
	SLIM_T("Channel"),
	SLIM_T("ChannelList"),
	SLIM_T("ChannelConfig"),
	SLIM_T("ParentalRating"),
	SLIM_T("ParentalRatingCollection"),
	SLIM_T("ParentalRatingScheme"),
	SLIM_T("ParentalRatingSchemeCollection"),
	SLIM_T("Query"),
	SLIM_T("SearchResults"),
	SLIM_T("MetadataSearch"),
	SLIM_T("SearchManager"),
	SLIM_T("Download"),
	SLIM_T("DownloadCollection"),
	SLIM_T("Application"),
	SLIM_T("ApplicationPrivateData"),
	SLIM_T("KeySet"),
	SLIM_T("Keyset"),
	SLIM_T("Configuration"),
	SLIM_T("DiscInfo"),
	SLIM_T("DRMControlInformation"),
	SLIM_T("DRMControlInfoCollection"),
	SLIM_T("AVComponent"),
	SLIM_T("AVComponentArray"),
	SLIM_T("OipfObjectFactory"),
	SLIM_T("KeyEvent"),
	SLIM_T("MetadataSearchEvent"),
	SLIM_T("MetadataUpdateEvent"),
};

SLIM_PRIVATE SLIM_ROM TDOMMethodProcInfo cSlim_DOM822Method_Proc[SLIM_TOKEN_DOM822M_TOKENS] =
{
	{SLIM_TKNAM_DOM822M_abort, DOM822_Method_abort, 0, DOM822_MethodPreCheck, DOM822__method__abort__ProcArray, sii_nil},	/* abort */
	{SLIM_TKNAM_DOM822M_activate, DOM822_Method_activate, 0, DOM822_MethodPreCheck, DOM822__method__activate__ProcArray, sii_nil},	/* activate */
	{SLIM_TKNAM_DOM822M_addChannelConstraint, DOM822_Method_addChannelConstraint, 1, DOM822_MethodPreCheck, DOM822__method__addChannelConstraint__ProcArray, sii_nil},	/* addChannelConstraint */
	{SLIM_TKNAM_DOM822M_addCurrentRatingConstraint, DOM822_Method_addCurrentRatingConstraint, 0, DOM822_MethodPreCheck, DOM822__method__addCurrentRatingConstraint__ProcArray, sii_nil},	/* addCurrentRatingConstraint */
	{SLIM_TKNAM_DOM822M_addRatingConstraint, DOM822_Method_addRatingConstraint, 2, DOM822_MethodPreCheck, DOM822__method__addRatingConstraint__ProcArray, sii_nil},	/* addRatingConstraint */
	{SLIM_TKNAM_DOM822M_and, DOM822_Method_and, 1, DOM822_MethodPreCheck, DOM822__method__and__ProcArray, sii_nil},	/* and */
	{SLIM_TKNAM_DOM822M_createApplication, DOM822_Method_createApplication, 2, DOM822_MethodPreCheck, DOM822__method__createApplication__ProcArray, sii_nil},	/* createApplication */
	{SLIM_TKNAM_DOM822M_createApplicationManagerObject, DOM822_Method_createApplicationManagerObject, 0, DOM822_MethodPreCheck, DOM822__method__createApplicationManagerObject__ProcArray, sii_nil},	/* createApplicationManagerObject */
	{SLIM_TKNAM_DOM822M_createCapabilitiesObject, DOM822_Method_createCapabilitiesObject, 0, DOM822_MethodPreCheck, DOM822__method__createCapabilitiesObject__ProcArray, sii_nil},	/* createCapabilitiesObject */
	{SLIM_TKNAM_DOM822M_createConfigurationObject, DOM822_Method_createConfigurationObject, 0, DOM822_MethodPreCheck, DOM822__method__createConfigurationObject__ProcArray, sii_nil},	/* createConfigurationObject */
	{SLIM_TKNAM_DOM822M_createDownloadManagerObject, DOM822_Method_createDownloadManagerObject, 0, DOM822_MethodPreCheck, DOM822__method__createDownloadManagerObject__ProcArray, sii_nil},	/* createDownloadManagerObject */
	{SLIM_TKNAM_DOM822M_createDownloadTriggerObject, DOM822_Method_createDownloadTriggerObject, 0, DOM822_MethodPreCheck, DOM822__method__createDownloadTriggerObject__ProcArray, sii_nil},	/* createDownloadTriggerObject */
	{SLIM_TKNAM_DOM822M_createDrmAgentObject, DOM822_Method_createDrmAgentObject, 0, DOM822_MethodPreCheck, DOM822__method__createDrmAgentObject__ProcArray, sii_nil},	/* createDrmAgentObject */
	{SLIM_TKNAM_DOM822M_createParentalControlManagerObject, DOM822_Method_createParentalControlManagerObject, 0, DOM822_MethodPreCheck, DOM822__method__createParentalControlManagerObject__ProcArray, sii_nil},	/* createParentalControlManagerObject */
	{SLIM_TKNAM_DOM822M_createQuery, DOM822_Method_createQuery, 3, DOM822_MethodPreCheck, DOM822__method__createQuery__ProcArray, sii_nil},	/* createQuery */
	{SLIM_TKNAM_DOM822M_createSearch, DOM822_Method_createSearch, 1, DOM822_MethodPreCheck, DOM822__method__createSearch__ProcArray, sii_nil},	/* createSearch */
	{SLIM_TKNAM_DOM822M_createSearchManagerObject, DOM822_Method_createSearchManagerObject, 0, DOM822_MethodPreCheck, DOM822__method__createSearchManagerObject__ProcArray, sii_nil},	/* createSearchManagerObject */
	{SLIM_TKNAM_DOM822M_createVideoBroadcastObject, DOM822_Method_createVideoBroadcastObject, 0, DOM822_MethodPreCheck, DOM822__method__createVideoBroadcastObject__ProcArray, sii_nil},	/* createVideoBroadcastObject */
	{SLIM_TKNAM_DOM822M_createVideoMpegObject, DOM822_Method_createVideoMpegObject, 0, DOM822_MethodPreCheck, DOM822__method__createVideoMpegObject__ProcArray, sii_nil},	/* createVideoMpegObject */
	{SLIM_TKNAM_DOM822M_deactivate, DOM822_Method_deactivate, 0, DOM822_MethodPreCheck, DOM822__method__deactivate__ProcArray, sii_nil},	/* deactivate */
	{SLIM_TKNAM_DOM822M_destroyApplication, DOM822_Method_destroyApplication, 0, DOM822_MethodPreCheck, DOM822__method__destroyApplication__ProcArray, sii_nil},	/* destroyApplication */
	{SLIM_TKNAM_DOM822M_findProgrammesFromStream, DOM822_Method_findProgrammesFromStream, 3, DOM822_MethodPreCheck, DOM822__method__findProgrammesFromStream__ProcArray, sii_nil},	/* findProgrammesFromStream */
	{SLIM_TKNAM_DOM822M_getChannel, DOM822_Method_getChannel, 1, DOM822_MethodPreCheck, DOM822__method__getChannel__ProcArray, sii_nil},	/* getChannel */
	{SLIM_TKNAM_DOM822M_getChannelByTriplet, DOM822_Method_getChannelByTriplet, 3, DOM822_MethodPreCheck, DOM822__method__getChannelByTriplet__ProcArray, sii_nil},	/* getChannelByTriplet */
	{SLIM_TKNAM_DOM822M_getChannelConfig, DOM822_Method_getChannelConfig, 0, DOM822_MethodPreCheck, DOM822__method__getChannelConfig__ProcArray, sii_nil},	/* getChannelConfig */
	{SLIM_TKNAM_DOM822M_getFreeMem, DOM822_Method_getFreeMem, 0, DOM822_MethodPreCheck, DOM822__method__getFreeMem__ProcArray, sii_nil},	/* getFreeMem */
	{SLIM_TKNAM_DOM822M_getParentalRatingScheme, DOM822_Method_getParentalRatingScheme, 1, DOM822_MethodPreCheck, DOM822__method__getParentalRatingScheme__ProcArray, sii_nil},	/* getParentalRatingScheme */
	{SLIM_TKNAM_DOM822M_getResults, DOM822_Method_getResults, 2, DOM822_MethodPreCheck, DOM822__method__getResults__ProcArray, sii_nil},	/* getResults */
	{SLIM_TKNAM_DOM822M_getText, DOM822_Method_getText, 1, DOM822_MethodPreCheck, DOM822__method__getText__ProcArray, sii_nil},	/* getText */
	{SLIM_TKNAM_DOM822M_hide, DOM822_Method_hide, 0, DOM822_MethodPreCheck, DOM822__method__hide__ProcArray, sii_nil},	/* hide */
	{SLIM_TKNAM_DOM822M_iconUri, DOM822_Method_iconUri, 1, DOM822_MethodPreCheck, DOM822__method__iconUri__ProcArray, sii_nil},	/* iconUri */
	{SLIM_TKNAM_DOM822M_indexOf, DOM822_Method_indexOf, 1, DOM822_MethodPreCheck, DOM822__method__indexOf__ProcArray, sii_nil},	/* indexOf */
	{SLIM_TKNAM_DOM822M_isObjectSupported, DOM822_Method_isObjectSupported, 1, DOM822_MethodPreCheck, DOM822__method__isObjectSupported__ProcArray, sii_nil},	/* isObjectSupported */
	{SLIM_TKNAM_DOM822M_item, DOM822_Method_item, 1, DOM822_MethodPreCheck, DOM822__method__item__ProcArray, sii_nil},	/* item */
	{SLIM_TKNAM_DOM822M_not, DOM822_Method_not, 0, DOM822_MethodPreCheck, DOM822__method__not__ProcArray, sii_nil},	/* not */
	{SLIM_TKNAM_DOM822M_or, DOM822_Method_or, 1, DOM822_MethodPreCheck, DOM822__method__or__ProcArray, sii_nil},	/* or */
	{SLIM_TKNAM_DOM822M_orderBy, DOM822_Method_orderBy, 2, DOM822_MethodPreCheck, DOM822__method__orderBy__ProcArray, sii_nil},	/* orderBy */
	{SLIM_TKNAM_DOM822M_setText, DOM822_Method_setText, 2, DOM822_MethodPreCheck, DOM822__method__setText__ProcArray, sii_nil},	/* setText */
	{SLIM_TKNAM_DOM822M_setValue, DOM822_Method_setValue, 2, DOM822_MethodPreCheck, DOM822__method__setValue__ProcArray, sii_nil},	/* setValue */
	{SLIM_TKNAM_DOM822M_show, DOM822_Method_show, 0, DOM822_MethodPreCheck, DOM822__method__show__ProcArray, sii_nil},	/* show */
	{SLIM_TKNAM_DOM822M_toString, DOM822_Method_toString, 0, DOM822_MethodPreCheck, DOM822__method__toString__ProcArray, sii_nil},	/* toString */
	{SLIM_TKNAM_DOM822M_update, DOM822_Method_update, 0, DOM822_MethodPreCheck, DOM822__method__update__ProcArray, sii_nil},	/* update */
	{SLIM_TKNAM_DOM822M_valueOf, DOM822_Method_valueOf, 0, DOM822_MethodPreCheck, DOM822__method__valueOf__ProcArray, sii_nil},	/* valueOf */
};

void
TDOMModuleEntry_SetDOM822IFNameTable(TDOMModuleEntry *self)
{
	self->fIFNameTable = (slim_char **)cSlim_DOM822IFName;
}

void
TDOMModuleEntry_SetDOM822MethodProcTable(TDOMModuleEntry *self)
{
	self->fMethodProcTable = (TDOMMethodProcInfo *)cSlim_DOM822Method_Proc;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */


