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
*  Task/Module Name    :  NVRAM Module                                        *
*  File Name           :  istorage.h                                            *
*  Author              :  Kunal K                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface for Modules of AppEngine                  *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:           $$Date:                                 *
*                                                                             *
******************************************************************************/

#ifndef _ISTORAGE_H_
#define _ISTORAGE_H_

#include "storage.h"

/*For Modulation Type QPSK or BPSK*/
#define MODULATION_TYPE(modulation)             (modulation & 0x03)

/*For Modulation System DVBS or DVBS2*/
#define MODULATION_SYSTEM(modulation)           ((modulation >> 2) & 0x01)

/*For DVBS2 Support*/
#define DVB_SYSTEM_DVB_S                        (0)
#define DVB_SYSTEM_DVB_S2                       (1)

/*Default flag value passed in for APICaSetSafetyPreferences() */
#define CA_SAFETY_PREFERENCE_FLAG               (0xFF)

#ifdef FEATURE_AMS
#define POST_AMS_LNB_TYPE_DATA(is_boot, is_lnb_config_change, prev_lnb_mode, new_lnb_mode, prev_lo1, prev_lo2, new_lo1, new_lo2) \
        Storage_PostAMSLNBTypeData(is_boot, is_lnb_config_change, prev_lnb_mode, new_lnb_mode, \
                           prev_lo1, prev_lo2, new_lo1, new_lo2);
#else
#define POST_AMS_LNB_TYPE_DATA(_isboot, _is_lnb_config_change, prev_lnb_mode, new_lnb_mode, _prev_lo1, _prev_lo2, _new_lo1, _new_lo2)
#endif

STATUS STORAGE_IsBoxSetupDone(BOOLEAN *is_setup_done);
STATUS STORAGE_ApplicationNVRAMRequest(void);
void STORAGE_Init(void);
void STORAGE_InitGlobal(void);
STATUS STORAGE_GetNvHeaderInfo(_in_ NVRAM_HEADER_INFO *hdr);
/*  Compute a 7 bit checksum */
UBYTE CheckSum (const void *data, USHORT len); /*Nitin Soni ???*/

/* 0 Non TLV Version */
#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS STORAGE_GetVersion(_out_ NVRAM_VERSION *version);
STATUS STORAGE_PutVersion(_in_ NVRAM_VERSION *version);
#endif

/* 1 General Settings */
STATUS STORAGE_GetGeneralSettings(_out_ NVRAM_GENERAL_SETTINGS* general_settings);
STATUS STORAGE_PutGeneralSettings(_in_ NVRAM_GENERAL_SETTINGS* general_settings);
STATUS STORAGE_GetGeneralSettingsEx(_out_ NVRAM_GENERAL_SETTINGS_EX* general_settings);
STATUS STORAGE_PutGeneralSettingsEx(_in_ NVRAM_GENERAL_SETTINGS_EX* general_settings);
STATUS STORAGE_GetLocalTimeOffset( _out_ SHORT* offset_minutes);
STATUS STORAGE_SetLocalTimeOffset( _in_ SHORT offset_minutes);
STATUS STORAGE_GetBookedProgramAlertTime( _in_ USHORT* booked_program_alert_time);
STATUS STORAGE_SetBookedProgramAlertTime( _in_ USHORT booked_program_alert_time);
STATUS STORAGE_GetAutoTuneOption(_out_ AUTO_TUNE_OPTION* auto_tune_option);
STATUS STORAGE_SetAutoTuneOption(_in_ AUTO_TUNE_OPTION auto_tune_option);
STATUS STORAGE_GetRegionId(_out_ USHORT* region_id);
STATUS STORAGE_SetRegionId(_in_ USHORT region_id);
STATUS STORAGE_SetBroadcasterNetworkID(_in_ USHORT broadcaster_network_id);
STATUS STORAGE_GetPasswordStatus(_out_ UBYTE *PPV_password_on);
STATUS STORAGE_SetPasswordStatus(_in_ UBYTE PPV_password_on);
STATUS STORAGE_GetPinStatus(_out_ UBYTE *pin_status, _in_ ULONG use_case_type);
STATUS STORAGE_SetPinStatus(_in_ UBYTE pin_status, _in_ ULONG use_case_type);
STATUS STORAGE_GetBroadcasterNetworkID(_out_ USHORT *broadcaster_network_id);

