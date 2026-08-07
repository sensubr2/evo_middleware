/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */
/**
 * ============================
 * Client_CfgCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 24-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L2 Test cases
    for Client_Cfg APIs. it uses Unique class object to handle C to CPP call transition.
 */

#include "Client_CfgCommonMock.h"

extern "C" {

STATUS CLIENT_GetDeafultAutoHWTestSettings(AUTO_HW_TEST_SETTINGS* auto_hw_test_settings)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDeafultAutoHWTestSettings(auto_hw_test_settings));
}

STATUS CLIENT_InitialiseDefaultFolders(void **folder)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_InitialiseDefaultFolders(folder));
}

USHORT CLIENT_GetPrimaryBroadcasterNetworkId(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetPrimaryBroadcasterNetworkId());
}

STATUS CLIENT_GetBroadcasterNetworkIdList(USHORT **nw_ids, UBYTE *no_of_nw_ids)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetBroadcasterNetworkIdList(nw_ids, no_of_nw_ids));
}

USHORT CLIENT_EntryPointType(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_EntryPointType());
}

UBYTE* CLIENT_DefaultEntryPointName(USHORT entry_point_index)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultEntryPointName(entry_point_index));
}

USHORT CLIENT_DefaultStartupEntryPointIndex(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultStartupEntryPointIndex());
}

USHORT CLIENT_DefaultRegionId(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultRegionId());
}

SHORT CLIENT_DefaultLocalTimeOffsetMins(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultLocalTimeOffsetMins());
}

USHORT CLIENT_DefaultBannerTimeoutSecs(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultBannerTimeoutSecs());
}

USHORT CLIENT_DefaultBookedProgramAlertTime(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultBookedProgramAlertTime());
}

UBYTE CLIENT_DefaultAutoTuneOption(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultAutoTuneOption());
}

UBYTE CLIENT_DefaultNoSubtitlesOnSameAudioOption(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultNoSubtitlesOnSameAudioOption());
}

UBYTE CLIENT_DefaultUrgentMailOn(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultUrgentMailOn());
}

BYTE CLIENT_DefaultPercentageVolLevel(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultPercentageVolLevel());
}

UBYTE CLIENT_DefaultUHFChannel(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultUHFChannel());
}

USHORT CLIENT_NumClientFonts(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_NumClientFonts());
}

STATUS CLIENT_GetClientFont(USHORT font_index, CLIENT_FONT_EX* client_font)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetClientFont(font_index, client_font));
}

USHORT CLIENT_GetEMMRebootWaitTime(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetEMMRebootWaitTime());
}

SUBTITLE_FONTS* CLIENT_GetDynamicFontList(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDynamicFontList());
}

USHORT CLIENT_GetNumDynamicFontsInList(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNumDynamicFontsInList());
}

USHORT CLIENT_NumITVClientFonts(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_NumITVClientFonts());
}

STATUS CLIENT_GetITVClientFont(USHORT font_index, CLIENT_FONT_EX* client_font)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetITVClientFont(font_index, client_font));
}

STATUS CLIENT_getDefaultTuningData(USHORT entry_point_index, DELIVERY_DESC* delivery_desc)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getDefaultTuningData(entry_point_index, delivery_desc));
}

STATUS CLIENT_getDefaultAudioPrefLang(ISO639* audio_pref_lang)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getDefaultAudioPrefLang(audio_pref_lang));
}

STATUS CLIENT_getDefaultSubtitlePrefLang(ISO639* subtitle_pref_lang)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getDefaultSubtitlePrefLang(subtitle_pref_lang));
}

STATUS CLIENT_getDefaultBoxLang(ISO639* def_box_long)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getDefaultBoxLang(def_box_long));
}

STATUS CLIENT_getDefaultLnbConfig(LNB_CONFIG* lnb_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getDefaultLnbConfig(lnb_config));
}

TV_ASPECT_RATIOS CLIENT_DefaultAspectRatio(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultAspectRatio());
}

CHANNEL_MODE CLIENT_DefaultUHFBandPlan(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultUHFBandPlan());
}

DEF_LINE_STD CLIENT_DefaultLineStd(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultLineStd());
}

LONG CLIENT_GetDeletionMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDeletionMode());
}

LONG CLIENT_GetReviewBufferDuration(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetReviewBufferDuration());
}

LONG CLIENT_GetStartRecordGuardTime(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetStartRecordGuardTime());
}

LONG CLIENT_GetEndRecordGuardTime(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetEndRecordGuardTime());
}

USHORT CLIENT_GetRBStartTime(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetRBStartTime());
}

LONG CLIENT_GetRecordAllowedLatency(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetRecordAllowedLatency());
}

ULONG CLIENT_GetUserExplicitEventBookingPriority(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetUserExplicitEventBookingPriority());
}

USHORT CLIENT_GetTunerConflictTimeout(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetTunerConflictTimeout());
}

USHORT CLIENT_GetDiskConflictManualModeTimeout(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDiskConflictManualModeTimeout());
}

USHORT CLIENT_GetDiskConflictWarningModeTimeout(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDiskConflictWarningModeTimeout());
}

BOOLEAN CLIENT_Multi_Digital_Audio_Ports_Supported(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_Multi_Digital_Audio_Ports_Supported());
}

UBYTE CLIENT_GetDefaultIEC958OutputPref(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultIEC958OutputPref());
}

UBYTE CLIENT_GetDefaultHDMIOutputPref(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultHDMIOutputPref());
}

UBYTE CLIENT_GetDefaultDolbydigitalEnableStatus(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultDolbydigitalEnableStatus());
}

UBYTE CLIENT_GetDefaultDolbydigitalOutputmode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultDolbydigitalOutputmode());
}

UBYTE* CLIENT_GetDefaultEpgBuffer(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultEpgBuffer());
}

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
void CLIENT_GetNVRAMMapperDetails(UBYTE *mapper_elements, void **nvram_mapper)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNVRAMMapperDetails(mapper_elements, nvram_mapper);
}

STATUS CLIENT_GetNVRAMIdOrder(USHORT *no_of_itemids, void **nvram_item_id)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNVRAMIdOrder(no_of_itemids, nvram_item_id));
}
#endif

UBYTE CLIENT_GetNvramUpdateParamsVersion(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNvramUpdateParamsVersion());
}

STATUS CLIENT_GetXTVEventPrivateDataItemOrder(USHORT *num_of_item, USHORT **xtv_private_item_id)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetXTVEventPrivateDataItemOrder(num_of_item, xtv_private_item_id));
}

STATUS CLIENT_GetClientLnbConfigByIndex(USHORT client_index, LNB_CONFIG_EX* lnb_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetClientLnbConfigByIndex(client_index, lnb_config));
}

STATUS CLIENT_GetClientNetworkInfo(USHORT network_id, CLIENT_NETWORK_INFO *info)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetClientNetworkInfo(network_id, info));
}

STATUS CLIENT_GetClientNetworkInfoByIndex(USHORT client_index, CLIENT_NETWORK_INFO *info)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetClientNetworkInfoByIndex(client_index, info));
}

STATUS CLIENT_GetClientNetworkInfoByNetworkID(USHORT network_id, CLIENT_NETWORK_INFO *info)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetClientNetworkInfoByNetworkID(network_id, info));
}

STATUS CLIENT_GetClientDefaultScartScreenFormat(SCART_PIN8_LEVELS *vcr_pin8_level, SCART_PIN8_LEVELS *tv_pin8_level)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetClientDefaultScartScreenFormat(vcr_pin8_level, tv_pin8_level));
}

STATUS CLIENT_GetClientDefaultScartVideoFormat(SCART_VIDEO_FORMATS *vcr_video_format, SCART_VIDEO_FORMATS *tv_video_format)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetClientDefaultScartVideoFormat(vcr_video_format, tv_video_format));
}

BOOLEAN CLIENT_NdsCardRequiredForCam(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_NdsCardRequiredForCam());
}

VIDEO_STANDARDS CLIENT_DefaultVideoStandardType(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultVideoStandardType());
}

