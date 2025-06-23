/*
 * Mock Definitions for client_cfg.h  *
 * This file provides the mock function definitions for all public (non-static) functions
 * declared in client_cfg.h, delegating to the AppEngine_clientCfgMock singleton instance.
 * Follows the style and conventions of periodicreboot.cpp.
 */

#include "client_cfgMock.h"

template<>
AppEngine_clientCfgMock& GetInstance<AppEngine_clientCfgMock>() {
    static AppEngine_clientCfgMock instance;
    return instance;
}

extern "C" {

STATUS CLIENT_GetDeafultAutoHWTestSettings(AUTO_HW_TEST_SETTINGS* auto_hw_test_settings)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDeafultAutoHWTestSettings(auto_hw_test_settings));
}

STATUS CLIENT_InitialiseDefaultFolders(void **folder)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_InitialiseDefaultFolders(folder));
}

USHORT CLIENT_GetPrimaryBroadcasterNetworkId(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetPrimaryBroadcasterNetworkId());
}

STATUS CLIENT_GetBroadcasterNetworkIdList(USHORT **nw_ids, UBYTE *no_of_nw_ids)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetBroadcasterNetworkIdList(nw_ids, no_of_nw_ids));
}

USHORT CLIENT_EntryPointType(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_EntryPointType());
}

UBYTE* CLIENT_DefaultEntryPointName(USHORT entry_point_index)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultEntryPointName(entry_point_index));
}

USHORT CLIENT_DefaultStartupEntryPointIndex(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultStartupEntryPointIndex());
}

USHORT CLIENT_DefaultRegionId(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultRegionId());
}

SHORT CLIENT_DefaultLocalTimeOffsetMins(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultLocalTimeOffsetMins());
}

USHORT CLIENT_DefaultBannerTimeoutSecs(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultBannerTimeoutSecs());
}

USHORT CLIENT_DefaultBookedProgramAlertTime(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultBookedProgramAlertTime());
}

UBYTE CLIENT_DefaultAutoTuneOption(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultAutoTuneOption());
}

UBYTE CLIENT_DefaultNoSubtitlesOnSameAudioOption(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultNoSubtitlesOnSameAudioOption());
}

UBYTE CLIENT_DefaultUrgentMailOn(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultUrgentMailOn());
}

BYTE CLIENT_DefaultPercentageVolLevel(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultPercentageVolLevel());
}

UBYTE CLIENT_DefaultUHFChannel(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultUHFChannel());
}

USHORT CLIENT_NumClientFonts(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_NumClientFonts());
}

STATUS CLIENT_GetClientFont(USHORT font_index, CLIENT_FONT_EX* client_font)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetClientFont(font_index, client_font));
}

USHORT CLIENT_GetEMMRebootWaitTime(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetEMMRebootWaitTime());
}

SUBTITLE_FONTS* CLIENT_GetDynamicFontList(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDynamicFontList());
}

USHORT CLIENT_GetNumDynamicFontsInList(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNumDynamicFontsInList());
}

USHORT CLIENT_NumITVClientFonts(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_NumITVClientFonts());
}

STATUS CLIENT_GetITVClientFont(USHORT font_index, CLIENT_FONT_EX* client_font)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetITVClientFont(font_index, client_font));
}

STATUS CLIENT_getDefaultTuningData(USHORT entry_point_index, DELIVERY_DESC* delivery_desc)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getDefaultTuningData(entry_point_index, delivery_desc));
}

STATUS CLIENT_getDefaultAudioPrefLang(ISO639* audio_pref_lang)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getDefaultAudioPrefLang(audio_pref_lang));
}

STATUS CLIENT_getDefaultSubtitlePrefLang(ISO639* subtitle_pref_lang)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getDefaultSubtitlePrefLang(subtitle_pref_lang));
}

STATUS CLIENT_getDefaultBoxLang(ISO639* def_box_long)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getDefaultBoxLang(def_box_long));
}

STATUS CLIENT_getDefaultLnbConfig(LNB_CONFIG* lnb_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getDefaultLnbConfig(lnb_config));
}

TV_ASPECT_RATIOS CLIENT_DefaultAspectRatio(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultAspectRatio());
}

CHANNEL_MODE CLIENT_DefaultUHFBandPlan(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultUHFBandPlan());
}

DEF_LINE_STD CLIENT_DefaultLineStd(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultLineStd());
}

LONG CLIENT_GetDeletionMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDeletionMode());
}

LONG CLIENT_GetReviewBufferDuration(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetReviewBufferDuration());
}

LONG CLIENT_GetStartRecordGuardTime(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetStartRecordGuardTime());
}

LONG CLIENT_GetEndRecordGuardTime(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetEndRecordGuardTime());
}

USHORT CLIENT_GetRBStartTime(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetRBStartTime());
}

LONG CLIENT_GetRecordAllowedLatency(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetRecordAllowedLatency());
}

ULONG CLIENT_GetUserExplicitEventBookingPriority(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetUserExplicitEventBookingPriority());
}

USHORT CLIENT_GetTunerConflictTimeout(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetTunerConflictTimeout());
}

USHORT CLIENT_GetDiskConflictManualModeTimeout(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDiskConflictManualModeTimeout());
}

USHORT CLIENT_GetDiskConflictWarningModeTimeout(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDiskConflictWarningModeTimeout());
}

BOOLEAN CLIENT_Multi_Digital_Audio_Ports_Supported(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_Multi_Digital_Audio_Ports_Supported());
}

UBYTE CLIENT_GetDefaultIEC958OutputPref(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultIEC958OutputPref());
}

UBYTE CLIENT_GetDefaultHDMIOutputPref(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultHDMIOutputPref());
}

UBYTE CLIENT_GetDefaultDolbydigitalEnableStatus(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultDolbydigitalEnableStatus());
}

UBYTE CLIENT_GetDefaultDolbydigitalOutputmode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultDolbydigitalOutputmode());
}

UBYTE* CLIENT_GetDefaultEpgBuffer(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultEpgBuffer());
}

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
void CLIENT_GetNVRAMMapperDetails(UBYTE *mapper_elements, void **nvram_mapper)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNVRAMMapperDetails(mapper_elements, nvram_mapper);
}

STATUS CLIENT_GetNVRAMIdOrder(USHORT *no_of_itemids, void **nvram_item_id)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNVRAMIdOrder(no_of_itemids, nvram_item_id));
}
#endif

UBYTE CLIENT_GetNvramUpdateParamsVersion(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNvramUpdateParamsVersion());
}

STATUS CLIENT_GetXTVEventPrivateDataItemOrder(USHORT *num_of_item, USHORT **xtv_private_item_id)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetXTVEventPrivateDataItemOrder(num_of_item, xtv_private_item_id));
}

STATUS CLIENT_GetClientLnbConfigByIndex(USHORT client_index, LNB_CONFIG_EX* lnb_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetClientLnbConfigByIndex(client_index, lnb_config));
}

STATUS CLIENT_GetClientNetworkInfo(USHORT network_id, CLIENT_NETWORK_INFO *info)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetClientNetworkInfo(network_id, info));
}

STATUS CLIENT_GetClientNetworkInfoByIndex(USHORT client_index, CLIENT_NETWORK_INFO *info)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetClientNetworkInfoByIndex(client_index, info));
}

STATUS CLIENT_GetClientNetworkInfoByNetworkID(USHORT network_id, CLIENT_NETWORK_INFO *info)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetClientNetworkInfoByNetworkID(network_id, info));
}

STATUS CLIENT_GetClientDefaultScartScreenFormat(SCART_PIN8_LEVELS *vcr_pin8_level, SCART_PIN8_LEVELS *tv_pin8_level)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetClientDefaultScartScreenFormat(vcr_pin8_level, tv_pin8_level));
}

