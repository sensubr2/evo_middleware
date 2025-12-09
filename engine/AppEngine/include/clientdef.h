/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Application Configuration                           *
*  File Name           :  ClientDef.h                                         *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Application configuration    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.37  $$Author:   baskara  $$Date:   Aug 27 2007 15:58:44  $ *
*                                                                             *
******************************************************************************/
#ifndef _CLIENT_DEF_H_
#define _CLIENT_DEF_H_

#ifdef WIN32
    #ifdef EXTERN_CLIENT_API
        /* For compiling as dll in Windows platform */
        #ifdef CLIENTDLL_EXPORTS
            #define CLIENTDLL_API __declspec(dllexport)
        #else
            #define CLIENTDLL_API __declspec(dllimport) /* Not used */
        #endif
    #else
        /* Windows Platform for Simulation */
            /********* Function pointer type declarations ************/
        #include "client_win32.h"
        /* Required for Windows Simulation, to load the functions through DLL */
        extern STATUS init_clientDLL();
    #endif
#else
    /* For STB build */
    #ifndef EXTERN_CLIENT_API
    #define EXTERN_CLIENT_API
    #endif
    /* empty definition for STB */
    #define CLIENTDLL_API
#endif

#ifdef EXTERN_CLIENT_API

/********************************************************************
    Client API declarations for exporting the functions as DLL
    for the simulator build.
 ********************************************************************/
extern CLIENTDLL_API ULONG    CLIENT_NumServicesWithEitSch (void);

extern CLIENTDLL_API USHORT   CLIENT_BouquetBaseValue (void);

extern CLIENTDLL_API USHORT   CLIENT_BouquetOffset (void);

extern CLIENTDLL_API USHORT   CLIENT_SubBouquetOffset (void);

extern CLIENTDLL_API ULONG    CLIENT_GetBroadcasterNetworkTuneDuration(void);

extern CLIENTDLL_API USHORT CLIENT_NumConstantEntryPoints(void);

extern CLIENTDLL_API BOOLEAN    CLIENT_IsAutoScanEnabledonUserEntryPoint(void);

extern CLIENTDLL_API LONG     CLIENT_ParentalRatingOverrideTimeout (void);

extern CLIENTDLL_API ULONG                CLIENT_BlockedChannelOverrideTimeout(void);

extern CLIENTDLL_API FONT*                CLIENT_ClientSubtitleFont(void);

/* Subtitle/Teletext related client default settings */
extern CLIENTDLL_API SUBTITLE_FONTS*            CLIENT_GetSubtitleFontList(void);

extern CLIENTDLL_API USHORT                     CLIENT_GetSubtitleFontCount(void);

extern CLIENTDLL_API TELETEXT_TRIPLET_DETAILS*  CLIENT_GetTeletextTripletList(void);

extern CLIENTDLL_API USHORT                     CLIENT_GetTeletextTripletsCount(void);

/* XTV related client default settings */
extern CLIENTDLL_API LONG     CLIENT_GetDefaultAverageBitRate (void) ;

extern CLIENTDLL_API USHORT   CLIENT_GetCaHoleSkipLength (void) ;

extern CLIENTDLL_API LONG     CLIENT_GetRBAllowedServiceTypes (void);

extern CLIENTDLL_API USHORT   CLIENT_GetLedDisplayTimeout (void);

extern CLIENTDLL_API USHORT CLIENT_GetNumCASubscriberAccounts(void);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
extern  CLIENTDLL_API STATUS Client_GetNvramResetItems(_in_out_ NVRAM_RESET_SETTINGS *pstreset_settings);
#endif

extern CLIENTDLL_API STATUS
    CLIENT_GetLedPreferrenceBasedonServiceType (_out_ ENG_SVC_INDICATOR_TYPE **source_array,
        _out_ UBYTE *no_of_sources);

extern CLIENTDLL_API STATUS
    CLIENT_GetModemConfigParam ( _out_ MODEM_PARAMS* modem_paramm);

extern CLIENTDLL_API STATUS
    CLIENT_GetBmailLEDExcludeDestinationList(LONG** destination_list, USHORT* size);

extern CLIENTDLL_API BOOLEAN
    CLIENT_IsLEDControlInInteractiveRequired(void);

extern CLIENTDLL_API BOOLEAN
    CLIENT_LightBmailLEDForUrgentMailsOnly(void);

extern CLIENTDLL_API ULONG CLIENT_GetNVRAMResetMask(void);

extern CLIENTDLL_API STATUS CLIENT_GetIgnoreCardMsgStatus(
            _out_ IGNORE_CARD_MESSAGES_CONFIG *card_config);

extern CLIENTDLL_API BOOLEAN CLIENT_GetIVGEnableStatus(void);

extern CLIENTDLL_API BOOLEAN CLIENT_EnableBouquetfromApplication(void);

extern CLIENTDLL_API STATUS CLIENT_GetHomeNetworkInfoIndex(_out_ USHORT **client_index, _out_ USHORT *num_of_home_nw);

extern CLIENTDLL_API BOOLEAN CLIENT_EnableNonStdTablePID(void);

extern CLIENTDLL_API USHORT CLIENT_GetMaxTablePidInfo(void);

extern CLIENTDLL_API STATUS CLIENT_GetTablePidData(USHORT client_index, TABLE_TYPE_PID* table_typepid);

extern CLIENTDLL_API BOOLEAN CLIENT_EnableChannelStackingLNBFSupport(void);

extern CLIENTDLL_API USHORT CLIENT_GetMaxSATCRUserBands(void);

extern CLIENTDLL_API STATUS
    CLIENT_GetCAMessagePriorityTable(APP_CA_MSG_PRIORITY_AND_TEXT* engine_table_ptr, USHORT* size);

extern CLIENTDLL_API USHORT
    CLIENT_GetInvalidIntteractiveCarouselPID(void);

extern CLIENTDLL_API  SAT_GENERIC_TUNING_MODE
    CLIENT_GetSatelliteTuningMode   (void);

extern CLIENTDLL_API  STATUS
    CLIENT_GetSATCRUserBandFrequencies(USHORT *user_frequncies);

extern CLIENTDLL_API  BOOLEAN
    CLIENT_IsDefaultSiLanguagePrefEnabled(void);