ULONG CLIENT_GetTeletextDefaultTransparencyLevel(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetTeletextDefaultTransparencyLevel());
}

VIDEO_STOP_MODES CLIENT_GetVideoStopMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetVideoStopMode());
}

USHORT CLIENT_GetActiveHDPort(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetActiveHDPort());
}

UBYTE CLIENT_GetHdAspectRatio(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetHdAspectRatio());
}

BOOLEAN CLIENT_IsWaitForFastLoadCompleteOnBootUp(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsWaitForFastLoadCompleteOnBootUp());
}

BOOLEAN CLIENT_IsNotifyFastLoadCompleteOnBootUp(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsNotifyFastLoadCompleteOnBootUp());
}

STATUS CLIENT_FastLoadCompleteDays(EIT_SCHED_DAYS *fast_load_days)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_FastLoadCompleteDays(fast_load_days));
}

UBYTE CLIENT_GetHdDisplayFormat(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetHdDisplayFormat());
}

BOOLEAN CLIENT_IsHDSupported(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsHDSupported());
}

void CLIENT_GetScreenOffset(USHORT *vertical_offset, USHORT *horizontal_offset)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_GetScreenOffset(vertical_offset, horizontal_offset);
}

UBYTE CLIENT_GetDefaultVideoMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultVideoMode());
}

LONG CLIENT_GetLivePriority(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetLivePriority());
}

ULONG CLIENT_GetDownloadSpoofing_OUI_SSU_ProviderValue(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDownloadSpoofing_OUI_SSU_ProviderValue());
}

TABLE_TYPE_LINKAGE_DESC CLIENT_GetDownloadSpoofing_OUI_SSU_Table_Type(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDownloadSpoofing_OUI_SSU_Table_Type());
}

STATUS CLIENT_GetClientNetworkConfigByIndex(USHORT client_index, CLIENT_NETWORK_CONFIG* client_network_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetClientNetworkConfigByIndex(client_index, client_network_config));
}

USHORT CLIENT_GetClientDiseqCModeByIndex(USHORT client_index, DISEQC_MODE* diseqc_mode)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetClientDiseqCModeByIndex(client_index, diseqc_mode));
}

USHORT CLIENT_GetFTABaseChannelNumber(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetFTABaseChannelNumber());
}

STATUS CLIENT_getPPVPasswordStatus(UBYTE *PPV_password_on)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getPPVPasswordStatus(PPV_password_on));
}

STATUS CLIENT_GetDefaultPinStatus(UBYTE *default_pin_status)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultPinStatus(default_pin_status));
}

BOOLEAN CLIENT_GetDefaultIRReceiverControlStatus(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultIRReceiverControlStatus());
}

BOOLEAN CLIENT_IsAudioTypePrefOverLanguage(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsAudioTypePrefOverLanguage());
}

SAT_GENERIC_TUNING_MODE CLIENT_GetSatelliteTuningMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSatelliteTuningMode());
}

void CLIENT_IsSubtitleEnabledStatus(BOOLEAN *subtitle)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_IsSubtitleEnabledStatus(subtitle);
}

STATUS CLIENT_GetDefaultSiLanguagePref(ISO639* arg_default_si_lang)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultSiLanguagePref(arg_default_si_lang));
}

UBYTE CLIENT_GetIEC958AudioDelay(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetIEC958AudioDelay());
}

UBYTE CLIENT_GetHDMIAudioDelay(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetHDMIAudioDelay());
}

UBYTE CLIENT_GetDefaultIRUnitProtocol(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultIRUnitProtocol());
}

void* CLIENT_GetBissWord(USHORT biss_word_index)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetBissWord(biss_word_index));
}

BOOLEAN CLIENT_IsFirstTimeInstallationNeeded(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsFirstTimeInstallationNeeded());
}

STATUS CLIENT_getDefaultCALanguage(ISO639 *ca_lang)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getDefaultCALanguage(ca_lang));
}

BOOLEAN CLIENT_IsMultipleGoForSubtitleEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsMultipleGoForSubtitleEnabled());
}

STATUS CLIENT_DefaultIPConfig(CLIENT_IPCONFIG_CONTROL* ip_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultIPConfig(ip_config));
}

BOOLEAN CLIENT_IsIPConfigSupportEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsIPConfigSupportEnabled());
}

ULONG CLIENT_GetDefaultRecurringBookingPriority(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultRecurringBookingPriority());
}

STATUS CLIENT_GetReturnpathDetails(RETURN_PATH_CFG_STRUCT *cfg)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetReturnpathDetails(cfg));
}

STATUS CLIENT_GetReturnpathAvailabilityDetails(RETURN_PATH_CFG_STRUCT *cfg)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetReturnpathAvailabilityDetails(cfg));
}

ULONG CLIENT_GetDefaultTtxtSubtitleTransparency(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultTtxtSubtitleTransparency());
}

BOOLEAN CLIENT_IsUpdateAudioControlSettingsRequired(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsUpdateAudioControlSettingsRequired());
}

BOOLEAN CLIENT_IsAutoScanOnStartupEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsAutoScanOnStartupEnabled());
}

ULONG CLIENT_GetDefaultExpirationTime(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultExpirationTime());
}

ULONG CLIENT_GetDefaultPPVPushExpirationTime(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultPPVPushExpirationTime());
}

LONG CLIENT_GetHDDSpinDownDeviceID(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetHDDSpinDownDeviceID());
}

STATUS CLIENT_GetOCTConfigParam(OOB_CONFIG_PARAM *oob_config_param)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetOCTConfigParam(oob_config_param));
}

BOOLEAN CLIENT_IsPPCConfigSupportEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsPPCConfigSupportEnabled());
}

STATUS CLIENT_GetDefaultPPCConfig(CLIENT_PPCCONFIG_CONTROL* ppc_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultPPCConfig(ppc_config));
}

ULONG CLIENT_GetDefaultPPVExpirationDuration(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultPPVExpirationDuration());
}

STATUS CLIENT_GetDefaultAutoStandbySettings(void *settings)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultAutoStandbySettings(settings));
}

LONG CLIENT_GetOtherNetworkServicesStorage(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetOtherNetworkServicesStorage());
}

USHORT CLIENT_GetFlashRecordWriteThreshold(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetFlashRecordWriteThreshold());
}

UBYTE CLIENT_GetFFSFTAFileVersion(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetFFSFTAFileVersion());
}

STATUS CLIENT_GetInteractiveExitKey(ULONG **itv_exit_event_list, USHORT *itv_exit_key_count)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetInteractiveExitKey(itv_exit_event_list, itv_exit_key_count));
}

STATUS CLIENT_GetITVExitMultikey(ULONG **itv_exit_multikey_list, USHORT *itv_exit_multikey_count)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetITVExitMultikey(itv_exit_multikey_list, itv_exit_multikey_count));
}

USHORT CLIENT_GetNITCableVODotherNetworkId(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNITCableVODotherNetworkId());
}

STATUS CLIENT_GetDefaultFavUserName(USHORT user_index, UBYTE *user_name)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultFavUserName(user_index, user_name));
}

BOOLEAN CLIENT_IsAutoFECEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsAutoFECEnabled());
}

BOOLEAN CLIENT_XTV_General_Settings_Supported(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_XTV_General_Settings_Supported());
}

BOOLEAN CLIENT_Dolby_Digital_Settings_Supported(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_Dolby_Digital_Settings_Supported());
}

BOOLEAN CLIENT_HD_Settings_Supported(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_HD_Settings_Supported());
}

BOOLEAN CLIENT_Audio_Control_Supported(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_Audio_Control_Supported());
}

BOOLEAN CLIENT_SCART_Settings_Supported(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_SCART_Settings_Supported());
}

ULONG CLIENT_GetMaxAllowedBookmarks(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetMaxAllowedBookmarks());
}

BOOLEAN CLIENT_MDUSateliteDeliveryForFTAEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_MDUSateliteDeliveryForFTAEnabled());
}

USHORT CLIENT_MDUDefaultSateliteDeliveryRegionID(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_MDUDefaultSateliteDeliveryRegionID());
}