STATUS CLIENT_GetClientDefaultScartVideoFormat(SCART_VIDEO_FORMATS *vcr_video_format, SCART_VIDEO_FORMATS *tv_video_format)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetClientDefaultScartVideoFormat(vcr_video_format, tv_video_format));
}

BOOLEAN CLIENT_NdsCardRequiredForCam(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_NdsCardRequiredForCam());
}

VIDEO_STANDARDS CLIENT_DefaultVideoStandardType(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultVideoStandardType());
}

ULONG CLIENT_GetTeletextDefaultTransparencyLevel(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetTeletextDefaultTransparencyLevel());
}

VIDEO_STOP_MODES CLIENT_GetVideoStopMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetVideoStopMode());
}

USHORT CLIENT_GetActiveHDPort(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetActiveHDPort());
}

UBYTE CLIENT_GetHdAspectRatio(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetHdAspectRatio());
}

BOOLEAN CLIENT_IsWaitForFastLoadCompleteOnBootUp(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsWaitForFastLoadCompleteOnBootUp());
}

BOOLEAN CLIENT_IsNotifyFastLoadCompleteOnBootUp(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsNotifyFastLoadCompleteOnBootUp());
}

STATUS CLIENT_FastLoadCompleteDays(EIT_SCHED_DAYS *fast_load_days)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_FastLoadCompleteDays(fast_load_days));
}

UBYTE CLIENT_GetHdDisplayFormat(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetHdDisplayFormat());
}

BOOLEAN CLIENT_IsHDSupported(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsHDSupported());
}

void CLIENT_GetScreenOffset(USHORT *vertical_offset, USHORT *horizontal_offset)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_GetScreenOffset(vertical_offset, horizontal_offset);
}

UBYTE CLIENT_GetDefaultVideoMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultVideoMode());
}

LONG CLIENT_GetLivePriority(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetLivePriority());
}

ULONG CLIENT_GetDownloadSpoofing_OUI_SSU_ProviderValue(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDownloadSpoofing_OUI_SSU_ProviderValue());
}

TABLE_TYPE_LINKAGE_DESC CLIENT_GetDownloadSpoofing_OUI_SSU_Table_Type(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDownloadSpoofing_OUI_SSU_Table_Type());
}

STATUS CLIENT_GetClientNetworkConfigByIndex(USHORT client_index, CLIENT_NETWORK_CONFIG* client_network_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetClientNetworkConfigByIndex(client_index, client_network_config));
}

USHORT CLIENT_GetClientDiseqCModeByIndex(USHORT client_index, DISEQC_MODE* diseqc_mode)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetClientDiseqCModeByIndex(client_index, diseqc_mode));
}

USHORT CLIENT_GetFTABaseChannelNumber(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetFTABaseChannelNumber());
}

STATUS CLIENT_getPPVPasswordStatus(UBYTE *PPV_password_on)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getPPVPasswordStatus(PPV_password_on));
}

STATUS CLIENT_GetDefaultPinStatus(UBYTE *default_pin_status)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultPinStatus(default_pin_status));
}

BOOLEAN CLIENT_GetDefaultIRReceiverControlStatus(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultIRReceiverControlStatus());
}

BOOLEAN CLIENT_IsAudioTypePrefOverLanguage(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsAudioTypePrefOverLanguage());
}

SAT_GENERIC_TUNING_MODE CLIENT_GetSatelliteTuningMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSatelliteTuningMode());
}

void CLIENT_IsSubtitleEnabledStatus(BOOLEAN *subtitle)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_IsSubtitleEnabledStatus(subtitle);
}

STATUS CLIENT_GetDefaultSiLanguagePref(ISO639* arg_default_si_lang)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultSiLanguagePref(arg_default_si_lang));
}

UBYTE CLIENT_GetIEC958AudioDelay(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetIEC958AudioDelay());
}

UBYTE CLIENT_GetHDMIAudioDelay(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetHDMIAudioDelay());
}

UBYTE CLIENT_GetDefaultIRUnitProtocol(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultIRUnitProtocol());
}

void* CLIENT_GetBissWord(USHORT biss_word_index)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetBissWord(biss_word_index));
}

BOOLEAN CLIENT_IsFirstTimeInstallationNeeded(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsFirstTimeInstallationNeeded());
}

STATUS CLIENT_getDefaultCALanguage(ISO639 *ca_lang)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getDefaultCALanguage(ca_lang));
}

BOOLEAN CLIENT_IsMultipleGoForSubtitleEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsMultipleGoForSubtitleEnabled());
}

STATUS CLIENT_DefaultIPConfig(CLIENT_IPCONFIG_CONTROL* ip_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultIPConfig(ip_config));
}

BOOLEAN CLIENT_IsIPConfigSupportEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsIPConfigSupportEnabled());
}

ULONG CLIENT_GetDefaultRecurringBookingPriority(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultRecurringBookingPriority());
}

STATUS CLIENT_GetReturnpathDetails(RETURN_PATH_CFG_STRUCT *cfg)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetReturnpathDetails(cfg));
}

STATUS CLIENT_GetReturnpathAvailabilityDetails(RETURN_PATH_CFG_STRUCT *cfg)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetReturnpathAvailabilityDetails(cfg));
}

ULONG CLIENT_GetDefaultTtxtSubtitleTransparency(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultTtxtSubtitleTransparency());
}

BOOLEAN CLIENT_IsUpdateAudioControlSettingsRequired(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsUpdateAudioControlSettingsRequired());
}

STATUS CLIENT_GetCountryCodeMapperData(USHORT client_index, COUNTRY_CODE **mapper_table)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetCountryCodeMapperData(client_index, mapper_table));
}

BOOLEAN CLIENT_IsAutoScanOnStartupEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsAutoScanOnStartupEnabled());
}

ULONG CLIENT_GetDefaultExpirationTime(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultExpirationTime());
}

ULONG CLIENT_GetDefaultPPVPushExpirationTime(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultPPVPushExpirationTime());
}

LONG CLIENT_GetHDDSpinDownDeviceID(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetHDDSpinDownDeviceID());
}

STATUS CLIENT_GetOCTConfigParam(OOB_CONFIG_PARAM *oob_config_param)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetOCTConfigParam(oob_config_param));
}

BOOLEAN CLIENT_IsPPCConfigSupportEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsPPCConfigSupportEnabled());
}

STATUS CLIENT_GetDefaultPPCConfig(CLIENT_PPCCONFIG_CONTROL* ppc_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultPPCConfig(ppc_config));
}

ULONG CLIENT_GetDefaultPPVExpirationDuration(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultPPVExpirationDuration());
}

STATUS CLIENT_GetDefaultAutoStandbySettings(void *settings)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultAutoStandbySettings(settings));
}

LONG CLIENT_GetOtherNetworkServicesStorage(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetOtherNetworkServicesStorage());
}

USHORT CLIENT_GetFlashRecordWriteThreshold(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetFlashRecordWriteThreshold());
}

UBYTE CLIENT_GetFFSFTAFileVersion(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetFFSFTAFileVersion());
}

STATUS CLIENT_GetInteractiveExitKey(ULONG **itv_exit_event_list, USHORT *itv_exit_key_count)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetInteractiveExitKey(itv_exit_event_list, itv_exit_key_count));
}

STATUS CLIENT_GetITVExitMultikey(ULONG **itv_exit_multikey_list, USHORT *itv_exit_multikey_count)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetITVExitMultikey(itv_exit_multikey_list, itv_exit_multikey_count));
}

USHORT CLIENT_GetNITCableVODotherNetworkId(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNITCableVODotherNetworkId());
}

STATUS CLIENT_GetDefaultFavUserName(USHORT user_index, UBYTE *user_name)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultFavUserName(user_index, user_name));
}

