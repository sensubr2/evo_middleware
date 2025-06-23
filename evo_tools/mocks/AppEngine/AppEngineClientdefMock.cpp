/*
 * Mock Definitions for clientdef.h
 *
 * This file provides the mock function definitions for all public (non-static) functions
 * declared in clientdef.h, delegating to the AppEngine_clientdefMock singleton instance.
 * Follows the style and conventions of periodicreboot.cpp.
 */

#include "clientdefMock.h"

template<>
AppEngine_clientdefMock& GetInstance<AppEngine_clientdefMock>() {
    static AppEngine_clientdefMock instance;
    return instance;
}

extern "C" {

// Mock function definitions for clientdef.h (excerpt: lines 60-450)
ULONG CLIENT_NumServicesWithEitSch(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_NumServicesWithEitSch());
}

USHORT CLIENT_BouquetBaseValue(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_BouquetBaseValue());
}

USHORT CLIENT_BouquetOffset(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_BouquetOffset());
}

USHORT CLIENT_SubBouquetOffset(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_SubBouquetOffset());
}

ULONG CLIENT_GetBroadcasterNetworkTuneDuration(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetBroadcasterNetworkTuneDuration());
}

USHORT CLIENT_NumConstantEntryPoints(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_NumConstantEntryPoints());
}

BOOLEAN CLIENT_IsAutoScanEnabledonUserEntryPoint(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsAutoScanEnabledonUserEntryPoint());
}

LONG CLIENT_ParentalRatingOverrideTimeout(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_ParentalRatingOverrideTimeout());
}

ULONG CLIENT_BlockedChannelOverrideTimeout(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_BlockedChannelOverrideTimeout());
}

FONT* CLIENT_ClientSubtitleFont(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_ClientSubtitleFont());
}

SUBTITLE_FONTS* CLIENT_GetSubtitleFontList(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSubtitleFontList());
}

USHORT CLIENT_GetSubtitleFontCount(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSubtitleFontCount());
}

TELETEXT_TRIPLET_DETAILS* CLIENT_GetTeletextTripletList(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTeletextTripletList());
}

USHORT CLIENT_GetTeletextTripletsCount(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTeletextTripletsCount());
}

LONG CLIENT_GetDefaultAverageBitRate(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultAverageBitRate());
}

USHORT CLIENT_GetCaHoleSkipLength(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCaHoleSkipLength());
}

LONG CLIENT_GetRBAllowedServiceTypes(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetRBAllowedServiceTypes());
}

USHORT CLIENT_GetLedDisplayTimeout(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLedDisplayTimeout());
}

USHORT CLIENT_GetNumCASubscriberAccounts(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNumCASubscriberAccounts());
}

STATUS Client_GetNvramResetItems(NVRAM_RESET_SETTINGS *pstreset_settings)
{
    return (GetInstance<AppEngine_clientdefMock>().Client_GetNvramResetItems(pstreset_settings));
}

STATUS CLIENT_GetLedPreferrenceBasedonServiceType(ENG_SVC_INDICATOR_TYPE **source_array, UBYTE *no_of_sources)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLedPreferrenceBasedonServiceType(source_array, no_of_sources));
}

STATUS CLIENT_GetModemConfigParam(MODEM_PARAMS* modem_paramm)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetModemConfigParam(modem_paramm));
}

STATUS CLIENT_GetBmailLEDExcludeDestinationList(LONG** destination_list, USHORT* size)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetBmailLEDExcludeDestinationList(destination_list, size));
}

BOOLEAN CLIENT_IsLEDControlInInteractiveRequired(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsLEDControlInInteractiveRequired());
}

BOOLEAN CLIENT_LightBmailLEDForUrgentMailsOnly(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_LightBmailLEDForUrgentMailsOnly());
}

ULONG CLIENT_GetNVRAMResetMask(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNVRAMResetMask());
}

STATUS CLIENT_GetIgnoreCardMsgStatus(IGNORE_CARD_MESSAGES_CONFIG *card_config)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetIgnoreCardMsgStatus(card_config));
}

BOOLEAN CLIENT_GetIVGEnableStatus(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetIVGEnableStatus());
}

BOOLEAN CLIENT_EnableBouquetfromApplication(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnableBouquetfromApplication());
}

STATUS CLIENT_GetHomeNetworkInfoIndex(USHORT **client_index, USHORT *num_of_home_nw)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetHomeNetworkInfoIndex(client_index, num_of_home_nw));
}

BOOLEAN CLIENT_EnableNonStdTablePID(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnableNonStdTablePID());
}

USHORT CLIENT_GetMaxTablePidInfo(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMaxTablePidInfo());
}

STATUS CLIENT_GetTablePidData(USHORT client_index, TABLE_TYPE_PID* table_typepid)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTablePidData(client_index, table_typepid));
}

BOOLEAN CLIENT_EnableChannelStackingLNBFSupport(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnableChannelStackingLNBFSupport());
}

USHORT CLIENT_GetMaxSATCRUserBands(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMaxSATCRUserBands());
}

STATUS CLIENT_GetCAMessagePriorityTable(APP_CA_MSG_PRIORITY_AND_TEXT* engine_table_ptr, USHORT* size)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCAMessagePriorityTable(engine_table_ptr, size));
}

USHORT CLIENT_GetInvalidIntteractiveCarouselPID(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetInvalidIntteractiveCarouselPID());
}

SAT_GENERIC_TUNING_MODE CLIENT_GetSatelliteTuningMode(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSatelliteTuningMode());
}

STATUS CLIENT_GetSATCRUserBandFrequencies(USHORT *user_frequncies)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSATCRUserBandFrequencies(user_frequncies));
}

BOOLEAN CLIENT_IsDefaultSiLanguagePrefEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsDefaultSiLanguagePrefEnabled());
}

BOOLEAN CLIENT_IncreaseSubGenreRange(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IncreaseSubGenreRange());
}

STATUS CLIENT_GetDefaultResolutionListSize(USHORT *list_size)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultResolutionListSize(list_size));
}

STATUS CLIENT_GetDefaultResolutionList(UBYTE *client_supported_resolution)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultResolutionList(client_supported_resolution));
}

STATUS CLIENT_SupportedListHDMI(UBYTE *flag)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_SupportedListHDMI(flag));
}

USHORT CLIENT_GetITVTransitoinKeyBufferSize(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetITVTransitoinKeyBufferSize());
}

ULONG CLIENT_DefaultFastZapTimeDuration(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_DefaultFastZapTimeDuration());
}

ULONG CLIENT_DefaultFastZapTimerDelay(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_DefaultFastZapTimerDelay());
}

USHORT CLIENT_GetTimeoutSignalLockNotification(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTimeoutSignalLockNotification());
}

USHORT CLIENT_GetAdditionalTimeoutSignalLockNotification(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAdditionalTimeoutSignalLockNotification());
}

STATUS CLIENT_GetTimeoutSignalLockNotificationByTunerType(FRONTEND_TYPE tuner_type, FRONTEND_SUB_TYPE tuner_sub_type, USHORT *timeout)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTimeoutSignalLockNotificationByTunerType(tuner_type, tuner_sub_type, timeout));
}

BOOLEAN CLIENT_ImageRunningFromRAM(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_ImageRunningFromRAM());
}

void CLIENT_IsIAppLegacyKeyHandlingEnabled(BOOLEAN *is_enabled)
{
    GetInstance<AppEngine_clientdefMock>().CLIENT_IsIAppLegacyKeyHandlingEnabled(is_enabled);
}

void CLIENT_IsIAppLegacyKeyReleaseRequired(BOOLEAN *is_key_release_req)
{
    GetInstance<AppEngine_clientdefMock>().CLIENT_IsIAppLegacyKeyReleaseRequired(is_key_release_req);
}

STATUS CLIENT_SetKeyRepeatPeriod(UBYTE *hold_time, UBYTE *repeat_period)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_SetKeyRepeatPeriod(hold_time, repeat_period));
}