BOOLEAN CLIENT_NDSHybridModulaionForDVBS2Enabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_NDSHybridModulaionForDVBS2Enabled());
}

BOOLEAN CLIENT_IsSignedNITEnable(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsSignedNITEnable());
}

USHORT CLIENT_GetDefaultVideoDisplayMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultVideoDisplayMode());
}

BOOLEAN CLIENT_IsRegionIdFromCardSupported(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsRegionIdFromCardSupported());
}

ULONG CLIENT_GetMaxAllowedNumPushEvents(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetMaxAllowedNumPushEvents());
}

STATUS CLIENT_GetTestNetworkId(USHORT *test_network_id)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetTestNetworkId(test_network_id));
}

BOOLEAN CLIENT_IsVolumeCompensationEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsVolumeCompensationEnabled());
}

UBYTE CLIENT_GetDefaultCallerIDDisplayDuration(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultCallerIDDisplayDuration());
}

STATUS CLIENT_GetSatelliteName(DELIVERY_DESC tuning_data, UBYTE* satellite_name)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSatelliteName(tuning_data, satellite_name));
}

BOOLEAN CLIENT_DisableSubtitlesInDefaultLanguage(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DisableSubtitlesInDefaultLanguage());
}

ULONG CLIENT_GetSoftwareDownloadStandbyWaitTime(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSoftwareDownloadStandbyWaitTime());
}

ULONG CLIENT_GetXTVSuppressionExpiryTimeInSecs(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetXTVSuppressionExpiryTimeInSecs());
}

BOOLEAN CLIENT_IsBoxInfoEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsBoxInfoEnabled());
}

UBYTE CLIENT_GetDefaultLNBMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultLNBMode());
}

STATUS CLIENT_GetUserNvramResetItemList(void *reset_item_list)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetUserNvramResetItemList(reset_item_list));
}

ULONG CLIENT_MonitorSITableLoadStatusWhileScanning(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_MonitorSITableLoadStatusWhileScanning());
}

USHORT CLIENT_GetInvalidPseudoChannelNumber(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetInvalidPseudoChannelNumber());
}

BOOLEAN CLIENT_IsPostProcessingRequiredForCableScan(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsPostProcessingRequiredForCableScan());
}

BOOLEAN CLIENT_IsDynamicUpdationOfHomeTSRefEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsDynamicUpdationOfHomeTSRefEnabled());
}

BOOLEAN CLIENT_IsSIAcquisitionSupportedForOtherNetwork(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsSIAcquisitionSupportedForOtherNetwork());
}

STATUS CLIENT_GetDefaultPinControl(UBYTE *triesleft, UBYTE *timeleft)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultPinControl(triesleft, timeleft));
}

BOOLEAN CLIENT_IsBATServicesSubsetOfOtherNetwork(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsBATServicesSubsetOfOtherNetwork());
}

STATUS CLIENT_GetBroadcasterHiddenLCN(USHORT *lcn)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetBroadcasterHiddenLCN(lcn));
}

BOOLEAN CLIENT_IsUserMonitoringEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsUserMonitoringEnabled());
}

STATUS CLIENT_GetSecondaryPinControlItemOrder(USHORT *no_of_itemids, void **item_id)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSecondaryPinControlItemOrder(no_of_itemids, item_id));
}

STATUS CLIENT_GetPinControlTypeOrder(USHORT *no_of_items, void **item_type)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetPinControlTypeOrder(no_of_items, item_type));
}

BOOLEAN CLIENT_IsXtvSupportReqInCardlessOp(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsXtvSupportReqInCardlessOp());
}

STATUS CLIENT_GetOtherNetworkServicesPCNOrderingRange(USHORT range_idx, ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range, ONS_CLIENT_PCN_ORDERING_TYPE *type)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx, pcn_range, type));
}

STATUS CLIENT_GetOCTServerClientIndex(LONG oct_server_type, UBYTE *client_server_index)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetOCTServerClientIndex(oct_server_type, client_server_index));
}

STATUS CLIENT_GetServerPortOffset(OCT_SERVER_TYPE oct_server_type, USHORT *offset)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetServerPortOffset(oct_server_type, offset));
}

STATUS CLIENT_GetDefaultOCTServerInfo(LONG oct_server_type, void *serverInfo)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultOCTServerInfo(oct_server_type, serverInfo));
}

BOOLEAN CLIENT_IsSoftwareDownloadNotificationReq(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsSoftwareDownloadNotificationReq());
}

ONS_CONTENT_TAG CLIENT_GetONSFlashStorageContentTag(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetONSFlashStorageContentTag());
}

BOOLEAN CLIENT_IsStorageDeviceInfoEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsStorageDeviceInfoEnabled());
}

ULONG CLIENT_GetActiveToPassiveStandbyDuration(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetActiveToPassiveStandbyDuration());
}

BOOLEAN CLIENT_IsPassiveStandbyEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsPassiveStandbyEnabled());
}

void CLIENT_GetDefaultScreenSaverSettings(APPMGR_SCREENSAVER_SETTINGS *scr_saver_settings)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultScreenSaverSettings(scr_saver_settings);
}

USHORT CLIENT_getNumOfDefaultMulticastAddress(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getNumOfDefaultMulticastAddress());
}

STATUS CLIENT_getDefaultMuticastAddressList(USHORT multicast_info_index, USHORT *prov_info_type, PROVISION_INFORMATION *prov_info)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getDefaultMuticastAddressList(multicast_info_index, prov_info_type, prov_info));
}

UBYTE CLIENT_GetDefaultValidationMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultValidationMode());
}

void CLIENT_GetDefaultFrontEndType(UBYTE *num_front_end, ULONG **default_front_end_type)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultFrontEndType(num_front_end, default_front_end_type);
}

USHORT CLIENT_GetDefaultInstallationMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultInstallationMode());
}

void CLIENT_GetDhcpVendorClassId(DHCP_VENDOR_CLASS_ID_INFO *dhcpVendorClassId, USHORT installation_mode)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDhcpVendorClassId(dhcpVendorClassId, installation_mode);
}

STATUS CLIENT_GetDefaultFETypeBasedOnConnectionType(SOURCE_CONNECTION_TYPE source_connection, FRONTEND_TYPE* front_end_source)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultFETypeBasedOnConnectionType(source_connection, front_end_source));
}

BOOLEAN CLIENT_IsFavouriteLCNSupportEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsFavouriteLCNSupportEnabled());
}

BOOLEAN CLIENT_IsDynamicNITSigningEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsDynamicNITSigningEnabled());
}

BOOLEAN CLIENT_IsDynamicBATSigningEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsDynamicBATSigningEnabled());
}

STATUS CLIENT_GetNITPassphraseByteIndexOfCard(UBYTE *num_of_list, CARD_BYTE_INDEX *card_byte_index)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNITPassphraseByteIndexOfCard(num_of_list, card_byte_index));
}

STATUS CLIENT_GetBATPassphraseByteIndexOfCard(UBYTE *num_of_list, CARD_BYTE_INDEX *card_byte_index)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetBATPassphraseByteIndexOfCard(num_of_list, card_byte_index));
}

STATUS CLIENT_GetDVBCharSetPrefix(UBYTE *char_set)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDVBCharSetPrefix(char_set));
}

STATUS CLIENT_GetCommonServiceGenreValue(ULONG *genre_value)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetCommonServiceGenreValue(genre_value));
}

UBYTE CLIENT_GetGenreDescriptorTag(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetGenreDescriptorTag());
}

STATUS CLIENT_GetSEConfigParams(STAT_ENG_CONFIG_PARAMS *se_config_params)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSEConfigParams(se_config_params));
}

STATUS CLIENT_GetSEServiceSuppressionList(STAT_ENG_SERVICE_SUPPRESSION_LIST *se_service_suppression_list)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSEServiceSuppressionList(se_service_suppression_list));
}

STATUS CLIENT_GetSEGenreSuppressionList(STAT_ENG_GENRE_SUPPRESSION_LIST *se_service_suppression_list)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSEGenreSuppressionList(se_service_suppression_list));
}