BOOLEAN CLIENT_IsAutoFECEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsAutoFECEnabled());
}

BOOLEAN CLIENT_XTV_General_Settings_Supported(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_XTV_General_Settings_Supported());
}

BOOLEAN CLIENT_Dolby_Digital_Settings_Supported(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_Dolby_Digital_Settings_Supported());
}

BOOLEAN CLIENT_HD_Settings_Supported(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_HD_Settings_Supported());
}

BOOLEAN CLIENT_Audio_Control_Supported(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_Audio_Control_Supported());
}

BOOLEAN CLIENT_SCART_Settings_Supported(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_SCART_Settings_Supported());
}

ULONG CLIENT_GetMaxAllowedBookmarks(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetMaxAllowedBookmarks());
}

BOOLEAN CLIENT_MDUSateliteDeliveryForFTAEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_MDUSateliteDeliveryForFTAEnabled());
}

USHORT CLIENT_MDUDefaultSateliteDeliveryRegionID(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_MDUDefaultSateliteDeliveryRegionID());
}

BOOLEAN CLIENT_NDSHybridModulaionForDVBS2Enabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_NDSHybridModulaionForDVBS2Enabled());
}

BOOLEAN CLIENT_IsSignedNITEnable(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsSignedNITEnable());
}

USHORT CLIENT_GetDefaultVideoDisplayMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultVideoDisplayMode());
}

BOOLEAN CLIENT_IsRegionIdFromCardSupported(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsRegionIdFromCardSupported());
}

ULONG CLIENT_GetMaxAllowedNumPushEvents(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetMaxAllowedNumPushEvents());
}

STATUS CLIENT_GetTestNetworkId(USHORT *test_network_id)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetTestNetworkId(test_network_id));
}

BOOLEAN CLIENT_IsVolumeCompensationEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsVolumeCompensationEnabled());
}

UBYTE CLIENT_GetDefaultCallerIDDisplayDuration(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultCallerIDDisplayDuration());
}

STATUS CLIENT_GetSatelliteName(DELIVERY_DESC tuning_data, UBYTE* satellite_name)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSatelliteName(tuning_data, satellite_name));
}

BOOLEAN CLIENT_DisableSubtitlesInDefaultLanguage(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DisableSubtitlesInDefaultLanguage());
}

ULONG CLIENT_GetSoftwareDownloadStandbyWaitTime(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSoftwareDownloadStandbyWaitTime());
}

ULONG CLIENT_GetXTVSuppressionExpiryTimeInSecs(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetXTVSuppressionExpiryTimeInSecs());
}

BOOLEAN CLIENT_IsBoxInfoEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsBoxInfoEnabled());
}

UBYTE CLIENT_GetDefaultLNBMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultLNBMode());
}

STATUS CLIENT_GetUserNvramResetItemList(void *reset_item_list)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetUserNvramResetItemList(reset_item_list));
}

ULONG CLIENT_MonitorSITableLoadStatusWhileScanning(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_MonitorSITableLoadStatusWhileScanning());
}

USHORT CLIENT_GetInvalidPseudoChannelNumber(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetInvalidPseudoChannelNumber());
}

BOOLEAN CLIENT_IsPostProcessingRequiredForCableScan(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsPostProcessingRequiredForCableScan());
}

BOOLEAN CLIENT_IsDynamicUpdationOfHomeTSRefEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsDynamicUpdationOfHomeTSRefEnabled());
}

BOOLEAN CLIENT_IsSIAcquisitionSupportedForOtherNetwork(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsSIAcquisitionSupportedForOtherNetwork());
}

STATUS CLIENT_GetDefaultPinControl(UBYTE *triesleft, UBYTE *timeleft)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultPinControl(triesleft, timeleft));
}

BOOLEAN CLIENT_IsBATServicesSubsetOfOtherNetwork(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsBATServicesSubsetOfOtherNetwork());
}

STATUS CLIENT_GetBroadcasterHiddenLCN(USHORT *lcn)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetBroadcasterHiddenLCN(lcn));
}

BOOLEAN CLIENT_IsUserMonitoringEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsUserMonitoringEnabled());
}

STATUS CLIENT_GetSecondaryPinControlItemOrder(USHORT *no_of_itemids, void **item_id)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSecondaryPinControlItemOrder(no_of_itemids, item_id));
}

STATUS CLIENT_GetPinControlTypeOrder(USHORT *no_of_items, void **item_type)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetPinControlTypeOrder(no_of_items, item_type));
}

BOOLEAN CLIENT_IsXtvSupportReqInCardlessOp(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsXtvSupportReqInCardlessOp());
}

STATUS CLIENT_GetOtherNetworkServicesPCNOrderingRange(USHORT range_idx, ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range, ONS_CLIENT_PCN_ORDERING_TYPE *type)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx, pcn_range, type));
}

STATUS CLIENT_GetOCTServerClientIndex(LONG oct_server_type, UBYTE *client_server_index)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetOCTServerClientIndex(oct_server_type, client_server_index));
}

STATUS CLIENT_GetServerPortOffset(OCT_SERVER_TYPE oct_server_type, USHORT *offset)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetServerPortOffset(oct_server_type, offset));
}

STATUS CLIENT_GetDefaultOCTServerInfo(LONG oct_server_type, void *serverInfo)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultOCTServerInfo(oct_server_type, serverInfo));
}

BOOLEAN CLIENT_IsSoftwareDownloadNotificationReq(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsSoftwareDownloadNotificationReq());
}

ONS_CONTENT_TAG CLIENT_GetONSFlashStorageContentTag(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetONSFlashStorageContentTag());
}

BOOLEAN CLIENT_IsStorageDeviceInfoEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsStorageDeviceInfoEnabled());
}

ULONG CLIENT_GetActiveToPassiveStandbyDuration(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetActiveToPassiveStandbyDuration());
}

BOOLEAN CLIENT_IsPassiveStandbyEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsPassiveStandbyEnabled());
}

void CLIENT_GetDefaultScreenSaverSettings(APPMGR_SCREENSAVER_SETTINGS *scr_saver_settings)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultScreenSaverSettings(scr_saver_settings);
}

USHORT CLIENT_getNumOfDefaultMulticastAddress(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getNumOfDefaultMulticastAddress());
}

STATUS CLIENT_getDefaultMuticastAddressList(USHORT multicast_info_index, USHORT *prov_info_type, PROVISION_INFORMATION *prov_info)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getDefaultMuticastAddressList(multicast_info_index, prov_info_type, prov_info));
}

UBYTE CLIENT_GetDefaultValidationMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultValidationMode());
}

void CLIENT_GetDefaultFrontEndType(UBYTE *num_front_end, ULONG **default_front_end_type)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultFrontEndType(num_front_end, default_front_end_type);
}

USHORT CLIENT_GetDefaultInstallationMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultInstallationMode());
}

void CLIENT_GetDhcpVendorClassId(DHCP_VENDOR_CLASS_ID_INFO *dhcpVendorClassId, USHORT installation_mode)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDhcpVendorClassId(dhcpVendorClassId, installation_mode);
}

STATUS CLIENT_GetDefaultFETypeBasedOnConnectionType(SOURCE_CONNECTION_TYPE source_connection, FRONTEND_TYPE* front_end_source)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultFETypeBasedOnConnectionType(source_connection, front_end_source));
}

BOOLEAN CLIENT_IsFavouriteLCNSupportEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsFavouriteLCNSupportEnabled());
}

BOOLEAN CLIENT_IsDynamicNITSigningEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsDynamicNITSigningEnabled());
}

BOOLEAN CLIENT_IsDynamicBATSigningEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsDynamicBATSigningEnabled());
}

STATUS CLIENT_GetNITPassphraseByteIndexOfCard(UBYTE *num_of_list, CARD_BYTE_INDEX *card_byte_index)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNITPassphraseByteIndexOfCard(num_of_list, card_byte_index));
}