extern CLIENTDLL_API  BOOLEAN
    CLIENT_IncreaseSubGenreRange(void);

extern CLIENTDLL_API  STATUS
    CLIENT_GetDefaultResolutionListSize(USHORT *list_size);

extern CLIENTDLL_API  STATUS
    CLIENT_GetDefaultResolutionList(UBYTE *client_supported_resolution);

extern CLIENTDLL_API  STATUS
    CLIENT_SupportedListHDMI(UBYTE *flag);

extern CLIENTDLL_API  USHORT CLIENT_GetITVTransitoinKeyBufferSize(void);

extern CLIENTDLL_API ULONG CLIENT_DefaultFastZapTimeDuration(void);

extern CLIENTDLL_API ULONG CLIENT_DefaultFastZapTimerDelay(void);

extern CLIENTDLL_API USHORT CLIENT_GetTimeoutSignalLockNotification(void);

extern CLIENTDLL_API USHORT CLIENT_GetAdditionalTimeoutSignalLockNotification(void);

extern CLIENTDLL_API STATUS CLIENT_GetTimeoutSignalLockNotificationByTunerType(FRONTEND_TYPE tuner_type,
    FRONTEND_SUB_TYPE tuner_sub_type, USHORT *timeout);

extern CLIENTDLL_API BOOLEAN CLIENT_ImageRunningFromRAM(void);

extern CLIENTDLL_API void CLIENT_IsIAppLegacyKeyHandlingEnabled(BOOLEAN *is_enabled);

extern void CLIENT_IsIAppLegacyKeyReleaseRequired (_out_ BOOLEAN *is_key_release_req);

extern CLIENTDLL_API STATUS CLIENT_SetKeyRepeatPeriod(UBYTE *hold_time, UBYTE *repeat_period);

extern CLIENTDLL_API STATUS CLIENT_ConfigureProxyserver(PROXY_SERVER *proxy_settings);

extern CLIENTDLL_API UBYTE CLIENT_GetRatingForForcedCAPIN(void);

extern CLIENTDLL_API BOOLEAN CLIENT_EnableCountryCodeMapper(void);

extern CLIENTDLL_API STATUS CLIENT_GetWifiRegulatoryDomain(_in_ COUNTRY_CODE *dvb_country_code,_out_ UBYTE *wifi_domain);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultCountryCodeForWifiRegulatoryDomain ( _out_ COUNTRY_CODE *dvb_country_code );

extern CLIENTDLL_API USHORT CLIENT_GetMaxContryCodeList(void);

extern CLIENTDLL_API UBYTE CLIENT_GetHomeNetworkIndex(void);

extern CLIENTDLL_API UBYTE* CLIENT_GetClientCurrencyTable(USHORT currency_id, ULONG* size);

extern CLIENTDLL_API void CLIENT_GetSNTPServerConfig(void** sntp_config);

extern CLIENTDLL_API STATUS CLIENT_GetOCTConfigParam(OOB_CONFIG_PARAM* oob_config_param );

extern CLIENTDLL_API BOOLEAN CLIENT_OverrideTimeOffsetFromTOT(void);
/*KirtiK : PDL Changes - END */

