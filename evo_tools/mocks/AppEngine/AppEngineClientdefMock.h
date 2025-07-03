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
 * AppEngineClientdefMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 24-06-2025
 *
 * @brief This file contains the Mock Class header file GTest L2 Test cases
    for AppEngine API's Interfaces it uses Unique class object to handle C to CPP call transition.
 */

#ifndef CLIENTDEF_MOCK_HEADER
#define CLIENTDEF_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include <stdio.h>
#include <time.h>
#include <string.h>


#ifdef __cplusplus
extern "C" {
#endif


#include "type.h"
#include "device.h"
#include "apitype.h"

#include "xtv1_037.h"

#include "appevent.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "api_ieng.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apicdb.h"
#include "apidev.h"
#include "apiprov.h"
#include "apidld.h"
#include "appmgr.h"
#include "apihdtv.h"
#include "apinvram.h"
#include "apievent.h"
#include "api_upnp.h"
#include "api_ffs.h"

#include "apicontext.h"

/* #ifdef FEATURE_GLOBAL_SEARCH
#include "gsa_api.h"
#endif */

#ifdef __cplusplus
#define class c_struct_class_member // Temporarily define 'class' to avoid keyword clash
#define operator c_struct_operator_member // Temporarily define 'class' to avoid keyword clash
#endif
#include "gsa_api.h"
#ifdef __cplusplus
#undef class // Restore 'class' as a keyword for C++
#undef operator // Restore 'operator' as a keword for C++
#endif

#include "hdiusrio.h"

/* CMCF Inc */
#if (defined FEATURE_RICH_METADATA || defined FEATURE_METADATA_IMAGE_CACHING \
    || defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_CHANNEL_LOGO)
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#endif

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"

#ifdef __cplusplus
#define class c_struct_class_member // Temporarily define 'class' to avoid keyword clash
#define operator c_struct_operator_member // Temporarily define 'class' to avoid keyword clash
#endif
#include "naviapi.h"
#ifdef __cplusplus
#undef class // Restore 'class' as a keyword for C++
#undef operator // Restore 'operator' as a keword for C++
#endif

/* SafeC includes */
/* #ifdef SAFEC_LIB_SUPPORT */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
/* #endif */ /* SAFEC_LIB_SUPPORT */

#if (defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_METADATA_IMAGE_CACHING \
    || defined FEATURE_CHANNEL_LOGO)
#include "apimdm.h"
#endif

#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO)
#include "imagecaching.h"
#endif /* FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO */

#include "memcfg.h"
#include "psclite_nvram.h"
#include "locator.h"
#include "storage_api.h"
/* #define EXTERN_CLIENT_API - For MHDK on Win32 */
#define EXTERN_CLIENT_API
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine */
#include "appbase.h"
#include "istorage.h"
#include "transportstream.h"
#include "apicaprv.h"
#include "purchase.h"
#include "dvbsim.h"
#include "xtvsim.h"
#include "dvbeim.h"
#include "onsim.h"
#include "xtveim.h"
#include "mosaic.h"
#include "parental.h"
#include "videoguard.h"
#include "favourites.h"
#include "cablescan.h"
#include "sevensegmentdisplay.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "stream.h"
#include "system.h"
#include "pinman.h"
#include "ppcparams.h"
#include "frontpanel.h"
#include "networksearch.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"
#include "blocked.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif /* FEATURE_AMS */
#include "wifi.h"

#ifndef FEATURE_ALL
#include "client.h"
#endif

#ifdef FEATURE_GLOBAL_SEARCH
#include "globalsearch.h"
#endif

#ifdef ENGINE_AIT_SUPPORT_ENABLED
#include "api_ait.h"
#include "aithandler.h"
#endif
#include "mhcclient.h"
/* Extern all Client APIs in clientdef.h */
#include "clientdef.h"

#include "systemconfig.h"


DIGITAL_AUDIO_OUTPUT_FORMAT f_iec958Support = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
DIGITAL_AUDIO_OUTPUT_FORMAT f_hdmiSupport = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
OPMODE_SUPPORT f_opModeSwitching = OPMODE_SWITCHABLE_NONE;
BOOLEAN f_isDolbyDecoderPresent = (BOOLEAN) FALSE;

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

/**
 * @brief Mock class for clientdef.h public APIs.
 * Inherits from EvoModuleMock and provides MOCK_METHODs for each public function.
 */
class AppEngineClientdefMock : public EvoModuleMock
{
public:
    virtual ~AppEngineClientdefMock() {}