/* 3 XTV General Settings */
#ifndef FEATURE_XTV_TWO_STEP_INIT
void STORAGE_InitXtvSettingsInPSC(void);
#endif

STATUS STORAGE_SetDeletionMode (_in_ LONG disk_mode);
STATUS STORAGE_GetRBRecordStartTime(_out_ USHORT *start_time);

/* 6 Entry Point */
STATUS STORAGE_GetEntryPoint(NVRAM_ENTRY_POINT* entry, USHORT nvram_index);
void STORAGE_UpdateEntryPoint( USHORT network_id );
STATUS STORAGE_SetDeliveryDescriptor(_in_ USHORT nvram_index, _in_ const DELIVERY_DESC *deliveryDescriptor);


/* 7 Blocked Channel */
STATUS STORAGE_GetBlockedChannelList(_out_ NVRAM_BLOCKED_CHANNEL * blocked);
STATUS STORAGE_PutBlockedChannelList(_in_ NVRAM_BLOCKED_CHANNEL * blocked);

/* 8 Favourites */
STATUS STORAGE_GetFavoriteList(_out_ NVRAM_FAVORITE_CHANNEL *fav_chanl);
STATUS STORAGE_PutFavoriteList(_in_ NVRAM_FAVORITE_CHANNEL *fav_chanl);

/* 9 User */
STATUS STORAGE_PutUser(_in_ NVRAM_USER *user, _in_ USHORT user_idx);

/* 10 Booked Program*/
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
STATUS STORAGE_PutBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nv_idx);
STATUS STORAGE_GetBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nv_idx);
#endif

/* 11 Currency Format */
STATUS STORAGE_GetCurrencyFormat(_out_ NVRAM_CURRENCY_FORMAT *currency_format, _in_ UBYTE nv_idx);
STATUS STORAGE_PutCurrencyFormat( _in_ NVRAM_CURRENCY_FORMAT *currency_format, _in_ UBYTE nv_idx);

/* 15 Network Info */
STATUS STORAGE_GetNetworkInfo(_out_ NVRAM_NETWORK_INFO* entry, USHORT nvram_index);

/* 16 Other Service Network Info */
STATUS STORAGE_GetOtherNetworkServiceInfo(_out_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info);
STATUS STORAGE_PutOtherNetworkServiceInfo(_in_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info);

/* 17 Scart Settings */
void STORAGE_InitScartSetting(void);

/* 18 HD Settings */
STATUS STORAGE_GetHDSettings(_out_ NVRAM_HD_SETTINGS *nvram_hd_settings);

/* 21 IP Config Control */
STATUS STORAGE_InitIPParameters(void);

/* 23 Remote Booking */
STATUS STORAGE_GetRemoteBookConfigList(_out_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config);
STATUS STORAGE_PutRemoteBookConfigList(_in_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config);

/* 24 PPC Config Params */
STATUS STORAGE_GetPPCConfigParams(_out_ NVRAM_PPCCONFIG_PARAMS *cfg_params);
STATUS STORAGE_PutPPCConfigParams(_in_ NVRAM_PPCCONFIG_PARAMS *cfg_params);

/* 25 Booked Programm History */
STATUS STORAGE_GetBookedProgramHistory(_out_ NVRAM_BOOKED_PROGRAM_HISTORY *booked,
    USHORT ppv_history_index);
STATUS STORAGE_PutBookedProgramHistory(_in_ NVRAM_BOOKED_PROGRAM_HISTORY *booked,
    USHORT ppv_history_index, _in_ LOCATOR *dvb_event_locator);

/* 26 BISS */
STATUS STORAGE_GetBissConfigList(_out_ NVRAM_BISS_CONFIG *biss_cfg);
STATUS STORAGE_PutBissConfigList(_in_ NVRAM_BISS_CONFIG *biss_cfg);

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
/* 27 DU CFG */
STATUS STORAGE_GetDUCfg(_out_ NVRAM_DU_CFG *nvram_du_cfg);
STATUS STORAGE_PutDUCfg(_in_ NVRAM_DU_CFG *nvram_du_cfg);

/* 29 DU Diagnostics */
STATUS STORAGE_GetDUDiagnostics(_out_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag);
STATUS STORAGE_PutDUDiagnostics(_in_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag);
#endif