STATUS CLIENT_ConfigureProxyserver(PROXY_SERVER *proxy_settings)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_ConfigureProxyserver(proxy_settings));
}

UBYTE CLIENT_GetRatingForForcedCAPIN(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetRatingForForcedCAPIN());
}

BOOLEAN CLIENT_EnableCountryCodeMapper(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnableCountryCodeMapper());
}

STATUS CLIENT_GetWifiRegulatoryDomain(COUNTRY_CODE *dvb_country_code, UBYTE *wifi_domain)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetWifiRegulatoryDomain(dvb_country_code, wifi_domain));
}

STATUS CLIENT_GetDefaultCountryCodeForWifiRegulatoryDomain(COUNTRY_CODE *dvb_country_code)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultCountryCodeForWifiRegulatoryDomain(dvb_country_code));
}

USHORT CLIENT_GetMaxContryCodeList(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMaxContryCodeList());
}

UBYTE CLIENT_GetHomeNetworkIndex(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetHomeNetworkIndex());
}

UBYTE* CLIENT_GetClientCurrencyTable(USHORT currency_id, ULONG* size)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetClientCurrencyTable(currency_id, size));
}

void CLIENT_GetSNTPServerConfig(void** sntp_config)
{
    GetInstance<AppEngine_clientdefMock>().CLIENT_GetSNTPServerConfig(sntp_config);
}

STATUS CLIENT_GetOCTConfigParam(OOB_CONFIG_PARAM* oob_config_param)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetOCTConfigParam(oob_config_param));
}

BOOLEAN CLIENT_OverrideTimeOffsetFromTOT(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_OverrideTimeOffsetFromTOT());
}

BOOLEAN CLIENT_IgnoreViewingProblemOnValidCW(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IgnoreViewingProblemOnValidCW());
}

BOOLEAN CLIENT_IsHomeNwServiceNotAllowedInAutoScan(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsHomeNwServiceNotAllowedInAutoScan());
}

int CLIENT_GetCableVODvendorType(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCableVODvendorType());
}

ULONG CLIENT_GetRCULowBatteryBannerRepeatTimeInSec(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetRCULowBatteryBannerRepeatTimeInSec());
}

ULONG CLIENT_GetMinRCULowBatteryEventCount(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinRCULowBatteryEventCount());
}

BOOLEAN CLIENT_IsRcuLowBatteryNotificationNeededOnStandbyOut(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsRcuLowBatteryNotificationNeededOnStandbyOut());
}

USHORT CLIENT_DefaultOriginalNetworkID(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_DefaultOriginalNetworkID());
}

BOOLEAN CLIENT_IsLastViewedChannelStoredInNVRAM(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsLastViewedChannelStoredInNVRAM());
}

BOOLEAN CLIENT_IsLEDDecimalPointEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsLEDDecimalPointEnabled());
}

ULONG CLIENT_GetMinRCUFullBatteryIRKeyCount(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinRCUFullBatteryIRKeyCount());
}

UBYTE CLIENT_GetMinRCUBatteryPercenatge(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinRCUBatteryPercenatge());
}

BOOLEAN CLIENT_GetAutoOverridePinAfterSetup(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAutoOverridePinAfterSetup());
}

USHORT CLIENT_GetTimeoutValueForHDDFailureNotification(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTimeoutValueForHDDFailureNotification());
}

BOOLEAN CLIENT_GetBmailRawDataEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetBmailRawDataEnabled());
}

BOOLEAN CLIENT_EnableBlockOnPlayback(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnableBlockOnPlayback());
}

STATUS CLIENT_GetNITSignatureInfo(USHORT *num_of_signature, NIT_PASSPHRASE *nit_signature_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNITSignatureInfo(num_of_signature, nit_signature_info));
}

STATUS CLIENT_GetFingerprintClutColorDepth(UBYTE *fp_clut_color_depth)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetFingerprintClutColorDepth(fp_clut_color_depth));
}

STATUS CLIENT_GetFingerprintClutColors(OSDYUVCOLOUR *overt_fp_clut, UBYTE fp_clut_color_depth)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetFingerprintClutColors(overt_fp_clut, fp_clut_color_depth));
}

USHORT CLIENT_GetMaxAdvanceSearchResults(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMaxAdvanceSearchResults());
}

USHORT CLIENT_GetNumOfDaysForAdvanceSearch(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNumOfDaysForAdvanceSearch());
}

USHORT CLIENT_GetAdvanceSearchSchemaType(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAdvanceSearchSchemaType());
}

USHORT CLIENT_AdvanceSearchNumResultsPerPage(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_AdvanceSearchNumResultsPerPage());
}

STATUS CLIENT_GetDecimalBufferMap(SHORT *decimal_buffer_map)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDecimalBufferMap(decimal_buffer_map));
}

BOOLEAN CLIENT_IsLEDEPGControlEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsLEDEPGControlEnabled());
}

BOOLEAN CLIENT_HddDegradedModeSupported(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_HddDegradedModeSupported());
}

STATUS CLIENT_GetUserMonitoringSettings(USHORT* timerDuration, USHORT* nvramUpdateInterval)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetUserMonitoringSettings(timerDuration, nvramUpdateInterval));
}

#ifdef FEATURE_CONTEXT_SUPPORT
void CLIENT_GetSecondaryVideoOsdGapFill(SECONDARY_VIDEO_OSD_GAP_FILL *gap_fill)
{
    GetInstance<AppEngine_clientdefMock>().CLIENT_GetSecondaryVideoOsdGapFill(gap_fill);
}
#endif

STATUS CLIENT_GetSIMonitoringSettings(SIMONITORING_CONFIG_PARAMS *settings)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSIMonitoringSettings(settings));
}

BOOLEAN CLIENT_EnableTransponderlistUpdate(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnableTransponderlistUpdate());
}

BOOLEAN CLIENT_IsSIMonitoringEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsSIMonitoringEnabled());
}

BOOLEAN CLIENT_IsRBAllowedOnNonRecordableService(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsRBAllowedOnNonRecordableService());
}

STATUS CLIENT_IsHEVCServiceAllowed(BOOLEAN *hevc4kAllowed, BOOLEAN *hevcHDAllowed)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsHEVCServiceAllowed(hevc4kAllowed, hevcHDAllowed));
}

STATUS CLIENT_GetAppFDRName(UBYTE *app_fdr)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAppFDRName(app_fdr));
}

USHORT CLIENT_GetInvalidPseudoChannelNumber(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetInvalidPseudoChannelNumber());
}

ULONG CLIENT_GetTSBufferHighThreshold(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTSBufferHighThreshold());
}

ULONG CLIENT_GetTSBufferLowThreshold(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTSBufferLowThreshold());
}

BOOLEAN CLIENT_IsSingleSILanguageSupported(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsSingleSILanguageSupported());
}

USHORT CLIENT_GetRBCleanupStartTime(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetRBCleanupStartTime());
}

USHORT CLIENT_GetThermalShutdownDelay(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetThermalShutdownDelay());
}

UBYTE CLIENT_GetDefaultServListMode(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultServListMode());
}

UBYTE* CLIENT_GetResidentThemeCatalogURL(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetResidentThemeCatalogURL());
}

STATUS CLIENT_GetDefaultAppUrl(UBYTE *app_fdr)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultAppUrl(app_fdr));
}

STATUS CLIENT_GetBootUpOSDResolution(USHORT *display_resolution)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetBootUpOSDResolution(display_resolution));
}

STATUS CLIENT_GetCmafTestAutomationServerAddress(UBYTE *cmafTestAutomationServerAddress)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCmafTestAutomationServerAddress(cmafTestAutomationServerAddress));
}

BOOLEAN CLIENT_IsSecureVideoPipelineEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsSecureVideoPipelineEnabled());
}

ULONG CLIENT_GetMinPlayDuration(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinPlayDuration());
}

