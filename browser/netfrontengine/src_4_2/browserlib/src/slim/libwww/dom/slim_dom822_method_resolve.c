/*
	slim_dom822_method_resolve.c
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/www/dom.h>
#include <slim/private/www/dom822bind.h>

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
	{SLIM_TKNAM_DOM822M_abort, DOM822_Method_abort, 0, DOM822_MethodPreCheck},	/* abort */
	{SLIM_TKNAM_DOM822M_activate, DOM822_Method_activate, 0, DOM822_MethodPreCheck},	/* activate */
	{SLIM_TKNAM_DOM822M_addChannelConstraint, DOM822_Method_addChannelConstraint, 1, DOM822_MethodPreCheck},	/* addChannelConstraint */
	{SLIM_TKNAM_DOM822M_addCurrentRatingConstraint, DOM822_Method_addCurrentRatingConstraint, 0, DOM822_MethodPreCheck},	/* addCurrentRatingConstraint */
	{SLIM_TKNAM_DOM822M_addRatingConstraint, DOM822_Method_addRatingConstraint, 2, DOM822_MethodPreCheck},	/* addRatingConstraint */
	{SLIM_TKNAM_DOM822M_and, DOM822_Method_and, 1, DOM822_MethodPreCheck},	/* and */
	{SLIM_TKNAM_DOM822M_createApplication, DOM822_Method_createApplication, 2, DOM822_MethodPreCheck},	/* createApplication */
	{SLIM_TKNAM_DOM822M_createApplicationManagerObject, DOM822_Method_createApplicationManagerObject, 0, DOM822_MethodPreCheck},	/* createApplicationManagerObject */
	{SLIM_TKNAM_DOM822M_createCapabilitiesObject, DOM822_Method_createCapabilitiesObject, 0, DOM822_MethodPreCheck},	/* createCapabilitiesObject */
	{SLIM_TKNAM_DOM822M_createConfigurationObject, DOM822_Method_createConfigurationObject, 0, DOM822_MethodPreCheck},	/* createConfigurationObject */
	{SLIM_TKNAM_DOM822M_createDownloadManagerObject, DOM822_Method_createDownloadManagerObject, 0, DOM822_MethodPreCheck},	/* createDownloadManagerObject */
	{SLIM_TKNAM_DOM822M_createDownloadTriggerObject, DOM822_Method_createDownloadTriggerObject, 0, DOM822_MethodPreCheck},	/* createDownloadTriggerObject */
	{SLIM_TKNAM_DOM822M_createDrmAgentObject, DOM822_Method_createDrmAgentObject, 0, DOM822_MethodPreCheck},	/* createDrmAgentObject */
	{SLIM_TKNAM_DOM822M_createParentalControlManagerObject, DOM822_Method_createParentalControlManagerObject, 0, DOM822_MethodPreCheck},	/* createParentalControlManagerObject */
	{SLIM_TKNAM_DOM822M_createQuery, DOM822_Method_createQuery, 3, DOM822_MethodPreCheck},	/* createQuery */
	{SLIM_TKNAM_DOM822M_createSearch, DOM822_Method_createSearch, 1, DOM822_MethodPreCheck},	/* createSearch */
	{SLIM_TKNAM_DOM822M_createSearchManagerObject, DOM822_Method_createSearchManagerObject, 0, DOM822_MethodPreCheck},	/* createSearchManagerObject */
	{SLIM_TKNAM_DOM822M_createVideoBroadcastObject, DOM822_Method_createVideoBroadcastObject, 0, DOM822_MethodPreCheck},	/* createVideoBroadcastObject */
	{SLIM_TKNAM_DOM822M_createVideoMpegObject, DOM822_Method_createVideoMpegObject, 0, DOM822_MethodPreCheck},	/* createVideoMpegObject */
	{SLIM_TKNAM_DOM822M_deactivate, DOM822_Method_deactivate, 0, DOM822_MethodPreCheck},	/* deactivate */
	{SLIM_TKNAM_DOM822M_destroyApplication, DOM822_Method_destroyApplication, 0, DOM822_MethodPreCheck},	/* destroyApplication */
	{SLIM_TKNAM_DOM822M_findProgrammesFromStream, DOM822_Method_findProgrammesFromStream, 3, DOM822_MethodPreCheck},	/* findProgrammesFromStream */
	{SLIM_TKNAM_DOM822M_getChannel, DOM822_Method_getChannel, 1, DOM822_MethodPreCheck},	/* getChannel */
	{SLIM_TKNAM_DOM822M_getChannelByTriplet, DOM822_Method_getChannelByTriplet, 3, DOM822_MethodPreCheck},	/* getChannelByTriplet */
	{SLIM_TKNAM_DOM822M_getChannelConfig, DOM822_Method_getChannelConfig, 0, DOM822_MethodPreCheck},	/* getChannelConfig */
	{SLIM_TKNAM_DOM822M_getFreeMem, DOM822_Method_getFreeMem, 0, DOM822_MethodPreCheck},	/* getFreeMem */
	{SLIM_TKNAM_DOM822M_getParentalRatingScheme, DOM822_Method_getParentalRatingScheme, 1, DOM822_MethodPreCheck},	/* getParentalRatingScheme */
	{SLIM_TKNAM_DOM822M_getResults, DOM822_Method_getResults, 2, DOM822_MethodPreCheck},	/* getResults */
	{SLIM_TKNAM_DOM822M_getText, DOM822_Method_getText, 1, DOM822_MethodPreCheck},	/* getText */
	{SLIM_TKNAM_DOM822M_hide, DOM822_Method_hide, 0, DOM822_MethodPreCheck},	/* hide */
	{SLIM_TKNAM_DOM822M_iconUri, DOM822_Method_iconUri, 1, DOM822_MethodPreCheck},	/* iconUri */
	{SLIM_TKNAM_DOM822M_indexOf, DOM822_Method_indexOf, 1, DOM822_MethodPreCheck},	/* indexOf */
	{SLIM_TKNAM_DOM822M_isObjectSupported, DOM822_Method_isObjectSupported, 1, DOM822_MethodPreCheck},	/* isObjectSupported */
	{SLIM_TKNAM_DOM822M_item, DOM822_Method_item, 1, DOM822_MethodPreCheck},	/* item */
	{SLIM_TKNAM_DOM822M_not, DOM822_Method_not, 0, DOM822_MethodPreCheck},	/* not */
	{SLIM_TKNAM_DOM822M_or, DOM822_Method_or, 1, DOM822_MethodPreCheck},	/* or */
	{SLIM_TKNAM_DOM822M_orderBy, DOM822_Method_orderBy, 2, DOM822_MethodPreCheck},	/* orderBy */
	{SLIM_TKNAM_DOM822M_setText, DOM822_Method_setText, 2, DOM822_MethodPreCheck},	/* setText */
	{SLIM_TKNAM_DOM822M_setValue, DOM822_Method_setValue, 2, DOM822_MethodPreCheck},	/* setValue */
	{SLIM_TKNAM_DOM822M_show, DOM822_Method_show, 0, DOM822_MethodPreCheck},	/* show */
	{SLIM_TKNAM_DOM822M_toString, DOM822_Method_toString, 0, DOM822_MethodPreCheck},	/* toString */
	{SLIM_TKNAM_DOM822M_update, DOM822_Method_update, 0, DOM822_MethodPreCheck},	/* update */
	{SLIM_TKNAM_DOM822M_valueOf, DOM822_Method_valueOf, 0, DOM822_MethodPreCheck},	/* valueOf */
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