/* 30 CARD SLOT PPV DATA */
STATUS STORAGE_GetCardPPVData(_out_ NVRAM_CARD_SLOT_PPVDATA *nvram_card_slot_ppvdata,
    _in_ USHORT slot_index);
STATUS STORAGE_PutCardPPVData(_in_ NVRAM_CARD_SLOT_PPVDATA * nvram_card_slot_ppvdata,
    _in_ USHORT slot_index);

/* 31 User Monitoring */
STATUS STORAGE_ResetUserMonitoring(void);
STATUS STORAGE_GetUserMonitoringSettings(_out_ NVRAM_USER_MONITORING_DATA* user_monitoring);
STATUS STORAGE_PutUserMonitoringSettings(_in_ NVRAM_USER_MONITORING_DATA* user_monitoring);

/* 32 Home TS Ref */
STATUS STORAGE_GetHomeTSRef(_out_ NVRAM_HOME_TS_REF  *home_ts_ref, _in_ USHORT nvram_index);
STATUS STORAGE_SetHomeTSRef(_in_ NVRAM_HOME_TS_REF *home_ts_ref, _in_ USHORT nvram_index);

/* 33 PIN Control */
STATUS STORAGE_GetPinControl(_in_ USHORT nv_index, _out_ NVRAM_PIN_CONTROL* entry);
STATUS STORAGE_PutPinControl(_in_ USHORT nv_index, _in_ NVRAM_PIN_CONTROL* entry);

/* 34 Secondary PIN Control */
STATUS STORAGE_GetSecondaryPinControl(_out_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
    _in_ USHORT nvram_index);
STATUS STORAGE_GetSecondaryPinControlNvIndex(_in_ PIN_CONTROL_ITEM_ID pin_item_id,
    _out_ USHORT *nv_index);

/* 35 OCT Server Info */
#ifdef FEATURE_IP_SUPPORT
STATUS STORAGE_GetOCTServerInfo(_in_ NVRAM_OCT_SERVER_INFO *serverInfo, _in_ USHORT nvram_index);
STATUS STORAGE_PutOCTServerInfo(_in_ NVRAM_OCT_SERVER_INFO *serverInfo, _in_ USHORT nvram_index);
#endif

#ifdef FEATURE_PLUGGABLE_DEVICE
/* 36 Storage Device Info */
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS STORAGE_GetStorageDeviceList(_out_ NVRAM_STORAGE_DEVICE *nv_storage_device_list);
STATUS STORAGE_SetStorageDeviceList(_in_ NVRAM_STORAGE_DEVICE *nv_storage_device_list);
#else
STATUS STORAGE_GetStorageDeviceList(_out_ NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list);
STATUS STORAGE_SetStorageDeviceList(_in_ NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list);
#endif

/* 39 Storage Device Control */
STATUS STORAGE_GetStorageDeviceControl(_out_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_dev_ctrl);
STATUS STORAGE_PutStorageDeviceControl(_in_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_dev_ctrl);
#endif

/* 40 Front End Type */
USHORT STORAGE_GetEntryPointType(void);

#ifdef FEATURE_PASSIVE_STANDBY
/* 41 PSB Settings */
STATUS STORAGE_GetPassiveStandbySettings(_out_ NVRAM_PSB_SETTINGS *psb_settings);
#endif

/* 42 NIT Passphress */
STATUS STORAGE_GetNITPassphrase(_out_ NVRAM_PASSPHRASE* nit_passphrase, _in_ USHORT nvram_index);
STATUS STORAGE_PutNITPassphrase(NVRAM_PASSPHRASE* nit_passphrase, _in_ USHORT nvram_index);

/* 43 BAT Passphrase */
STATUS STORAGE_GetBATPassphrase(_out_ NVRAM_PASSPHRASE* bat_passphrase, _in_ USHORT nvram_index);
STATUS STORAGE_PutBATPassphrase(NVRAM_PASSPHRASE* bat_passphrase, _in_ USHORT nvram_index);

#ifdef FEATURE_AUTO_FAVOURITES
/* 44 Auto Fav Suppressed Services */
STATUS STORAGE_GetAutoFavServiceSuppressionListSize(_out_ USHORT *size);
STATUS STORAGE_GetAutoFavServiceSuppressionList(_out_ AUTO_FAVOURITE_SUPPRESSED_SERVICES *srvs);
STATUS STORAGE_SetAutoFavServiceSuppressionList(_in_ AUTO_FAVOURITE_SUPPRESSED_SERVICES *srvs);

