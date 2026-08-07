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
 * Client_CfgCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 24-06-2025
 *
 * @brief This file contains the Mock Class header file GTest L2 Test cases
    for core_4_0 API's Interfaces it uses Unique class object to handle C to CPP call transition.
 */

#ifndef CLIENT_CFG_MOCK_HEADER
#define CLIENT_CFG_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apiprov.h"
#include "apihdtv.h"
#include "apicc.h"
#include "apiusrio.h"
#include "api_upnp.h"
// Undefine ACTION_FAILED macro to prevent conflicts with enum definitions in other headers
#undef ACTION_FAILED
#include "apidev.h"
#include "apicagen.h"
#include "apicaprv.h"

#include "ucos.h"

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#include "ipevent.h"
#include "netutils.h"

#include "apihmcnwmgr.h"
#endif
#ifdef ENABLE_SWUPGRADE_SUPPORT
#include "api_dev_swupgrade.h"
#endif

#include "memcfg.h"
#include "locator.h"
#include "psclite_nvram.h"
#include "ca_core.h"

#include "storage_api.h"
#include "apinvram.h"
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "ppm_la_cfg.h"
#endif

#ifndef FEATURE_ALL
#include "client.h"
#endif

#include "dbm_svm.h"
#include "ip_util.h"

#ifdef CLIENT_FONT_DEFS_EX
/* If the font configuration (client.h) requires fontStyles to be considered,
   the style definitions needs to be referred from the following header file. */
#include "api_dvci.h"
#endif

#include "apixdbg.h"
#include "coredbg.h"
#include "apibridge.h"
#include "iface_config.h"

#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
#include "hdiusrio.h"
#endif

#include "systemconfig.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#ifdef FEATURE_MULTIDRM_SUPPORT
#include "mdrm_api.h"
#endif

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
#include "hdivideo.h"
#include "dldcore.h"
#include "ndldmgw.h"
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */

#include "client_cfg.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @brief Mock class for client_cfg.h public APIs.
 * Inherits from EvoModuleMock and provides MOCK_METHODs for each public function.
 */
class core_4_0Client_cfgMock : public EvoModuleMock
{
public:
    virtual ~core_4_0Client_cfgMock() {}