STATUS CLIENT_GetBATPassphraseByteIndexOfCard(UBYTE *num_of_list, CARD_BYTE_INDEX *card_byte_index)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetBATPassphraseByteIndexOfCard(num_of_list, card_byte_index));
}

STATUS CLIENT_GetDVBCharSetPrefix(UBYTE *char_set)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDVBCharSetPrefix(char_set));
}

STATUS CLIENT_GetCommonServiceGenreValue(ULONG *genre_value)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetCommonServiceGenreValue(genre_value));
}

UBYTE CLIENT_GetGenreDescriptorTag(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetGenreDescriptorTag());
}

STATUS CLIENT_GetSEConfigParams(STAT_ENG_CONFIG_PARAMS *se_config_params)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSEConfigParams(se_config_params));
}

STATUS CLIENT_GetSEServiceSuppressionList(STAT_ENG_SERVICE_SUPPRESSION_LIST *se_service_suppression_list)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSEServiceSuppressionList(se_service_suppression_list));
}

STATUS CLIENT_GetSEGenreSuppressionList(STAT_ENG_GENRE_SUPPRESSION_LIST *se_service_suppression_list)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSEGenreSuppressionList(se_service_suppression_list));
}

STATUS CLIENT_GetSEServiceTypeSuppressionList(STAT_ENG_SERVICE_TYPE_SUPPRESSION_LIST *se_service_type_suppression_list)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSEServiceTypeSuppressionList(se_service_type_suppression_list));
}

STATUS CLIENT_GetSEAllGenreCombinations(STAT_ENG_GENRE_COMBOS *se_all_genre_combos, UBYTE *size)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSEAllGenreCombinations(se_all_genre_combos, size));
}

ULONG CLIENT_GetAllSDTAcquisitionTimeout(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetAllSDTAcquisitionTimeout());
}

STATUS CLIENT_GetAutoFavSuppressedServiceTypes(AUTOFAV_SUPPRESSED_SVC_TYPES *supp_svc_types)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetAutoFavSuppressedServiceTypes(supp_svc_types));
}

SUBTITLE_TYPE_PREF CLIENT_GetSubtitleTypePreference(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSubtitleTypePreference());
}

STATUS CLIENT_DefaultReturnPathConfiguration(void* rpath_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DefaultReturnPathConfiguration(rpath_config));
}

STATUS CLIENT_GetGracePeriodDuration(ULONG *ippv_grace_period, ULONG *oppv_grace_period)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetGracePeriodDuration(ippv_grace_period, oppv_grace_period));
}

BOOLEAN CLIENT_IsEITScheduleNotificationDisabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsEITScheduleNotificationDisabled());
}

void CLIENT_GetDefaultBackgroundColour(OSDYUVCOLOUR* colour_config)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultBackgroundColour(colour_config);
}

BOOLEAN CLIENT_IsKeepDisplayFormatInPIGWindow(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsKeepDisplayFormatInPIGWindow());
}

BOOLEAN CLIENT_IsOverrideCardRegionID(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsOverrideCardRegionID());
}

STATUS CLIENT_GetCountryCode(COUNTRY_CODE *country_code)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetCountryCode(country_code));
}

USHORT CLIENT_GetOverriddenRegionId(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetOverriddenRegionId());
}

BOOLEAN CLIENT_IsUserProfileEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsUserProfileEnabled());
}

STATUS CLIENT_GetUserPropertyList(UBYTE *num_user_property, void** user_profile)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetUserPropertyList(num_user_property, user_profile));
}

STATUS CLIENT_GetUserMaxServiceBoundary(UBYTE *num_user_list, USER_NVRAM_MAX_SERVICE_BOUNDARY **user_service_boundary)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetUserMaxServiceBoundary(num_user_list, user_service_boundary));
}

void CLIENT_GetStaticRecordedProgramCatalogInfo(int *filter_type, int *sort_type)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_GetStaticRecordedProgramCatalogInfo(filter_type, sort_type);
}

USHORT CLIENT_GetDefaultVODAssetEncodingType(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultVODAssetEncodingType());
}

PUSH_GROUP_NAME_SOURCE CLIENT_GetTargetedPushGroupNameSource(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetTargetedPushGroupNameSource());
}

BOOLEAN CLIENT_IsPinProtectedForInteractiveXpush(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsPinProtectedForInteractiveXpush());
}

BOOLEAN CLIENT_DisablePrivateDataSpecifier(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DisablePrivateDataSpecifier());
}

UBYTE CLIENT_EMMBasedBouquetOffset(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_EMMBasedBouquetOffset());
}

ULONG CLIENT_GetPsuedoPFSchedulingMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetPsuedoPFSchedulingMode());
}

STATUS CLIENT_GetFrontEndsConfiguration(FRONTEND_CONFIGURATION **frontend_config, USHORT *total_frontends)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetFrontEndsConfiguration(frontend_config, total_frontends));
}

STATUS CLIENT_GetLiveTunerReservedLnbModes(uint32_t *total_lnb_modes, uint32_t **live_tuner_reserved_lnb_modes)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetLiveTunerReservedLnbModes(total_lnb_modes, live_tuner_reserved_lnb_modes));
}

BOOLEAN ClientDisableLiveStreamingFor2TunerMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().ClientDisableLiveStreamingFor2TunerMode());
}

UBYTE CLIENT_GetDefaultSlideShowDelay(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultSlideShowDelay());
}

USHORT CLIENT_GetBootUpAdIframeZoneID(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetBootUpAdIframeZoneID());
}

USHORT CLIENT_GetBootUpAdVideoZoneID(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetBootUpAdVideoZoneID());
}

void CLIENT_GetDefaultEPGServiceListInfo(void *srv_list_info)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultEPGServiceListInfo(srv_list_info);
}

SERVICE_CHANNEL_NUM CLIENT_GetDefaultStartupService(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultStartupService());
}

BOOLEAN CLIENT_IsSearchHistoryStoredInNVRAM(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsSearchHistoryStoredInNVRAM());
}

STATUS CLIENT_GetDefaultSubscriptionExpirationConfig(CLIENT_DEFAULT_SE_CONFIG *expiration_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultSubscriptionExpirationConfig(expiration_config));
}

UBYTE CLIENT_GetDefaultAudioRouting(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultAudioRouting());
}

UBYTE CLIENT_GetDefaultTVType(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultTVType());
}

STATUS CLIENT_GetWifiConnectionRetriesConfiguration(CLIENT_WIFI_CONNECTION_CONFIG * wifi_connection_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetWifiConnectionRetriesConfiguration(wifi_connection_config));
}

STATUS CLIENT_GetWifiTimeOutValues(CLIENT_WIFI_TIMEOUT_CONFIG *timeout_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetWifiTimeOutValues(timeout_config));
}

STATUS CLIENT_GetWifiAPConfigParams(CLIENT_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetWifiAPConfigParams(wifi_ap_config_params));
}

STATUS CLIENT_GetWifiAPPreference(CLIENT_WIFI_AP_PREFERENCE *ap_pref)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetWifiAPPreference(ap_pref));
}

STATUS CLIENT_GetDefaultPrepaidServiceExpirationConfig(CLIENT_DEFAULT_PS_CONFIG *expiration_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultPrepaidServiceExpirationConfig(expiration_config));
}

STATUS CLIENT_GetSATCRDevicesInfo(SATCR_DEVICE_INFO** satcr_info, USHORT* size)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSATCRDevicesInfo(satcr_info, size));
}

STATUS CLIENT_GetSubtitlePreferenceOrder(SUBTITLE_STANDARD **lang_std, USHORT *num_item)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSubtitlePreferenceOrder(lang_std, num_item));
}