ULONG CLIENT_GetMinPlayFutureDuration(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinPlayFutureDuration());
}

ULONG CLIENT_GetMinPlayDownloadDuration(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinPlayDownloadDuration());
}

BOOLEAN CLIENT_EnableParentalOnPlayback(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnableParentalOnPlayback());
}

BOOLEAN CLIENT_ClearViewingProblemOnPurchaseStatus(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_ClearViewingProblemOnPurchaseStatus());
}

STATUS CLIENT_GetSatelliteName(DELIVERY_DESC tuning_data, UBYTE* satellite_name)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSatelliteName(tuning_data, satellite_name));
}

UBYTE CLIENT_GetAudioStepCount(BOOLEAN* is_step_count_defined)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAudioStepCount(is_step_count_defined));
}

BOOLEAN CLIENT_IsUserConfirmedSoftwareDownloadEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsUserConfirmedSoftwareDownloadEnabled());
}

BOOLEAN CLIENT_EnableOnDemandRequests(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnableOnDemandRequests());
}

STATUS CLIENT_GetGridRequestMode(UBYTE *flag)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetGridRequestMode(flag));
}

STATUS CLIENT_GetDefaultSATCRUserbandFrequencyToTunerMap(UBYTE *tuner_map)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultSATCRUserbandFrequencyToTunerMap(tuner_map));
}

USHORT CLIENT_GetDefaultCardBouquetID(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultCardBouquetID());
}

USHORT CLIENT_GetDefaultBroadcasterBouquetID(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultBroadcasterBouquetID());
}

BOOLEAN CLIENT_IsParentalRatingNotHandledByCA(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsParentalRatingNotHandledByCA());
}

BOOLEAN CLIENT_IsParentalCheckingReqdInEventChange(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsParentalCheckingReqdInEventChange());
}

BOOLEAN CLIENT_IsAVShownOnEITPFTimeOutForSIParentalHandler(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsAVShownOnEITPFTimeOutForSIParentalHandler());
}

ULONG CLIENT_DefaultEITPFTimeOutForSIParentalHandler(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_DefaultEITPFTimeOutForSIParentalHandler());
}

USHORT CLIENT_GetHDMIEServiceAuthorizedBitPos(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetHDMIEServiceAuthorizedBitPos());
}

STATUS CLIENT_GetHDCPCopyProtectionBitPos(UBYTE *card_hdcp_copy_area)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetHDCPCopyProtectionBitPos(card_hdcp_copy_area));
}

STATUS CLIENT_GetCGMSAValueToControlCompositeOutput(UBYTE *cgmsa_value)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCGMSAValueToControlCompositeOutput(cgmsa_value));
}

STATUS CLIENT_GetNumOfAlternateLanguageCodes(UBYTE *no_of_lang_codes)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNumOfAlternateLanguageCodes(no_of_lang_codes));
}

STATUS CLIENT_GetAlternateLanguageCodes(ALTERNATE_LANG_CODES *alternate_lang_codes)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAlternateLanguageCodes(alternate_lang_codes));
}

STATUS CLIENT_GetLinkageDescriptorInfo(TABLE_TYPE *table_type, LINKAGE_REF *linkage_ref)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLinkageDescriptorInfo(table_type, linkage_ref));
}

STATUS CLIENT_GetHouseKeepingConfiguration(USHORT subtask_index, HOUSE_KEEPING_ACTIVITY_SET *activity_set)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetHouseKeepingConfiguration(subtask_index, activity_set));
}

BOOLEAN CLIENT_IsHDDSpinDownReqdWhileHousekeeping(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsHDDSpinDownReqdWhileHousekeeping());
}

UBYTE CLIENT_GetNumOfHouseKeepingActivitySets(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNumOfHouseKeepingActivitySets());
}

BOOLEAN CLIENT_GetParentalRatingEventCacheEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetParentalRatingEventCacheEnabled());
}

BOOLEAN CLIENT_IsSecondaryPinUsedForBlockedChannels(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsSecondaryPinUsedForBlockedChannels());
}

UBYTE CLIENT_GetMaxParentalRatingValue(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMaxParentalRatingValue());
}

ULONG CLIENT_GetThresholdTimeInStandbyToStartActivity(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetThresholdTimeInStandbyToStartActivity());
}

ULONG CLIENT_GetNITNotificationTimeout(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNITNotificationTimeout());
}

ULONG CLIENT_GetPassiveStandbyWindow(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPassiveStandbyWindow());
}

ULONG CLIENT_GetMaxPassiveStandbyDuration(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMaxPassiveStandbyDuration());
}

ULONG CLIENT_GetDefaultPassiveStandbyDuration(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultPassiveStandbyDuration());
}

ULONG CLIENT_GetSTBWakeUpGuardDuration(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSTBWakeUpGuardDuration());
}

BOOLEAN CLIENT_ConsiderReminderInStandby(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_ConsiderReminderInStandby());
}

USHORT CLIENT_GetSoftwareDownloadDuration(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSoftwareDownloadDuration());
}

UBYTE CLIENT_GetXTVCapabilityMask(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetXTVCapabilityMask());
}

USHORT CLIENT_NumEnhancedKey(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_NumEnhancedKey());
}

STATUS CLIENT_getEnhancedKeyInfo(USHORT key_table_index, ULONG *key_code, ULONG *key_type)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_getEnhancedKeyInfo(key_table_index, key_code, key_type));
}

ULONG CLIENT_GetLongKeyDuration(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLongKeyDuration());
}

ULONG CLIENT_GetRepeatKeyLatency(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetRepeatKeyLatency());
}

ULONG CLIENT_GetRepeatKeyDuration(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetRepeatKeyDuration());
}

STATUS CLIENT_GetServicePreferredComponents(SERVICE_TYPE svc_type, APP_CA_SERVICE_PREFERRED_COMPONENTS *svc_preferred_comp)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetServicePreferredComponents(svc_type, svc_preferred_comp));
}

STATUS CLIENT_GetTimeOutForCaCallbackTrigger(ULONG* time_out_value)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTimeOutForCaCallbackTrigger(time_out_value));
}

STATUS CLIENT_GetNetworkSearchInfoCount(NETWORK_TYPE nw_type, USHORT* nw_info_count)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNetworkSearchInfoCount(nw_type, nw_info_count));
}

STATUS CLIENT_GetNetworkSearchInfo(NETWORK_TYPE nw_type, USHORT nw_index, NETWORK_INFO* nw_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNetworkSearchInfo(nw_type, nw_index, nw_info));
}

ULONG CLIENT_GetResolutionsToAcquire(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetResolutionsToAcquire());
}

STATUS CLIENT_GetWhiteListedDeviceList(void** device_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetWhiteListedDeviceList(device_info));
}

STATUS CLIENT_GetSupportedSATCRDeviceIds(ULONG *satcr_devices_id_buff)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSupportedSATCRDeviceIds(satcr_devices_id_buff));
}

BOOLEAN CLIENT_IsWhiteListUpdateEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsWhiteListUpdateEnabled());
}

USHORT CLIENT_GetMinStorageDeviceCapacity(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinStorageDeviceCapacity());
}

USHORT CLIENT_GetMaxStorageDeviceCapacity(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMaxStorageDeviceCapacity());
}

LNB_CONFIG_EX* CLIENT_GetLnbListinfo(USHORT *LnbListSize)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLnbListinfo(LnbListSize));
}

BOOLEAN CLIENT_IsGreenListCheckRequired(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsGreenListCheckRequired());
}

USHORT CLIENT_GetMinReadThroughput(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinReadThroughput());
}

USHORT CLIENT_GetMinWriteThroughput(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinWriteThroughput());
}

USHORT CLIENT_GetEitPFEventStartTimeTolerance(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetEitPFEventStartTimeTolerance());
}

BOOLEAN CLIENT_IsAVBlockedOnViewingProblem(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsAVBlockedOnViewingProblem());
}