/* 45 Auto Fav Suppressed Genres */
STATUS STORAGE_GetAutoFavGenreSuppressionList(_out_ AUTO_FAVOURITE_SUPPRESSED_GENRES *genres);
STATUS STORAGE_SetAutoFavGenreSuppressionList(_in_ AUTO_FAVOURITE_SUPPRESSED_GENRES *genres);
#endif

/* 47 Region Info */
STATUS STORAGE_GetRegionInfo(_out_ NVRAM_REGION_INFO *region_info);
STATUS STORAGE_PutRegionInfo(_in_ NVRAM_REGION_INFO *region_info);

/* 48 User Profile */
USER_PROFILE_INFO* STORAGE_GetUserProfileInfo(void);

/* 49 Startup Service */
STATUS STORAGE_SetStartupService(_in_ void *payload);

#ifdef FEATURE_GLOBAL_SEARCH
/* 52 Global search history */
STATUS STORAGE_GetSearchHistory(_out_ NVRAM_SEARCH_HISTORY* search_history, _in_ USHORT nv_idx);
STATUS STORAGE_PutSearchHistory(_in_ NVRAM_SEARCH_HISTORY* search_history, _in_ USHORT nv_idx);
#endif

/* 53 Subscription Expiration info */
STATUS STORAGE_GetSubscriptionExpirationInfo(_out_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *expiration_info);
STATUS STORAGE_PutSubscriptionExpirationInfo(_in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *expiration_info);

/* 54 EMM Configuratiion */
STATUS STORAGE_GetGirgitEMM(_out_ NVRAM_GIRGIT_EMM *girgit_emm, _in_ USHORT nv_idx);
STATUS STORAGE_PutGirgitEMM(_in_ NVRAM_GIRGIT_EMM *girgit_emm, _in_ USHORT nv_idx);

/* 55 Profile Service List */
STATUS STORAGE_GetProfileServiceList(_out_ NVRAM_PROFILE_SERVICE_LIST *profile_service_list,
    _in_ USHORT nvram_index);
STATUS STORAGE_PutProfileServiceList(_in_ NVRAM_PROFILE_SERVICE_LIST *profile_service_list,
    _in_ USHORT nvram_index);

/* 58 Wifi Related Information */
STATUS STORAGE_GetWifiInformation(_out_ NVRAM_WIFI_INFO *wifi_info, _in_ USHORT nv_idx);
STATUS STORAGE_PutWifiInformation(_in_ NVRAM_WIFI_INFO *wifi_info, _in_ USHORT nv_idx);

/* 59 Prepaid service expiration info */
STATUS STORAGE_GetPrepaidServiceExpirationInfo(_out_ NVRAM_PREPAID_SERVICE_EXPIRATION *expiration_info);
STATUS STORAGE_PutPrepaidServiceExpirationInfo(_in_ NVRAM_PREPAID_SERVICE_EXPIRATION *expiration_info);

#if (defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY))
/* 72 Unified Content Identifier */
STATUS STORAGE_PutUnifiedContentIdentifier(_in_ NVRAM_UNIFIED_CONTENT_IDENTIFIER * nv_content_id,
    _in_ USHORT slot_index);
STATUS STORAGE_GetUnifiedContentIdentifier(_out_ NVRAM_UNIFIED_CONTENT_IDENTIFIER * nv_content_id,
    _in_ USHORT slot_index);
#endif /* defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY */

/* Extra */
STATUS STORAGE_VolumeMute(void);
STATUS STORAGE_VolumeChange(_in_ APP_KEY_STATE  key_state);
STATUS STORAGE_GetVolumeInPercentage(_in_ UBYTE volume_in_db, _out_ UBYTE *percentage_level);
STATUS STORAGE_SetSoundEffectVolumePercentage(_in_ BYTE volume_percentage);
STATUS STORAGE_GetSpendingLimit(_out_ SPENDING_LIMIT *spending_limit,
    _in_ UBYTE spending_limit_type,_in_ UBYTE *magic_pin, _in_ UBYTE pin_len);