    // Mock APIs for client_cfg.h (excerpt lines 961-1060)
    MOCK_METHOD(STATUS, CLIENT_GetDeafultAutoHWTestSettings, (AUTO_HW_TEST_SETTINGS* auto_hw_test_settings), ());
    MOCK_METHOD(STATUS, CLIENT_InitialiseDefaultFolders, (void **folder), ());
    MOCK_METHOD(USHORT, CLIENT_GetPrimaryBroadcasterNetworkId, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetBroadcasterNetworkIdList, (USHORT **nw_ids, UBYTE *no_of_nw_ids), ());
    MOCK_METHOD(USHORT, CLIENT_EntryPointType, (), ());
    MOCK_METHOD(UBYTE*, CLIENT_DefaultEntryPointName, (USHORT entry_point_index), ());
    MOCK_METHOD(USHORT, CLIENT_DefaultStartupEntryPointIndex, (), ());
    MOCK_METHOD(USHORT, CLIENT_DefaultRegionId, (), ());
    MOCK_METHOD(SHORT, CLIENT_DefaultLocalTimeOffsetMins, (), ());
    MOCK_METHOD(USHORT, CLIENT_DefaultBannerTimeoutSecs, (), ());
    MOCK_METHOD(USHORT, CLIENT_DefaultBookedProgramAlertTime, (), ());
    MOCK_METHOD(UBYTE, CLIENT_DefaultAutoTuneOption, (), ());
    MOCK_METHOD(UBYTE, CLIENT_DefaultNoSubtitlesOnSameAudioOption, (), ());
    MOCK_METHOD(UBYTE, CLIENT_DefaultUrgentMailOn, (), ());
    MOCK_METHOD(BYTE, CLIENT_DefaultPercentageVolLevel, (), ());
    MOCK_METHOD(UBYTE, CLIENT_DefaultUHFChannel, (), ());
    MOCK_METHOD(USHORT, CLIENT_NumClientFonts, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetClientFont, (USHORT font_index, CLIENT_FONT_EX* client_font), ());
    MOCK_METHOD(USHORT, CLIENT_GetEMMRebootWaitTime, (), ());
    MOCK_METHOD(SUBTITLE_FONTS*, CLIENT_GetDynamicFontList, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetNumDynamicFontsInList, (), ());
    MOCK_METHOD(USHORT, CLIENT_NumITVClientFonts, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetITVClientFont, (USHORT font_index, CLIENT_FONT_EX* client_font), ());
    MOCK_METHOD(STATUS, CLIENT_getDefaultTuningData, (USHORT entry_point_index, DELIVERY_DESC* delivery_desc), ());
    MOCK_METHOD(STATUS, CLIENT_getDefaultAudioPrefLang, (ISO639* audio_pref_lang), ());
    MOCK_METHOD(STATUS, CLIENT_getDefaultSubtitlePrefLang, (ISO639* subtitle_pref_lang), ());
    MOCK_METHOD(STATUS, CLIENT_getDefaultBoxLang, (ISO639* def_box_long), ());
    MOCK_METHOD(STATUS, CLIENT_getDefaultLnbConfig, (LNB_CONFIG* lnb_config), ());
    MOCK_METHOD(TV_ASPECT_RATIOS, CLIENT_DefaultAspectRatio, (), ());
    MOCK_METHOD(CHANNEL_MODE, CLIENT_DefaultUHFBandPlan, (), ());
    MOCK_METHOD(DEF_LINE_STD, CLIENT_DefaultLineStd, (), ());
    MOCK_METHOD(LONG, CLIENT_GetDeletionMode, (), ());
    MOCK_METHOD(LONG, CLIENT_GetReviewBufferDuration, (), ());
    MOCK_METHOD(LONG, CLIENT_GetStartRecordGuardTime, (), ());
    MOCK_METHOD(LONG, CLIENT_GetEndRecordGuardTime, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetRBStartTime, (), ());
    MOCK_METHOD(LONG, CLIENT_GetRecordAllowedLatency, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetUserExplicitEventBookingPriority, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetTunerConflictTimeout, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetDiskConflictManualModeTimeout, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetDiskConflictWarningModeTimeout, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_Multi_Digital_Audio_Ports_Supported, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultIEC958OutputPref, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultHDMIOutputPref, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultDolbydigitalEnableStatus, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultDolbydigitalOutputmode, (), ());
    MOCK_METHOD(UBYTE*, CLIENT_GetDefaultEpgBuffer, (), ());
#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    MOCK_METHOD(void, CLIENT_GetNVRAMMapperDetails, (UBYTE *mapper_elements, void **nvram_mapper), ());
    MOCK_METHOD(STATUS, CLIENT_GetNVRAMIdOrder, (USHORT *no_of_itemids, void **nvram_item_id), ());
#endif
    MOCK_METHOD(UBYTE, CLIENT_GetNvramUpdateParamsVersion, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetXTVEventPrivateDataItemOrder, (USHORT *num_of_item, USHORT **xtv_private_item_id), ());
    MOCK_METHOD(STATUS, CLIENT_GetClientLnbConfigByIndex, (USHORT client_index, LNB_CONFIG_EX* lnb_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetClientNetworkInfo, (USHORT network_id, CLIENT_NETWORK_INFO *info), ());
    MOCK_METHOD(STATUS, CLIENT_GetClientNetworkInfoByIndex, (USHORT client_index, CLIENT_NETWORK_INFO *info), ());
    MOCK_METHOD(STATUS, CLIENT_GetClientNetworkInfoByNetworkID, (USHORT network_id, CLIENT_NETWORK_INFO *info), ());
    MOCK_METHOD(STATUS, CLIENT_GetClientDefaultScartScreenFormat, (SCART_PIN8_LEVELS *vcr_pin8_level, SCART_PIN8_LEVELS *tv_pin8_level), ());
    MOCK_METHOD(STATUS, CLIENT_GetClientDefaultScartVideoFormat, (SCART_VIDEO_FORMATS *vcr_video_format, SCART_VIDEO_FORMATS *tv_video_format), ());
    MOCK_METHOD(BOOLEAN, CLIENT_NdsCardRequiredForCam, (), ());
    MOCK_METHOD(VIDEO_STANDARDS, CLIENT_DefaultVideoStandardType, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetTeletextDefaultTransparencyLevel, (), ());
    MOCK_METHOD(VIDEO_STOP_MODES, CLIENT_GetVideoStopMode, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetActiveHDPort, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetHdAspectRatio, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsWaitForFastLoadCompleteOnBootUp, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsNotifyFastLoadCompleteOnBootUp, (), ());
    MOCK_METHOD(STATUS, CLIENT_FastLoadCompleteDays, (EIT_SCHED_DAYS *fast_load_days), ());
    MOCK_METHOD(UBYTE, CLIENT_GetHdDisplayFormat, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsHDSupported, (), ());
    MOCK_METHOD(void, CLIENT_GetScreenOffset, (USHORT *vertical_offset, USHORT *horizontal_offset), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultVideoMode, (), ());
    MOCK_METHOD(LONG, CLIENT_GetLivePriority, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetDownloadSpoofing_OUI_SSU_ProviderValue, (), ());
    MOCK_METHOD(TABLE_TYPE_LINKAGE_DESC, CLIENT_GetDownloadSpoofing_OUI_SSU_Table_Type, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetClientNetworkConfigByIndex, (USHORT client_index, CLIENT_NETWORK_CONFIG* client_network_config), ());
    MOCK_METHOD(USHORT, CLIENT_GetClientDiseqCModeByIndex, (USHORT client_index, DISEQC_MODE* diseqc_mode), ());
    MOCK_METHOD(USHORT, CLIENT_GetFTABaseChannelNumber, (), ());
    MOCK_METHOD(STATUS, CLIENT_getPPVPasswordStatus, (UBYTE *PPV_password_on), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultPinStatus, (UBYTE *default_pin_status), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetDefaultIRReceiverControlStatus, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsAudioTypePrefOverLanguage, (), ());
    MOCK_METHOD(SAT_GENERIC_TUNING_MODE, CLIENT_GetSatelliteTuningMode, (), ());
    MOCK_METHOD(void, CLIENT_IsSubtitleEnabledStatus, (BOOLEAN *subtitle), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultSiLanguagePref, (ISO639* arg_default_si_lang), ());
    MOCK_METHOD(UBYTE, CLIENT_GetIEC958AudioDelay, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetHDMIAudioDelay, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultIRUnitProtocol, (), ());
    MOCK_METHOD(void*, CLIENT_GetBissWord, (USHORT biss_word_index), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsFirstTimeInstallationNeeded, (), ());
    MOCK_METHOD(STATUS, CLIENT_getDefaultCALanguage, (ISO639 *ca_lang), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsMultipleGoForSubtitleEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_DefaultIPConfig, (CLIENT_IPCONFIG_CONTROL* ip_config), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsIPConfigSupportEnabled, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetDefaultRecurringBookingPriority, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetReturnpathDetails, (RETURN_PATH_CFG_STRUCT *cfg), ());
    MOCK_METHOD(STATUS, CLIENT_GetReturnpathAvailabilityDetails, (RETURN_PATH_CFG_STRUCT *cfg), ());
    MOCK_METHOD(ULONG, CLIENT_GetDefaultTtxtSubtitleTransparency, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsUpdateAudioControlSettingsRequired, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsAutoScanOnStartupEnabled, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetDefaultExpirationTime, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetDefaultPPVPushExpirationTime, (), ());
    MOCK_METHOD(LONG, CLIENT_GetHDDSpinDownDeviceID, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetOCTConfigParam, (OOB_CONFIG_PARAM *oob_config_param), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsPPCConfigSupportEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultPPCConfig, (CLIENT_PPCCONFIG_CONTROL* ppc_config), ());
    MOCK_METHOD(ULONG, CLIENT_GetDefaultPPVExpirationDuration, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultAutoStandbySettings, (void *settings), ());
    MOCK_METHOD(LONG, CLIENT_GetOtherNetworkServicesStorage, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetFlashRecordWriteThreshold, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetFFSFTAFileVersion, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetInteractiveExitKey, (ULONG **itv_exit_event_list, USHORT *itv_exit_key_count), ());
    MOCK_METHOD(STATUS, CLIENT_GetITVExitMultikey, (ULONG **itv_exit_multikey_list, USHORT *itv_exit_multikey_count), ());
    MOCK_METHOD(USHORT, CLIENT_GetNITCableVODotherNetworkId, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultFavUserName, (USHORT user_index, UBYTE *user_name), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsAutoFECEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_XTV_General_Settings_Supported, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_Dolby_Digital_Settings_Supported, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_HD_Settings_Supported, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_Audio_Control_Supported, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_SCART_Settings_Supported, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetMaxAllowedBookmarks, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_MDUSateliteDeliveryForFTAEnabled, (), ());
    MOCK_METHOD(USHORT, CLIENT_MDUDefaultSateliteDeliveryRegionID, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_NDSHybridModulaionForDVBS2Enabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSignedNITEnable, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetDefaultVideoDisplayMode, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsRegionIdFromCardSupported, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetMaxAllowedNumPushEvents, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetTestNetworkId, (USHORT *test_network_id), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsVolumeCompensationEnabled, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultCallerIDDisplayDuration, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetSatelliteName, (DELIVERY_DESC tuning_data, UBYTE* satellite_name), ());
    MOCK_METHOD(BOOLEAN, CLIENT_DisableSubtitlesInDefaultLanguage, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetSoftwareDownloadStandbyWaitTime, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetXTVSuppressionExpiryTimeInSecs, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsBoxInfoEnabled, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultLNBMode, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetUserNvramResetItemList, (void *reset_item_list), ());
    MOCK_METHOD(ULONG, CLIENT_MonitorSITableLoadStatusWhileScanning, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetInvalidPseudoChannelNumber, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsPostProcessingRequiredForCableScan, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsDynamicUpdationOfHomeTSRefEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSIAcquisitionSupportedForOtherNetwork, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultPinControl, (UBYTE *triesleft, UBYTE *timeleft), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsBATServicesSubsetOfOtherNetwork, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetBroadcasterHiddenLCN, (USHORT *lcn), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsUserMonitoringEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetSecondaryPinControlItemOrder, (USHORT *no_of_itemids, void **item_id), ());
    MOCK_METHOD(STATUS, CLIENT_GetPinControlTypeOrder, (USHORT *no_of_items, void **item_type), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsXtvSupportReqInCardlessOp, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetOtherNetworkServicesPCNOrderingRange, (USHORT range_idx, ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range, ONS_CLIENT_PCN_ORDERING_TYPE *type), ());
    MOCK_METHOD(STATUS, CLIENT_GetOCTServerClientIndex, (LONG oct_server_type, UBYTE *client_server_index), ());
    MOCK_METHOD(STATUS, CLIENT_GetServerPortOffset, (OCT_SERVER_TYPE oct_server_type, USHORT *offset), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultOCTServerInfo, (LONG oct_server_type, void *serverInfo), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSoftwareDownloadNotificationReq, (), ());
    MOCK_METHOD(ONS_CONTENT_TAG, CLIENT_GetONSFlashStorageContentTag, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsStorageDeviceInfoEnabled, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetActiveToPassiveStandbyDuration, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsPassiveStandbyEnabled, (), ());
    MOCK_METHOD(void, CLIENT_GetDefaultScreenSaverSettings, (APPMGR_SCREENSAVER_SETTINGS *scr_saver_settings), ());
    MOCK_METHOD(USHORT, CLIENT_getNumOfDefaultMulticastAddress, (), ());
    MOCK_METHOD(STATUS, CLIENT_getDefaultMuticastAddressList, (USHORT multicast_info_index, USHORT *prov_info_type, PROVISION_INFORMATION *prov_info), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultValidationMode, (), ());
    MOCK_METHOD(void, CLIENT_GetDefaultFrontEndType, (UBYTE *num_front_end, ULONG **default_front_end_type), ());
    MOCK_METHOD(USHORT, CLIENT_GetDefaultInstallationMode, (), ());
    MOCK_METHOD(void, CLIENT_GetDhcpVendorClassId, (DHCP_VENDOR_CLASS_ID_INFO *dhcpVendorClassId, USHORT installation_mode), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultFETypeBasedOnConnectionType, (SOURCE_CONNECTION_TYPE source_connection, FRONTEND_TYPE* front_end_source), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsFavouriteLCNSupportEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsDynamicNITSigningEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsDynamicBATSigningEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetNITPassphraseByteIndexOfCard, (UBYTE *num_of_list, CARD_BYTE_INDEX *card_byte_index), ());
    MOCK_METHOD(STATUS, CLIENT_GetBATPassphraseByteIndexOfCard, (UBYTE *num_of_list, CARD_BYTE_INDEX *card_byte_index), ());
    MOCK_METHOD(STATUS, CLIENT_GetDVBCharSetPrefix, (UBYTE *char_set), ());
    MOCK_METHOD(STATUS, CLIENT_GetCommonServiceGenreValue, (ULONG *genre_value), ());
    MOCK_METHOD(UBYTE, CLIENT_GetGenreDescriptorTag, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetSEConfigParams, (STAT_ENG_CONFIG_PARAMS *se_config_params), ());
    MOCK_METHOD(STATUS, CLIENT_GetSEServiceSuppressionList, (STAT_ENG_SERVICE_SUPPRESSION_LIST *se_service_suppression_list), ());
    MOCK_METHOD(STATUS, CLIENT_GetSEGenreSuppressionList, (STAT_ENG_GENRE_SUPPRESSION_LIST *se_service_suppression_list), ());
    MOCK_METHOD(STATUS, CLIENT_GetSEServiceTypeSuppressionList, (STAT_ENG_SERVICE_TYPE_SUPPRESSION_LIST *se_service_type_suppression_list), ());
    MOCK_METHOD(STATUS, CLIENT_GetSEAllGenreCombinations, (STAT_ENG_GENRE_COMBOS *se_all_genre_combos, UBYTE *size), ());
    MOCK_METHOD(ULONG, CLIENT_GetAllSDTAcquisitionTimeout, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetAutoFavSuppressedServiceTypes, (AUTOFAV_SUPPRESSED_SVC_TYPES *supp_svc_types), ());
    MOCK_METHOD(SUBTITLE_TYPE_PREF, CLIENT_GetSubtitleTypePreference, (), ());
    MOCK_METHOD(STATUS, CLIENT_DefaultReturnPathConfiguration, (void* rpath_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetGracePeriodDuration, (ULONG *ippv_grace_period, ULONG *oppv_grace_period), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsEITScheduleNotificationDisabled, (), ());
    MOCK_METHOD(void, CLIENT_GetDefaultBackgroundColour, (OSDYUVCOLOUR* colour_config), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsKeepDisplayFormatInPIGWindow, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsOverrideCardRegionID, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetCountryCode, (COUNTRY_CODE *country_code), ());
    MOCK_METHOD(USHORT, CLIENT_GetOverriddenRegionId, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsUserProfileEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetUserPropertyList, (UBYTE *num_user_property, void** user_profile), ());
    MOCK_METHOD(STATUS, CLIENT_GetUserMaxServiceBoundary, (UBYTE *num_user_list, USER_NVRAM_MAX_SERVICE_BOUNDARY **user_service_boundary), ());
    MOCK_METHOD(void, CLIENT_GetStaticRecordedProgramCatalogInfo, (int *filter_type, int *sort_type), ());
    MOCK_METHOD(USHORT, CLIENT_GetDefaultVODAssetEncodingType, (), ());
    MOCK_METHOD(PUSH_GROUP_NAME_SOURCE, CLIENT_GetTargetedPushGroupNameSource, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsPinProtectedForInteractiveXpush, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_DisablePrivateDataSpecifier, (), ());
    MOCK_METHOD(UBYTE, CLIENT_EMMBasedBouquetOffset, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetPsuedoPFSchedulingMode, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetFrontEndsConfiguration, (FRONTEND_CONFIGURATION **frontend_config, USHORT *total_frontends), ());
    MOCK_METHOD(STATUS, CLIENT_GetLiveTunerReservedLnbModes, (uint32_t *total_lnb_modes, uint32_t **live_tuner_reserved_lnb_modes), ());
    MOCK_METHOD(BOOLEAN, ClientDisableLiveStreamingFor2TunerMode, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultSlideShowDelay, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetBootUpAdIframeZoneID, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetBootUpAdVideoZoneID, (), ());
    MOCK_METHOD(void, CLIENT_GetDefaultEPGServiceListInfo, (void *srv_list_info), ());
    MOCK_METHOD(SERVICE_CHANNEL_NUM, CLIENT_GetDefaultStartupService, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSearchHistoryStoredInNVRAM, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultSubscriptionExpirationConfig, (CLIENT_DEFAULT_SE_CONFIG *expiration_config), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultAudioRouting, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultTVType, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetWifiConnectionRetriesConfiguration, (CLIENT_WIFI_CONNECTION_CONFIG * wifi_connection_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetWifiTimeOutValues, (CLIENT_WIFI_TIMEOUT_CONFIG *timeout_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetWifiAPConfigParams, (CLIENT_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params), ());
    MOCK_METHOD(STATUS, CLIENT_GetWifiAPPreference, (CLIENT_WIFI_AP_PREFERENCE *ap_pref), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultPrepaidServiceExpirationConfig, (CLIENT_DEFAULT_PS_CONFIG *expiration_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetSATCRDevicesInfo, (SATCR_DEVICE_INFO** satcr_info, USHORT* size), ());
    MOCK_METHOD(STATUS, CLIENT_GetSubtitlePreferenceOrder, (SUBTITLE_STANDARD **lang_std, USHORT *num_item), ());
    MOCK_METHOD(STATUS, CLIENT_GetClosedCaptionFonts, (CLIENT_FONT_EX **cc_fonts, USHORT *num_fonts), ());
    MOCK_METHOD(ULONG, CLIENT_GetDefaultUserSubtitlePreference, (), ());
    MOCK_METHOD(void, CLIENT_GetFDCAPreferredDeliveryTag, (UBYTE *pref_delivery_tag), ());
    MOCK_METHOD(STATUS, CLIENT_GetPlayerFDConfiguration, (UBYTE fd_id, ULONG *fd_state), ());
    MOCK_METHOD(USHORT, CLIENT_getDefaultTuningDataListSize, (USHORT tag), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultPDLPlaybackSetting, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetUpnpMediaServerConfigInfo, (CLIENT_UPNP_MEDIASERVER_PROPERTIES *props_data), ());
    MOCK_METHOD(STATUS, CLIENT_GetMRDVRDeviceSTBFeatureList, (UBYTE** feature_list), ());
    MOCK_METHOD(STATUS, CLIENT_GetUpnpDeviceModelDescSuffix, (CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX_TYPE *suffix_id), ());
    MOCK_METHOD(STATUS, CLIENT_GetONSPCNOrderingRangeEx, (ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range, UBYTE *arr_size, ONS_CLIENT_PCN_ORDERING_TYPE *type), ());
    MOCK_METHOD(USHORT, CLIENT_GetNetworkConfigListSize, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetNetworkInfoConfig, (CLIENT_NETWORK_INFO **info, USHORT *no_of_configs), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultServerURLConfig, (void **server_url_config, USHORT *config_size), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsEITEnabledForThirdPartyServicesInBouquet, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetUnsubscribedTableInformation, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultCustomOSDSettings, (ISO639* default_lang), ());
    MOCK_METHOD(STATUS, CLIENT_GetApplicationMenuConfig, (APP_MENU_BLOCK_DEFAULT_CONFIG *menu_config), ());
    MOCK_METHOD(void, CLIENT_GetActiveOutputPortConfig, (USHORT *default_active_ports), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultLNBConnectionConfig, (void* connection_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetClosedCaptionConfigParams, (void *cc_params), ());
    MOCK_METHOD(BOOLEAN, CLIENT_isCCInsertionOnVBIEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetFPMonitorCAOSDExemptionList, (ULONG **ca_msg_num_list, UBYTE *list_size), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsADAcquisitionRequiredOnBootUp, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetFrontPanelDisplaySetting, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetUserInactiveTime, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetStandbyLuminosity, (), ());
    MOCK_METHOD(void*, CLIENT_GetCustomService, (UBYTE indx), ());
    MOCK_METHOD(UBYTE, CLIENT_GetBoxPurchaseMode, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetServListAcqstnTimeout, (), ());
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
    MOCK_METHOD(ULONG, CLIENT_GetStreamAuxPrivateDataTimeout, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetStreamAuxPrivateDataTableId, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetAuxPrivateDataStreamType, (), ());
#endif
    MOCK_METHOD(UBYTE, CLIENT_GetResetFavoriteUserID, (), ());
    MOCK_METHOD(AD_DATA_SOURCE, CLIENT_GetAdDataSource, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetBouquetOffsetForHybrid, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_UseBouquetOffsetForIPMode, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetBouquetOffsetForIPMCOTTMode, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsOpenBATFilteringEnabled, (), ());
    MOCK_METHOD(void, CLIENT_GetDefaultReminderAttributes, (void *reminder_attributes), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultTimeBasedMasterBlockConfig, (void *time_based_block_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultTimeBasedServiceBlockConfig, (void *time_based_block_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetSeriesDelimeter, (SERIES_DELIMITERS *delimiters), ());
    MOCK_METHOD(USHORT, CLIENT_GetCountForServiceRemoval, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetSoftwareDownloadBookingPriority, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetReviewBufferPriority, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetRemoteBookingPriority, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetSupportedPVRCapabalities, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetSecondaryPinControl, (USHORT nv_index, void *client_pin_info), ());
    MOCK_METHOD(UBYTE, CLIENT_GetContentTransferThreshold, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetDefaultEnabledUpnpServices, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetOCTServerClientOrder, (void **oct_server_order), ());
    MOCK_METHOD(USHORT, CLIENT_GetDefaultJumpOffsetDuration, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetDefaultTrickplayBannerTimeout, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultSessionSettings, (CLIENT_SESSION_SETTINGS *settings), ());
    MOCK_METHOD(STATUS, CLIENT_GetDbRefreshInfoOnBraodcasterUpdate, (DB_REFRESH_INFO **db_refresh_info, USHORT *num_elements), ());
    MOCK_METHOD(EIT_SOURCE, CLIENT_GetEITSource, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDRMASAC4ListenerPortNumber, (USHORT *port_num), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultPDLSettings, (void *pdl_settings), ());
    MOCK_METHOD(SERVICE_CHANNEL_NUM, CLIENT_GetPushPsuedoChannelNumber, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetServiceTuneBlockParam, (SERVICE_TUNE_BLOCK_PARAMS *serv_tune_block_param), ());
    MOCK_METHOD(UBYTE, CLIENT_GetServiceTypeOfDataService, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetFeatureAuthorizationInfo, (FEATURE_AUTHORIZATION_INFO *authorization_info), ());
    MOCK_METHOD(SERVICE_TYPE_MASK, CLIENT_GetPushBlockedServiceTypeMask, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetJitWindow, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetQuickSearchDuration, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsXPUSHStartTimeBasedDeletionSupported, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetCAExpiryDateTypesSupported, (ULONG *expiry_dates_types), ());
    MOCK_METHOD(STATUS, CLIENT_GetCardlessOpFeatureSupportList, (CLIENT_FEATURE_IN_CARD_LESS **feature_list, USHORT *no_of_configs), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultSwitchModes, (CLIENT_SWITCH_MODES **modes, USHORT *total_modes), ());
    MOCK_METHOD(STATUS, CLIENT_GetUnicastDefaultSwdldCtrlFilePath, (UBYTE **dld_url), ());
    MOCK_METHOD(STATUS, CLIENT_GetUnicastDefaultSwdldVersion, (USHORT *version), ());
    MOCK_METHOD(STATUS, CLIENT_GetDownloadTuningData, (USHORT entry_point_index, DELIVERY_DESC *delivery_desc), ());
    MOCK_METHOD(UBYTE, CLIENT_GetEDIDDefaultAudioPreference, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultDDOutputPreferred, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetEdidAudioPreference, (UBYTE *pref_list), ());
    MOCK_METHOD(UBYTE, CLIENT_GetEdidAudioPrefListSize, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetEDIDResolutionPreferenceList, (void *preference_list), ());
    MOCK_METHOD(UBYTE, CLIENT_GetEDIDRefreshRatePreferenceList, (void *rf_rate_preference_list), ());
    MOCK_METHOD(UBYTE, CLIENT_GetEDIDDefaultVideoPreference, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetNetworkDevicePriorityList, (NW_DEV_PRIORITY_LIST **nw_device_priority, USHORT *priority_array_size), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultEPGPrefLang, (ISO639 *default_epg_pref_lang, UBYTE* no_of_pref_lang), ());
    MOCK_METHOD(STATUS, CLIENT_GetDeviceIDTypeForHECommunication, (DEVICE_ID_TYPE *device_id_type), ());
    MOCK_METHOD(STATUS, CLIENT_GetDeviceIDTypeForRNCCPEIDConfig, (DEVICE_ID_TYPE *device_id_type), ());
    MOCK_METHOD(STATUS, CLIENT_GetLongKeyPressConfig, (LONG_KEY_ACTION_INFO** action_info, ULONG* count), ());
    MOCK_METHOD(STATUS, CLIENT_GetLongKeyPressDuration, (ULONG* duration), ());
    MOCK_METHOD(STATUS, CLIENT_GetCountryNameFromDVBCountryCode, (COUNTRY_CODE *country_code, UBYTE *country_name), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultPRMServerInfo, (OCT_SERVER_INFO *serverInfo), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultMDRMServerInfo, (void *serverInfo), ());
    MOCK_METHOD(UBYTE, CLIENT_GetSkipChannelStartBitOnCardRegion, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetTotalNumOfSkipBitsOnCardRegion, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetIptvCommonTableList, (USHORT **table_array_ptr, USHORT *table_array_size), ());
    MOCK_METHOD(STATUS, CLIENT_GetIptvNewTsNullConsumerTableList, (USHORT **table_array_ptr, USHORT *table_array_size), ());
    MOCK_METHOD(UBYTE, CLIENT_GetMaxNumOfEditableEntryPointSlots, (), ());
    MOCK_METHOD(UBYTE*, CLIENT_GetEditableEntryPointIndexList, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsListPostionUpdateRequireOnBootup, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsStartupServStoredAsTriplet, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsEITAcquisitionEnabledFromSource, (EIT_ACQUISITION_SOURCE eit_source), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultStartUpServEnableStatus, (), ());
    MOCK_METHOD(STATUS, CLIENT_IsHEVCServiceAllowed, (BOOLEAN *hevc4kAllowed, BOOLEAN *hevcHDAllowed), ());
    MOCK_METHOD(STATUS, CLIENT_GetPrimeTimeDefaultConfiguration, (PRIMETIME_CONFIGURATION *primetime_config), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetIsPPVRecordFromCDAllowed, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetIsPPVReminderFromCDAllowed, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetClientDefaultEDIDMode, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultBootupAdDuration, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsPPVHistoryAllowedForSeriesId, (USHORT series_id), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetIsReadDeviceDescSuffixFromBCA, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetLinearEventsExpiryDateTypesSupported, (ULONG *expiry_dates_types), ());
    MOCK_METHOD(STATUS, CLIENT_GetNVRAMAreaTypeRemoveList, (USHORT *no_of_items, void **remove_list), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultParentalRating, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetSATCRActualUserBandSequence, (ULONG *actualUBSequence), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultSatCrUBConfigSet, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultNoSignalDescData, (UBYTE *default_len, UBYTE *default_desc_data), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultRecommendationSettings, (STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultEULASettings, (USHORT client_index, EULA_STATUS *eula_status), ());
    MOCK_METHOD(STATUS, CLIENT_GetEULASettingsIndex, (EULA_TYPE eula_type, USHORT *client_index), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultMOCASettings, (STORAGE_MOCA_SETTINGS *moca_settings), ());
    MOCK_METHOD(STATUS, CLIENT_GetCryptoSeedKeyPair, (CLIENT_CRYPTO_SEED_KEY_PAIR *moca_seed_key_pair), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultNUANCESettings, (STORAGE_NUANCE_SETTINGS *nuance_settings), ());
    MOCK_METHOD(UBYTE, CLIENT_GetWatermarkUniqueIdentifier, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsEditableEntryPoint, (USHORT entry_point_index), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsRollBackBackupInFFSRequired, (), ());
    MOCK_METHOD(BOOLEAN, ClientEnableFavouriteListAMSLoggingOnBootup, (), ());
    MOCK_METHOD(STATUS, Client_GetDefaultMulticastHosts, (MULTICAST_HOST_NAME_PORT *multicastHostNameAndPortInfo), ());
    MOCK_METHOD(STATUS, Client_GetDefaultSATCRDeviceInfo, (USHORT satcr_device_mode, USHORT *satcr_device_port_no), ());
    MOCK_METHOD(STATUS, CLIENT_GetIpcSwDownloadConfig, (DLDMGWMHC_CONFIG *ipc_sw_dld_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetSwUpgradeSourceInfo, (void *upgrade_src_info), ());
    MOCK_METHOD(USHORT, CLIENT_GetDefaultDeliveryRegionId, (LNB_DEVICE lnb_mode), ());
    MOCK_METHOD(ULONG, CLIENT_GetDefaultBSLCOMMTableId, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetForceSyncConfig, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetGreenFactoryConfig, (), ());
    MOCK_METHOD(CLOUD_SYNC_FEATURE_MASK, CLIENT_GetCloudSyncFeatureMask, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultNwIfaceStatusList, (void **iface_config, USHORT *num_of_iface), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultMGWStaticIPNWParams, (NETWORK_PARAMETERS *net_param), ());
    MOCK_METHOD(ULONG, CLIENT_GetDigitalLnbValues, (ULONG signal_frequency, UBYTE lnb_type, UBYTE polarisation), ());
    MOCK_METHOD(STATUS, Client_AutoStandRebootConfig, (AUTO_STANDBY_REBOOT_CONFIG *standbyConfigInfo), ());
    MOCK_METHOD(uint32_t, Client_GetTimeOffsetForIpOperatingMode, (), ());
    MOCK_METHOD(void, CLIENT_GetConfiguredNetworkInterfacesForHBM, (UBYTE *no_of_interfaces, UBYTE ***interfaceList), ());
    MOCK_METHOD(UBYTE, CLIENT_GetLocalPVREnabledStatus, (), ());
    MOCK_METHOD(STATUS, CLIENT_IsStaticPVRWhiteListEnabled, (UBYTE *is_whitelist_enabled), ());
    MOCK_METHOD(STATUS, CLIENT_getDefaultDCSSTuningData, (USHORT entry_point_index, DELIVERY_DESC *delivery_desc), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultEPGTransparencyLevel, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetDefaultHomeScreenTimeout, (), ());
    MOCK_METHOD(STATUS, CLIENT_getActionDelayDuration, (CLIENT_ID_FOR_RANDOM_DELAY client_id, uint32_t *client_config_delay_duration), ());
    MOCK_METHOD(STATUS, CLIENT_GetIvpParentalMappingTable, (USHORT *ivp_pr_value, USHORT *card_pr_value, USHORT* size), ());
    MOCK_METHOD(BOOLEAN, CLIENT_ExitInteractiveForUnhandledViewingProblem, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetInteractiveExitViewingProblems, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsReminderAcceptByDefaultEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_getDefaultDCSSReProgramStageVersion, (STORAGE_ODU_REPROGRAM_INFO *dcss_reprog_stage_info), ());
    MOCK_METHOD(uint32_t, CLIENT_GetSubstitutionTriggerDelay, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetNumInvalidTranspondersInNIT, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetNVRAMInitRetryCount, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSkipChannelByAuthStatusFromMasterSource, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSecureVideoPipelineEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsUserAgentWithSTBIdentityEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultCurrencyCode, (CLIENT_CURRENCY_CODE *currency_code), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultSubscriberUri, (UBYTE *uri_str, ULONG uri_length), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultStbId, (UBYTE *stb_id, ULONG length), ());
    MOCK_METHOD(STATUS, CLIENT_GetAccountBalanceBitPositions, (UBYTE *display_bit_pos, UBYTE *calculate_bit_pos), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsNDSCasWhiteListEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetNDSCasWhiteList, (USHORT *nds_cas_white_list, USHORT* size), ());
    MOCK_METHOD(BOOLEAN, CLIENT_ControlNdsGFXClients, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsNativeSystemUIEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetKeyEventMappingForEPG, (KEY_MAPPING_INFO** key_mapping_info, UBYTE* count), ());
    MOCK_METHOD(STATUS, CLIENT_GetVirtualKeyEventList, (ULONG** virtual_key_event_list, UBYTE* count), ());
    MOCK_METHOD(USHORT, Client_MaxDigitInChannelNumber, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetAppBootonSuspendValidationList, (UBYTE *num_criteria, APP_BOOTON_SUSPEND_CRITERIA_TYPE *launch_criteria), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsRcuSWUpdateSupported, (), ());
    MOCK_METHOD(uint32_t, CLIENT_GetBTDiscoveryTimeout, (), ());
    MOCK_METHOD(int32_t, CLIENT_IsServicesFoundNotificationEnabledPerTS, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_DCSSLNBReprogramScanRequired, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsConnectedBlockedChannelImplEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetDolbyDigitalEnableStatusFromMW, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSwDownloadEMMFromPersistenceEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetSwDownloadEMMExpiryDuration, (ULONG *emm_expiry_duration), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSwDownloadEMMFromRAMEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsParentalMigrationSupported, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetParentalMigrationMappingTable, (UBYTE *old_threshold_values, UBYTE *new_threshold_values, UBYTE* count), ());
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
    MOCK_METHOD(STATUS, CLIENT_GetSupportedAppList, (UBYTE *num_apps, PREINTOTTAPPS_SUPPORTED_APP_INFO supported_app_Name_list[OTTAPPS_MAX_SUPPORTED_APP_NAMES]), ());
    MOCK_METHOD(STATUS, CLIENT_GetAppVersionRetryCount, (USHORT *num_retry), ());
    MOCK_METHOD(STATUS, CLIENT_GetAppVersionRetryInterval, (USHORT *retry_interval), ());
    MOCK_METHOD(STATUS, CLIENT_GetAppVersionCacheInterval, (USHORT *cache_interval_min), ());
    MOCK_METHOD(STATUS, CLIENT_GetWebHostedAppPrefix, (UBYTE **web_hosted_app_prefix), ());
#endif
    MOCK_METHOD(void, Client_GetOffsetValuesForCovertFP, (COVERTFP_OFFSET *offsetvalue), ());
    MOCK_METHOD(BOOLEAN, Client_GetDefaultWifiAPBssidCheckAllowedStatus, (), ());
    MOCK_METHOD(BOOLEAN, Client_GetWifiAPInfoWithoutMacDependency, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultSATCRDeviceInfoIndex, (USHORT satcr_nvram_index, USHORT *satcr_default_client_info_index), ());
    MOCK_METHOD(STATUS, CLIENT_GetTimeZoneInfo, (UBYTE **tz_softlink_path, UBYTE **tz_prefix_path, TIME_ZONE_COUNTRY_DATA **timeZone_data, ULONG *max_country), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsTSBasedServiceFilteringEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultOnScreenLangEnable, (UBYTE *lang_enabled), ());
    MOCK_METHOD(STATUS, CLIENT_GetLinkageTypePerFeature, (TABLE_TYPE_LINKAGE_DESC table_type, LINKAGE_DESC_DATA linkage_data, UBYTE *linkage_type), ());
    MOCK_METHOD(int32_t, Client_GetLoaderVersionForWiFiMeshRoamingSuport, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetWifiAutoSwitchDelayDuration, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetDefaultCloudSyncFlag, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsRcuSwVersionVendorIdIgnored, (), ());
    MOCK_METHOD(BOOLEAN, Client_GetProvisiongUpdateFlag, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultPeriodicRebootSettings, (PERIODIC_REBOOT_SETTINGS *settings), ());
    MOCK_METHOD(STATUS, CLIENT_GetFallbackTSScanIndexRange, (UBYTE *start_index, UBYTE *end_index), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsFallbackTSScanEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetModemConfigParam, (MODEM_PARAMS *modem_param), ());
    MOCK_METHOD(STATUS, CLIENT_GetCommercialIconInfo, (CLIENT_COMMERCIAL_ICON_INFO *commercial_icon_cfg), ());	
#ifdef ENABLE_HDMI_CEC_SUPPORT
    MOCK_METHOD(STATUS, CLIENT_GetHdmiCecConfig, (HDMI_CEC_CONFIG *cec_config), ());
#endif
	MOCK_METHOD(UBYTE, CLIENT_GetDefaultAdultFiteringSetting, (), ());
	MOCK_METHOD(BOOLEAN, CLIENT_GetDefaultBTAutoConnectStatus, (), ());
	MOCK_METHOD(STATUS, CLIENT_GetDefaultBTAdapterFriendlyName, (UBYTE *friendly_name), ());
	MOCK_METHOD(STATUS, CLIENT_GetDcssReprogrammingConfiguration, (_out_ DCSS_REPROGRAMMING_CONFIGURATION *dcss_reprogramming_config), ());
	MOCK_METHOD(STATUS, CLIENT_GetUSBWhiteListDeviceList, (_in_out_ CLIENT_DEVICE_INFORMATION** device_info), ());
	MOCK_METHOD(ULONG, CLIENT_GetUserDefinedDcssSwitchPoint, (), ());
	MOCK_METHOD(BOOLEAN, CLIENT_IsTransientSignalLockStatusEnabled, (), ());
	MOCK_METHOD(ULONG, CLIENT_GetTimeInStandbyToStartDCSS, (), ());
	MOCK_METHOD(ULONG, CLIENT_GetRandomTimeInStandbyToStartDCSS, (), ());
	MOCK_METHOD(STATUS, CLIENT_GetDCSSReprogramData, (_in_ DCSS_VENDOR_TYPE vendor_type, _out_ DCSS_PROGRAM_DATA **reprogram_data), ());
	MOCK_METHOD(STATUS, CLIENT_getDCSSReProgramLnbOrder, (UBYTE * lnb_count, ULONG * lnb_order), ());
	MOCK_METHOD(STATUS, CLIENT_getDefaultDCSSReProgramTuningData, (USHORT entry_point_index, DELIVERY_DESC *delivery_desc), ());
#ifdef ENABLE_FP_MONITORING
    MOCK_METHOD(STATUS, CLIENT_GetFPMonitorNITLinkage, (UBYTE *nit_linkage), ());
#endif /* ENABLE_FP_MONITORING */
	

};

#endif /* CLIENT_CFG_MOCK_HEADER */