STATUS CLIENT_GetSEServiceTypeSuppressionList(STAT_ENG_SERVICE_TYPE_SUPPRESSION_LIST *se_service_type_suppression_list)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSEServiceTypeSuppressionList(se_service_type_suppression_list));
}

STATUS CLIENT_GetSEAllGenreCombinations(STAT_ENG_GENRE_COMBOS *se_all_genre_combos, UBYTE *size)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSEAllGenreCombinations(se_all_genre_combos, size));
}

ULONG CLIENT_GetAllSDTAcquisitionTimeout(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetAllSDTAcquisitionTimeout());
}

STATUS CLIENT_GetAutoFavSuppressedServiceTypes(AUTOFAV_SUPPRESSED_SVC_TYPES *supp_svc_types)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetAutoFavSuppressedServiceTypes(supp_svc_types));
}

SUBTITLE_TYPE_PREF CLIENT_GetSubtitleTypePreference(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSubtitleTypePreference());
}

STATUS CLIENT_DefaultReturnPathConfiguration(void* rpath_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DefaultReturnPathConfiguration(rpath_config));
}

STATUS CLIENT_GetGracePeriodDuration(ULONG *ippv_grace_period, ULONG *oppv_grace_period)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetGracePeriodDuration(ippv_grace_period, oppv_grace_period));
}

BOOLEAN CLIENT_IsEITScheduleNotificationDisabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsEITScheduleNotificationDisabled());
}

void CLIENT_GetDefaultBackgroundColour(OSDYUVCOLOUR* colour_config)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultBackgroundColour(colour_config);
}

BOOLEAN CLIENT_IsKeepDisplayFormatInPIGWindow(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsKeepDisplayFormatInPIGWindow());
}

BOOLEAN CLIENT_IsOverrideCardRegionID(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsOverrideCardRegionID());
}

STATUS CLIENT_GetCountryCode(COUNTRY_CODE *country_code)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetCountryCode(country_code));
}

USHORT CLIENT_GetOverriddenRegionId(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetOverriddenRegionId());
}

BOOLEAN CLIENT_IsUserProfileEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsUserProfileEnabled());
}

STATUS CLIENT_GetUserPropertyList(UBYTE *num_user_property, void** user_profile)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetUserPropertyList(num_user_property, user_profile));
}

STATUS CLIENT_GetUserMaxServiceBoundary(UBYTE *num_user_list, USER_NVRAM_MAX_SERVICE_BOUNDARY **user_service_boundary)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetUserMaxServiceBoundary(num_user_list, user_service_boundary));
}

void CLIENT_GetStaticRecordedProgramCatalogInfo(int *filter_type, int *sort_type)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_GetStaticRecordedProgramCatalogInfo(filter_type, sort_type);
}

USHORT CLIENT_GetDefaultVODAssetEncodingType(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultVODAssetEncodingType());
}

PUSH_GROUP_NAME_SOURCE CLIENT_GetTargetedPushGroupNameSource(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetTargetedPushGroupNameSource());
}

BOOLEAN CLIENT_IsPinProtectedForInteractiveXpush(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsPinProtectedForInteractiveXpush());
}

BOOLEAN CLIENT_DisablePrivateDataSpecifier(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DisablePrivateDataSpecifier());
}

UBYTE CLIENT_EMMBasedBouquetOffset(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_EMMBasedBouquetOffset());
}

ULONG CLIENT_GetPsuedoPFSchedulingMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetPsuedoPFSchedulingMode());
}

STATUS CLIENT_GetFrontEndsConfiguration(FRONTEND_CONFIGURATION **frontend_config, USHORT *total_frontends)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetFrontEndsConfiguration(frontend_config, total_frontends));
}

STATUS CLIENT_GetLiveTunerReservedLnbModes(uint32_t *total_lnb_modes, uint32_t **live_tuner_reserved_lnb_modes)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetLiveTunerReservedLnbModes(total_lnb_modes, live_tuner_reserved_lnb_modes));
}

BOOLEAN ClientDisableLiveStreamingFor2TunerMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().ClientDisableLiveStreamingFor2TunerMode());
}

UBYTE CLIENT_GetDefaultSlideShowDelay(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultSlideShowDelay());
}

USHORT CLIENT_GetBootUpAdIframeZoneID(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetBootUpAdIframeZoneID());
}

USHORT CLIENT_GetBootUpAdVideoZoneID(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetBootUpAdVideoZoneID());
}

void CLIENT_GetDefaultEPGServiceListInfo(void *srv_list_info)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultEPGServiceListInfo(srv_list_info);
}

SERVICE_CHANNEL_NUM CLIENT_GetDefaultStartupService(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultStartupService());
}

BOOLEAN CLIENT_IsSearchHistoryStoredInNVRAM(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsSearchHistoryStoredInNVRAM());
}

STATUS CLIENT_GetDefaultSubscriptionExpirationConfig(CLIENT_DEFAULT_SE_CONFIG *expiration_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultSubscriptionExpirationConfig(expiration_config));
}

UBYTE CLIENT_GetDefaultAudioRouting(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultAudioRouting());
}

UBYTE CLIENT_GetDefaultTVType(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultTVType());
}

STATUS CLIENT_GetWifiConnectionRetriesConfiguration(CLIENT_WIFI_CONNECTION_CONFIG * wifi_connection_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetWifiConnectionRetriesConfiguration(wifi_connection_config));
}

STATUS CLIENT_GetWifiTimeOutValues(CLIENT_WIFI_TIMEOUT_CONFIG *timeout_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetWifiTimeOutValues(timeout_config));
}

STATUS CLIENT_GetWifiAPConfigParams(CLIENT_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetWifiAPConfigParams(wifi_ap_config_params));
}

STATUS CLIENT_GetWifiAPPreference(CLIENT_WIFI_AP_PREFERENCE *ap_pref)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetWifiAPPreference(ap_pref));
}

STATUS CLIENT_GetDefaultPrepaidServiceExpirationConfig(CLIENT_DEFAULT_PS_CONFIG *expiration_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultPrepaidServiceExpirationConfig(expiration_config));
}

STATUS CLIENT_GetSATCRDevicesInfo(SATCR_DEVICE_INFO** satcr_info, USHORT* size)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSATCRDevicesInfo(satcr_info, size));
}

STATUS CLIENT_GetSubtitlePreferenceOrder(SUBTITLE_STANDARD **lang_std, USHORT *num_item)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSubtitlePreferenceOrder(lang_std, num_item));
}

STATUS CLIENT_GetClosedCaptionFonts(CLIENT_FONT_EX **cc_fonts, USHORT *num_fonts)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetClosedCaptionFonts(cc_fonts, num_fonts));
}

ULONG CLIENT_GetDefaultUserSubtitlePreference(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultUserSubtitlePreference());
}

void CLIENT_GetFDCAPreferredDeliveryTag(UBYTE *pref_delivery_tag)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_GetFDCAPreferredDeliveryTag(pref_delivery_tag);
}

STATUS CLIENT_GetPlayerFDConfiguration(UBYTE fd_id, ULONG *fd_state)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetPlayerFDConfiguration(fd_id, fd_state));
}

USHORT CLIENT_getDefaultTuningDataListSize(USHORT tag)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getDefaultTuningDataListSize(tag));
}

UBYTE CLIENT_GetDefaultPDLPlaybackSetting(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultPDLPlaybackSetting());
}

STATUS CLIENT_GetUpnpMediaServerConfigInfo(CLIENT_UPNP_MEDIASERVER_PROPERTIES *props_data)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetUpnpMediaServerConfigInfo(props_data));
}

STATUS CLIENT_GetMRDVRDeviceSTBFeatureList(UBYTE** feature_list)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetMRDVRDeviceSTBFeatureList(feature_list));
}

STATUS CLIENT_GetUpnpDeviceModelDescSuffix(CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX_TYPE *suffix_id)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetUpnpDeviceModelDescSuffix(suffix_id));
}