STATUS STORAGE_SetSpendingLimit(_in_ SPENDING_LIMIT *spending_limit,
    _in_ UBYTE spending_limit_type,_in_ UBYTE *magic_pin, _in_ UBYTE pin_len);
STATUS STORAGE_GetDefaultAudioVolume(_out_ USHORT* percentage_level);
STATUS STORAGE_SetDefaultAudioVolume(_in_ USHORT value);
STATUS STORAGE_GetParentalRating(_in_ UBYTE user_id, _out_ UBYTE *param_value);
STATUS STORAGE_SetParentalRating(_in_ UBYTE user_id, _in_ UBYTE param_value);

#ifdef FEATURE_HDSUPPORT
STATUS STORAGE_SetHDValuesToCore(PERSISTENT_HD_PORT *persistent_hd_port);
STATUS STORAGE_SetPortProperties(void);
STATUS STORAGE_GetActiveVideoOutputPorts(_out_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_output_port);
#endif

STATUS STORAGE_SetSatCRUserBandInfo( _in_ UBYTE tuner_device_id,
   _in_ USERBAND_CONFIG* userband_config, _in_ USHORT satcr_idx);

/* Wish List Info */
STATUS STORAGE_GetWishList(_out_ NVRAM_WISH_LIST_ITEM *wish_list_item);
STATUS STORAGE_PutWishList(_in_ NVRAM_WISH_LIST_ITEM *wish_list_item);
STATUS STORAGE_PutWishListItem(_in_ NVRAM_WISH_LIST_ITEM* wish_list_item, _in_ USHORT nv_idx);


void STORAGE_CorruptionDateUpdateRequired(BOOLEAN flag);
void STORAGE_HandleTDTAndTOTNotification(void); /* Update corruption date on new
                                TDT or TOT notification if NVRAM is corrupted*/
STATUS STORAGE_SetCUGGroupInfo(UBYTE *buffer);

STATUS STORAGE_GetFrontEndConfiguration(_in_out_ NVRAM_FRONTEND_CONFIGURATION *front_end_config);

STATUS STORAGE_SetFrontEndConfiguration(_in_ NVRAM_FRONTEND_CONFIGURATION  *front_end_config) ;

STATUS STORAGE_GetNetworkConnectionPath(_out_ STORAGE_NETWORK_CONNECTION_PATH *nv_config, _in_ USHORT nv_idx);

STATUS STORAGE_SetNetworkConnectionPath(_in_ STORAGE_NETWORK_CONNECTION_PATH *nv_config, _in_ USHORT nv_idx);

STATUS STORAGE_GetAppMenuBlockConfig(_out_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config);

STATUS STORAGE_PutAppMenuBlockConfig(_in_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config);

STATUS STORAGE_SetAppMenuBlockState(_in_ UBYTE block_state);

void STORAGE_ResetOtherNetworkSettings(void);

void STORAGE_ResetFavouritesToDefault(void);

void STORAGE_ResetBlockedToDefault(void);

UBYTE STORAGE_CheckSum(_in_ const void *data, _in_ USHORT len);

STATUS STORAGE_SetLNBConfigEx(_in_ USHORT lnb_index, _in_ LNB_CONFIG *lnb,
    _in_ USHORT orbital_position,_in_ UBYTE west_east_flag,
    _in_ UBYTE diseqc_port_mapped, _in_ USHORT satcr_no);

/* System Settings */
STATUS STORAGE_SetLineCompStd(_in_ VIDEO_STANDARDS video_standard_type,
    _in_ DEF_LINE_STD line_standard);
STATUS STORAGE_GetLineCompStd(_out_ VIDEO_STANDARDS *video_standard_type);
STATUS STORAGE_SetDefaultFreezeFrameMode(_in_ VIDEO_STOP_MODES video_stop_mode);
STATUS STORAGE_GetDefaultFreezeFrameMode(_out_ VIDEO_STOP_MODES *video_stop_mode);
STATUS STORAGE_SetDefaultLineStandard(_in_ DEF_LINE_STD line_standard);
STATUS STORAGE_GetDefaultLineStandard(_out_ DEF_LINE_STD *line_standard);
STATUS STORAGE_GetLineStandard(_out_ BOOLEAN *allowed_625, _out_ BOOLEAN *allowed_525);
STATUS STORAGE_SetLineStandard(_in_ BOOLEAN allowed_625, _in_ BOOLEAN allowed_525);
STATUS STORAGE_SetCompositeVideoOutput(_in_ CHANNEL_MODE comp_video_channel_mode,
    _in_ UBYTE comp_video_channel_num);