BOOLEAN CLIENT_IsAVBlockedOnOPPVLowBalExpiry(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsAVBlockedOnOPPVLowBalExpiry());
}

ULONG CLIENT_GetServiceTypeForPFEventFiltering(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetServiceTypeForPFEventFiltering());
}

UBYTE CLIENT_GetVODServiceGroupIDMask(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetVODServiceGroupIDMask());
}

UBYTE CLIENT_GetVODLinkageServiceType(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetVODLinkageServiceType());
}

STATUS CLIENT_GetOverlayApplicationData(void *overlay_properties, BOOLEAN is_sd_screen)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetOverlayApplicationData(overlay_properties, is_sd_screen));
}

BOOLEAN CLIENT_IsRBDisabledOnStoredServices(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsRBDisabledOnStoredServices());
}

BOOLEAN CLIENT_IsSIParentalRatingEnabledForFTAService(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsSIParentalRatingEnabledForFTAService());
}

STATUS CLIENT_GetStartFavouriteChannelNumber(USHORT *fav_start_chan_num)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetStartFavouriteChannelNumber(fav_start_chan_num));
}

BOOLEAN CLIENT_IsDVBTableSigningEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsDVBTableSigningEnabled());
}

STATUS CLIENT_GetNITPassphrase(UBYTE *num_of_signature, NIT_PASSPHRASE *nit_signature_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNITPassphrase(num_of_signature, nit_signature_info));
}

STATUS CLIENT_GetBATPassphrase(UBYTE *num_of_signature, BAT_PASSPHRASE *bat_signature_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetBATPassphrase(num_of_signature, bat_signature_info));
}

STATUS CLIENT_GetPassphraseCardRegionBlockIndex(UBYTE *region_block_index)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPassphraseCardRegionBlockIndex(region_block_index));
}

BOOLEAN CLIENT_IsVODServiceTSIDAvailabeFromSRM(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsVODServiceTSIDAvailabeFromSRM());
}

BOOLEAN CLIENT_PerformSGDAfterManualTune(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_PerformSGDAfterManualTune());
}

BOOLEAN CLIENT_IsOverlayAppUseOffScreenCanvas(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsOverlayAppUseOffScreenCanvas());
}

STATUS CLIENT_GetClassificationKey(char *classification_key)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetClassificationKey(classification_key));
}

STATUS CLIENT_GetPosterClassificationKey(char *poster_classification_key)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPosterClassificationKey(poster_classification_key));
}

STATUS CLIENT_GetCatalogIDPosition(UBYTE *catalogue_id_position)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCatalogIDPosition(catalogue_id_position));
}

STATUS CLIENT_GetServiceScanExcludeNetworkID(USHORT *num_of_item, USHORT **scan_exclude_network_id)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetServiceScanExcludeNetworkID(num_of_item, scan_exclude_network_id));
}

BOOLEAN CLIENT_EnableProximityEnforcement(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnableProximityEnforcement());
}

BOOLEAN CLIENT_IsKeepDisplayFormatInPIGWindow(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsKeepDisplayFormatInPIGWindow());
}

BOOLEAN CLIENT_IsFastChannelZapInInteractiveEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsFastChannelZapInInteractiveEnabled());
}

BOOLEAN CLIENT_AutoUpdateDefaultEntryPointIndex(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_AutoUpdateDefaultEntryPointIndex());
}

STATUS CLIENT_GetTimeoutForVolumeLevelPersistence(USHORT *timeout)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTimeoutForVolumeLevelPersistence(timeout));
}

STATUS CLIENT_GetConstrainImageSizePort(UBYTE* no_of_ports, CONSTRAIN_IMAGE_SIZE_PORT** constrain_size)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetConstrainImageSizePort(no_of_ports, constrain_size));
}

STATUS CLIENT_GetSupportedTrickmodeSpeed(USHORT content_type, UBYTE *num_supported_speed, LONG **supported_speed_list)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSupportedTrickmodeSpeed(content_type, num_supported_speed, supported_speed_list));
}

ULONG CLIENT_GetPsuedoPFSchedulingMode(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPsuedoPFSchedulingMode());
}

STATUS CLIENT_GetSystemStateBasedFrontendTunerInfo(USHORT *total_frontend_tuners, SYSTEMSTATE_FRONTEND_TUNERS_INFO **frontend_tuners_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSystemStateBasedFrontendTunerInfo(total_frontend_tuners, frontend_tuners_info));
}

STATUS CLIENT_GetMaxSimultaneousRecordingsSupported(USHORT *max_recordings)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMaxSimultaneousRecordingsSupported(max_recordings));
}

STATUS CLIENT_GetSelfDLNAConfiguration(ENG_DLNA_STB_SELF_CONFIGURATION *dlna_self_config)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSelfDLNAConfiguration(dlna_self_config));
}

STATUS CLIENT_GetDLNADevDiscoverySettings(ENG_DLNA_CLIENT_SETTINGS *dlna_client_settings)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDLNADevDiscoverySettings(dlna_client_settings));
}

ULONG CLIENT_GetTableMaskForServiceListUpdation(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTableMaskForServiceListUpdation());
}

STATUS CLIENT_GetTimeOutForCaCallbackTrigger(ULONG* time_out_value)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTimeOutForCaCallbackTrigger(time_out_value));
}

STATUS CLIENT_GetNetworkSearchInfoCount(NETWORK_TYPE nw_type, USHORT* nw_info_count)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNetworkSearchInfoCount(nw_type, nw_info_count));
}

STATUS CLIENT_GetNetworkSearchInfo(NETWORK_TYPE nw_type, USHORT nw_index, NETWORK_INFO* nw_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNetworkSearchInfo(nw_type, nw_index, nw_info));
}

ULONG CLIENT_GetResolutionsToAcquire(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetResolutionsToAcquire());
}

STATUS CLIENT_GetWhiteListedDeviceList(void** device_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetWhiteListedDeviceList(device_info));
}

STATUS CLIENT_GetSupportedSATCRDeviceIds(ULONG *satcr_devices_id_buff)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSupportedSATCRDeviceIds(satcr_devices_id_buff));
}

BOOLEAN CLIENT_IsWhiteListUpdateEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsWhiteListUpdateEnabled());
}

USHORT CLIENT_GetMinStorageDeviceCapacity(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinStorageDeviceCapacity());
}

USHORT CLIENT_GetMaxStorageDeviceCapacity(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMaxStorageDeviceCapacity());
}

LNB_CONFIG_EX* CLIENT_GetLnbListinfo(USHORT *LnbListSize)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLnbListinfo(LnbListSize));
}

BOOLEAN CLIENT_IsGreenListCheckRequired(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsGreenListCheckRequired());
}

USHORT CLIENT_GetMinReadThroughput(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinReadThroughput());
}

USHORT CLIENT_GetMinWriteThroughput(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinWriteThroughput());
}

USHORT CLIENT_GetEitPFEventStartTimeTolerance(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetEitPFEventStartTimeTolerance());
}

BOOLEAN CLIENT_IsAVBlockedOnViewingProblem(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsAVBlockedOnViewingProblem());
}

BOOLEAN CLIENT_IsAVBlockedOnOPPVLowBalExpiry(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsAVBlockedOnOPPVLowBalExpiry());
}

ULONG CLIENT_GetServiceTypeForPFEventFiltering(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetServiceTypeForPFEventFiltering());
}

UBYTE CLIENT_GetVODServiceGroupIDMask(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetVODServiceGroupIDMask());
}

UBYTE CLIENT_GetVODLinkageServiceType(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetVODLinkageServiceType());
}

STATUS CLIENT_GetOverlayApplicationData(void *overlay_properties, BOOLEAN is_sd_screen)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetOverlayApplicationData(overlay_properties, is_sd_screen));
}

BOOLEAN CLIENT_IsRBDisabledOnStoredServices(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsRBDisabledOnStoredServices());
}