STATUS CLIENT_GetONSPCNOrderingRangeEx(ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range, UBYTE *arr_size, ONS_CLIENT_PCN_ORDERING_TYPE *type)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetONSPCNOrderingRangeEx(pcn_range, arr_size, type));
}

USHORT CLIENT_GetNetworkConfigListSize(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNetworkConfigListSize());
}

STATUS CLIENT_GetNetworkInfoConfig(CLIENT_NETWORK_INFO **info, USHORT *no_of_configs)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNetworkInfoConfig(info, no_of_configs));
}

STATUS CLIENT_GetDefaultServerURLConfig(void **server_url_config, USHORT *config_size)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultServerURLConfig(server_url_config, config_size));
}

BOOLEAN CLIENT_IsEITEnabledForThirdPartyServicesInBouquet(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsEITEnabledForThirdPartyServicesInBouquet());
}

ULONG CLIENT_GetUnsubscribedTableInformation(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetUnsubscribedTableInformation());
}

STATUS CLIENT_GetDefaultCustomOSDSettings(ISO639* default_lang)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultCustomOSDSettings(default_lang));
}

STATUS CLIENT_GetApplicationMenuConfig(APP_MENU_BLOCK_DEFAULT_CONFIG *menu_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetApplicationMenuConfig(menu_config));
}

void CLIENT_GetActiveOutputPortConfig(USHORT *default_active_ports)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_GetActiveOutputPortConfig(default_active_ports);
}

STATUS CLIENT_GetDefaultLNBConnectionConfig(void* connection_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultLNBConnectionConfig(connection_config));
}

STATUS CLIENT_GetClosedCaptionConfigParams(void *cc_params)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetClosedCaptionConfigParams(cc_params));
}

BOOLEAN CLIENT_isCCInsertionOnVBIEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_isCCInsertionOnVBIEnabled());
}

BOOLEAN CLIENT_IsADAcquisitionRequiredOnBootUp(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsADAcquisitionRequiredOnBootUp());
}

UBYTE CLIENT_GetFrontPanelDisplaySetting(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetFrontPanelDisplaySetting());
}

ULONG CLIENT_GetUserInactiveTime(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetUserInactiveTime());
}

ULONG CLIENT_GetStandbyLuminosity(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetStandbyLuminosity());
}

void* CLIENT_GetCustomService(UBYTE indx)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetCustomService(indx));
}

UBYTE CLIENT_GetBoxPurchaseMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetBoxPurchaseMode());
}

UBYTE CLIENT_GetServListAcqstnTimeout(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetServListAcqstnTimeout());
}

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
ULONG CLIENT_GetStreamAuxPrivateDataTimeout(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetStreamAuxPrivateDataTimeout());
}

UBYTE CLIENT_GetStreamAuxPrivateDataTableId(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetStreamAuxPrivateDataTableId());
}

UBYTE CLIENT_GetAuxPrivateDataStreamType(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetAuxPrivateDataStreamType());
}
#endif

UBYTE CLIENT_GetResetFavoriteUserID(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetResetFavoriteUserID());
}

AD_DATA_SOURCE CLIENT_GetAdDataSource(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetAdDataSource());
}

USHORT CLIENT_GetBouquetOffsetForHybrid(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetBouquetOffsetForHybrid());
}

BOOLEAN CLIENT_UseBouquetOffsetForIPMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_UseBouquetOffsetForIPMode());
}

USHORT CLIENT_GetBouquetOffsetForIPMCOTTMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetBouquetOffsetForIPMCOTTMode());
}

BOOLEAN CLIENT_IsOpenBATFilteringEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsOpenBATFilteringEnabled());
}

void CLIENT_GetDefaultReminderAttributes(void *reminder_attributes)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultReminderAttributes(reminder_attributes);
}

STATUS CLIENT_GetDefaultTimeBasedMasterBlockConfig(void *time_based_block_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultTimeBasedMasterBlockConfig(time_based_block_config));
}

STATUS CLIENT_GetDefaultTimeBasedServiceBlockConfig(void *time_based_block_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultTimeBasedServiceBlockConfig(time_based_block_config));
}

STATUS CLIENT_GetSeriesDelimeter(SERIES_DELIMITERS *delimiters)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSeriesDelimeter(delimiters));
}

USHORT CLIENT_GetCountForServiceRemoval(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetCountForServiceRemoval());
}

ULONG CLIENT_GetSoftwareDownloadBookingPriority(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSoftwareDownloadBookingPriority());
}

ULONG CLIENT_GetReviewBufferPriority(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetReviewBufferPriority());
}

ULONG CLIENT_GetRemoteBookingPriority(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetRemoteBookingPriority());
}

ULONG CLIENT_GetSupportedPVRCapabalities(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSupportedPVRCapabalities());
}

STATUS CLIENT_GetSecondaryPinControl(USHORT nv_index, void *client_pin_info)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSecondaryPinControl(nv_index, client_pin_info));
}

UBYTE CLIENT_GetContentTransferThreshold(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetContentTransferThreshold());
}

ULONG CLIENT_GetDefaultEnabledUpnpServices(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultEnabledUpnpServices());
}

STATUS CLIENT_GetOCTServerClientOrder(void **oct_server_order)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetOCTServerClientOrder(oct_server_order));
}

USHORT CLIENT_GetDefaultJumpOffsetDuration(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultJumpOffsetDuration());
}

USHORT CLIENT_GetDefaultTrickplayBannerTimeout(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultTrickplayBannerTimeout());
}

STATUS CLIENT_GetDefaultSessionSettings(CLIENT_SESSION_SETTINGS *settings)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultSessionSettings(settings));
}

STATUS CLIENT_GetDbRefreshInfoOnBraodcasterUpdate(DB_REFRESH_INFO **db_refresh_info, USHORT *num_elements)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDbRefreshInfoOnBraodcasterUpdate(db_refresh_info, num_elements));
}

EIT_SOURCE CLIENT_GetEITSource(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetEITSource());
}

STATUS CLIENT_GetDRMASAC4ListenerPortNumber(USHORT *port_num)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDRMASAC4ListenerPortNumber(port_num));
}

STATUS CLIENT_GetDefaultPDLSettings(void *pdl_settings)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultPDLSettings(pdl_settings));
}

SERVICE_CHANNEL_NUM CLIENT_GetPushPsuedoChannelNumber(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetPushPsuedoChannelNumber());
}

STATUS CLIENT_GetServiceTuneBlockParam(SERVICE_TUNE_BLOCK_PARAMS *serv_tune_block_param)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetServiceTuneBlockParam(serv_tune_block_param));
}

UBYTE CLIENT_GetServiceTypeOfDataService(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetServiceTypeOfDataService());
}

STATUS CLIENT_GetFeatureAuthorizationInfo(FEATURE_AUTHORIZATION_INFO *authorization_info)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetFeatureAuthorizationInfo(authorization_info));
}

SERVICE_TYPE_MASK CLIENT_GetPushBlockedServiceTypeMask(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetPushBlockedServiceTypeMask());
}

ULONG CLIENT_GetJitWindow(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetJitWindow());
}

ULONG CLIENT_GetQuickSearchDuration(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetQuickSearchDuration());
}

BOOLEAN CLIENT_IsXPUSHStartTimeBasedDeletionSupported(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsXPUSHStartTimeBasedDeletionSupported());
}

STATUS CLIENT_GetCAExpiryDateTypesSupported(ULONG *expiry_dates_types)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetCAExpiryDateTypesSupported(expiry_dates_types));
}

STATUS CLIENT_GetCardlessOpFeatureSupportList(CLIENT_FEATURE_IN_CARD_LESS **feature_list, USHORT *no_of_configs)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetCardlessOpFeatureSupportList(feature_list, no_of_configs));
}

STATUS CLIENT_GetDefaultSwitchModes(CLIENT_SWITCH_MODES **modes, USHORT *total_modes)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultSwitchModes(modes, total_modes));
}

STATUS CLIENT_GetUnicastDefaultSwdldCtrlFilePath(UBYTE **dld_url)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetUnicastDefaultSwdldCtrlFilePath(dld_url));
}