STATUS STORAGE_GetCompositeVideoOutput(_out_ CHANNEL_MODE *comp_video_channel_mode,
    _out_ UBYTE *comp_video_channel_num);
STATUS STORAGE_SetPreferenceLanguage(_in_ LANG_TYPE langType,
    _in_ LANG_PREF pref, _in_ ISO639* lang);
STATUS STORAGE_GetPreferenceLanguage(_in_ LANG_TYPE langType,
    _in_ LANG_PREF pref, _out_ ISO639* lang);

STATUS STORAGE_GetServerURLClientIndex(_in_ STORAGE_SERVER_TYPE server_type,
                                     _out_ USHORT *client_index);

STATUS STORAGE_IsSuperLNBModeActive(_out_ BOOLEAN *is_super_lnb_active);

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
STATUS STORAGE_GetAccountBalanceInfoEx(_out_ STORAGE_ACCOUNT_BALANCE_INFO_EX *balance_info);
STATUS STORAGE_PutAccountBalanceInfoEx(_in_ STORAGE_ACCOUNT_BALANCE_INFO_EX *balance_info);
#endif /* EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX */
/* Account Balance Info */
STATUS STORAGE_GetAccountBalanceInfo(_out_ NVRAM_ACCOUNT_BALANCE_INFO *balance_info);

STATUS STORAGE_PutAccountBalanceInfo(_in_ NVRAM_ACCOUNT_BALANCE_INFO *balance_info);
#endif /* FEATURE_ACCOUNT_BALANCE */

/* Get and Put low balance info */
STATUS STORAGE_GetLowBalanceInfo(_out_ NVRAM_LOW_BALANCE_INFO *low_balance_info);
STATUS STORAGE_PutLowBalanceInfo(_in_ NVRAM_LOW_BALANCE_INFO *low_balance_info);



#ifdef FEATURE_MRDVR_SRS_CLIENT
void STORAGE_InitBookingServerSettings(void);
#endif

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
void STORAGE_InitUpnpDeviceSettings(void);
#endif /*FEATURE_EPGE_UPNP_DEVICE_SETTINGS*/

STATUS STORAGE_GetCustomOSDSettings(_out_ NVRAM_CUSTOM_OSD_SETTINGS* osd_settings);

#ifdef FEATURE_AMS
void Storage_PostAMSLNBTypeData(_in_ BOOLEAN is_boot,_in_ BOOLEAN is_lnb_config_change,_in_ UBYTE prev_lnb_mode,
                                    _in_ UBYTE new_lnb_mode, _in_ USHORT prev_lo1,_in_ USHORT prev_lo2,_in_ USHORT new_lo1,_in_ USHORT new_lo2);
STATUS STORAGE_LogAMSBootupNumberOfTunerSettings();
STATUS STORAGE_LogAMSBootupSystemLanguage();
void STORAGE_LogAMSBootupParentalRating(void);
void STORAGE_LogAMSBootupSatCRUserBandInfo(void);
void STORAGE_LogAMSBootupLNBSatelliteConfig(void);
#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
void STORAGE_LogAMSBootupNetworkPreference(void);
#endif
void STORAGE_LogAMSBootupDiskSpaceDeletionMode(void);
#endif
STATUS STORAGE_GetEPGPrefLangSettings(_out_ STORAGE_EPG_PREF_LANG_SETTINGS* epg_pref_lang_settings);
STATUS STORAGE_PutEPGPrefLangSettings(_in_ STORAGE_EPG_PREF_LANG_SETTINGS* epg_pref_lang_settings);

void STORAGE_HandleFactoryReset(_in_ void *payload);

STATUS STORAGE_GetTimeBasedBlockConfig(STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config, UBYTE block_mode);

STATUS STORAGE_HandleIPRenewal(void);
STATUS STORAGE_SetAudioVolumeToCore(_in_ BYTE  set_level,_in_ BOOLEAN force_unmute);
STATUS STORAGE_GetSATCRIndexbyDeviceId(_in_ UBYTE satcr_device,_out_ UBYTE *satcr_index);
void STORAGE_HandleNewNit(void);
#endif /* _ISTORAGE_H_ */