BOOLEAN CLIENT_IsSIParentalRatingEnabledForFTAService(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsSIParentalRatingEnabledForFTAService());
}

STATUS CLIENT_GetStartFavouriteChannelNumber(USHORT *fav_start_chan_num)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetStartFavouriteChannelNumber(fav_start_chan_num));
}

BOOLEAN CLIENT_IsDVBTableSigningEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsDVBTableSigningEnabled());
}

STATUS CLIENT_GetNITPassphrase(UBYTE *num_of_signature, NIT_PASSPHRASE *nit_signature_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNITPassphrase(num_of_signature, nit_signature_info));
}

STATUS CLIENT_GetBATPassphrase(UBYTE *num_of_signature, BAT_PASSPHRASE *bat_signature_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetBATPassphrase(num_of_signature, bat_signature_info));
}

STATUS CLIENT_GetPassphraseCardRegionBlockIndex(UBYTE *region_block_index)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPassphraseCardRegionBlockIndex(region_block_index));
}

BOOLEAN CLIENT_IsVODServiceTSIDAvailabeFromSRM(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsVODServiceTSIDAvailabeFromSRM());
}

BOOLEAN CLIENT_PerformSGDAfterManualTune(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_PerformSGDAfterManualTune());
}

BOOLEAN CLIENT_IsOverlayAppUseOffScreenCanvas(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsOverlayAppUseOffScreenCanvas());
}

STATUS CLIENT_GetClassificationKey(char *classification_key)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetClassificationKey(classification_key));
}

STATUS CLIENT_GetPosterClassificationKey(char *poster_classification_key)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPosterClassificationKey(poster_classification_key));
}

STATUS CLIENT_GetCatalogIDPosition(UBYTE *catalogue_id_position)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCatalogIDPosition(catalogue_id_position));
}

STATUS CLIENT_GetServiceScanExcludeNetworkID(USHORT *num_of_item, USHORT **scan_exclude_network_id)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetServiceScanExcludeNetworkID(num_of_item, scan_exclude_network_id));
}

BOOLEAN CLIENT_EnableProximityEnforcement(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnableProximityEnforcement());
}

BOOLEAN CLIENT_IsKeepDisplayFormatInPIGWindow(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsKeepDisplayFormatInPIGWindow());
}

BOOLEAN CLIENT_IsFastChannelZapInInteractiveEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsFastChannelZapInInteractiveEnabled());
}

BOOLEAN CLIENT_AutoUpdateDefaultEntryPointIndex(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_AutoUpdateDefaultEntryPointIndex());
}

STATUS CLIENT_GetTimeoutForVolumeLevelPersistence(USHORT *timeout)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTimeoutForVolumeLevelPersistence(timeout));
}

STATUS CLIENT_GetConstrainImageSizePort(UBYTE* no_of_ports, CONSTRAIN_IMAGE_SIZE_PORT** constrain_size)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetConstrainImageSizePort(no_of_ports, constrain_size));
}

STATUS CLIENT_GetSupportedTrickmodeSpeed(USHORT content_type, UBYTE *num_supported_speed, LONG **supported_speed_list)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSupportedTrickmodeSpeed(content_type, num_supported_speed, supported_speed_list));
}

ULONG CLIENT_GetPsuedoPFSchedulingMode(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPsuedoPFSchedulingMode());
}

STATUS CLIENT_GetSystemStateBasedFrontendTunerInfo(USHORT *total_frontend_tuners, SYSTEMSTATE_FRONTEND_TUNERS_INFO **frontend_tuners_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSystemStateBasedFrontendTunerInfo(total_frontend_tuners, frontend_tuners_info));
}

STATUS CLIENT_GetMaxSimultaneousRecordingsSupported(USHORT *max_recordings)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMaxSimultaneousRecordingsSupported(max_recordings));
}

STATUS CLIENT_GetSelfDLNAConfiguration(ENG_DLNA_STB_SELF_CONFIGURATION *dlna_self_config)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSelfDLNAConfiguration(dlna_self_config));
}

STATUS CLIENT_GetDLNADevDiscoverySettings(ENG_DLNA_CLIENT_SETTINGS *dlna_client_settings)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDLNADevDiscoverySettings(dlna_client_settings));
}

ULONG CLIENT_GetTableMaskForServiceListUpdation(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTableMaskForServiceListUpdation());
}

void CLIENT_GetNearestDCASearchInfo(NEAREST_DCA_SEARCH_INFO *nearest_dca_search_info)
{
    GetInstance<AppEngine_clientdefMock>().CLIENT_GetNearestDCASearchInfo(nearest_dca_search_info);
}

BOOLEAN CLIENT_IsNonCertifiedDeviceAllowedForPVR(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsNonCertifiedDeviceAllowedForPVR());
}

USHORT CLIENT_GetBootUpAdIframeZoneID(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetBootUpAdIframeZoneID());
}

USHORT CLIENT_GetBootUpAdVideoZoneID(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetBootUpAdVideoZoneID());
}

USHORT CLIENT_GetAutoGeneratedPinAlgorithmId(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAutoGeneratedPinAlgorithmId());
}

STATUS CLIENT_GetAdAppInfo(EPGE_ADS_APP_INFO *app_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAdAppInfo(app_info));
}

UBYTE CLIENT_GetVODServiceGroupIDMaskType(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetVODServiceGroupIDMaskType());
}

ULONG CLIENT_GetVODServiceGroupIDMaskValue(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetVODServiceGroupIDMaskValue());
}

BOOLEAN CLIENT_OverrideCAClearModeOnTrailerPlayback(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_OverrideCAClearModeOnTrailerPlayback());
}

STATUS CLIENT_GetStorageDevCapacityForPVR(USHORT bus_type, STORAGE_DEVICE_CAPACITY device_capacity, PVR_FUNCTIONALITY_TYPE functionality, USHORT *capacity)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetStorageDevCapacityForPVR(bus_type, device_capacity, functionality, capacity));
}

void CLIENT_GetDefaultSearchSourceOrdering(ULONG **source_array, UBYTE *no_of_sources)
{
    GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultSearchSourceOrdering(source_array, no_of_sources);
}

BOOLEAN CLIENT_IsBlackScreenOnFastZapSupported(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsBlackScreenOnFastZapSupported());
}

UBYTE CLIENT_GetPPCConfigValueType(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPPCConfigValueType());
}

UBYTE CLIENT_GetPPCTrailerConfigValueType(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPPCTrailerConfigValueType());
}

BOOLEAN CLIENT_IsFavPseudoNumberRangeDifferent(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsFavPseudoNumberRangeDifferent());
}

STATUS CLIENT_GetServiceListSortingData(LIST_SORTING_DATA *data)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetServiceListSortingData(data));
}

BOOLEAN CLIENT_IsONSAppendedToBATInNonSingleSortedDataBase(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsONSAppendedToBATInNonSingleSortedDataBase());
}

USHORT CLIENT_GetFrontPanelDisplayType(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetFrontPanelDisplayType());
}

BOOLEAN CLIENT_GetSSDFrontPanelDisplayAlignment(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSSDFrontPanelDisplayAlignment());
}

STATUS CLIENT_GetITVExitResetSettings(ULONG *settings)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetITVExitResetSettings(settings));
}

BOOLEAN CLIENT_IsOTAOSDOnCardRemovalRetained(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsOTAOSDOnCardRemovalRetained());
}

UBYTE* CLIENT_GetMRDVRDeviceDescDoc(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMRDVRDeviceDescDoc());
}

UBYTE* CLIENT_GetDefaultWebDir(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultWebDir());
}

TERRESTRIAL_SCAN_PREFERENCE CLIENT_GetTerrestrialScanPreference(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTerrestrialScanPreference());
}

USHORT CLIENT_GetAppStoreActivityTimeOut(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAppStoreActivityTimeOut());
}

BOOLEAN CLIENT_IsDUSavable(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsDUSavable());
}