STATUS CLIENT_GetClosedCaptionFonts(CLIENT_FONT_EX **cc_fonts, USHORT *num_fonts)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetClosedCaptionFonts(cc_fonts, num_fonts));
}

ULONG CLIENT_GetDefaultUserSubtitlePreference(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultUserSubtitlePreference());
}

void CLIENT_GetFDCAPreferredDeliveryTag(UBYTE *pref_delivery_tag)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_GetFDCAPreferredDeliveryTag(pref_delivery_tag);
}

STATUS CLIENT_GetPlayerFDConfiguration(UBYTE fd_id, ULONG *fd_state)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetPlayerFDConfiguration(fd_id, fd_state));
}

USHORT CLIENT_getDefaultTuningDataListSize(USHORT tag)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getDefaultTuningDataListSize(tag));
}

UBYTE CLIENT_GetDefaultPDLPlaybackSetting(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultPDLPlaybackSetting());
}

STATUS CLIENT_GetUpnpMediaServerConfigInfo(CLIENT_UPNP_MEDIASERVER_PROPERTIES *props_data)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetUpnpMediaServerConfigInfo(props_data));
}

STATUS CLIENT_GetMRDVRDeviceSTBFeatureList(UBYTE** feature_list)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetMRDVRDeviceSTBFeatureList(feature_list));
}

STATUS CLIENT_GetUpnpDeviceModelDescSuffix(CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX_TYPE *suffix_id)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetUpnpDeviceModelDescSuffix(suffix_id));
}

STATUS CLIENT_GetONSPCNOrderingRangeEx(ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range, UBYTE *arr_size, ONS_CLIENT_PCN_ORDERING_TYPE *type)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetONSPCNOrderingRangeEx(pcn_range, arr_size, type));
}

USHORT CLIENT_GetNetworkConfigListSize(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNetworkConfigListSize());
}

STATUS CLIENT_GetNetworkInfoConfig(CLIENT_NETWORK_INFO **info, USHORT *no_of_configs)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNetworkInfoConfig(info, no_of_configs));
}

STATUS CLIENT_GetDefaultServerURLConfig(void **server_url_config, USHORT *config_size)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultServerURLConfig(server_url_config, config_size));
}

BOOLEAN CLIENT_IsEITEnabledForThirdPartyServicesInBouquet(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsEITEnabledForThirdPartyServicesInBouquet());
}

ULONG CLIENT_GetUnsubscribedTableInformation(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetUnsubscribedTableInformation());
}

STATUS CLIENT_GetDefaultCustomOSDSettings(ISO639* default_lang)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultCustomOSDSettings(default_lang));
}

STATUS CLIENT_GetApplicationMenuConfig(APP_MENU_BLOCK_DEFAULT_CONFIG *menu_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetApplicationMenuConfig(menu_config));
}

void CLIENT_GetActiveOutputPortConfig(USHORT *default_active_ports)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_GetActiveOutputPortConfig(default_active_ports);
}

STATUS CLIENT_GetDefaultLNBConnectionConfig(void* connection_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultLNBConnectionConfig(connection_config));
}

STATUS CLIENT_GetClosedCaptionConfigParams(void *cc_params)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetClosedCaptionConfigParams(cc_params));
}

BOOLEAN CLIENT_isCCInsertionOnVBIEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_isCCInsertionOnVBIEnabled());
}

BOOLEAN CLIENT_IsADAcquisitionRequiredOnBootUp(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsADAcquisitionRequiredOnBootUp());
}

UBYTE CLIENT_GetFrontPanelDisplaySetting(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetFrontPanelDisplaySetting());
}

ULONG CLIENT_GetUserInactiveTime(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetUserInactiveTime());
}

ULONG CLIENT_GetStandbyLuminosity(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetStandbyLuminosity());
}

void* CLIENT_GetCustomService(UBYTE indx)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetCustomService(indx));
}

UBYTE CLIENT_GetBoxPurchaseMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetBoxPurchaseMode());
}

UBYTE CLIENT_GetServListAcqstnTimeout(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetServListAcqstnTimeout());
}

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
ULONG CLIENT_GetStreamAuxPrivateDataTimeout(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetStreamAuxPrivateDataTimeout());
}

UBYTE CLIENT_GetStreamAuxPrivateDataTableId(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetStreamAuxPrivateDataTableId());
}

UBYTE CLIENT_GetAuxPrivateDataStreamType(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetAuxPrivateDataStreamType());
}
#endif

UBYTE CLIENT_GetResetFavoriteUserID(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetResetFavoriteUserID());
}

AD_DATA_SOURCE CLIENT_GetAdDataSource(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetAdDataSource());
}

USHORT CLIENT_GetBouquetOffsetForHybrid(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetBouquetOffsetForHybrid());
}

BOOLEAN CLIENT_UseBouquetOffsetForIPMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_UseBouquetOffsetForIPMode());
}

USHORT CLIENT_GetBouquetOffsetForIPMCOTTMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetBouquetOffsetForIPMCOTTMode());
}

BOOLEAN CLIENT_IsOpenBATFilteringEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsOpenBATFilteringEnabled());
}

void CLIENT_GetDefaultReminderAttributes(void *reminder_attributes)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultReminderAttributes(reminder_attributes);
}

STATUS CLIENT_GetDefaultTimeBasedMasterBlockConfig(void *time_based_block_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultTimeBasedMasterBlockConfig(time_based_block_config));
}

STATUS CLIENT_GetDefaultTimeBasedServiceBlockConfig(void *time_based_block_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultTimeBasedServiceBlockConfig(time_based_block_config));
}

STATUS CLIENT_GetSeriesDelimeter(SERIES_DELIMITERS *delimiters)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSeriesDelimeter(delimiters));
}

USHORT CLIENT_GetCountForServiceRemoval(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetCountForServiceRemoval());
}

ULONG CLIENT_GetSoftwareDownloadBookingPriority(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSoftwareDownloadBookingPriority());
}

ULONG CLIENT_GetReviewBufferPriority(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetReviewBufferPriority());
}

ULONG CLIENT_GetRemoteBookingPriority(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetRemoteBookingPriority());
}

ULONG CLIENT_GetSupportedPVRCapabalities(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSupportedPVRCapabalities());
}

STATUS CLIENT_GetSecondaryPinControl(USHORT nv_index, void *client_pin_info)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSecondaryPinControl(nv_index, client_pin_info));
}

UBYTE CLIENT_GetContentTransferThreshold(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetContentTransferThreshold());
}

ULONG CLIENT_GetDefaultEnabledUpnpServices(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultEnabledUpnpServices());
}

STATUS CLIENT_GetOCTServerClientOrder(void **oct_server_order)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetOCTServerClientOrder(oct_server_order));
}

USHORT CLIENT_GetDefaultJumpOffsetDuration(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultJumpOffsetDuration());
}

USHORT CLIENT_GetDefaultTrickplayBannerTimeout(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultTrickplayBannerTimeout());
}

STATUS CLIENT_GetDefaultSessionSettings(CLIENT_SESSION_SETTINGS *settings)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultSessionSettings(settings));
}

STATUS CLIENT_GetDbRefreshInfoOnBraodcasterUpdate(DB_REFRESH_INFO **db_refresh_info, USHORT *num_elements)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDbRefreshInfoOnBraodcasterUpdate(db_refresh_info, num_elements));
}

EIT_SOURCE CLIENT_GetEITSource(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetEITSource());
}

STATUS CLIENT_GetDRMASAC4ListenerPortNumber(USHORT *port_num)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDRMASAC4ListenerPortNumber(port_num));
}

STATUS CLIENT_GetDefaultPDLSettings(void *pdl_settings)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultPDLSettings(pdl_settings));
}