STATUS CLIENT_GetUnicastDefaultSwdldVersion(USHORT *version)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetUnicastDefaultSwdldVersion(version));
}

STATUS CLIENT_GetDownloadTuningData(USHORT entry_point_index, DELIVERY_DESC *delivery_desc)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDownloadTuningData(entry_point_index, delivery_desc));
}

UBYTE CLIENT_GetEDIDDefaultAudioPreference(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetEDIDDefaultAudioPreference());
}

UBYTE CLIENT_GetDefaultDDOutputPreferred(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultDDOutputPreferred());
}

STATUS CLIENT_GetEdidAudioPreference(UBYTE *pref_list)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetEdidAudioPreference(pref_list));
}

UBYTE CLIENT_GetEdidAudioPrefListSize(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetEdidAudioPrefListSize());
}

UBYTE CLIENT_GetEDIDResolutionPreferenceList(void *preference_list)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetEDIDResolutionPreferenceList(preference_list));
}

UBYTE CLIENT_GetEDIDRefreshRatePreferenceList(void *rf_rate_preference_list)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetEDIDRefreshRatePreferenceList(rf_rate_preference_list));
}

UBYTE CLIENT_GetEDIDDefaultVideoPreference(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetEDIDDefaultVideoPreference());
}

STATUS CLIENT_GetNetworkDevicePriorityList(NW_DEV_PRIORITY_LIST **nw_device_priority, USHORT *priority_array_size)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNetworkDevicePriorityList(nw_device_priority, priority_array_size));
}

STATUS CLIENT_GetDefaultEPGPrefLang(ISO639 *default_epg_pref_lang, UBYTE* no_of_pref_lang)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultEPGPrefLang(default_epg_pref_lang, no_of_pref_lang));
}

STATUS CLIENT_GetDeviceIDTypeForHECommunication(DEVICE_ID_TYPE *device_id_type)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDeviceIDTypeForHECommunication(device_id_type));
}

STATUS CLIENT_GetDeviceIDTypeForRNCCPEIDConfig(DEVICE_ID_TYPE *device_id_type)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDeviceIDTypeForRNCCPEIDConfig(device_id_type));
}

STATUS CLIENT_GetLongKeyPressConfig(LONG_KEY_ACTION_INFO** action_info, ULONG* count)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetLongKeyPressConfig(action_info, count));
}

STATUS CLIENT_GetLongKeyPressDuration(ULONG* duration)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetLongKeyPressDuration(duration));
}

STATUS CLIENT_GetCountryNameFromDVBCountryCode(COUNTRY_CODE *country_code, UBYTE *country_name)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetCountryNameFromDVBCountryCode(country_code, country_name));
}

STATUS CLIENT_GetDefaultPRMServerInfo(OCT_SERVER_INFO *serverInfo)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultPRMServerInfo(serverInfo));
}

STATUS CLIENT_GetDefaultMDRMServerInfo(void *serverInfo)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultMDRMServerInfo(serverInfo));
}

UBYTE CLIENT_GetSkipChannelStartBitOnCardRegion(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSkipChannelStartBitOnCardRegion());
}

UBYTE CLIENT_GetTotalNumOfSkipBitsOnCardRegion(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetTotalNumOfSkipBitsOnCardRegion());
}

STATUS CLIENT_GetIptvCommonTableList(USHORT **table_array_ptr, USHORT *table_array_size)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetIptvCommonTableList(table_array_ptr, table_array_size));
}

STATUS CLIENT_GetIptvNewTsNullConsumerTableList(USHORT **table_array_ptr, USHORT *table_array_size)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetIptvNewTsNullConsumerTableList(table_array_ptr, table_array_size));
}

UBYTE CLIENT_GetMaxNumOfEditableEntryPointSlots(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetMaxNumOfEditableEntryPointSlots());
}

UBYTE* CLIENT_GetEditableEntryPointIndexList(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetEditableEntryPointIndexList());
}

BOOLEAN CLIENT_IsListPostionUpdateRequireOnBootup(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsListPostionUpdateRequireOnBootup());
}

BOOLEAN CLIENT_IsStartupServStoredAsTriplet(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsStartupServStoredAsTriplet());
}

BOOLEAN CLIENT_IsEITAcquisitionEnabledFromSource(EIT_ACQUISITION_SOURCE eit_source)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsEITAcquisitionEnabledFromSource(eit_source));
}

UBYTE CLIENT_GetDefaultStartUpServEnableStatus(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultStartUpServEnableStatus());
}

STATUS CLIENT_IsHEVCServiceAllowed(BOOLEAN *hevc4kAllowed, BOOLEAN *hevcHDAllowed)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsHEVCServiceAllowed(hevc4kAllowed, hevcHDAllowed));
}

STATUS CLIENT_GetPrimeTimeDefaultConfiguration(PRIMETIME_CONFIGURATION *primetime_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetPrimeTimeDefaultConfiguration(primetime_config));
}

BOOLEAN CLIENT_GetIsPPVRecordFromCDAllowed(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetIsPPVRecordFromCDAllowed());
}

BOOLEAN CLIENT_GetIsPPVReminderFromCDAllowed(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetIsPPVReminderFromCDAllowed());
}

UBYTE CLIENT_GetClientDefaultEDIDMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetClientDefaultEDIDMode());
}

UBYTE CLIENT_GetDefaultBootupAdDuration(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultBootupAdDuration());
}

BOOLEAN CLIENT_IsPPVHistoryAllowedForSeriesId(USHORT series_id)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsPPVHistoryAllowedForSeriesId(series_id));
}

BOOLEAN CLIENT_GetIsReadDeviceDescSuffixFromBCA(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetIsReadDeviceDescSuffixFromBCA());
}

STATUS CLIENT_GetLinearEventsExpiryDateTypesSupported(ULONG *expiry_dates_types)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetLinearEventsExpiryDateTypesSupported(expiry_dates_types));
}

STATUS CLIENT_GetNVRAMAreaTypeRemoveList(USHORT *no_of_items, void **remove_list)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNVRAMAreaTypeRemoveList(no_of_items, remove_list));
}

UBYTE CLIENT_GetDefaultParentalRating(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultParentalRating());
}

STATUS CLIENT_GetSATCRActualUserBandSequence(ULONG *actualUBSequence)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSATCRActualUserBandSequence(actualUBSequence));
}

UBYTE CLIENT_GetDefaultSatCrUBConfigSet(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultSatCrUBConfigSet());
}

STATUS CLIENT_GetDefaultNoSignalDescData(UBYTE *default_len, UBYTE *default_desc_data)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultNoSignalDescData(default_len, default_desc_data));
}

STATUS CLIENT_GetDefaultRecommendationSettings(STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultRecommendationSettings(recommendation_settings));
}

STATUS CLIENT_GetDefaultEULASettings(USHORT client_index, EULA_STATUS *eula_status)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultEULASettings(client_index, eula_status));
}

STATUS CLIENT_GetEULASettingsIndex(EULA_TYPE eula_type, USHORT *client_index)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetEULASettingsIndex(eula_type, client_index));
}

STATUS CLIENT_GetDefaultMOCASettings(STORAGE_MOCA_SETTINGS *moca_settings)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultMOCASettings(moca_settings));
}

STATUS CLIENT_GetCryptoSeedKeyPair(CLIENT_CRYPTO_SEED_KEY_PAIR *moca_seed_key_pair)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetCryptoSeedKeyPair(moca_seed_key_pair));
}

STATUS CLIENT_GetDefaultNUANCESettings(STORAGE_NUANCE_SETTINGS *nuance_settings)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultNUANCESettings(nuance_settings));
}

UBYTE CLIENT_GetWatermarkUniqueIdentifier(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetWatermarkUniqueIdentifier());
}

BOOLEAN CLIENT_IsEditableEntryPoint(USHORT entry_point_index)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsEditableEntryPoint(entry_point_index));
}

BOOLEAN CLIENT_IsRollBackBackupInFFSRequired(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsRollBackBackupInFFSRequired());
}