USHORT CLIENT_GetDUIPDownloadDelayRandamisationWindow(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDUIPDownloadDelayRandamisationWindow());
}

STATUS CLIENT_GetSkinSequence(UBYTE* skin_sequence, UBYTE* number_of_skins)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSkinSequence(skin_sequence, number_of_skins));
}

STATUS CLIENT_GetThemeCatalogGirgitLocators(GIRGIT_LOCATOR *girgit_locator, UBYTE *num_locators)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetThemeCatalogGirgitLocators(girgit_locator, num_locators));
}

STATUS CLIENT_GetLanguagePackCatalogGirgitLocators(GIRGIT_LOCATOR *girgit_locator, UBYTE *num_locators)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLanguagePackCatalogGirgitLocators(girgit_locator, num_locators));
}

STATUS CLIENT_GetFixedRBDeviceList(void** p_devices, USHORT* list_size)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetFixedRBDeviceList(p_devices, list_size));
}

STATUS CLIENT_GetFixedRBDepth(LONG* fixed_rb_depth)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetFixedRBDepth(fixed_rb_depth));
}

ULONG CLIENT_GetHttpTsPlaybackBufferRecoveryTime(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetHttpTsPlaybackBufferRecoveryTime());
}

STATUS CLIENT_GetAMSForAppSupportedDataTypes(ULONG *ams_supported_mask, UBYTE size)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAMSForAppSupportedDataTypes(ams_supported_mask, size));
}

BOOLEAN CLIENT_EnableAMSForPref2Languages(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnableAMSForPref2Languages());
}

STATUS CLIENT_GetRestrictedPVRFeatureDeviceList(void** p_devices, USHORT* list_size)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetRestrictedPVRFeatureDeviceList(p_devices, list_size));
}

STATUS CLIENT_GetPDLRemoteBookingInfo(PDL_REMOTE_BOOKING_INFO *pdl_remote_booking_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPDLRemoteBookingInfo(pdl_remote_booking_info));
}

STATUS CLIENT_GetSatelliteIDsByCountry(CLIENT_SATELLITE_IDS *sat_ids)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSatelliteIDsByCountry(sat_ids));
}

STATUS CLIENT_GetImageContentConfiguraion(void** config_data, USHORT* no_of_elements)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetImageContentConfiguraion(config_data, no_of_elements));
}

STATUS CLIENT_GetCARegionBasedPropertyInputData(CA_REGION_BASED_PROPERTY_INPUT_DATA *data)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCARegionBasedPropertyInputData(data));
}

USHORT CLIENT_NumDLNADeviceDiscoveryConfiguration(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_NumDLNADeviceDiscoveryConfiguration());
}

STATUS CLIENT_GetDLNADeviceDiscoveryConfiguration(UBYTE idx, ENG_DLNA_DEVICE_DISCOVERY_CONFIG **dev_disc_config)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDLNADeviceDiscoveryConfiguration(idx, dev_disc_config));
}

STATUS CLIENT_GetSubtitlePreferenceOrder(SUBTITLE_STANDARD **lang_std, USHORT *num_item)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSubtitlePreferenceOrder(lang_std, num_item));
}

STATUS CLIENT_GetMagicPINCode(UBYTE **magic_pin, UBYTE *pin_length)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMagicPINCode(magic_pin, pin_length));
}

STATUS CLIENT_GetHomeTSScanEntryPointSource(USHORT** sources, USHORT* size)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetHomeTSScanEntryPointSource(sources, size));
}

STATUS CLIENT_GetHomeTSScanValidationTables(USHORT* tables)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetHomeTSScanValidationTables(tables));
}

BOOLEAN CLIENT_EnableWifiDeviceOnBootUp(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnableWifiDeviceOnBootUp());
}

STATUS CLIENT_GetAdvancedBrowserEnablerParam(SYSTEM_REGIONBIT_PARAM *enabler_param)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAdvancedBrowserEnablerParam(enabler_param));
}

STATUS CLIENT_GetVersionStringForCatalogueId(UBYTE **version)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetVersionStringForCatalogueId(version));
}

STATUS CLIENT_GetPersonalBitInfoForFeature(FEATURE_PERSONAL_BIT_INFO *bit_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPersonalBitInfoForFeature(bit_info));
}

STATUS CLIENT_GetClearNvramOnKeyPressInfo(SYSTEM_LONG_KEY_PRESS_NVCLEAR_INFO *clear_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetClearNvramOnKeyPressInfo(clear_info));
}

STATUS CLIENT_GetAnimatedLoadingIconFiles(APP_ANIMATED_LOADING_ICON_FILES *file_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAnimatedLoadingIconFiles(file_info));
}

STATUS CLIENT_GetAutoCompleteConfiguration(void *ac_config)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAutoCompleteConfiguration(ac_config));
}

BOOLEAN CLIENT_IsEnhancedKeyEnableOnBootUp(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsEnhancedKeyEnableOnBootUp());
}

BOOLEAN CLIENT_IsGraphicsPlaneReconfigRequired(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsGraphicsPlaneReconfigRequired());
}

STATUS CLIENT_ValidHttpURI(UBYTE** client_url)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_ValidHttpURI(client_url));
}

STATUS CLIENT_GetDefaultContextConfiguration(void **context_config, USHORT *number_of_contexts)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultContextConfiguration(context_config, number_of_contexts));
}

BOOLEAN CLIENT_EnterPassiveStandByAlwaysOnLongKeyPress(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_EnterPassiveStandByAlwaysOnLongKeyPress());
}

BOOLEAN CLIENT_IsFDCADeliveryUpdateRequired(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsFDCADeliveryUpdateRequired());
}

STATUS CLIENT_GetLedControlConfiguration(void **led_control_config, USHORT *config_size)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLedControlConfiguration(led_control_config, config_size));
}

BOOLEAN CLIENT_IgnoreShemaTypeInCookiesForAllApps(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IgnoreShemaTypeInCookiesForAllApps());
}

STATUS CLIENT_GetBaseStationCount(UBYTE *client_base_station_count)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetBaseStationCount(client_base_station_count));
}

USHORT CLIENT_GetFrontPanelTimeDisplayFormat(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetFrontPanelTimeDisplayFormat());
}

UBYTE CLIENT_GetPersonalAreaForDynamicBATPid(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPersonalAreaForDynamicBATPid());
}

USHORT CLIENT_GetPersonalBitForDynamicBATPid(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPersonalBitForDynamicBATPid());
}

STATUS CLIENT_GetGhostBATPid(TABLE_TYPE_PID *table_type_pid)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetGhostBATPid(table_type_pid));
}

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
STATUS CLIENT_GetStreamContentDataInfo(void *Client_Stream_content_Aux_info, AUX_DATA_COMP_TYPE comp_type)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetStreamContentDataInfo(Client_Stream_content_Aux_info, comp_type));
}
#endif

STATUS CLIENT_GetAITConfigParams(void *ait_config_params)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAITConfigParams(ait_config_params));
}

void CLIENT_GetMetadataStorageConfiguration(void *configuration)
{
    GetInstance<AppEngine_clientdefMock>().CLIENT_GetMetadataStorageConfiguration(configuration);
}

BOOLEAN CLIENT_IsBrowserKeyEventCachingEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsBrowserKeyEventCachingEnabled());
}

ULONG CLIENT_GetSIPreferenceForHybridService(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSIPreferenceForHybridService());
}

ULONG CLIENT_SwitchbackTime(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_SwitchbackTime());
}

STATUS CLIENT_GetLocalConfigRegionIDSource(REGION_ID_SOURCE *source)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLocalConfigRegionIDSource(source));
}

STATUS CLIENT_GetSTBFriendlyName(STB_FRIENDLY_NAME_INFO *stb_friendly_name)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSTBFriendlyName(stb_friendly_name));
}