SERVICE_CHANNEL_NUM CLIENT_GetPushPsuedoChannelNumber(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetPushPsuedoChannelNumber());
}

STATUS CLIENT_GetServiceTuneBlockParam(SERVICE_TUNE_BLOCK_PARAMS *serv_tune_block_param)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetServiceTuneBlockParam(serv_tune_block_param));
}

UBYTE CLIENT_GetServiceTypeOfDataService(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetServiceTypeOfDataService());
}

STATUS CLIENT_GetFeatureAuthorizationInfo(FEATURE_AUTHORIZATION_INFO *authorization_info)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetFeatureAuthorizationInfo(authorization_info));
}

SERVICE_TYPE_MASK CLIENT_GetPushBlockedServiceTypeMask(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetPushBlockedServiceTypeMask());
}

ULONG CLIENT_GetJitWindow(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetJitWindow());
}

ULONG CLIENT_GetQuickSearchDuration(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetQuickSearchDuration());
}

BOOLEAN CLIENT_IsXPUSHStartTimeBasedDeletionSupported(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsXPUSHStartTimeBasedDeletionSupported());
}

STATUS CLIENT_GetCAExpiryDateTypesSupported(ULONG *expiry_dates_types)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetCAExpiryDateTypesSupported(expiry_dates_types));
}

STATUS CLIENT_GetCardlessOpFeatureSupportList(CLIENT_FEATURE_IN_CARD_LESS **feature_list, USHORT *no_of_configs)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetCardlessOpFeatureSupportList(feature_list, no_of_configs));
}

STATUS CLIENT_GetDefaultSwitchModes(CLIENT_SWITCH_MODES **modes, USHORT *total_modes)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultSwitchModes(modes, total_modes));
}

STATUS CLIENT_GetUnicastDefaultSwdldCtrlFilePath(UBYTE **dld_url)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetUnicastDefaultSwdldCtrlFilePath(dld_url));
}

STATUS CLIENT_GetUnicastDefaultSwdldVersion(USHORT *version)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetUnicastDefaultSwdldVersion(version));
}

STATUS CLIENT_GetDownloadTuningData(USHORT entry_point_index, DELIVERY_DESC *delivery_desc)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDownloadTuningData(entry_point_index, delivery_desc));
}

UBYTE CLIENT_GetEDIDDefaultAudioPreference(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetEDIDDefaultAudioPreference());
}

UBYTE CLIENT_GetDefaultDDOutputPreferred(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultDDOutputPreferred());
}

STATUS CLIENT_GetEdidAudioPreference(UBYTE *pref_list)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetEdidAudioPreference(pref_list));
}

UBYTE CLIENT_GetEdidAudioPrefListSize(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetEdidAudioPrefListSize());
}

UBYTE CLIENT_GetEDIDResolutionPreferenceList(void *preference_list)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetEDIDResolutionPreferenceList(preference_list));
}

UBYTE CLIENT_GetEDIDRefreshRatePreferenceList(void *rf_rate_preference_list)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetEDIDRefreshRatePreferenceList(rf_rate_preference_list));
}

UBYTE CLIENT_GetEDIDDefaultVideoPreference(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetEDIDDefaultVideoPreference());
}

STATUS CLIENT_GetNetworkDevicePriorityList(NW_DEV_PRIORITY_LIST **nw_device_priority, USHORT *priority_array_size)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNetworkDevicePriorityList(nw_device_priority, priority_array_size));
}

STATUS CLIENT_GetDefaultEPGPrefLang(ISO639 *default_epg_pref_lang, UBYTE* no_of_pref_lang)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultEPGPrefLang(default_epg_pref_lang, no_of_pref_lang));
}

STATUS CLIENT_GetDeviceIDTypeForHECommunication(DEVICE_ID_TYPE *device_id_type)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDeviceIDTypeForHECommunication(device_id_type));
}

STATUS CLIENT_GetDeviceIDTypeForRNCCPEIDConfig(DEVICE_ID_TYPE *device_id_type)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDeviceIDTypeForRNCCPEIDConfig(device_id_type));
}

STATUS CLIENT_GetLongKeyPressConfig(LONG_KEY_ACTION_INFO** action_info, ULONG* count)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetLongKeyPressConfig(action_info, count));
}

STATUS CLIENT_GetLongKeyPressDuration(ULONG* duration)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetLongKeyPressDuration(duration));
}

STATUS CLIENT_GetCountryNameFromDVBCountryCode(COUNTRY_CODE *country_code, UBYTE *country_name)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetCountryNameFromDVBCountryCode(country_code, country_name));
}

STATUS CLIENT_GetDefaultPRMServerInfo(OCT_SERVER_INFO *serverInfo)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultPRMServerInfo(serverInfo));
}

STATUS CLIENT_GetDefaultMDRMServerInfo(void *serverInfo)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultMDRMServerInfo(serverInfo));
}

UBYTE CLIENT_GetSkipChannelStartBitOnCardRegion(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSkipChannelStartBitOnCardRegion());
}

UBYTE CLIENT_GetTotalNumOfSkipBitsOnCardRegion(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetTotalNumOfSkipBitsOnCardRegion());
}

STATUS CLIENT_GetIptvCommonTableList(USHORT **table_array_ptr, USHORT *table_array_size)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetIptvCommonTableList(table_array_ptr, table_array_size));
}

STATUS CLIENT_GetIptvNewTsNullConsumerTableList(USHORT **table_array_ptr, USHORT *table_array_size)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetIptvNewTsNullConsumerTableList(table_array_ptr, table_array_size));
}

UBYTE CLIENT_GetMaxNumOfEditableEntryPointSlots(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetMaxNumOfEditableEntryPointSlots());
}

UBYTE* CLIENT_GetEditableEntryPointIndexList(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetEditableEntryPointIndexList());
}

BOOLEAN CLIENT_IsListPostionUpdateRequireOnBootup(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsListPostionUpdateRequireOnBootup());
}

BOOLEAN CLIENT_IsStartupServStoredAsTriplet(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsStartupServStoredAsTriplet());
}

BOOLEAN CLIENT_IsEITAcquisitionEnabledFromSource(EIT_ACQUISITION_SOURCE eit_source)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsEITAcquisitionEnabledFromSource(eit_source));
}

UBYTE CLIENT_GetDefaultStartUpServEnableStatus(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultStartUpServEnableStatus());
}

STATUS CLIENT_IsHEVCServiceAllowed(BOOLEAN *hevc4kAllowed, BOOLEAN *hevcHDAllowed)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsHEVCServiceAllowed(hevc4kAllowed, hevcHDAllowed));
}

STATUS CLIENT_GetPrimeTimeDefaultConfiguration(PRIMETIME_CONFIGURATION *primetime_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetPrimeTimeDefaultConfiguration(primetime_config));
}

BOOLEAN CLIENT_GetIsPPVRecordFromCDAllowed(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetIsPPVRecordFromCDAllowed());
}

BOOLEAN CLIENT_GetIsPPVReminderFromCDAllowed(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetIsPPVReminderFromCDAllowed());
}

UBYTE CLIENT_GetClientDefaultEDIDMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetClientDefaultEDIDMode());
}

UBYTE CLIENT_GetDefaultBootupAdDuration(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultBootupAdDuration());
}

BOOLEAN CLIENT_IsPPVHistoryAllowedForSeriesId(USHORT series_id)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsPPVHistoryAllowedForSeriesId(series_id));
}

BOOLEAN CLIENT_GetIsReadDeviceDescSuffixFromBCA(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetIsReadDeviceDescSuffixFromBCA());
}

STATUS CLIENT_GetLinearEventsExpiryDateTypesSupported(ULONG *expiry_dates_types)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetLinearEventsExpiryDateTypesSupported(expiry_dates_types));
}