extern CLIENTDLL_API BOOLEAN CLIENT_IgnoreViewingProblemOnValidCW(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsHomeNwServiceNotAllowedInAutoScan(void);

extern CLIENTDLL_API int CLIENT_GetCableVODvendorType(void);

extern CLIENTDLL_API ULONG CLIENT_GetRCULowBatteryBannerRepeatTimeInSec(void);

extern CLIENTDLL_API ULONG CLIENT_GetMinRCULowBatteryEventCount(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsRcuLowBatteryNotificationNeededOnStandbyOut(void);

extern CLIENTDLL_API USHORT CLIENT_DefaultOriginalNetworkID(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsLastViewedChannelStoredInNVRAM(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsLEDDecimalPointEnabled(void);

extern CLIENTDLL_API ULONG CLIENT_GetMinRCUFullBatteryIRKeyCount(void);

extern CLIENTDLL_API UBYTE CLIENT_GetMinRCUBatteryPercenatge(void);

extern CLIENTDLL_API BOOLEAN CLIENT_GetAutoOverridePinAfterSetup(void);

extern CLIENTDLL_API USHORT CLIENT_GetTimeoutValueForHDDFailureNotification(void);

extern CLIENTDLL_API BOOLEAN CLIENT_GetBmailRawDataEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_EnableBlockOnPlayback(void);

extern CLIENTDLL_API STATUS CLIENT_GetNITSignatureInfo(USHORT *num_of_signature, NIT_PASSPHRASE *nit_signature_info);

extern CLIENTDLL_API STATUS CLIENT_GetFingerprintClutColorDepth(UBYTE *fp_clut_color_depth);

extern CLIENTDLL_API STATUS CLIENT_GetFingerprintClutColors(_out_ OSDYUVCOLOUR *overt_fp_clut, _in_ UBYTE fp_clut_color_depth);

extern CLIENTDLL_API USHORT CLIENT_GetMaxAdvanceSearchResults(void);

extern CLIENTDLL_API USHORT CLIENT_GetNumOfDaysForAdvanceSearch(void);

extern CLIENTDLL_API USHORT CLIENT_GetAdvanceSearchSchemaType(void) ;

extern CLIENTDLL_API USHORT CLIENT_AdvanceSearchNumResultsPerPage(void);

extern CLIENTDLL_API STATUS CLIENT_GetDecimalBufferMap(SHORT *decimal_buffer_map);

extern CLIENTDLL_API BOOLEAN CLIENT_IsLEDEPGControlEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_HddDegradedModeSupported(void);

extern CLIENTDLL_API STATUS CLIENT_GetUserMonitoringSettings(USHORT* timerDuration, USHORT* nvramUpdateInterval);

#ifdef FEATURE_CONTEXT_SUPPORT
extern CLIENTDLL_API void CLIENT_GetSecondaryVideoOsdGapFill(SECONDARY_VIDEO_OSD_GAP_FILL *gap_fill);
#endif

extern CLIENTDLL_API STATUS CLIENT_GetSIMonitoringSettings(SIMONITORING_CONFIG_PARAMS *settings);

extern CLIENTDLL_API BOOLEAN CLIENT_EnableTransponderlistUpdate(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsSIMonitoringEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsRBAllowedOnNonRecordableService(void);

extern CLIENTDLL_API STATUS CLIENT_IsHEVCServiceAllowed(BOOLEAN *hevc4kAllowed, BOOLEAN *hevcHDAllowed);

extern CLIENTDLL_API STATUS CLIENT_GetAppFDRName(UBYTE *app_fdr);

extern CLIENTDLL_API USHORT CLIENT_GetInvalidPseudoChannelNumber(void);

extern CLIENTDLL_API ULONG CLIENT_GetTSBufferHighThreshold(void);

extern CLIENTDLL_API ULONG CLIENT_GetTSBufferLowThreshold(void);

extern CLIENTDLL_API BOOLEAN  CLIENT_IsSingleSILanguageSupported(void);

extern CLIENTDLL_API USHORT CLIENT_GetRBCleanupStartTime(void);

extern CLIENTDLL_API USHORT CLIENT_GetThermalShutdownDelay(void);

extern CLIENTDLL_API UBYTE CLIENT_GetDefaultServListMode(void);

extern CLIENTDLL_API UBYTE *CLIENT_GetResidentThemeCatalogURL(void);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultAppUrl(UBYTE *app_fdr);

extern CLIENTDLL_API STATUS CLIENT_GetBootUpOSDResolution(USHORT *display_resolution);

extern CLIENTDLL_API STATUS CLIENT_GetCmafTestAutomationServerAddress(UBYTE *cmafTestAutomationServerAddress);

extern CLIENTDLL_API BOOLEAN CLIENT_IsSecureVideoPipelineEnabled(void);

/********************************************************************
 NOTE:
 -----
 Please add extern declaration for new Client APIs above this note.

 Prefix the macro CLIENTDLL_API before the signature for enabling
 the WIN32 compiler to export the function in DLL, as is a
 requirement for Simulator.
 ********************************************************************/
/*KirtiK : PDL Changes */
extern CLIENTDLL_API ULONG  CLIENT_GetMinPlayDuration(void);

extern CLIENTDLL_API ULONG CLIENT_GetMinPlayFutureDuration(void);

extern CLIENTDLL_API ULONG CLIENT_GetMinPlayDownloadDuration(void);
/*KirtiK : PDL Changes - END */

extern CLIENTDLL_API BOOLEAN CLIENT_EnableParentalOnPlayback(void);

extern CLIENTDLL_API BOOLEAN CLIENT_ClearViewingProblemOnPurchaseStatus(void);

extern CLIENTDLL_API STATUS CLIENT_GetSatelliteName(_in_ DELIVERY_DESC tuning_data, _out_ UBYTE* satellite_name);

extern CLIENTDLL_API BOOLEAN CLIENT_ClearViewingProblemOnPurchaseStatus(void);

extern CLIENTDLL_API UBYTE CLIENT_GetAudioStepCount(_out_ BOOLEAN* is_step_count_defined);

extern CLIENTDLL_API BOOLEAN CLIENT_IsUserConfirmedSoftwareDownloadEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_EnableOnDemandRequests(void);

extern CLIENTDLL_API STATUS CLIENT_GetGridRequestMode(_in_ UBYTE *flag);

extern  CLIENTDLL_API STATUS CLIENT_GetDefaultSATCRUserbandFrequencyToTunerMap(UBYTE *tuner_map);

extern CLIENTDLL_API USHORT CLIENT_GetDefaultCardBouquetID (void);

extern CLIENTDLL_API USHORT CLIENT_GetDefaultBroadcasterBouquetID (void);

extern CLIENTDLL_API  BOOLEAN CLIENT_IsParentalRatingNotHandledByCA(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsParentalCheckingReqdInEventChange(void);

extern CLIENTDLL_API BOOLEAN  CLIENT_IsAVShownOnEITPFTimeOutForSIParentalHandler(void);

extern CLIENTDLL_API ULONG CLIENT_DefaultEITPFTimeOutForSIParentalHandler(void);

extern  CLIENTDLL_API USHORT CLIENT_GetHDMIEServiceAuthorizedBitPos(void);

extern  CLIENTDLL_API STATUS CLIENT_GetHDCPCopyProtectionBitPos(_out_ UBYTE *card_hdcp_copy_area);

extern  CLIENTDLL_API STATUS CLIENT_GetCGMSAValueToControlCompositeOutput(_out_ UBYTE *cgmsa_value);

extern CLIENTDLL_API STATUS CLIENT_GetNumOfAlternateLanguageCodes(UBYTE *no_of_lang_codes);

extern CLIENTDLL_API STATUS CLIENT_GetAlternateLanguageCodes(ALTERNATE_LANG_CODES *alternate_lang_codes);

extern CLIENTDLL_API STATUS CLIENT_GetLinkageDescriptorInfo(_out_ TABLE_TYPE
    *table_type, _out_ LINKAGE_REF *linkage_ref);

extern CLIENTDLL_API STATUS CLIENT_GetHouseKeepingConfiguration(USHORT subtask_index,
    HOUSE_KEEPING_ACTIVITY_SET *activity_set);

extern CLIENTDLL_API BOOLEAN CLIENT_IsHDDSpinDownReqdWhileHousekeeping(void);

extern CLIENTDLL_API UBYTE CLIENT_GetNumOfHouseKeepingActivitySets(void);

extern CLIENTDLL_API BOOLEAN CLIENT_GetParentalRatingEventCacheEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsSecondaryPinUsedForBlockedChannels(void);

extern CLIENTDLL_API UBYTE CLIENT_GetMaxParentalRatingValue(void);

extern CLIENTDLL_API ULONG CLIENT_GetThresholdTimeInStandbyToStartActivity(void);

extern CLIENTDLL_API ULONG CLIENT_GetNITNotificationTimeout(void);

extern CLIENTDLL_API ULONG CLIENT_GetPassiveStandbyWindow(void);

extern CLIENTDLL_API ULONG CLIENT_GetMaxPassiveStandbyDuration(void);

extern CLIENTDLL_API ULONG CLIENT_GetDefaultPassiveStandbyDuration(void);

extern CLIENTDLL_API ULONG CLIENT_GetSTBWakeUpGuardDuration(void);

extern CLIENTDLL_API BOOLEAN CLIENT_ConsiderReminderInStandby(void);

extern CLIENTDLL_API USHORT CLIENT_GetSoftwareDownloadDuration(void);

extern CLIENTDLL_API UBYTE CLIENT_GetXTVCapabilityMask(void);

extern CLIENTDLL_API USHORT CLIENT_NumEnhancedKey(void);

extern CLIENTDLL_API STATUS  CLIENT_getEnhancedKeyInfo(USHORT key_table_index,ULONG *key_code,ULONG *key_type);

extern CLIENTDLL_API ULONG CLIENT_GetLongKeyDuration(void);

extern CLIENTDLL_API ULONG CLIENT_GetRepeatKeyLatency(void);

extern CLIENTDLL_API ULONG CLIENT_GetRepeatKeyDuration(void);

extern CLIENTDLL_API STATUS CLIENT_GetServicePreferredComponents(_in_ SERVICE_TYPE svc_type,
                                _out_ APP_CA_SERVICE_PREFERRED_COMPONENTS *svc_preferred_comp);

extern CLIENTDLL_API STATUS CLIENT_GetTimeOutForCaCallbackTrigger(_out_ ULONG* time_out_value);

extern CLIENTDLL_API STATUS CLIENT_GetNetworkSearchInfoCount(_in_ NETWORK_TYPE nw_type,
                        _out_ USHORT* nw_info_count);

extern CLIENTDLL_API STATUS CLIENT_GetNetworkSearchInfo(_in_ NETWORK_TYPE nw_type,
                        _in_ USHORT nw_index, _out_ NETWORK_INFO* nw_info);

extern CLIENTDLL_API ULONG CLIENT_GetResolutionsToAcquire(void);

extern CLIENTDLL_API STATUS CLIENT_GetWhiteListedDeviceList(_out_ void** device_info);

extern CLIENTDLL_API STATUS CLIENT_GetSupportedSATCRDeviceIds(_out_ ULONG *satcr_devices_id_buff);

extern CLIENTDLL_API BOOLEAN CLIENT_IsWhiteListUpdateEnabled (void);

extern CLIENTDLL_API USHORT CLIENT_GetMinStorageDeviceCapacity(void);

extern CLIENTDLL_API USHORT CLIENT_GetMaxStorageDeviceCapacity(void);

extern CLIENTDLL_API LNB_CONFIG_EX* CLIENT_GetLnbListinfo(USHORT *LnbListSize );
extern CLIENTDLL_API BOOLEAN CLIENT_IsGreenListCheckRequired(void);

extern CLIENTDLL_API USHORT CLIENT_GetMinReadThroughput(void);

extern CLIENTDLL_API USHORT CLIENT_GetMinWriteThroughput(void);

extern CLIENTDLL_API USHORT CLIENT_GetEitPFEventStartTimeTolerance(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsAVBlockedOnViewingProblem(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsAVBlockedOnOPPVLowBalExpiry(void);

extern CLIENTDLL_API ULONG CLIENT_GetServiceTypeForPFEventFiltering(void);

extern CLIENTDLL_API UBYTE CLIENT_GetVODServiceGroupIDMask(void);

extern CLIENTDLL_API UBYTE CLIENT_GetVODLinkageServiceType(void);

extern CLIENTDLL_API STATUS CLIENT_GetOverlayApplicationData(_out_ void *overlay_properties, _in_ BOOLEAN is_sd_screen);

extern CLIENTDLL_API BOOLEAN CLIENT_IsRBDisabledOnStoredServices(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsSIParentalRatingEnabledForFTAService(void);

extern CLIENTDLL_API STATUS CLIENT_GetStartFavouriteChannelNumber (_out_ USHORT *fav_start_chan_num);

extern CLIENTDLL_API BOOLEAN CLIENT_IsDVBTableSigningEnabled(void);

extern CLIENTDLL_API STATUS CLIENT_GetNITPassphrase(
    _in_out_ UBYTE *num_of_signature, _out_ NIT_PASSPHRASE *nit_signature_info);

extern CLIENTDLL_API STATUS CLIENT_GetBATPassphrase(
    _in_out_ UBYTE *num_of_signature, _out_ BAT_PASSPHRASE *bat_signature_info);

extern CLIENTDLL_API STATUS CLIENT_GetPassphraseCardRegionBlockIndex(
    _out_ UBYTE *region_block_index);

extern CLIENTDLL_API BOOLEAN CLIENT_IsVODServiceTSIDAvailabeFromSRM(void);

extern CLIENTDLL_API BOOLEAN CLIENT_PerformSGDAfterManualTune(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsOverlayAppUseOffScreenCanvas(void);

extern CLIENTDLL_API STATUS CLIENT_GetClassificationKey(_out_ char *classification_key);

extern CLIENTDLL_API STATUS CLIENT_GetPosterClassificationKey(_out_ char *poster_classification_key);

extern CLIENTDLL_API STATUS CLIENT_GetCatalogIDPosition(_out_ UBYTE *catalogue_id_position);

extern CLIENTDLL_API STATUS
    CLIENT_GetServiceScanExcludeNetworkID(_out_ USHORT *num_of_item,
                                        _out_ USHORT **scan_exclude_network_id);

extern CLIENTDLL_API BOOLEAN CLIENT_EnableProximityEnforcement(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsKeepDisplayFormatInPIGWindow(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsFastChannelZapInInteractiveEnabled(void);

extern CLIENTDLL_API BOOLEAN CLIENT_AutoUpdateDefaultEntryPointIndex(void);

extern CLIENTDLL_API STATUS CLIENT_GetTimeoutForVolumeLevelPersistence(_out_ USHORT *timeout);

extern CLIENTDLL_API STATUS CLIENT_GetConstrainImageSizePort(_out_ UBYTE* no_of_ports,
                            _out_ CONSTRAIN_IMAGE_SIZE_PORT** constrain_size);

extern CLIENTDLL_API STATUS CLIENT_GetSupportedTrickmodeSpeed(_in_ USHORT content_type,
                            _out_ UBYTE *num_supported_speed, _out_ LONG **supported_speed_list);

extern CLIENTDLL_API ULONG CLIENT_GetPsuedoPFSchedulingMode(void);

extern CLIENTDLL_API STATUS CLIENT_GetSystemStateBasedFrontendTunerInfo(_out_ USHORT *total_frontend_tuners,
                                        _out_ SYSTEMSTATE_FRONTEND_TUNERS_INFO **frontend_tuners_info);

extern CLIENTDLL_API STATUS CLIENT_GetMaxSimultaneousRecordingsSupported(_out_ USHORT *max_recordings);

extern CLIENTDLL_API STATUS CLIENT_GetSelfDLNAConfiguration(ENG_DLNA_STB_SELF_CONFIGURATION *dlna_self_config);

extern CLIENTDLL_API STATUS CLIENT_GetDLNADevDiscoverySettings(ENG_DLNA_CLIENT_SETTINGS *dlna_client_settings);

extern CLIENTDLL_API ULONG CLIENT_GetTableMaskForServiceListUpdation(void);

extern CLIENTDLL_API void CLIENT_GetNearestDCASearchInfo (_out_ NEAREST_DCA_SEARCH_INFO *nearest_dca_search_info);

extern CLIENTDLL_API BOOLEAN CLIENT_IsNonCertifiedDeviceAllowedForPVR (void);

extern CLIENTDLL_API USHORT CLIENT_GetBootUpAdIframeZoneID(void);

extern CLIENTDLL_API USHORT CLIENT_GetBootUpAdVideoZoneID(void);

extern CLIENTDLL_API USHORT CLIENT_GetAutoGeneratedPinAlgorithmId(void);

extern CLIENTDLL_API STATUS CLIENT_GetAdAppInfo(_out_ EPGE_ADS_APP_INFO *app_info);

extern CLIENTDLL_API UBYTE CLIENT_GetVODServiceGroupIDMaskType(void);

extern CLIENTDLL_API ULONG CLIENT_GetVODServiceGroupIDMaskValue(void);

extern CLIENTDLL_API BOOLEAN CLIENT_OverrideCAClearModeOnTrailerPlayback(void);

extern CLIENTDLL_API STATUS CLIENT_GetStorageDevCapacityForPVR(_in_ USHORT bus_type,
    _in_ STORAGE_DEVICE_CAPACITY device_capacity, _in_ PVR_FUNCTIONALITY_TYPE functionality, _out_ USHORT *capacity);

extern CLIENTDLL_API void CLIENT_GetDefaultSearchSourceOrdering(ULONG **source_array, UBYTE *no_of_sources);

extern CLIENTDLL_API BOOLEAN CLIENT_IsBlackScreenOnFastZapSupported(void);

/* PDL changes */
extern CLIENTDLL_API UBYTE CLIENT_GetPPCConfigValueType(void);
extern CLIENTDLL_API UBYTE CLIENT_GetPPCTrailerConfigValueType(void);
/* PDL changes - END */
extern CLIENTDLL_API BOOLEAN CLIENT_IsFavPseudoNumberRangeDifferent(void);

extern CLIENTDLL_API STATUS CLIENT_GetServiceListSortingData(_out_ LIST_SORTING_DATA *data);

extern CLIENTDLL_API BOOLEAN CLIENT_IsONSAppendedToBATInNonSingleSortedDataBase(void);

extern CLIENTDLL_API USHORT CLIENT_GetFrontPanelDisplayType(void);

extern CLIENTDLL_API BOOLEAN CLIENT_GetSSDFrontPanelDisplayAlignment(void);

extern CLIENTDLL_API STATUS CLIENT_GetITVExitResetSettings(ULONG *settings);

extern CLIENTDLL_API BOOLEAN CLIENT_IsOTAOSDOnCardRemovalRetained(void);

extern CLIENTDLL_API UBYTE* CLIENT_GetMRDVRDeviceDescDoc(void);


extern CLIENTDLL_API UBYTE* CLIENT_GetDefaultWebDir(void);

extern CLIENTDLL_API TERRESTRIAL_SCAN_PREFERENCE CLIENT_GetTerrestrialScanPreference(void);

extern CLIENTDLL_API USHORT CLIENT_GetAppStoreActivityTimeOut(void);

extern CLIENTDLL_API BOOLEAN  CLIENT_IsDUSavable(void);

extern CLIENTDLL_API USHORT  CLIENT_GetDUIPDownloadDelayRandamisationWindow(void);

extern CLIENTDLL_API STATUS CLIENT_GetSkinSequence(_out_ UBYTE* skin_sequence, _out_ UBYTE* number_of_skins);

extern CLIENTDLL_API STATUS CLIENT_GetThemeCatalogGirgitLocators(GIRGIT_LOCATOR *girgit_locator, UBYTE *num_locators);

extern CLIENTDLL_API STATUS CLIENT_GetLanguagePackCatalogGirgitLocators(GIRGIT_LOCATOR *girgit_locator, UBYTE *num_locators);

extern CLIENTDLL_API STATUS CLIENT_GetFixedRBDeviceList (_out_ void** p_devices, _out_ USHORT* list_size);

extern CLIENTDLL_API STATUS CLIENT_GetFixedRBDepth (_out_ LONG* fixed_rb_depth);

extern CLIENTDLL_API ULONG CLIENT_GetHttpTsPlaybackBufferRecoveryTime(void);

extern CLIENTDLL_API STATUS CLIENT_GetAMSForAppSupportedDataTypes(_out_ ULONG *ams_supported_mask, _in_ UBYTE size);

extern CLIENTDLL_API BOOLEAN CLIENT_EnableAMSForPref2Languages(void);

extern CLIENTDLL_API STATUS CLIENT_GetRestrictedPVRFeatureDeviceList (_out_ void** p_devices, _out_ USHORT* list_size);

extern CLIENTDLL_API STATUS CLIENT_GetPDLRemoteBookingInfo(_out_ PDL_REMOTE_BOOKING_INFO *pdl_remote_booking_info);

extern CLIENTDLL_API STATUS CLIENT_GetSatelliteIDsByCountry(
    _in_out_ CLIENT_SATELLITE_IDS *sat_ids);

extern CLIENTDLL_API STATUS CLIENT_GetImageContentConfiguraion(_in_out_ void** config_data,_out_ USHORT* no_of_elements);

extern CLIENTDLL_API STATUS CLIENT_GetCARegionBasedPropertyInputData(_in_out_ CA_REGION_BASED_PROPERTY_INPUT_DATA *data);

extern CLIENTDLL_API USHORT CLIENT_NumDLNADeviceDiscoveryConfiguration(void);

extern CLIENTDLL_API STATUS CLIENT_GetDLNADeviceDiscoveryConfiguration(_in_ UBYTE idx,  _out_ ENG_DLNA_DEVICE_DISCOVERY_CONFIG **dev_disc_config);

extern CLIENTDLL_API STATUS CLIENT_GetSubtitlePreferenceOrder(
        _out_ SUBTITLE_STANDARD **lang_std, _out_ USHORT *num_item);

extern CLIENTDLL_API STATUS CLIENT_GetMagicPINCode(_out_ UBYTE **magic_pin,
                                _out_ UBYTE *pin_length);

extern CLIENTDLL_API STATUS CLIENT_GetHomeTSScanEntryPointSource (_out_ USHORT** sources, _out_ USHORT* size);

extern CLIENTDLL_API STATUS CLIENT_GetHomeTSScanValidationTables (_out_ USHORT* tables);

extern CLIENTDLL_API BOOLEAN CLIENT_EnableWifiDeviceOnBootUp(void);

extern CLIENTDLL_API STATUS CLIENT_GetAdvancedBrowserEnablerParam(_out_ SYSTEM_REGIONBIT_PARAM *enabler_param);

extern CLIENTDLL_API STATUS CLIENT_GetVersionStringForCatalogueId(_out_ UBYTE **version);

extern CLIENTDLL_API STATUS CLIENT_GetPersonalBitInfoForFeature (_in_out_ FEATURE_PERSONAL_BIT_INFO *bit_info);

extern CLIENTDLL_API STATUS CLIENT_GetClearNvramOnKeyPressInfo (_out_ SYSTEM_LONG_KEY_PRESS_NVCLEAR_INFO *clear_info);

extern CLIENTDLL_API STATUS CLIENT_GetAnimatedLoadingIconFiles(_out_ APP_ANIMATED_LOADING_ICON_FILES *file_info);

extern CLIENTDLL_API STATUS CLIENT_GetAutoCompleteConfiguration (_out_ void *ac_config);

extern CLIENTDLL_API BOOLEAN CLIENT_IsEnhancedKeyEnableOnBootUp(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsGraphicsPlaneReconfigRequired(void);

extern CLIENTDLL_API STATUS CLIENT_ValidHttpURI(_in_out_ UBYTE** client_url);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultContextConfiguration(void **context_config,
                                                        USHORT *number_of_contexts);

extern CLIENTDLL_API BOOLEAN CLIENT_EnterPassiveStandByAlwaysOnLongKeyPress (void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsFDCADeliveryUpdateRequired(void);

extern CLIENTDLL_API STATUS CLIENT_GetLedControlConfiguration(_out_ void **led_control_config,
                                _out_ USHORT *config_size);

extern CLIENTDLL_API BOOLEAN CLIENT_IgnoreShemaTypeInCookiesForAllApps(void);

extern CLIENTDLL_API STATUS CLIENT_GetBaseStationCount(_out_ UBYTE *client_base_station_count);

extern CLIENTDLL_API USHORT CLIENT_GetFrontPanelTimeDisplayFormat(void);

extern CLIENTDLL_API UBYTE CLIENT_GetPersonalAreaForDynamicBATPid(void);

extern CLIENTDLL_API USHORT CLIENT_GetPersonalBitForDynamicBATPid(void);

extern CLIENTDLL_API STATUS CLIENT_GetGhostBATPid(TABLE_TYPE_PID *table_type_pid);

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
extern CLIENTDLL_API STATUS CLIENT_GetStreamContentDataInfo(void *Client_Stream_content_Aux_info,
                                                            AUX_DATA_COMP_TYPE comp_type);
#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */

extern CLIENTDLL_API STATUS CLIENT_GetAITConfigParams(void *ait_config_params);

extern CLIENTDLL_API  void CLIENT_GetMetadataStorageConfiguration(_in_out_ void *configuration);

extern CLIENTDLL_API  BOOLEAN CLIENT_IsBrowserKeyEventCachingEnabled(void);

extern CLIENTDLL_API ULONG CLIENT_GetSIPreferenceForHybridService(void);

extern CLIENTDLL_API ULONG CLIENT_SwitchbackTime(void);

extern CLIENTDLL_API STATUS CLIENT_GetLocalConfigRegionIDSource(_out_ REGION_ID_SOURCE *source);

extern CLIENTDLL_API STATUS CLIENT_GetSTBFriendlyName(_out_ STB_FRIENDLY_NAME_INFO *stb_friendly_name);

extern CLIENTDLL_API STATUS CLIENT_GetWifiAPFriendlyName(_out_ WIFI_AP_FRIENDLY_NAME_INFO *wifi_ap_friendly_name);

extern CLIENTDLL_API STATUS CLIENT_GetWifiInterfaceDetails(_in_ UBYTE * wifi_interface_name, _out_ WIFI_INTERFACE_DETAILS * interface_details);

extern CLIENTDLL_API STATUS CLIENT_GetBridgeDefaultWifiInterface(UBYTE * iface_name);

extern CLIENTDLL_API UBYTE CLIENT_GetEPGAssetPlatformId(void);

extern CLIENTDLL_API ULONG CLIENT_GetHTTPServerClientMode(void);

extern CLIENTDLL_API void CLIENT_GetHTTPSeverAliasClientConfiguration(_out_ void *configuration);

extern CLIENTDLL_API STATUS CLIENT_GetPPCConfigForEngineInitiatedPurchase(void* ppc_for_purchase);

extern CLIENTDLL_API STATUS CLIENT_GetPPCConfigForTrailers(CLIENT_PPCCONFIG_CONTROL *ppc_config);

extern CLIENTDLL_API  USHORT CLIENT_GetCSBResetFrequency(void);

extern CLIENTDLL_API  STATUS CLIENT_GetBOVTriggerOffset(_out_ ULONG *trigger_offset);

extern CLIENTDLL_API  STATUS CLIENT_GetTimerDelayForReadingCatalogProperty(_out_ ULONG *catalog_read_delay);

extern CLIENTDLL_API  STATUS CLIENT_GetParentalRatingForAdultContent(_out_ UBYTE *parental_rating);

extern CLIENTDLL_API STATUS CLIENT_GetDVBAlternateCharacterConfig(UBYTE original_dvb_prefix,UBYTE* alternate_dvb_prefix,UBYTE* bytes_to_skip);

extern CLIENTDLL_API ULONG CLIENT_GetLVPUpdateInterval(_in_ USHORT playback_type);

extern CLIENTDLL_API  BOOLEAN CLIENT_IsKeyMappingEnabled(void);

extern CLIENTDLL_API  ULONG CLIENT_GetMappedKeyEvent(_in_ ULONG event);

extern CLIENTDLL_API USHORT CLIENT_GetRestartPlayLatency(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsClientCustomOSDLanguageSupport ( void );


extern CLIENTDLL_API STATUS CLIENT_GetMosaicAudioSelectionType(_out_ void *type);

extern CLIENTDLL_API STATUS CLIENT_GetMosaicNavigationDirection(_in_ USHORT direction,_out_ void *type);

extern CLIENTDLL_API ULONG CLIENT_PreTuneConfigurationTime(void);

extern CLIENTDLL_API STATUS CLIENT_GetBouquetIDFromCountryCode(_in_ COUNTRY_CODE country_code, _out_ USHORT *bouquet_id);

extern CLIENTDLL_API STATUS CLIENT_GetCountryCodeFromBouquetID(_in_ USHORT bouquet_id,_out_ COUNTRY_CODE *country_code);

extern CLIENTDLL_API BOOLEAN CLIENT_AreThirdPartyIAppsBlocked(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsExpiredOppvEntriesSupported(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsCMDCRegionIDFromUPM(void);
extern CLIENTDLL_API OPERATING_MODES CLIENT_GetPassiveStandbyMode(void);
extern CLIENTDLL_API STATUS CLIENT_GetStandbyJobListOnLongKeyPress(_out_ ULONG **maintenance_jobs, _out_ UBYTE *num_jobs);
extern CLIENTDLL_API STATUS CLIENT_GetPersonalAreaForSkipChannelByCardBit(_out_ UBYTE *card_personal_area);

extern CLIENTDLL_API STATUS CLIENT_GetDefaultSubBouquetID(UBYTE *sub_bouquet_id);

extern CLIENTDLL_API STATUS CLIENT_GetSTBIdPrefixValue(UBYTE *stb_id_prefix);

extern CLIENTDLL_API STATUS CLIENT_GetCAServiceIDForHostSelection(_out_ USHORT *ca_service_id);

extern CLIENTDLL_API STATUS CLIENT_GetCMDCHostHeader(_out_ UBYTE **host_name, _in_ UBYTE index);

extern CLIENTDLL_API STATUS CLIENT_GetHEPHostHeader(_out_ UBYTE **host_hdr);

extern CLIENTDLL_API STATUS CLIENT_GetEPG_App_Fonts(_out_ APP_FONTS *font_info);

extern CLIENTDLL_API STATUS CLIENT_GetInteractive_App_Fonts(_out_ APP_FONTS *font_info);

extern CLIENTDLL_API STATUS CLIENT_GetTSScanValidationTables (_in_ NETWORK_TYPE network_info_type , _out_ USHORT* tables);

extern CLIENTDLL_API BOOLEAN CLIENT_GetChipCheckDigitIsEnabled(void);

extern CLIENTDLL_API STATUS CLIENT_GetPAITProfileID(_out_ UBYTE *paitProfileID );

extern CLIENTDLL_API BOOLEAN CLIENT_IsParentalRatingHandledbyMW(void);

extern CLIENTDLL_API STATUS CLIENT_GetParentalRatingConfig(_out_ PARENTAL_RATING_CONFIG *settings);

extern CLIENTDLL_API BOOLEAN CLIENT_AreUserRestrictionsManagedByMW(void);

extern CLIENTDLL_API UBYTE CLIENT_GetSENotificationAlgorithmId(void);

extern CLIENTDLL_API BOOLEAN CLIENT_IsRemotePDLDeletionHandledInternallyInEngine(void);

extern CLIENTDLL_API STATUS CLIENT_GetPrivateEPGInfoBitMask(_in_ PRIV_EPG_INFO_BITS_MASK_ID mask_id, _out_ UBYTE *mask);

extern CLIENTDLL_API BOOLEAN CLIENT_SetSCGWServerInfoOnBoot(void);

extern CLIENTDLL_API STATUS CLIENT_GetCnrInfo(_out_ CNR_INFO *cnr_info);

extern CLIENTDLL_API STATUS CLIENT_GetHttpServerAliasName(UBYTE *alias_name);

extern CLIENTDLL_API UBYTE CLIENT_GetEPGUILook(void);

extern CLIENTDLL_API EPG_ASSET_TYPE CLIENT_GetEPGAssetType(void);

extern CLIENTDLL_API ULONG CLIENT_GetDefaultInteractiveAppContentType(void);

/* For fixing Warning Type - [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
extern CLIENTDLL_API BOOLEAN CLIENT_IsStoreFailedAppInfoEnabled(void);
#endif

extern CLIENTDLL_API BOOLEAN CLIENT_IsLnb22KHzToneEnabled(void);

extern CLIENTDLL_API ULONG CLIENT_GetLnbDeviceToDisable22KHzTone(void);

extern CLIENTDLL_API BOOLEAN CLIENT_NotiyLowBalanceThresholdState(void);

extern CLIENTDLL_API BOOLEAN CLIENT_HandleAccountDeactivationOnLowBalanceOPPVExpiry(void);

extern CLIENTDLL_API ULONG CLIENT_GetLocalTimeOffsetForLowBalanceEnabler(void);

/* GSAT Home Transponder Changes */
extern CLIENTDLL_API BOOLEAN CLIENT_ResetTuningParamsOnLNBChange(void);

#ifdef FEATURE_SECURE_NVRAM_CLEAR
extern CLIENTDLL_API STATUS CLIENT_GetNumOfKeysforSecureNVRAMClear(UBYTE *num_of_keys);

extern CLIENTDLL_API ULONG* CLIENT_GetSecureNVRAMClearKeyInfo(void);

extern CLIENTDLL_API STATUS CLIENT_GetLEDInfoforSecureNVRAMClear(UBYTE *num_of_leds, UBYTE **led_info);

extern CLIENTDLL_API UBYTE CLIENT_GetSecureNVRAMClearKeyWaitTime(void);
#endif /* FEATURE_SECURE_NVRAM_CLEAR */

#ifdef FEATURE_HEP_BILL_ON_VIEW
extern CLIENTDLL_API STATUS CLIENT_GetHepViewedReportParamList(_in_out_ ULONG *number_of_params,
        _out_ CASM_VIEWED_REPORT_REQ_PARAM_TYPE *viewed_params);
#endif /* FEATURE_HEP_BILL_ON_VIEW */

#endif /* EXTERN_CLIENT_API */

#ifdef FEATURE_ENABLE_HEP_SUPPORT
extern CLIENTDLL_API STATUS CLIENT_UpdateCumulativeBalance(void);
#endif /* FEATURE_ENABLE_HEP_SUPPORT*/

extern CLIENTDLL_API STATUS CLIENT_GetDeviceVideoFilterTypes(char **videofilter);
extern CLIENTDLL_API STATUS CLIENT_GetDeviceAudioFilterTypes(char **audiofilter);
extern CLIENTDLL_API STATUS CLIENT_GetDeviceImageFilterTypes(char **imagefilter);
extern CLIENTDLL_API STATUS CLIENT_GetNumberOfDURetryCount(_out_ UBYTE *retrycount );
extern CLIENTDLL_API STATUS CLIENT_IsFPDisplayTimeOnBootUp(BOOLEAN *is_fp_display_time_on_bootup);
extern CLIENTDLL_API LONG CLIENT_GetAMSLiveTuneInitiateTimerDelay(void);
extern CLIENTDLL_API STATUS CLIENT_GetPersonalAreaForHorizontalStreamingSession(_out_ UBYTE *region_block_index, _out_ USHORT *region_bit_location);
extern CLIENTDLL_API STATUS CLIENT_GetCatalogIdCardConfig(_out_ CATALOG_ID_CARD_CONFIG *catalog_id_config);
#ifdef FEATURE_WATER_MARKING_CIVOL_DYNAMIC_SUPPORT
extern CLIENTDLL_API UBYTE* CLIENT_GetCivolWatermarkingDynamicData(_in_ UBYTE wm_index);
#endif /* FEATURE_WATER_MARKING_CIVOL_DYNAMIC_SUPPORT */
extern CLIENTDLL_API STATUS CLIENT_GetRecommendationMHCAppInfo(_out_ void *app_info);
extern CLIENTDLL_API STATUS CLIENT_GetCaServiceMappingMHCAppInfo(_out_ void *app_info);
extern CLIENTDLL_API BOOLEAN CLIENT_IsCaSlotStatusChangeAvail(void);
extern CLIENTDLL_API STATUS CLIENT_GetOWRDVBServiceFilterMask(_out_ ULONG *servicemask);
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
extern CLIENTDLL_API STATUS CLIENT_GetSkipChannelBySubscrptionStatusConfig(_out_ SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG* skip_config);
#endif
extern CLIENTDLL_API STATUS CLIENT_GetMinPosterDownloadPercentageForOWR(_out_ USHORT *min_percentage);
extern CLIENTDLL_API STATUS CLIENT_ExtractSeasonAndEpisodeNumber(_in_ void* evt_ext_info, _out_ ULONG *season_num, _out_ ULONG *episode_num);
extern  CLIENTDLL_API  STATUS  CLIENT_getDefaultDCSSReProgramTuningData(USHORT entry_point_index,DELIVERY_DESC *delivery_desc);
extern  CLIENTDLL_API  ULONG CLIENT_GetTimeInStandbyToStartDCSS(void);
extern  CLIENTDLL_API  ULONG CLIENT_GetRandomTimeInStandbyToStartDCSS(void);
extern CLIENTDLL_API  STATUS CLIENT_GetDCSSReprogramData(DCSS_VENDOR_TYPE   vendor_type,DCSS_PROGRAM_DATA **reprogram_data);
extern CLIENTDLL_API BOOLEAN CLIENT_PureInteractiveExitExtension(void);
extern CLIENTDLL_API BOOLEAN CLIENT_IsITVSameServiceTuningEnabled(void);
extern CLIENTDLL_API BOOLEAN CLIENT_IsMultiUserStatisticsEngineSupported(void);
extern CLIENTDLL_API STATUS CLIENT_GetCEMSNITLinkage(_out_ UBYTE *nit_linkage);
extern CLIENTDLL_API STATUS CLIENT_GetDcssReprogrammingConfiguration(_out_ DCSS_REPROGRAMMING_CONFIGURATION *dcss_reprogramming_config);
extern CLIENTDLL_API STATUS CLIENT_GetAppLaunchValidationList(
                            _in_out_ UBYTE                      *num_criteria,
                            _out_    APP_LAUNCH_CRITERIA_TYPE   *launch_criteria);
extern CLIENTDLL_API STATUS CLIENT_GetNetworkMappingInfo(_out_ void *nw_map_config);
extern CLIENTDLL_API STATUS CLIENT_GetPeriodicTimeIntervalForSatelliteSettingsAMSLogging(_out_ ULONG *time_interval);
extern CLIENTDLL_API ULONG CLIENT_GetWMDefaultTimeCodeValue(void);
extern CLIENTDLL_API BOOLEAN CLIENT_GetWatermarkErrorReportingSupport(void);
extern CLIENTDLL_API STATUS CLIENT_GetCaPersonalBitsCfg(_in_ UBYTE max_personal_bits_supported,
                            _out_ UBYTE *personal_bits_count,
                            _out_ CA_PERSONAL_BASED_PROPERTY_CONFIG_DATA *property_data_list);
extern CLIENTDLL_API STATUS CLIENT_GetFPAnimProperties(_in_out_ FP_ANIM_PROPS *fp_anim_props);
extern CLIENTDLL_API STATUS CLIENT_GetSystemKeyActionConfig(_out_ SYSTEM_KEY_ACTION_CONFIG **key_action_list, _out_ USHORT *num_config);
extern CLIENTDLL_API STATUS CLIENT_GetCSProfileMHCAppInfo(_out_ void *app_info);
extern CLIENTDLL_API STATUS CLIENT_GetCSCampaignMHCAppInfo(_out_ void *app_info);
extern CLIENTDLL_API STATUS CLIENT_GetEPGNvramBufferGenreIndexInfo(_out_ void* epgNvramBufferInfo);

#endif /* _CLIENT_DEF_H_ */