STATUS CLIENT_GetWifiAPFriendlyName(WIFI_AP_FRIENDLY_NAME_INFO *wifi_ap_friendly_name)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetWifiAPFriendlyName(wifi_ap_friendly_name));
}

STATUS CLIENT_GetWifiInterfaceDetails(UBYTE * wifi_interface_name, WIFI_INTERFACE_DETAILS * interface_details)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetWifiInterfaceDetails(wifi_interface_name, interface_details));
}

STATUS CLIENT_GetBridgeDefaultWifiInterface(UBYTE * iface_name)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetBridgeDefaultWifiInterface(iface_name));
}

UBYTE CLIENT_GetEPGAssetPlatformId(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetEPGAssetPlatformId());
}

ULONG CLIENT_GetHTTPServerClientMode(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetHTTPServerClientMode());
}

void CLIENT_GetHTTPSeverAliasClientConfiguration(void *configuration)
{
    GetInstance<AppEngine_clientdefMock>().CLIENT_GetHTTPSeverAliasClientConfiguration(configuration);
}

STATUS CLIENT_GetPPCConfigForEngineInitiatedPurchase(void* ppc_for_purchase)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPPCConfigForEngineInitiatedPurchase(ppc_for_purchase));
}

STATUS CLIENT_GetPPCConfigForTrailers(CLIENT_PPCCONFIG_CONTROL *ppc_config)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPPCConfigForTrailers(ppc_config));
}

USHORT CLIENT_GetCSBResetFrequency(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCSBResetFrequency());
}

STATUS CLIENT_GetBOVTriggerOffset(ULONG *trigger_offset)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetBOVTriggerOffset(trigger_offset));
}

STATUS CLIENT_GetTimerDelayForReadingCatalogProperty(ULONG *catalog_read_delay)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTimerDelayForReadingCatalogProperty(catalog_read_delay));
}

STATUS CLIENT_GetParentalRatingForAdultContent(UBYTE *parental_rating)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetParentalRatingForAdultContent(parental_rating));
}

STATUS CLIENT_GetDVBAlternateCharacterConfig(UBYTE original_dvb_prefix, UBYTE* alternate_dvb_prefix, UBYTE* bytes_to_skip)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDVBAlternateCharacterConfig(original_dvb_prefix, alternate_dvb_prefix, bytes_to_skip));
}

ULONG CLIENT_GetLVPUpdateInterval(USHORT playback_type)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLVPUpdateInterval(playback_type));
}

BOOLEAN CLIENT_IsKeyMappingEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsKeyMappingEnabled());
}

ULONG CLIENT_GetMappedKeyEvent(ULONG event)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMappedKeyEvent(event));
}

USHORT CLIENT_GetRestartPlayLatency(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetRestartPlayLatency());
}

BOOLEAN CLIENT_IsClientCustomOSDLanguageSupport(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsClientCustomOSDLanguageSupport());
}

STATUS CLIENT_GetMosaicAudioSelectionType(void *type)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMosaicAudioSelectionType(type));
}

STATUS CLIENT_GetMosaicNavigationDirection(USHORT direction, void *type)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMosaicNavigationDirection(direction, type));
}

ULONG CLIENT_PreTuneConfigurationTime(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_PreTuneConfigurationTime());
}

STATUS CLIENT_GetBouquetIDFromCountryCode(COUNTRY_CODE country_code, USHORT *bouquet_id)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetBouquetIDFromCountryCode(country_code, bouquet_id));
}

STATUS CLIENT_GetCountryCodeFromBouquetID(USHORT bouquet_id, COUNTRY_CODE *country_code)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCountryCodeFromBouquetID(bouquet_id, country_code));
}

BOOLEAN CLIENT_AreThirdPartyIAppsBlocked(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_AreThirdPartyIAppsBlocked());
}

BOOLEAN CLIENT_IsExpiredOppvEntriesSupported(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsExpiredOppvEntriesSupported());
}

BOOLEAN CLIENT_IsCMDCRegionIDFromUPM(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsCMDCRegionIDFromUPM());
}

OPERATING_MODES CLIENT_GetPassiveStandbyMode(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPassiveStandbyMode());
}

STATUS CLIENT_GetStandbyJobListOnLongKeyPress(ULONG **maintenance_jobs, UBYTE *num_jobs)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetStandbyJobListOnLongKeyPress(maintenance_jobs, num_jobs));
}

STATUS CLIENT_GetPersonalAreaForSkipChannelByCardBit(UBYTE *card_personal_area)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPersonalAreaForSkipChannelByCardBit(card_personal_area));
}

STATUS CLIENT_GetDefaultSubBouquetID(UBYTE *sub_bouquet_id)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultSubBouquetID(sub_bouquet_id));
}

STATUS CLIENT_GetSTBIdPrefixValue(UBYTE *stb_id_prefix)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSTBIdPrefixValue(stb_id_prefix));
}

STATUS CLIENT_GetCAServiceIDForHostSelection(USHORT *ca_service_id)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCAServiceIDForHostSelection(ca_service_id));
}

STATUS CLIENT_GetCMDCHostHeader(UBYTE **host_name, UBYTE index)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCMDCHostHeader(host_name, index));
}

STATUS CLIENT_GetHEPHostHeader(UBYTE **host_hdr)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetHEPHostHeader(host_hdr));
}

STATUS CLIENT_GetEPG_App_Fonts(APP_FONTS *font_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetEPG_App_Fonts(font_info));
}

STATUS CLIENT_GetInteractive_App_Fonts(APP_FONTS *font_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetInteractive_App_Fonts(font_info));
}

STATUS CLIENT_GetTSScanValidationTables(NETWORK_TYPE network_info_type, USHORT* tables)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTSScanValidationTables(network_info_type, tables));
}

BOOLEAN CLIENT_GetChipCheckDigitIsEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetChipCheckDigitIsEnabled());
}

STATUS CLIENT_GetPAITProfileID(UBYTE *paitProfileID)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPAITProfileID(paitProfileID));
}

BOOLEAN CLIENT_IsParentalRatingHandledbyMW(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsParentalRatingHandledbyMW());
}

STATUS CLIENT_GetParentalRatingConfig(PARENTAL_RATING_CONFIG *settings)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetParentalRatingConfig(settings));
}

BOOLEAN CLIENT_AreUserRestrictionsManagedByMW(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_AreUserRestrictionsManagedByMW());
}

UBYTE CLIENT_GetSENotificationAlgorithmId(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSENotificationAlgorithmId());
}

BOOLEAN CLIENT_IsRemotePDLDeletionHandledInternallyInEngine(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsRemotePDLDeletionHandledInternallyInEngine());
}

STATUS CLIENT_GetPrivateEPGInfoBitMask(PRIV_EPG_INFO_BITS_MASK_ID mask_id, UBYTE *mask)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPrivateEPGInfoBitMask(mask_id, mask));
}

BOOLEAN CLIENT_SetSCGWServerInfoOnBoot(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_SetSCGWServerInfoOnBoot());
}

STATUS CLIENT_GetCnrInfo(CNR_INFO *cnr_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCnrInfo(cnr_info));
}

STATUS CLIENT_GetHttpServerAliasName(UBYTE *alias_name)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetHttpServerAliasName(alias_name));
}

UBYTE CLIENT_GetEPGUILook(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetEPGUILook());
}

ULONG CLIENT_GetDefaultInteractiveAppContentType(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDefaultInteractiveAppContentType());
}

#ifdef ENABLE_LP64_SUPPORT
BOOLEAN CLIENT_IsStoreFailedAppInfoEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsStoreFailedAppInfoEnabled());
}
#endif

BOOLEAN CLIENT_IsLnb22KHzToneEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsLnb22KHzToneEnabled());
}

ULONG CLIENT_GetLnbDeviceToDisable22KHzTone(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLnbDeviceToDisable22KHzTone());
}

BOOLEAN CLIENT_NotiyLowBalanceThresholdState(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_NotiyLowBalanceThresholdState());
}