STATUS CLIENT_GetDefaultConnectionManagerConfig(CONNECTION_MANAGER_CONFIG* config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultConnectionManagerConfig(config));
}

STATUS CLIENT_GetNVRAMAreaTypeRemoveList(USHORT *no_of_items, void **remove_list)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNVRAMAreaTypeRemoveList(no_of_items, remove_list));
}

UBYTE CLIENT_GetDefaultParentalRating(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultParentalRating());
}

STATUS CLIENT_GetSATCRActualUserBandSequence(ULONG *actualUBSequence)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSATCRActualUserBandSequence(actualUBSequence));
}

UBYTE CLIENT_GetDefaultSatCrUBConfigSet(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultSatCrUBConfigSet());
}

STATUS CLIENT_GetDefaultNoSignalDescData(UBYTE *default_len, UBYTE *default_desc_data)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultNoSignalDescData(default_len, default_desc_data));
}

STATUS CLIENT_GetDefaultRecommendationSettings(STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultRecommendationSettings(recommendation_settings));
}

STATUS CLIENT_GetDefaultEULASettings(USHORT client_index, EULA_STATUS *eula_status)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultEULASettings(client_index, eula_status));
}

STATUS CLIENT_GetEULASettingsIndex(EULA_TYPE eula_type, USHORT *client_index)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetEULASettingsIndex(eula_type, client_index));
}

STATUS CLIENT_GetDefaultMOCASettings(STORAGE_MOCA_SETTINGS *moca_settings)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultMOCASettings(moca_settings));
}

STATUS CLIENT_GetCryptoSeedKeyPair(CLIENT_CRYPTO_SEED_KEY_PAIR *moca_seed_key_pair)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetCryptoSeedKeyPair(moca_seed_key_pair));
}

STATUS CLIENT_GetDefaultNUANCESettings(STORAGE_NUANCE_SETTINGS *nuance_settings)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultNUANCESettings(nuance_settings));
}

UBYTE CLIENT_GetWatermarkUniqueIdentifier(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetWatermarkUniqueIdentifier());
}

BOOLEAN CLIENT_IsEditableEntryPoint(USHORT entry_point_index)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsEditableEntryPoint(entry_point_index));
}

BOOLEAN CLIENT_IsRollBackBackupInFFSRequired(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsRollBackBackupInFFSRequired());
}

BOOLEAN ClientEnableFavouriteListAMSLoggingOnBootup(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().ClientEnableFavouriteListAMSLoggingOnBootup());
}

STATUS Client_GetDefaultMulticastHosts(MULTICAST_HOST_NAME_PORT *multicastHostNameAndPortInfo)
{
    return (GetInstance<AppEngine_clientCfgMock>().Client_GetDefaultMulticastHosts(multicastHostNameAndPortInfo));
}

STATUS Client_GetDefaultSATCRDeviceInfo(USHORT satcr_device_mode, USHORT *satcr_device_port_no)
{
    return (GetInstance<AppEngine_clientCfgMock>().Client_GetDefaultSATCRDeviceInfo(satcr_device_mode, satcr_device_port_no));
}

STATUS CLIENT_GetIpcSwDownloadConfig(DLDMGWMHC_CONFIG *ipc_sw_dld_config)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetIpcSwDownloadConfig(ipc_sw_dld_config));
}

STATUS CLIENT_GetSwUpgradeSourceInfo(void *upgrade_src_info)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSwUpgradeSourceInfo(upgrade_src_info));
}

USHORT CLIENT_GetDefaultDeliveryRegionId(LNB_DEVICE lnb_mode)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultDeliveryRegionId(lnb_mode));
}

ULONG CLIENT_GetDefaultBSLCOMMTableId(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultBSLCOMMTableId());
}

BOOLEAN CLIENT_GetForceSyncConfig(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetForceSyncConfig());
}

BOOLEAN CLIENT_GetGreenFactoryConfig(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetGreenFactoryConfig());
}

CLOUD_SYNC_FEATURE_MASK CLIENT_GetCloudSyncFeatureMask(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetCloudSyncFeatureMask());
}

STATUS CLIENT_GetDefaultNwIfaceStatusList(void **iface_config, USHORT *num_of_iface)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultNwIfaceStatusList(iface_config, num_of_iface));
}

STATUS CLIENT_GetDefaultMGWStaticIPNWParams(NETWORK_PARAMETERS *net_param)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultMGWStaticIPNWParams(net_param));
}

ULONG CLIENT_GetDigitalLnbValues(ULONG signal_frequency, UBYTE lnb_type, UBYTE polarisation)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDigitalLnbValues(signal_frequency, lnb_type, polarisation));
}

STATUS Client_AutoStandRebootConfig(AUTO_STANDBY_REBOOT_CONFIG *standbyConfigInfo)
{
    return (GetInstance<AppEngine_clientCfgMock>().Client_AutoStandRebootConfig(standbyConfigInfo));
}

uint32_t Client_GetTimeOffsetForIpOperatingMode(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().Client_GetTimeOffsetForIpOperatingMode());
}

void CLIENT_GetConfiguredNetworkInterfacesForHBM(UBYTE *no_of_interfaces, UBYTE ***interfaceList)
{
    GetInstance<AppEngine_clientCfgMock>().CLIENT_GetConfiguredNetworkInterfacesForHBM(no_of_interfaces, interfaceList);
}

UBYTE CLIENT_GetLocalPVREnabledStatus(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetLocalPVREnabledStatus());
}

STATUS CLIENT_IsStaticPVRWhiteListEnabled(UBYTE *is_whitelist_enabled)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsStaticPVRWhiteListEnabled(is_whitelist_enabled));
}

STATUS CLIENT_getDefaultDCSSTuningData(USHORT entry_point_index, DELIVERY_DESC *delivery_desc)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getDefaultDCSSTuningData(entry_point_index, delivery_desc));
}

UBYTE CLIENT_GetDefaultEPGTransparencyLevel(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultEPGTransparencyLevel());
}

USHORT CLIENT_GetDefaultHomeScreenTimeout(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultHomeScreenTimeout());
}

STATUS CLIENT_getActionDelayDuration(CLIENT_ID_FOR_RANDOM_DELAY client_id, uint32_t *client_config_delay_duration)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getActionDelayDuration(client_id, client_config_delay_duration));
}

STATUS CLIENT_GetIvpParentalMappingTable(USHORT *ivp_pr_value, USHORT *card_pr_value, USHORT* size)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetIvpParentalMappingTable(ivp_pr_value, card_pr_value, size));
}

BOOLEAN CLIENT_ExitInteractiveForUnhandledViewingProblem(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_ExitInteractiveForUnhandledViewingProblem());
}

ULONG CLIENT_GetInteractiveExitViewingProblems(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetInteractiveExitViewingProblems());
}

BOOLEAN CLIENT_IsReminderAcceptByDefaultEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsReminderAcceptByDefaultEnabled());
}

STATUS CLIENT_getDefaultDCSSReProgramStageVersion(STORAGE_ODU_REPROGRAM_INFO *dcss_reprog_stage_info)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_getDefaultDCSSReProgramStageVersion(dcss_reprog_stage_info));
}

uint32_t CLIENT_GetSubstitutionTriggerDelay(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSubstitutionTriggerDelay());
}

ULONG CLIENT_GetNumInvalidTranspondersInNIT(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNumInvalidTranspondersInNIT());
}

UBYTE CLIENT_GetNVRAMInitRetryCount(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNVRAMInitRetryCount());
}

BOOLEAN CLIENT_IsSkipChannelByAuthStatusFromMasterSource(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsSkipChannelByAuthStatusFromMasterSource());
}

BOOLEAN CLIENT_IsSecureVideoPipelineEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsSecureVideoPipelineEnabled());
}

BOOLEAN CLIENT_IsUserAgentWithSTBIdentityEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsUserAgentWithSTBIdentityEnabled());
}

