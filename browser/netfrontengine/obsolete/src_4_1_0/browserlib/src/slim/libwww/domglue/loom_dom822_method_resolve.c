/*
	loom_dom822_method_resolve.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom822bind.h>

#ifdef SLIM_CONFIG_USE_HBBTV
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
	SLIM_T("Download"),
	SLIM_T("DownloadCollection"),
	SLIM_T("Application"),
	SLIM_T("ApplicationPrivateData"),
	SLIM_T("KeySet"),
	SLIM_T("Keyset"),
	SLIM_T("Configuration"),
	SLIM_T("DiscInfo"),
	SLIM_T("DRMControlInformation"),
	SLIM_T("DRMControlInformationCollection"),
	SLIM_T("AVComponent"),
	SLIM_T("OipfObjectFactory"),
	SLIM_T("KeyEvent"),
};

SLIM_PRIVATE SLIM_ROM TDOMMethodProcInfo cSlim_DOM822Method_Proc[SLIM_TOKEN_DOM822M_TOKENS] =
{
	{SLIM_TKNAM_DOM822M_createApplication, DOM822_Method_createApplication, 2, DOM822_MethodPreCheck, DOM822__method__createApplication__ProcArray, sii_nil },	/* createApplication */
	{SLIM_TKNAM_DOM822M_createApplicationManagerObject, DOM822_Method_createApplicationManagerObject, 0, DOM822_MethodPreCheck, DOM822__method__createApplicationManagerObject__ProcArray, sii_nil },	/* createApplicationManagerObject */
	{SLIM_TKNAM_DOM822M_createCapabilitiesObject, DOM822_Method_createCapabilitiesObject, 0, DOM822_MethodPreCheck, DOM822__method__createCapabilitiesObject__ProcArray, sii_nil },	/* createCapabilitiesObject */
	{SLIM_TKNAM_DOM822M_createConfigurationObject, DOM822_Method_createConfigurationObject, 0, DOM822_MethodPreCheck, DOM822__method__createConfigurationObject__ProcArray, sii_nil },	/* createConfigurationObject */
	{SLIM_TKNAM_DOM822M_createDownloadManagerObject, DOM822_Method_createDownloadManagerObject, 0, DOM822_MethodPreCheck, DOM822__method__createDownloadManagerObject__ProcArray, sii_nil },	/* createDownloadManagerObject */
	{SLIM_TKNAM_DOM822M_createDownloadTriggerObject, DOM822_Method_createDownloadTriggerObject, 0, DOM822_MethodPreCheck, DOM822__method__createDownloadTriggerObject__ProcArray, sii_nil },	/* createDownloadTriggerObject */
	{SLIM_TKNAM_DOM822M_createDrmAgentObject, DOM822_Method_createDrmAgentObject, 0, DOM822_MethodPreCheck, DOM822__method__createDrmAgentObject__ProcArray, sii_nil },	/* createDrmAgentObject */
	{SLIM_TKNAM_DOM822M_createParentalControlManagerObject, DOM822_Method_createParentalControlManagerObject, 0, DOM822_MethodPreCheck, DOM822__method__createParentalControlManagerObject__ProcArray, sii_nil },	/* createParentalControlManagerObject */
	{SLIM_TKNAM_DOM822M_createVideoBroadcastObject, DOM822_Method_createVideoBroadcastObject, 0, DOM822_MethodPreCheck, DOM822__method__createVideoBroadcastObject__ProcArray, sii_nil },	/* createVideoBroadcastObject */
	{SLIM_TKNAM_DOM822M_createVideoMpegObject, DOM822_Method_createVideoMpegObject, 0, DOM822_MethodPreCheck, DOM822__method__createVideoMpegObject__ProcArray, sii_nil },	/* createVideoMpegObject */
	{SLIM_TKNAM_DOM822M_destroyApplication, DOM822_Method_destroyApplication, 0, DOM822_MethodPreCheck, DOM822__method__destroyApplication__ProcArray, sii_nil },	/* destroyApplication */
	{SLIM_TKNAM_DOM822M_getChannel, DOM822_Method_getChannel, 1, DOM822_MethodPreCheck, DOM822__method__getChannel__ProcArray, sii_nil },	/* getChannel */
	{SLIM_TKNAM_DOM822M_getChannelByTriplet, DOM822_Method_getChannelByTriplet, 3, DOM822_MethodPreCheck, DOM822__method__getChannelByTriplet__ProcArray, sii_nil },	/* getChannelByTriplet */
	{SLIM_TKNAM_DOM822M_getFreeMem, DOM822_Method_getFreeMem, 0, DOM822_MethodPreCheck, DOM822__method__getFreeMem__ProcArray, sii_nil },	/* getFreeMem */
	{SLIM_TKNAM_DOM822M_getParentalRatingScheme, DOM822_Method_getParentalRatingScheme, 1, DOM822_MethodPreCheck, DOM822__method__getParentalRatingScheme__ProcArray, sii_nil },	/* getParentalRatingScheme */
	{SLIM_TKNAM_DOM822M_getText, DOM822_Method_getText, 1, DOM822_MethodPreCheck, DOM822__method__getText__ProcArray, sii_nil },	/* getText */
	{SLIM_TKNAM_DOM822M_hide, DOM822_Method_hide, 0, DOM822_MethodPreCheck, DOM822__method__hide__ProcArray, sii_nil },	/* hide */
	{SLIM_TKNAM_DOM822M_iconUri, DOM822_Method_iconUri, 1, DOM822_MethodPreCheck, DOM822__method__iconUri__ProcArray, sii_nil },	/* iconUri */
	{SLIM_TKNAM_DOM822M_indexOf, DOM822_Method_indexOf, 1, DOM822_MethodPreCheck, DOM822__method__indexOf__ProcArray, sii_nil },	/* indexOf */
	{SLIM_TKNAM_DOM822M_isObjectSupported, DOM822_Method_isObjectSupported, 1, DOM822_MethodPreCheck, DOM822__method__isObjectSupported__ProcArray, sii_nil },	/* isObjectSupported */
	{SLIM_TKNAM_DOM822M_item, DOM822_Method_item, 1, DOM822_MethodPreCheck, DOM822__method__item__ProcArray, sii_nil },	/* item */
	{SLIM_TKNAM_DOM822M_setText, DOM822_Method_setText, 2, DOM822_MethodPreCheck, DOM822__method__setText__ProcArray, sii_nil },	/* setText */
	{SLIM_TKNAM_DOM822M_setValue, DOM822_Method_setValue, 2, DOM822_MethodPreCheck, DOM822__method__setValue__ProcArray, sii_nil },	/* setValue */
	{SLIM_TKNAM_DOM822M_show, DOM822_Method_show, 0, DOM822_MethodPreCheck, DOM822__method__show__ProcArray, sii_nil },	/* show */
	{SLIM_TKNAM_DOM822M_toString, DOM822_Method_toString, 0, DOM822_MethodPreCheck, DOM822__method__toString__ProcArray, sii_nil },	/* toString */
	{SLIM_TKNAM_DOM822M_valueOf, DOM822_Method_valueOf, 0, DOM822_MethodPreCheck, DOM822__method__valueOf__ProcArray, sii_nil },	/* valueOf */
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
#endif /* SLIM_CONFIG_USE_HBBTV */