    // Mock APIs for clientdef.h (excerpt: lines 60-450)
    MOCK_METHOD(ULONG, CLIENT_NumServicesWithEitSch, (), ());
    MOCK_METHOD(USHORT, CLIENT_BouquetBaseValue, (), ());
    MOCK_METHOD(USHORT, CLIENT_BouquetOffset, (), ());
    MOCK_METHOD(USHORT, CLIENT_SubBouquetOffset, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetBroadcasterNetworkTuneDuration, (), ());
    MOCK_METHOD(USHORT, CLIENT_NumConstantEntryPoints, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsAutoScanEnabledonUserEntryPoint, (), ());
    MOCK_METHOD(LONG, CLIENT_ParentalRatingOverrideTimeout, (), ());
    MOCK_METHOD(ULONG, CLIENT_BlockedChannelOverrideTimeout, (), ());
    MOCK_METHOD(FONT*, CLIENT_ClientSubtitleFont, (), ());
    MOCK_METHOD(SUBTITLE_FONTS*, CLIENT_GetSubtitleFontList, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetSubtitleFontCount, (), ());
    MOCK_METHOD(TELETEXT_TRIPLET_DETAILS*, CLIENT_GetTeletextTripletList, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetTeletextTripletsCount, (), ());
    MOCK_METHOD(LONG, CLIENT_GetDefaultAverageBitRate, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetCaHoleSkipLength, (), ());
    MOCK_METHOD(LONG, CLIENT_GetRBAllowedServiceTypes, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetLedDisplayTimeout, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetNumCASubscriberAccounts, (), ());
    MOCK_METHOD(STATUS, Client_GetNvramResetItems, (NVRAM_RESET_SETTINGS *pstreset_settings), ());
    MOCK_METHOD(STATUS, CLIENT_GetLedPreferrenceBasedonServiceType, (ENG_SVC_INDICATOR_TYPE **source_array, UBYTE *no_of_sources), ());
    //MOCK_METHOD(STATUS, CLIENT_GetModemConfigParam, (MODEM_PARAMS* modem_paramm), ());
    MOCK_METHOD(STATUS, CLIENT_GetBmailLEDExcludeDestinationList, (LONG** destination_list, USHORT* size), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsLEDControlInInteractiveRequired, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_LightBmailLEDForUrgentMailsOnly, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetNVRAMResetMask, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetIgnoreCardMsgStatus, (IGNORE_CARD_MESSAGES_CONFIG *card_config), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetIVGEnableStatus, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_EnableBouquetfromApplication, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetHomeNetworkInfoIndex, (USHORT **client_index, USHORT *num_of_home_nw), ());
    MOCK_METHOD(BOOLEAN, CLIENT_EnableNonStdTablePID, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetMaxTablePidInfo, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetTablePidData, (USHORT client_index, TABLE_TYPE_PID* table_typepid), ());
    MOCK_METHOD(BOOLEAN, CLIENT_EnableChannelStackingLNBFSupport, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetMaxSATCRUserBands, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetCAMessagePriorityTable, (APP_CA_MSG_PRIORITY_AND_TEXT* engine_table_ptr, USHORT* size), ());
    MOCK_METHOD(USHORT, CLIENT_GetInvalidIntteractiveCarouselPID, (), ());
    //MOCK_METHOD(SAT_GENERIC_TUNING_MODE, CLIENT_GetSatelliteTuningMode, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetSATCRUserBandFrequencies, (USHORT *user_frequncies), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsDefaultSiLanguagePrefEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IncreaseSubGenreRange, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultResolutionListSize, (USHORT *list_size), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultResolutionList, (UBYTE *client_supported_resolution), ());
    MOCK_METHOD(STATUS, CLIENT_SupportedListHDMI, (UBYTE *flag), ());
    MOCK_METHOD(USHORT, CLIENT_GetITVTransitoinKeyBufferSize, (), ());
    MOCK_METHOD(ULONG, CLIENT_DefaultFastZapTimeDuration, (), ());
    MOCK_METHOD(ULONG, CLIENT_DefaultFastZapTimerDelay, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetTimeoutSignalLockNotification, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetAdditionalTimeoutSignalLockNotification, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetTimeoutSignalLockNotificationByTunerType, (FRONTEND_TYPE tuner_type, FRONTEND_SUB_TYPE tuner_sub_type, USHORT *timeout), ());
    MOCK_METHOD(BOOLEAN, CLIENT_ImageRunningFromRAM, (), ());
    MOCK_METHOD(void, CLIENT_IsIAppLegacyKeyHandlingEnabled, (BOOLEAN *is_enabled), ());
    MOCK_METHOD(void, CLIENT_IsIAppLegacyKeyReleaseRequired, (BOOLEAN *is_key_release_req), ());
    MOCK_METHOD(STATUS, CLIENT_SetKeyRepeatPeriod, (UBYTE *hold_time, UBYTE *repeat_period), ());
    MOCK_METHOD(STATUS, CLIENT_ConfigureProxyserver, (PROXY_SERVER *proxy_settings), ());
    MOCK_METHOD(UBYTE, CLIENT_GetRatingForForcedCAPIN, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_EnableCountryCodeMapper, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetWifiRegulatoryDomain, (COUNTRY_CODE *dvb_country_code, UBYTE *wifi_domain), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultCountryCodeForWifiRegulatoryDomain, (COUNTRY_CODE *dvb_country_code), ());
    MOCK_METHOD(USHORT, CLIENT_GetMaxContryCodeList, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetHomeNetworkIndex, (), ());
    MOCK_METHOD(UBYTE*, CLIENT_GetClientCurrencyTable, (USHORT currency_id, ULONG* size), ());
    MOCK_METHOD(void, CLIENT_GetSNTPServerConfig, (void** sntp_config), ());
    //MOCK_METHOD(STATUS, CLIENT_GetOCTConfigParam, (OOB_CONFIG_PARAM* oob_config_param), ());
    MOCK_METHOD(BOOLEAN, CLIENT_OverrideTimeOffsetFromTOT, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IgnoreViewingProblemOnValidCW, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsHomeNwServiceNotAllowedInAutoScan, (), ());
    MOCK_METHOD(int, CLIENT_GetCableVODvendorType, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetRCULowBatteryBannerRepeatTimeInSec, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetMinRCULowBatteryEventCount, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsRcuLowBatteryNotificationNeededOnStandbyOut, (), ());
    MOCK_METHOD(USHORT, CLIENT_DefaultOriginalNetworkID, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsLastViewedChannelStoredInNVRAM, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsLEDDecimalPointEnabled, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetMinRCUFullBatteryIRKeyCount, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetMinRCUBatteryPercenatge, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetAutoOverridePinAfterSetup, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetTimeoutValueForHDDFailureNotification, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetBmailRawDataEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_EnableBlockOnPlayback, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetNITSignatureInfo, (USHORT *num_of_signature, NIT_PASSPHRASE *nit_signature_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetFingerprintClutColorDepth, (UBYTE *fp_clut_color_depth), ());
    MOCK_METHOD(STATUS, CLIENT_GetFingerprintClutColors, (OSDYUVCOLOUR *overt_fp_clut, UBYTE fp_clut_color_depth), ());
    MOCK_METHOD(USHORT, CLIENT_GetMaxAdvanceSearchResults, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetNumOfDaysForAdvanceSearch, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetAdvanceSearchSchemaType, (), ());
    MOCK_METHOD(USHORT, CLIENT_AdvanceSearchNumResultsPerPage, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDecimalBufferMap, (SHORT *decimal_buffer_map), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsLEDEPGControlEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_HddDegradedModeSupported, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetUserMonitoringSettings, (USHORT* timerDuration, USHORT* nvramUpdateInterval), ());
#ifdef FEATURE_CONTEXT_SUPPORT
    MOCK_METHOD(void, CLIENT_GetSecondaryVideoOsdGapFill, (SECONDARY_VIDEO_OSD_GAP_FILL *gap_fill), ());
#endif
    MOCK_METHOD(STATUS, CLIENT_GetSIMonitoringSettings, (SIMONITORING_CONFIG_PARAMS *settings), ());
    MOCK_METHOD(BOOLEAN, CLIENT_EnableTransponderlistUpdate, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSIMonitoringEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsRBAllowedOnNonRecordableService, (), ());
    //MOCK_METHOD(STATUS, CLIENT_IsHEVCServiceAllowed, (BOOLEAN *hevc4kAllowed, BOOLEAN *hevcHDAllowed), ());
    MOCK_METHOD(STATUS, CLIENT_GetAppFDRName, (UBYTE *app_fdr), ());
    //MOCK_METHOD(USHORT, CLIENT_GetInvalidPseudoChannelNumber, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetTSBufferHighThreshold, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetTSBufferLowThreshold, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSingleSILanguageSupported, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetRBCleanupStartTime, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetThermalShutdownDelay, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetDefaultServListMode, (), ());
    MOCK_METHOD(UBYTE*, CLIENT_GetResidentThemeCatalogURL, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultAppUrl, (UBYTE *app_fdr), ());
    MOCK_METHOD(STATUS, CLIENT_GetBootUpOSDResolution, (USHORT *display_resolution), ());
    MOCK_METHOD(STATUS, CLIENT_GetCmafTestAutomationServerAddress, (UBYTE *cmafTestAutomationServerAddress), ());
    //MOCK_METHOD(BOOLEAN, CLIENT_IsSecureVideoPipelineEnabled, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetMinPlayDuration, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetMinPlayFutureDuration, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetMinPlayDownloadDuration, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_EnableParentalOnPlayback, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_ClearViewingProblemOnPurchaseStatus, (), ());
    //MOCK_METHOD(STATUS, CLIENT_GetSatelliteName, (DELIVERY_DESC tuning_data, UBYTE* satellite_name), ());
    //MOCK_METHOD(BOOLEAN, CLIENT_ClearViewingProblemOnPurchaseStatus, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetAudioStepCount, (BOOLEAN* is_step_count_defined), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsUserConfirmedSoftwareDownloadEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_EnableOnDemandRequests, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetGridRequestMode, (UBYTE *flag), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultSATCRUserbandFrequencyToTunerMap, (UBYTE *tuner_map), ());
    MOCK_METHOD(USHORT, CLIENT_GetDefaultCardBouquetID, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetDefaultBroadcasterBouquetID, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsParentalRatingNotHandledByCA, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsParentalCheckingReqdInEventChange, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsAVShownOnEITPFTimeOutForSIParentalHandler, (), ());
    MOCK_METHOD(ULONG, CLIENT_DefaultEITPFTimeOutForSIParentalHandler, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetHDMIEServiceAuthorizedBitPos, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetHDCPCopyProtectionBitPos, (UBYTE *card_hdcp_copy_area), ());
    MOCK_METHOD(STATUS, CLIENT_GetCGMSAValueToControlCompositeOutput, (UBYTE *cgmsa_value), ());
    MOCK_METHOD(STATUS, CLIENT_GetNumOfAlternateLanguageCodes, (UBYTE *no_of_lang_codes), ());
    MOCK_METHOD(STATUS, CLIENT_GetAlternateLanguageCodes, (ALTERNATE_LANG_CODES *alternate_lang_codes), ());
    MOCK_METHOD(STATUS, CLIENT_GetLinkageDescriptorInfo, (TABLE_TYPE *table_type, LINKAGE_REF *linkage_ref), ());
    MOCK_METHOD(STATUS, CLIENT_GetHouseKeepingConfiguration, (USHORT subtask_index, HOUSE_KEEPING_ACTIVITY_SET *activity_set), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsHDDSpinDownReqdWhileHousekeeping, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetNumOfHouseKeepingActivitySets, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetParentalRatingEventCacheEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSecondaryPinUsedForBlockedChannels, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetMaxParentalRatingValue, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetThresholdTimeInStandbyToStartActivity, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetNITNotificationTimeout, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetPassiveStandbyWindow, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetMaxPassiveStandbyDuration, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetDefaultPassiveStandbyDuration, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetSTBWakeUpGuardDuration, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_ConsiderReminderInStandby, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetSoftwareDownloadDuration, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetXTVCapabilityMask, (), ());
    MOCK_METHOD(USHORT, CLIENT_NumEnhancedKey, (), ());
    MOCK_METHOD(STATUS, CLIENT_getEnhancedKeyInfo, (USHORT key_table_index, ULONG *key_code, ULONG *key_type), ());
    MOCK_METHOD(ULONG, CLIENT_GetLongKeyDuration, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetRepeatKeyLatency, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetRepeatKeyDuration, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetServicePreferredComponents, (SERVICE_TYPE svc_type, APP_CA_SERVICE_PREFERRED_COMPONENTS *svc_preferred_comp), ());
    MOCK_METHOD(STATUS, CLIENT_GetTimeOutForCaCallbackTrigger, (ULONG* time_out_value), ());
    MOCK_METHOD(STATUS, CLIENT_GetNetworkSearchInfoCount, (NETWORK_TYPE nw_type, USHORT* nw_info_count), ());
    MOCK_METHOD(STATUS, CLIENT_GetNetworkSearchInfo, (NETWORK_TYPE nw_type, USHORT nw_index, NETWORK_INFO* nw_info), ());
    MOCK_METHOD(ULONG, CLIENT_GetResolutionsToAcquire, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetWhiteListedDeviceList, (void** device_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetSupportedSATCRDeviceIds, (ULONG *satcr_devices_id_buff), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsWhiteListUpdateEnabled, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetMinStorageDeviceCapacity, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetMaxStorageDeviceCapacity, (), ());
    MOCK_METHOD(LNB_CONFIG_EX*, CLIENT_GetLnbListinfo, (USHORT *LnbListSize), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsGreenListCheckRequired, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetMinReadThroughput, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetMinWriteThroughput, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetEitPFEventStartTimeTolerance, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsAVBlockedOnViewingProblem, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsAVBlockedOnOPPVLowBalExpiry, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetServiceTypeForPFEventFiltering, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetVODServiceGroupIDMask, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetVODLinkageServiceType, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetOverlayApplicationData, (void *overlay_properties, BOOLEAN is_sd_screen), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsRBDisabledOnStoredServices, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSIParentalRatingEnabledForFTAService, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetStartFavouriteChannelNumber, (USHORT *fav_start_chan_num), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsDVBTableSigningEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetNITPassphrase, (UBYTE *num_of_signature, NIT_PASSPHRASE *nit_signature_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetBATPassphrase, (UBYTE *num_of_signature, BAT_PASSPHRASE *bat_signature_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetPassphraseCardRegionBlockIndex, (UBYTE *region_block_index), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsVODServiceTSIDAvailabeFromSRM, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_PerformSGDAfterManualTune, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsOverlayAppUseOffScreenCanvas, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetClassificationKey, (char *classification_key), ());
    MOCK_METHOD(STATUS, CLIENT_GetPosterClassificationKey, (char *poster_classification_key), ());
    MOCK_METHOD(STATUS, CLIENT_GetCatalogIDPosition, (UBYTE *catalogue_id_position), ());
    MOCK_METHOD(STATUS, CLIENT_GetServiceScanExcludeNetworkID, (USHORT *num_of_item, USHORT **scan_exclude_network_id), ());
    MOCK_METHOD(BOOLEAN, CLIENT_EnableProximityEnforcement, (), ());
    //MOCK_METHOD(BOOLEAN, CLIENT_IsKeepDisplayFormatInPIGWindow, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsFastChannelZapInInteractiveEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_AutoUpdateDefaultEntryPointIndex, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetTimeoutForVolumeLevelPersistence, (USHORT *timeout), ());
    MOCK_METHOD(STATUS, CLIENT_GetConstrainImageSizePort, (UBYTE* no_of_ports, CONSTRAIN_IMAGE_SIZE_PORT** constrain_size), ());
    MOCK_METHOD(STATUS, CLIENT_GetSupportedTrickmodeSpeed, (USHORT content_type, UBYTE *num_supported_speed, LONG **supported_speed_list), ());
    //MOCK_METHOD(ULONG, CLIENT_GetPsuedoPFSchedulingMode, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetSystemStateBasedFrontendTunerInfo, (USHORT *total_frontend_tuners, SYSTEMSTATE_FRONTEND_TUNERS_INFO **frontend_tuners_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetMaxSimultaneousRecordingsSupported, (USHORT *max_recordings), ());
    MOCK_METHOD(STATUS, CLIENT_GetSelfDLNAConfiguration, (ENG_DLNA_STB_SELF_CONFIGURATION *dlna_self_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetDLNADevDiscoverySettings, (ENG_DLNA_CLIENT_SETTINGS *dlna_client_settings), ());
    MOCK_METHOD(ULONG, CLIENT_GetTableMaskForServiceListUpdation, (), ());
    MOCK_METHOD(void, CLIENT_GetNearestDCASearchInfo, (NEAREST_DCA_SEARCH_INFO *nearest_dca_search_info), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsNonCertifiedDeviceAllowedForPVR, (), ());
    //MOCK_METHOD(USHORT, CLIENT_GetBootUpAdIframeZoneID, (), ());
    //MOCK_METHOD(USHORT, CLIENT_GetBootUpAdVideoZoneID, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetAutoGeneratedPinAlgorithmId, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetAdAppInfo, (EPGE_ADS_APP_INFO *app_info), ());
    MOCK_METHOD(UBYTE, CLIENT_GetVODServiceGroupIDMaskType, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetVODServiceGroupIDMaskValue, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_OverrideCAClearModeOnTrailerPlayback, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetStorageDevCapacityForPVR, (USHORT bus_type, STORAGE_DEVICE_CAPACITY device_capacity, PVR_FUNCTIONALITY_TYPE functionality, USHORT *capacity), ());
    MOCK_METHOD(void, CLIENT_GetDefaultSearchSourceOrdering, (ULONG **source_array, UBYTE *no_of_sources), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsBlackScreenOnFastZapSupported, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetPPCConfigValueType, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetPPCTrailerConfigValueType, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsFavPseudoNumberRangeDifferent, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetServiceListSortingData, (LIST_SORTING_DATA *data), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsONSAppendedToBATInNonSingleSortedDataBase, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetFrontPanelDisplayType, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetSSDFrontPanelDisplayAlignment, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetITVExitResetSettings, (ULONG *settings), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsOTAOSDOnCardRemovalRetained, (), ());
    MOCK_METHOD(UBYTE*, CLIENT_GetMRDVRDeviceDescDoc, (), ());
    MOCK_METHOD(UBYTE*, CLIENT_GetDefaultWebDir, (), ());
    MOCK_METHOD(TERRESTRIAL_SCAN_PREFERENCE, CLIENT_GetTerrestrialScanPreference, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetAppStoreActivityTimeOut, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsDUSavable, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetDUIPDownloadDelayRandamisationWindow, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetSkinSequence, (UBYTE* skin_sequence, UBYTE* number_of_skins), ());
    MOCK_METHOD(STATUS, CLIENT_GetThemeCatalogGirgitLocators, (GIRGIT_LOCATOR *girgit_locator, UBYTE *num_locators), ());
    MOCK_METHOD(STATUS, CLIENT_GetLanguagePackCatalogGirgitLocators, (GIRGIT_LOCATOR *girgit_locator, UBYTE *num_locators), ());
    MOCK_METHOD(STATUS, CLIENT_GetFixedRBDeviceList, (void** p_devices, USHORT* list_size), ());
    MOCK_METHOD(STATUS, CLIENT_GetFixedRBDepth, (LONG* fixed_rb_depth), ());
    MOCK_METHOD(ULONG, CLIENT_GetHttpTsPlaybackBufferRecoveryTime, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetAMSForAppSupportedDataTypes, (ULONG *ams_supported_mask, UBYTE size), ());
    MOCK_METHOD(BOOLEAN, CLIENT_EnableAMSForPref2Languages, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetRestrictedPVRFeatureDeviceList, (void** p_devices, USHORT* list_size), ());
    MOCK_METHOD(STATUS, CLIENT_GetPDLRemoteBookingInfo, (PDL_REMOTE_BOOKING_INFO *pdl_remote_booking_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetSatelliteIDsByCountry, (CLIENT_SATELLITE_IDS *sat_ids), ());
    MOCK_METHOD(STATUS, CLIENT_GetImageContentConfiguraion, (void** config_data, USHORT* no_of_elements), ());
    MOCK_METHOD(STATUS, CLIENT_GetCARegionBasedPropertyInputData, (CA_REGION_BASED_PROPERTY_INPUT_DATA *data), ());
    MOCK_METHOD(USHORT, CLIENT_NumDLNADeviceDiscoveryConfiguration, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDLNADeviceDiscoveryConfiguration, (UBYTE idx, ENG_DLNA_DEVICE_DISCOVERY_CONFIG **dev_disc_config), ());
    //MOCK_METHOD(STATUS, CLIENT_GetSubtitlePreferenceOrder, (SUBTITLE_STANDARD **lang_std, USHORT *num_item), ());
    MOCK_METHOD(STATUS, CLIENT_GetMagicPINCode, (UBYTE **magic_pin, UBYTE *pin_length), ());
    MOCK_METHOD(STATUS, CLIENT_GetHomeTSScanEntryPointSource, (USHORT** sources, USHORT* size), ());
    MOCK_METHOD(STATUS, CLIENT_GetHomeTSScanValidationTables, (USHORT* tables), ());
    MOCK_METHOD(BOOLEAN, CLIENT_EnableWifiDeviceOnBootUp, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetAdvancedBrowserEnablerParam, (SYSTEM_REGIONBIT_PARAM *enabler_param), ());
    MOCK_METHOD(STATUS, CLIENT_GetVersionStringForCatalogueId, (UBYTE **version), ());
    MOCK_METHOD(STATUS, CLIENT_GetPersonalBitInfoForFeature, (FEATURE_PERSONAL_BIT_INFO *bit_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetClearNvramOnKeyPressInfo, (SYSTEM_LONG_KEY_PRESS_NVCLEAR_INFO *clear_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetAnimatedLoadingIconFiles, (APP_ANIMATED_LOADING_ICON_FILES *file_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetAutoCompleteConfiguration, (void *ac_config), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsEnhancedKeyEnableOnBootUp, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsGraphicsPlaneReconfigRequired, (), ());
    MOCK_METHOD(STATUS, CLIENT_ValidHttpURI, (UBYTE** client_url), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultContextConfiguration, (void **context_config, USHORT *number_of_contexts), ());
    MOCK_METHOD(BOOLEAN, CLIENT_EnterPassiveStandByAlwaysOnLongKeyPress, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsFDCADeliveryUpdateRequired, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetLedControlConfiguration, (void **led_control_config, USHORT *config_size), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IgnoreShemaTypeInCookiesForAllApps, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetBaseStationCount, (UBYTE *client_base_station_count), ());
    MOCK_METHOD(USHORT, CLIENT_GetFrontPanelTimeDisplayFormat, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetPersonalAreaForDynamicBATPid, (), ());
    MOCK_METHOD(USHORT, CLIENT_GetPersonalBitForDynamicBATPid, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetGhostBATPid, (TABLE_TYPE_PID *table_type_pid), ());
#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
    MOCK_METHOD(STATUS, CLIENT_GetStreamContentDataInfo, (void *Client_Stream_content_Aux_info, AUX_DATA_COMP_TYPE comp_type), ());
#endif
    MOCK_METHOD(STATUS, CLIENT_GetAITConfigParams, (void *ait_config_params), ());
    MOCK_METHOD(void, CLIENT_GetMetadataStorageConfiguration, (void *configuration), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsBrowserKeyEventCachingEnabled, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetSIPreferenceForHybridService, (), ());
    MOCK_METHOD(ULONG, CLIENT_SwitchbackTime, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetLocalConfigRegionIDSource, (REGION_ID_SOURCE *source), ());
    MOCK_METHOD(STATUS, CLIENT_GetSTBFriendlyName, (STB_FRIENDLY_NAME_INFO *stb_friendly_name), ());
    MOCK_METHOD(STATUS, CLIENT_GetWifiAPFriendlyName, (WIFI_AP_FRIENDLY_NAME_INFO *wifi_ap_friendly_name), ());
    MOCK_METHOD(STATUS, CLIENT_GetWifiInterfaceDetails, (UBYTE * wifi_interface_name, WIFI_INTERFACE_DETAILS * interface_details), ());
    MOCK_METHOD(STATUS, CLIENT_GetBridgeDefaultWifiInterface, (UBYTE * iface_name), ());
    MOCK_METHOD(UBYTE, CLIENT_GetEPGAssetPlatformId, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetHTTPServerClientMode, (), ());
    MOCK_METHOD(void, CLIENT_GetHTTPSeverAliasClientConfiguration, (void *configuration), ());
    MOCK_METHOD(STATUS, CLIENT_GetPPCConfigForEngineInitiatedPurchase, (void* ppc_for_purchase), ());
    MOCK_METHOD(STATUS, CLIENT_GetPPCConfigForTrailers, (CLIENT_PPCCONFIG_CONTROL *ppc_config), ());
    MOCK_METHOD(USHORT, CLIENT_GetCSBResetFrequency, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetBOVTriggerOffset, (ULONG *trigger_offset), ());
    MOCK_METHOD(STATUS, CLIENT_GetTimerDelayForReadingCatalogProperty, (ULONG *catalog_read_delay), ());
    MOCK_METHOD(STATUS, CLIENT_GetParentalRatingForAdultContent, (UBYTE *parental_rating), ());
    MOCK_METHOD(STATUS, CLIENT_GetDVBAlternateCharacterConfig, (UBYTE original_dvb_prefix, UBYTE* alternate_dvb_prefix, UBYTE* bytes_to_skip), ());
    MOCK_METHOD(ULONG, CLIENT_GetLVPUpdateInterval, (USHORT playback_type), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsKeyMappingEnabled, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetMappedKeyEvent, (ULONG event), ());
    MOCK_METHOD(USHORT, CLIENT_GetRestartPlayLatency, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsClientCustomOSDLanguageSupport, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetMosaicAudioSelectionType, (void *type), ());
    MOCK_METHOD(STATUS, CLIENT_GetMosaicNavigationDirection, (USHORT direction, void *type), ());
    MOCK_METHOD(ULONG, CLIENT_PreTuneConfigurationTime, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetBouquetIDFromCountryCode, (COUNTRY_CODE country_code, USHORT *bouquet_id), ());
    MOCK_METHOD(STATUS, CLIENT_GetCountryCodeFromBouquetID, (USHORT bouquet_id, COUNTRY_CODE *country_code), ());
    MOCK_METHOD(BOOLEAN, CLIENT_AreThirdPartyIAppsBlocked, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsExpiredOppvEntriesSupported, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsCMDCRegionIDFromUPM, (), ());
    MOCK_METHOD(OPERATING_MODES, CLIENT_GetPassiveStandbyMode, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetStandbyJobListOnLongKeyPress, (ULONG **maintenance_jobs, UBYTE *num_jobs), ());
    MOCK_METHOD(STATUS, CLIENT_GetPersonalAreaForSkipChannelByCardBit, (UBYTE *card_personal_area), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultSubBouquetID, (UBYTE *sub_bouquet_id), ());
    MOCK_METHOD(STATUS, CLIENT_GetSTBIdPrefixValue, (UBYTE *stb_id_prefix), ());
    MOCK_METHOD(STATUS, CLIENT_GetCAServiceIDForHostSelection, (USHORT *ca_service_id), ());
    MOCK_METHOD(STATUS, CLIENT_GetCMDCHostHeader, (UBYTE **host_name, UBYTE index), ());
    MOCK_METHOD(STATUS, CLIENT_GetHEPHostHeader, (UBYTE **host_hdr), ());
    MOCK_METHOD(STATUS, CLIENT_GetEPG_App_Fonts, (APP_FONTS *font_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetInteractive_App_Fonts, (APP_FONTS *font_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetTSScanValidationTables, (NETWORK_TYPE network_info_type, USHORT* tables), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetChipCheckDigitIsEnabled, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetPAITProfileID, (UBYTE *paitProfileID), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsParentalRatingHandledbyMW, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetParentalRatingConfig, (PARENTAL_RATING_CONFIG *settings), ());
    MOCK_METHOD(BOOLEAN, CLIENT_AreUserRestrictionsManagedByMW, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetSENotificationAlgorithmId, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsRemotePDLDeletionHandledInternallyInEngine, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetPrivateEPGInfoBitMask, (PRIV_EPG_INFO_BITS_MASK_ID mask_id, UBYTE *mask), ());
    MOCK_METHOD(BOOLEAN, CLIENT_SetSCGWServerInfoOnBoot, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetCnrInfo, (CNR_INFO *cnr_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetHttpServerAliasName, (UBYTE *alias_name), ());
    MOCK_METHOD(UBYTE, CLIENT_GetEPGUILook, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetDefaultInteractiveAppContentType, (), ());
#ifdef ENABLE_LP64_SUPPORT
    MOCK_METHOD(BOOLEAN, CLIENT_IsStoreFailedAppInfoEnabled, (), ());
#endif
    MOCK_METHOD(BOOLEAN, CLIENT_IsLnb22KHzToneEnabled, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetLnbDeviceToDisable22KHzTone, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_NotiyLowBalanceThresholdState, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_HandleAccountDeactivationOnLowBalanceOPPVExpiry, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetLocalTimeOffsetForLowBalanceEnabler, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_ResetTuningParamsOnLNBChange, (), ());
#ifdef FEATURE_SECURE_NVRAM_CLEAR
    MOCK_METHOD(STATUS, CLIENT_GetNumOfKeysforSecureNVRAMClear, (UBYTE *num_of_keys), ());
    MOCK_METHOD(ULONG*, CLIENT_GetSecureNVRAMClearKeyInfo, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetLEDInfoforSecureNVRAMClear, (UBYTE *num_of_leds, UBYTE **led_info), ());
    MOCK_METHOD(UBYTE, CLIENT_GetSecureNVRAMClearKeyWaitTime, (), ());
#endif
#ifdef FEATURE_HEP_BILL_ON_VIEW
    MOCK_METHOD(STATUS, CLIENT_GetHepViewedReportParamList, (ULONG *number_of_params, CASM_VIEWED_REPORT_REQ_PARAM_TYPE *viewed_params), ());
#endif
    #ifdef FEATURE_ENABLE_HEP_SUPPORT
    MOCK_METHOD(STATUS, CLIENT_UpdateCumulativeBalance, (), ());
#endif
    MOCK_METHOD(STATUS, CLIENT_GetDeviceVideoFilterTypes, (char **videofilter), ());
    MOCK_METHOD(STATUS, CLIENT_GetDeviceAudioFilterTypes, (char **audiofilter), ());
    MOCK_METHOD(STATUS, CLIENT_GetDeviceImageFilterTypes, (char **imagefilter), ());
    MOCK_METHOD(STATUS, CLIENT_GetNumberOfDURetryCount, (UBYTE *retrycount), ());
    MOCK_METHOD(STATUS, CLIENT_IsFPDisplayTimeOnBootUp, (BOOLEAN *is_fp_display_time_on_bootup), ());
    MOCK_METHOD(LONG, CLIENT_GetAMSLiveTuneInitiateTimerDelay, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetPersonalAreaForHorizontalStreamingSession, (UBYTE *region_block_index, USHORT *region_bit_location), ());
    MOCK_METHOD(STATUS, CLIENT_GetCatalogIdCardConfig, (CATALOG_ID_CARD_CONFIG *catalog_id_config), ());
#ifdef FEATURE_WATER_MARKING_CIVOL_DYNAMIC_SUPPORT
    MOCK_METHOD(UBYTE*, CLIENT_GetCivolWatermarkingDynamicData, (UBYTE wm_index), ());
#endif
    MOCK_METHOD(STATUS, CLIENT_GetRecommendationMHCAppInfo, (void *app_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetCaServiceMappingMHCAppInfo, (void *app_info), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsCaSlotStatusChangeAvail, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetOWRDVBServiceFilterMask, (ULONG *servicemask), ());
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
    MOCK_METHOD(STATUS, CLIENT_GetSkipChannelBySubscrptionStatusConfig, (SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG* skip_config), ());
#endif
    MOCK_METHOD(STATUS, CLIENT_GetMinPosterDownloadPercentageForOWR, (USHORT *min_percentage), ());
    MOCK_METHOD(STATUS, CLIENT_ExtractSeasonAndEpisodeNumber, (void* evt_ext_info, ULONG *season_num, ULONG *episode_num), ());
    MOCK_METHOD(STATUS, CLIENT_getDefaultDCSSReProgramTuningData, (USHORT entry_point_index, DELIVERY_DESC *delivery_desc), ());
    MOCK_METHOD(ULONG, CLIENT_GetTimeInStandbyToStartDCSS, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetRandomTimeInStandbyToStartDCSS, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDCSSReprogramData, (DCSS_VENDOR_TYPE vendor_type, DCSS_PROGRAM_DATA **reprogram_data), ());
    MOCK_METHOD(BOOLEAN, CLIENT_PureInteractiveExitExtension, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsITVSameServiceTuningEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsMultiUserStatisticsEngineSupported, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetCEMSNITLinkage, (UBYTE *nit_linkage), ());
    MOCK_METHOD(STATUS, CLIENT_GetDcssReprogrammingConfiguration, (DCSS_REPROGRAMMING_CONFIGURATION *dcss_reprogramming_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetAppLaunchValidationList, (UBYTE *num_criteria, APP_LAUNCH_CRITERIA_TYPE *launch_criteria), ());
    MOCK_METHOD(STATUS, CLIENT_GetNetworkMappingInfo, (void *nw_map_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetPeriodicTimeIntervalForSatelliteSettingsAMSLogging, (ULONG *time_interval), ());
    MOCK_METHOD(ULONG, CLIENT_GetWMDefaultTimeCodeValue, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_GetWatermarkErrorReportingSupport, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetCaPersonalBitsCfg, (UBYTE max_personal_bits_supported, UBYTE *personal_bits_count, CA_PERSONAL_BASED_PROPERTY_CONFIG_DATA *property_data_list), ());
    MOCK_METHOD(STATUS, CLIENT_GetFPAnimProperties, (FP_ANIM_PROPS *fp_anim_props), ());
    MOCK_METHOD(STATUS, CLIENT_GetSystemKeyActionConfig, (SYSTEM_KEY_ACTION_CONFIG **key_action_list, USHORT *num_config), ());
    MOCK_METHOD(STATUS, CLIENT_GetCSProfileMHCAppInfo, (void *app_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetCSCampaignMHCAppInfo, (void *app_info), ());
	
	
	
	// Need to move to respective component Mocked external APIs
    MOCK_METHOD(GCA_STATUS, APICaLanguageSetCurrent, (CA_ISO639 *ca_ird_language), ());
    MOCK_METHOD(HDI_STATUS, HDIActivateFrontPanelLED, (LED_TYPE led, BOOLEAN  state), ());
    MOCK_METHOD(errno_t, memcpy_s, (void * __restrict__ dest, rsize_t dmax, const void * __restrict__ src, rsize_t n), ());
    MOCK_METHOD(errno_t, memset_s, (void *s, rsize_t smax, int c, rsize_t n), ());
    MOCK_METHOD(void, OSTimeDly, (USHORT ticks), ());
    MOCK_METHOD(STATUS, STORAGE_GetGeneralSettings, (NVRAM_GENERAL_SETTINGS* general_settings), ());
    MOCK_METHOD(STATUS, STORAGE_GetSATCRIndexbyDeviceId, (UBYTE satcr_device,_in_ UBYTE *satcr_index), ());
};

#endif /* CLIENTDEF_MOCK_HEADER */