STATUS CLIENT_GetDefaultCurrencyCode(CLIENT_CURRENCY_CODE *currency_code)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultCurrencyCode(currency_code));
}

STATUS CLIENT_GetDefaultSubscriberUri(UBYTE *uri_str, ULONG uri_length)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultSubscriberUri(uri_str, uri_length));
}

STATUS CLIENT_GetDefaultStbId(UBYTE *stb_id, ULONG length)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultStbId(stb_id, length));
}

STATUS CLIENT_GetAccountBalanceBitPositions(UBYTE *display_bit_pos, UBYTE *calculate_bit_pos)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetAccountBalanceBitPositions(display_bit_pos, calculate_bit_pos));
}

BOOLEAN CLIENT_IsNDSCasWhiteListEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsNDSCasWhiteListEnabled());
}

STATUS CLIENT_GetNDSCasWhiteList(USHORT *nds_cas_white_list, USHORT* size)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetNDSCasWhiteList(nds_cas_white_list, size));
}

BOOLEAN CLIENT_ControlNdsGFXClients(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_ControlNdsGFXClients());
}

BOOLEAN CLIENT_IsNativeSystemUIEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsNativeSystemUIEnabled());
}

STATUS CLIENT_GetKeyEventMappingForEPG(KEY_MAPPING_INFO** key_mapping_info, UBYTE* count)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetKeyEventMappingForEPG(key_mapping_info, count));
}

STATUS CLIENT_GetVirtualKeyEventList(ULONG** virtual_key_event_list, UBYTE* count)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetVirtualKeyEventList(virtual_key_event_list, count));
}

USHORT Client_MaxDigitInChannelNumber(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().Client_MaxDigitInChannelNumber());
}

STATUS CLIENT_GetAppBootonSuspendValidationList(UBYTE *num_criteria, APP_BOOTON_SUSPEND_CRITERIA_TYPE *launch_criteria)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetAppBootonSuspendValidationList(num_criteria, launch_criteria));
}

BOOLEAN CLIENT_IsRcuSWUpdateSupported(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsRcuSWUpdateSupported());
}

uint32_t CLIENT_GetBTDiscoveryTimeout(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetBTDiscoveryTimeout());
}

int32_t CLIENT_IsServicesFoundNotificationEnabledPerTS(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsServicesFoundNotificationEnabledPerTS());
}

BOOLEAN CLIENT_DCSSLNBReprogramScanRequired(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_DCSSLNBReprogramScanRequired());
}

BOOLEAN CLIENT_IsConnectedBlockedChannelImplEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsConnectedBlockedChannelImplEnabled());
}

BOOLEAN CLIENT_GetDolbyDigitalEnableStatusFromMW(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDolbyDigitalEnableStatusFromMW());
}

BOOLEAN CLIENT_IsSwDownloadEMMFromPersistenceEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsSwDownloadEMMFromPersistenceEnabled());
}

STATUS CLIENT_GetSwDownloadEMMExpiryDuration(ULONG *emm_expiry_duration)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSwDownloadEMMExpiryDuration(emm_expiry_duration));
}

BOOLEAN CLIENT_IsSwDownloadEMMFromRAMEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsSwDownloadEMMFromRAMEnabled());
}

BOOLEAN CLIENT_IsParentalMigrationSupported(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsParentalMigrationSupported());
}

STATUS CLIENT_GetParentalMigrationMappingTable(UBYTE *old_threshold_values, UBYTE *new_threshold_values, UBYTE* count)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetParentalMigrationMappingTable(old_threshold_values, new_threshold_values, count));
}

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
STATUS CLIENT_GetSupportedAppList(UBYTE *num_apps, PREINTOTTAPPS_SUPPORTED_APP_INFO supported_app_Name_list[OTTAPPS_MAX_SUPPORTED_APP_NAMES])
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetSupportedAppList(num_apps, supported_app_Name_list));
}

STATUS CLIENT_GetAppVersionRetryCount(USHORT *num_retry)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetAppVersionRetryCount(num_retry));
}

STATUS CLIENT_GetAppVersionRetryInterval(USHORT *retry_interval)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetAppVersionRetryInterval(retry_interval));
}

STATUS CLIENT_GetAppVersionCacheInterval(USHORT *cache_interval_min)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetAppVersionCacheInterval(cache_interval_min));
}

STATUS CLIENT_GetWebHostedAppPrefix(UBYTE **web_hosted_app_prefix)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetWebHostedAppPrefix(web_hosted_app_prefix));
}
#endif

void Client_GetOffsetValuesForCovertFP(COVERTFP_OFFSET *offsetvalue)
{
    GetInstance<AppEngine_clientCfgMock>().Client_GetOffsetValuesForCovertFP(offsetvalue);
}

BOOLEAN Client_GetDefaultWifiAPBssidCheckAllowedStatus(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().Client_GetDefaultWifiAPBssidCheckAllowedStatus());
}

BOOLEAN Client_GetWifiAPInfoWithoutMacDependency(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().Client_GetWifiAPInfoWithoutMacDependency());
}

STATUS CLIENT_GetDefaultSATCRDeviceInfoIndex(USHORT satcr_nvram_index, USHORT *satcr_default_client_info_index)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultSATCRDeviceInfoIndex(satcr_nvram_index, satcr_default_client_info_index));
}

STATUS CLIENT_GetTimeZoneInfo(UBYTE **tz_softlink_path, UBYTE **tz_prefix_path, TIME_ZONE_COUNTRY_DATA **timeZone_data, ULONG *max_country)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetTimeZoneInfo(tz_softlink_path, tz_prefix_path, timeZone_data, max_country));
}

BOOLEAN CLIENT_IsTSBasedServiceFilteringEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsTSBasedServiceFilteringEnabled());
}

STATUS CLIENT_GetDefaultOnScreenLangEnable(UBYTE *lang_enabled)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultOnScreenLangEnable(lang_enabled));
}

STATUS CLIENT_GetLinkageTypePerFeature(TABLE_TYPE_LINKAGE_DESC table_type, LINKAGE_DESC_DATA linkage_data, UBYTE *linkage_type)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetLinkageTypePerFeature(table_type, linkage_data, linkage_type));
}

int32_t Client_GetLoaderVersionForWiFiMeshRoamingSuport(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().Client_GetLoaderVersionForWiFiMeshRoamingSuport());
}

ULONG CLIENT_GetWifiAutoSwitchDelayDuration(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetWifiAutoSwitchDelayDuration());
}

ULONG CLIENT_GetDefaultCloudSyncFlag(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultCloudSyncFlag());
}

BOOLEAN CLIENT_IsRcuSwVersionVendorIdIgnored(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsRcuSwVersionVendorIdIgnored());
}

BOOLEAN Client_GetProvisiongUpdateFlag(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().Client_GetProvisiongUpdateFlag());
}

STATUS CLIENT_GetDefaultPeriodicRebootSettings(PERIODIC_REBOOT_SETTINGS *settings)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetDefaultPeriodicRebootSettings(settings));
}

STATUS CLIENT_GetFallbackTSScanIndexRange(UBYTE *start_index, UBYTE *end_index)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetFallbackTSScanIndexRange(start_index, end_index));
}

BOOLEAN CLIENT_IsFallbackTSScanEnabled(void)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_IsFallbackTSScanEnabled());
}

STATUS CLIENT_GetModemConfigParam(MODEM_PARAMS *modem_param)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetModemConfigParam(modem_param));
}

STATUS CLIENT_GetCommercialIconInfo(CLIENT_COMMERCIAL_ICON_INFO *commercial_icon_cfg)
{
    return (GetInstance<AppEngine_clientCfgMock>().CLIENT_GetCommercialIconInfo(commercial_icon_cfg));
}

} // extern "C"