BOOLEAN ClientEnableFavouriteListAMSLoggingOnBootup(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().ClientEnableFavouriteListAMSLoggingOnBootup());
}

STATUS Client_GetDefaultMulticastHosts(MULTICAST_HOST_NAME_PORT *multicastHostNameAndPortInfo)
{
    return (GetInstance<core_4_0Client_cfgMock>().Client_GetDefaultMulticastHosts(multicastHostNameAndPortInfo));
}

STATUS Client_GetDefaultSATCRDeviceInfo(USHORT satcr_device_mode, USHORT *satcr_device_port_no)
{
    return (GetInstance<core_4_0Client_cfgMock>().Client_GetDefaultSATCRDeviceInfo(satcr_device_mode, satcr_device_port_no));
}

STATUS CLIENT_GetIpcSwDownloadConfig(DLDMGWMHC_CONFIG *ipc_sw_dld_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetIpcSwDownloadConfig(ipc_sw_dld_config));
}

STATUS CLIENT_GetSwUpgradeSourceInfo(void *upgrade_src_info)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSwUpgradeSourceInfo(upgrade_src_info));
}

USHORT CLIENT_GetDefaultDeliveryRegionId(LNB_DEVICE lnb_mode)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultDeliveryRegionId(lnb_mode));
}

ULONG CLIENT_GetDefaultBSLCOMMTableId(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultBSLCOMMTableId());
}

BOOLEAN CLIENT_GetForceSyncConfig(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetForceSyncConfig());
}

BOOLEAN CLIENT_GetGreenFactoryConfig(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetGreenFactoryConfig());
}

CLOUD_SYNC_FEATURE_MASK CLIENT_GetCloudSyncFeatureMask(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetCloudSyncFeatureMask());
}

STATUS CLIENT_GetDefaultNwIfaceStatusList(void **iface_config, USHORT *num_of_iface)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultNwIfaceStatusList(iface_config, num_of_iface));
}

STATUS CLIENT_GetDefaultMGWStaticIPNWParams(NETWORK_PARAMETERS *net_param)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultMGWStaticIPNWParams(net_param));
}

ULONG CLIENT_GetDigitalLnbValues(ULONG signal_frequency, UBYTE lnb_type, UBYTE polarisation)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDigitalLnbValues(signal_frequency, lnb_type, polarisation));
}

STATUS Client_AutoStandRebootConfig(AUTO_STANDBY_REBOOT_CONFIG *standbyConfigInfo)
{
    return (GetInstance<core_4_0Client_cfgMock>().Client_AutoStandRebootConfig(standbyConfigInfo));
}

uint32_t Client_GetTimeOffsetForIpOperatingMode(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().Client_GetTimeOffsetForIpOperatingMode());
}

void CLIENT_GetConfiguredNetworkInterfacesForHBM(UBYTE *no_of_interfaces, UBYTE ***interfaceList)
{
    GetInstance<core_4_0Client_cfgMock>().CLIENT_GetConfiguredNetworkInterfacesForHBM(no_of_interfaces, interfaceList);
}

UBYTE CLIENT_GetLocalPVREnabledStatus(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetLocalPVREnabledStatus());
}

STATUS CLIENT_IsStaticPVRWhiteListEnabled(UBYTE *is_whitelist_enabled)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsStaticPVRWhiteListEnabled(is_whitelist_enabled));
}

STATUS CLIENT_getDefaultDCSSTuningData(USHORT entry_point_index, DELIVERY_DESC *delivery_desc)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getDefaultDCSSTuningData(entry_point_index, delivery_desc));
}

UBYTE CLIENT_GetDefaultEPGTransparencyLevel(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultEPGTransparencyLevel());
}

USHORT CLIENT_GetDefaultHomeScreenTimeout(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultHomeScreenTimeout());
}

STATUS CLIENT_getActionDelayDuration(CLIENT_ID_FOR_RANDOM_DELAY client_id, uint32_t *client_config_delay_duration)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getActionDelayDuration(client_id, client_config_delay_duration));
}

STATUS CLIENT_GetIvpParentalMappingTable(USHORT *ivp_pr_value, USHORT *card_pr_value, USHORT* size)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetIvpParentalMappingTable(ivp_pr_value, card_pr_value, size));
}

BOOLEAN CLIENT_ExitInteractiveForUnhandledViewingProblem(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_ExitInteractiveForUnhandledViewingProblem());
}

ULONG CLIENT_GetInteractiveExitViewingProblems(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetInteractiveExitViewingProblems());
}

BOOLEAN CLIENT_IsReminderAcceptByDefaultEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsReminderAcceptByDefaultEnabled());
}

STATUS CLIENT_getDefaultDCSSReProgramStageVersion(STORAGE_ODU_REPROGRAM_INFO *dcss_reprog_stage_info)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getDefaultDCSSReProgramStageVersion(dcss_reprog_stage_info));
}

uint32_t CLIENT_GetSubstitutionTriggerDelay(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSubstitutionTriggerDelay());
}

ULONG CLIENT_GetNumInvalidTranspondersInNIT(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNumInvalidTranspondersInNIT());
}

UBYTE CLIENT_GetNVRAMInitRetryCount(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNVRAMInitRetryCount());
}

BOOLEAN CLIENT_IsSkipChannelByAuthStatusFromMasterSource(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsSkipChannelByAuthStatusFromMasterSource());
}

BOOLEAN CLIENT_IsSecureVideoPipelineEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsSecureVideoPipelineEnabled());
}

BOOLEAN CLIENT_IsUserAgentWithSTBIdentityEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsUserAgentWithSTBIdentityEnabled());
}

STATUS CLIENT_GetDefaultCurrencyCode(CLIENT_CURRENCY_CODE *currency_code)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultCurrencyCode(currency_code));
}

STATUS CLIENT_GetDefaultSubscriberUri(UBYTE *uri_str, ULONG uri_length)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultSubscriberUri(uri_str, uri_length));
}

STATUS CLIENT_GetDefaultStbId(UBYTE *stb_id, ULONG length)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultStbId(stb_id, length));
}

STATUS CLIENT_GetAccountBalanceBitPositions(UBYTE *display_bit_pos, UBYTE *calculate_bit_pos)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetAccountBalanceBitPositions(display_bit_pos, calculate_bit_pos));
}

BOOLEAN CLIENT_IsNDSCasWhiteListEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsNDSCasWhiteListEnabled());
}

STATUS CLIENT_GetNDSCasWhiteList(USHORT *nds_cas_white_list, USHORT* size)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetNDSCasWhiteList(nds_cas_white_list, size));
}

BOOLEAN CLIENT_ControlNdsGFXClients(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_ControlNdsGFXClients());
}

BOOLEAN CLIENT_IsNativeSystemUIEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsNativeSystemUIEnabled());
}

STATUS CLIENT_GetKeyEventMappingForEPG(KEY_MAPPING_INFO** key_mapping_info, UBYTE* count)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetKeyEventMappingForEPG(key_mapping_info, count));
}

STATUS CLIENT_GetVirtualKeyEventList(ULONG** virtual_key_event_list, UBYTE* count)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetVirtualKeyEventList(virtual_key_event_list, count));
}

USHORT Client_MaxDigitInChannelNumber(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().Client_MaxDigitInChannelNumber());
}

STATUS CLIENT_GetAppBootonSuspendValidationList(UBYTE *num_criteria, APP_BOOTON_SUSPEND_CRITERIA_TYPE *launch_criteria)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetAppBootonSuspendValidationList(num_criteria, launch_criteria));
}

BOOLEAN CLIENT_IsRcuSWUpdateSupported(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsRcuSWUpdateSupported());
}

uint32_t CLIENT_GetBTDiscoveryTimeout(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetBTDiscoveryTimeout());
}

int32_t CLIENT_IsServicesFoundNotificationEnabledPerTS(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsServicesFoundNotificationEnabledPerTS());
}

BOOLEAN CLIENT_DCSSLNBReprogramScanRequired(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_DCSSLNBReprogramScanRequired());
}