BOOLEAN CLIENT_HandleAccountDeactivationOnLowBalanceOPPVExpiry(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_HandleAccountDeactivationOnLowBalanceOPPVExpiry());
}

ULONG CLIENT_GetLocalTimeOffsetForLowBalanceEnabler(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLocalTimeOffsetForLowBalanceEnabler());
}

BOOLEAN CLIENT_ResetTuningParamsOnLNBChange(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_ResetTuningParamsOnLNBChange());
}

#ifdef FEATURE_SECURE_NVRAM_CLEAR
STATUS CLIENT_GetNumOfKeysforSecureNVRAMClear(UBYTE *num_of_keys)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNumOfKeysforSecureNVRAMClear(num_of_keys));
}

ULONG* CLIENT_GetSecureNVRAMClearKeyInfo(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSecureNVRAMClearKeyInfo());
}

STATUS CLIENT_GetLEDInfoforSecureNVRAMClear(UBYTE *num_of_leds, UBYTE **led_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetLEDInfoforSecureNVRAMClear(num_of_leds, led_info));
}

UBYTE CLIENT_GetSecureNVRAMClearKeyWaitTime(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSecureNVRAMClearKeyWaitTime());
}
#endif

#ifdef FEATURE_HEP_BILL_ON_VIEW
STATUS CLIENT_GetHepViewedReportParamList(ULONG *number_of_params, CASM_VIEWED_REPORT_REQ_PARAM_TYPE *viewed_params)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetHepViewedReportParamList(number_of_params, viewed_params));
}
#endif

#ifdef FEATURE_ENABLE_HEP_SUPPORT
STATUS CLIENT_UpdateCumulativeBalance(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_UpdateCumulativeBalance());
}
#endif

STATUS CLIENT_GetDeviceVideoFilterTypes(char **videofilter)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDeviceVideoFilterTypes(videofilter));
}

STATUS CLIENT_GetDeviceAudioFilterTypes(char **audiofilter)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDeviceAudioFilterTypes(audiofilter));
}

STATUS CLIENT_GetDeviceImageFilterTypes(char **imagefilter)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDeviceImageFilterTypes(imagefilter));
}

STATUS CLIENT_GetNumberOfDURetryCount(UBYTE *retrycount)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNumberOfDURetryCount(retrycount));
}

STATUS CLIENT_IsFPDisplayTimeOnBootUp(BOOLEAN *is_fp_display_time_on_bootup)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsFPDisplayTimeOnBootUp(is_fp_display_time_on_bootup));
}

LONG CLIENT_GetAMSLiveTuneInitiateTimerDelay(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAMSLiveTuneInitiateTimerDelay());
}

STATUS CLIENT_GetPersonalAreaForHorizontalStreamingSession(UBYTE *region_block_index, USHORT *region_bit_location)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPersonalAreaForHorizontalStreamingSession(region_block_index, region_bit_location));
}

STATUS CLIENT_GetCatalogIdCardConfig(CATALOG_ID_CARD_CONFIG *catalog_id_config)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCatalogIdCardConfig(catalog_id_config));
}

#ifdef FEATURE_WATER_MARKING_CIVOL_DYNAMIC_SUPPORT
UBYTE* CLIENT_GetCivolWatermarkingDynamicData(UBYTE wm_index)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCivolWatermarkingDynamicData(wm_index));
}
#endif

STATUS CLIENT_GetRecommendationMHCAppInfo(void *app_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetRecommendationMHCAppInfo(app_info));
}

STATUS CLIENT_GetCaServiceMappingMHCAppInfo(void *app_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCaServiceMappingMHCAppInfo(app_info));
}

BOOLEAN CLIENT_IsCaSlotStatusChangeAvail(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsCaSlotStatusChangeAvail());
}

STATUS CLIENT_GetOWRDVBServiceFilterMask(ULONG *servicemask)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetOWRDVBServiceFilterMask(servicemask));
}

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
STATUS CLIENT_GetSkipChannelBySubscrptionStatusConfig(SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG* skip_config)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSkipChannelBySubscrptionStatusConfig(skip_config));
}
#endif

STATUS CLIENT_GetMinPosterDownloadPercentageForOWR(USHORT *min_percentage)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetMinPosterDownloadPercentageForOWR(min_percentage));
}

STATUS CLIENT_ExtractSeasonAndEpisodeNumber(void* evt_ext_info, ULONG *season_num, ULONG *episode_num)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_ExtractSeasonAndEpisodeNumber(evt_ext_info, season_num, episode_num));
}

STATUS CLIENT_getDefaultDCSSReProgramTuningData(USHORT entry_point_index, DELIVERY_DESC *delivery_desc)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_getDefaultDCSSReProgramTuningData(entry_point_index, delivery_desc));
}

ULONG CLIENT_GetTimeInStandbyToStartDCSS(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetTimeInStandbyToStartDCSS());
}

ULONG CLIENT_GetRandomTimeInStandbyToStartDCSS(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetRandomTimeInStandbyToStartDCSS());
}

STATUS CLIENT_GetDCSSReprogramData(DCSS_VENDOR_TYPE vendor_type, DCSS_PROGRAM_DATA **reprogram_data)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDCSSReprogramData(vendor_type, reprogram_data));
}

BOOLEAN CLIENT_PureInteractiveExitExtension(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_PureInteractiveExitExtension());
}

BOOLEAN CLIENT_IsITVSameServiceTuningEnabled(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsITVSameServiceTuningEnabled());
}

BOOLEAN CLIENT_IsMultiUserStatisticsEngineSupported(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_IsMultiUserStatisticsEngineSupported());
}

STATUS CLIENT_GetCEMSNITLinkage(UBYTE *nit_linkage)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCEMSNITLinkage(nit_linkage));
}

STATUS CLIENT_GetDcssReprogrammingConfiguration(DCSS_REPROGRAMMING_CONFIGURATION *dcss_reprogramming_config)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetDcssReprogrammingConfiguration(dcss_reprogramming_config));
}

STATUS CLIENT_GetAppLaunchValidationList(UBYTE *num_criteria, APP_LAUNCH_CRITERIA_TYPE *launch_criteria)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetAppLaunchValidationList(num_criteria, launch_criteria));
}

STATUS CLIENT_GetNetworkMappingInfo(void *nw_map_config)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetNetworkMappingInfo(nw_map_config));
}

STATUS CLIENT_GetPeriodicTimeIntervalForSatelliteSettingsAMSLogging(ULONG *time_interval)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetPeriodicTimeIntervalForSatelliteSettingsAMSLogging(time_interval));
}

ULONG CLIENT_GetWMDefaultTimeCodeValue(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetWMDefaultTimeCodeValue());
}

BOOLEAN CLIENT_GetWatermarkErrorReportingSupport(void)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetWatermarkErrorReportingSupport());
}

STATUS CLIENT_GetCaPersonalBitsCfg(UBYTE max_personal_bits_supported, UBYTE *personal_bits_count, CA_PERSONAL_BASED_PROPERTY_CONFIG_DATA *property_data_list)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCaPersonalBitsCfg(max_personal_bits_supported, personal_bits_count, property_data_list));
}

STATUS CLIENT_GetFPAnimProperties(FP_ANIM_PROPS *fp_anim_props)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetFPAnimProperties(fp_anim_props));
}

STATUS CLIENT_GetSystemKeyActionConfig(SYSTEM_KEY_ACTION_CONFIG **key_action_list, USHORT *num_config)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetSystemKeyActionConfig(key_action_list, num_config));
}

STATUS CLIENT_GetCSProfileMHCAppInfo(void *app_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCSProfileMHCAppInfo(app_info));
}

STATUS CLIENT_GetCSCampaignMHCAppInfo(void *app_info)
{
    return (GetInstance<AppEngine_clientdefMock>().CLIENT_GetCSCampaignMHCAppInfo(app_info));
}


} // extern "C"