BOOLEAN CLIENT_IsConnectedBlockedChannelImplEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsConnectedBlockedChannelImplEnabled());
}

BOOLEAN CLIENT_GetDolbyDigitalEnableStatusFromMW(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDolbyDigitalEnableStatusFromMW());
}

BOOLEAN CLIENT_IsSwDownloadEMMFromPersistenceEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsSwDownloadEMMFromPersistenceEnabled());
}

STATUS CLIENT_GetSwDownloadEMMExpiryDuration(ULONG *emm_expiry_duration)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSwDownloadEMMExpiryDuration(emm_expiry_duration));
}

BOOLEAN CLIENT_IsSwDownloadEMMFromRAMEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsSwDownloadEMMFromRAMEnabled());
}

BOOLEAN CLIENT_IsParentalMigrationSupported(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsParentalMigrationSupported());
}

STATUS CLIENT_GetParentalMigrationMappingTable(UBYTE *old_threshold_values, UBYTE *new_threshold_values, UBYTE* count)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetParentalMigrationMappingTable(old_threshold_values, new_threshold_values, count));
}

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
STATUS CLIENT_GetSupportedAppList(UBYTE *num_apps, PREINTOTTAPPS_SUPPORTED_APP_INFO supported_app_Name_list[OTTAPPS_MAX_SUPPORTED_APP_NAMES])
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetSupportedAppList(num_apps, supported_app_Name_list));
}

STATUS CLIENT_GetAppVersionRetryCount(USHORT *num_retry)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetAppVersionRetryCount(num_retry));
}

STATUS CLIENT_GetAppVersionRetryInterval(USHORT *retry_interval)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetAppVersionRetryInterval(retry_interval));
}

STATUS CLIENT_GetAppVersionCacheInterval(USHORT *cache_interval_min)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetAppVersionCacheInterval(cache_interval_min));
}

STATUS CLIENT_GetWebHostedAppPrefix(UBYTE **web_hosted_app_prefix)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetWebHostedAppPrefix(web_hosted_app_prefix));
}
#endif

void Client_GetOffsetValuesForCovertFP(COVERTFP_OFFSET *offsetvalue)
{
    GetInstance<core_4_0Client_cfgMock>().Client_GetOffsetValuesForCovertFP(offsetvalue);
}

BOOLEAN Client_GetDefaultWifiAPBssidCheckAllowedStatus(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().Client_GetDefaultWifiAPBssidCheckAllowedStatus());
}

BOOLEAN Client_GetWifiAPInfoWithoutMacDependency(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().Client_GetWifiAPInfoWithoutMacDependency());
}

STATUS CLIENT_GetDefaultSATCRDeviceInfoIndex(USHORT satcr_nvram_index, USHORT *satcr_default_client_info_index)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultSATCRDeviceInfoIndex(satcr_nvram_index, satcr_default_client_info_index));
}

STATUS CLIENT_GetTimeZoneInfo(UBYTE **tz_softlink_path, UBYTE **tz_prefix_path, TIME_ZONE_COUNTRY_DATA **timeZone_data, ULONG *max_country)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetTimeZoneInfo(tz_softlink_path, tz_prefix_path, timeZone_data, max_country));
}

BOOLEAN CLIENT_IsTSBasedServiceFilteringEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsTSBasedServiceFilteringEnabled());
}

STATUS CLIENT_GetDefaultOnScreenLangEnable(UBYTE *lang_enabled)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultOnScreenLangEnable(lang_enabled));
}

STATUS CLIENT_GetLinkageTypePerFeature(TABLE_TYPE_LINKAGE_DESC table_type, LINKAGE_DESC_DATA linkage_data, UBYTE *linkage_type)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetLinkageTypePerFeature(table_type, linkage_data, linkage_type));
}

STATUS CLIENT_GetFPMonitorCAOSDExemptionList(ULONG **ca_msg_num_list, UBYTE *list_size)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetFPMonitorCAOSDExemptionList(ca_msg_num_list, list_size));
}

int32_t Client_GetLoaderVersionForWiFiMeshRoamingSuport(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().Client_GetLoaderVersionForWiFiMeshRoamingSuport());
}

ULONG CLIENT_GetWifiAutoSwitchDelayDuration(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetWifiAutoSwitchDelayDuration());
}

ULONG CLIENT_GetDefaultCloudSyncFlag(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultCloudSyncFlag());
}

BOOLEAN CLIENT_IsRcuSwVersionVendorIdIgnored(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsRcuSwVersionVendorIdIgnored());
}

BOOLEAN Client_GetProvisiongUpdateFlag(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().Client_GetProvisiongUpdateFlag());
}

STATUS CLIENT_GetDefaultPeriodicRebootSettings(PERIODIC_REBOOT_SETTINGS *settings)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultPeriodicRebootSettings(settings));
}

STATUS CLIENT_GetFallbackTSScanIndexRange(UBYTE *start_index, UBYTE *end_index)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetFallbackTSScanIndexRange(start_index, end_index));
}

BOOLEAN CLIENT_IsFallbackTSScanEnabled(void)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsFallbackTSScanEnabled());
}

STATUS CLIENT_GetModemConfigParam(MODEM_PARAMS *modem_param)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetModemConfigParam(modem_param));
}

STATUS CLIENT_GetCommercialIconInfo(CLIENT_COMMERCIAL_ICON_INFO *commercial_icon_cfg)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetCommercialIconInfo(commercial_icon_cfg));
}

#ifdef ENABLE_HDMI_CEC_SUPPORT
STATUS CLIENT_GetHdmiCecConfig(HDMI_CEC_CONFIG *cec_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetHdmiCecConfig(cec_config));
}
#endif

UBYTE CLIENT_GetDefaultAdultFiteringSetting()
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultAdultFiteringSetting());
}

BOOLEAN CLIENT_GetDefaultBTAutoConnectStatus()
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultBTAutoConnectStatus());
}

STATUS CLIENT_GetDefaultBTAdapterFriendlyName(UBYTE *friendly_name)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDefaultBTAdapterFriendlyName(friendly_name));
}


STATUS CLIENT_GetDcssReprogrammingConfiguration(_out_ DCSS_REPROGRAMMING_CONFIGURATION *dcss_reprogramming_config)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDcssReprogrammingConfiguration(dcss_reprogramming_config));
}

STATUS CLIENT_GetUSBWhiteListDeviceList(_in_out_ CLIENT_DEVICE_INFORMATION** device_info)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetUSBWhiteListDeviceList(device_info));
}

ULONG CLIENT_GetUserDefinedDcssSwitchPoint()
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetUserDefinedDcssSwitchPoint());
}

BOOLEAN CLIENT_IsTransientSignalLockStatusEnabled()
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_IsTransientSignalLockStatusEnabled());
}

ULONG CLIENT_GetTimeInStandbyToStartDCSS()
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetTimeInStandbyToStartDCSS());
}

ULONG CLIENT_GetRandomTimeInStandbyToStartDCSS()
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetRandomTimeInStandbyToStartDCSS());
}

STATUS CLIENT_GetDCSSReprogramData(_in_ DCSS_VENDOR_TYPE vendor_type, _out_ DCSS_PROGRAM_DATA **reprogram_data)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetDCSSReprogramData(vendor_type, reprogram_data));
}

STATUS CLIENT_getDCSSReProgramLnbOrder(UBYTE * lnb_count, ULONG * lnb_order)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getDCSSReProgramLnbOrder(lnb_count, lnb_order));
}

STATUS CLIENT_getDefaultDCSSReProgramTuningData(USHORT entry_point_index, DELIVERY_DESC *delivery_desc)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_getDefaultDCSSReProgramTuningData(entry_point_index, delivery_desc));
}

#ifdef ENABLE_FP_MONITORING
STATUS CLIENT_GetFPMonitorNITLinkage(UBYTE *nit_linkage)
{
    return (GetInstance<core_4_0Client_cfgMock>().CLIENT_GetFPMonitorNITLinkage(nit_linkage));
}
#endif /* ENABLE_FP_MONITORING */
} // extern "C"
