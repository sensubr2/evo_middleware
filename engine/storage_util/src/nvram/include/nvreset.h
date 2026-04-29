/*           Copyright (c) 2006       : NDS - News Digital Systems            *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************/
/*! \file nvreset.h
*   \brief  This nvram module sets the default item value in the Nvram
*
*   \module name STORAGE_UTIL
*   \author Kunal Kishor
*
*******************************************************************************/
#ifndef _NV_RESET_H_
#define _NV_RESET_H_

/******************************************************************************
Function    : NVRESET_ResetSetings

Description : function to reset nvram items to client default value
******************************************************************************/
void NvReset_ResetSettings(NVRAM_RESET_SETTINGS *reset_item_list);

/******************************************************************************
Function    : NvReset_FindNvramResetType

Description : function to find the out the reset item is required to only user
              setting or for complete nvram items
******************************************************************************/
UBYTE NvReset_FindNvramResetType(_in_ NVRAM_RESET_SETTINGS *reset_item_list);

/******************************************************************************
Function    : NvReset_ConstructResetItems

Description : function to create reset list
******************************************************************************/
STATUS NvReset_ConstructResetItems(_in_ UBYTE reset_type,
    _in_out_ NVRAM_RESET_SETTINGS *reset_item_list);

/******************************************************************************
Function    : NvReset_AllCurrencyFormat

Description : function to reset currency format to client default value
******************************************************************************/
 void NvReset_AllCurrencyFormat(void);

/******************************************************************************
Function    : NvReset_HomeTSRef

Description : function to reset home reference to  client default value
******************************************************************************/
void NvReset_HomeTSRef(void);

/******************************************************************************
Function    : NvReset_UserProfile

Description : function to reset user profile to  client default value
******************************************************************************/
STATUS NvReset_UserProfile(UBYTE user_index, ULONG field_reset_mask);

void NvReset_GirgitEMMSettings(void);

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))

/******************************************************************************
Function    : NvReset_DUSettings

Description : function to reset du setting  to client default value
******************************************************************************/
 void NvReset_DUSettings(void);

/******************************************************************************
Function    : NvReset_DUDiagnostics

Description : function to reset du diaganostics to client default value
******************************************************************************/
 void NvReset_DUDiagnostics(void);
#endif

/******************************************************************************
Function    : NvReset_NVRAMCardSlotPPVData

Description : function to reset card slot to client default value
******************************************************************************/
 void NvReset_NVRAMCardSlotPPVData(void);

#ifdef FEATURE_CALLER_ID_SUPPORT
/******************************************************************************
Function    : NvReset_CallerIDSettingsToDefault

Description : function to reset CallerID Settings to client default value
******************************************************************************/
  void NvReset_CallerIDSettingsToDefault(void);
#endif

/******************************************************************************
Function    : NvReset_ModemSettings

Description : function to reset Modem setting to client default value
******************************************************************************/
 void NvReset_ModemSettings(void);

/******************************************************************************
Function    : NvReset_NITPassphrase

Description : function to reset NIT phassphrase to client default value
******************************************************************************/
 void NvReset_NITPassphrase(void);

/******************************************************************************
Function    : NvReset_PPVConfig

Description : function to reset PPV configuration to client default value
******************************************************************************/
 void NvReset_PPVConfig(void);

/******************************************************************************
Function    : NvReset_NVUser

Description : function to reset user to client default value
******************************************************************************/
 STATUS NvReset_NVUser(void);

/******************************************************************************
Function    : NvReset_BATPassphrase

Description : function to reset BAT phassphrase to client default value
******************************************************************************/
 void NvReset_BATPassphrase(void);

/******************************************************************************
Function    : NvReset_IPConfigControl

Description : function to reset IP Configuration to client default value
******************************************************************************/
 STATUS NvReset_IPConfigControl(void);

#ifdef FEATURE_IP_PDL
/******************************************************************************
Function    : NvReset_PPCConfigControl

Description : function to reset PPC Configuration to client default value
******************************************************************************/
 void NvReset_PPCConfigControl(void);
#endif /* FEATURE_IP_PDL */

#ifdef FEATURE_IP_SUPPORT
/******************************************************************************
Function    : NvReset_OCTServerInfo

Description : function to reset OCT server Info to client default value
******************************************************************************/
 void NvReset_OCTServerInfo(void);

#endif /* FEATURE_IP_SUPPORT */

/******************************************************************************
Function    : NvReset_BissConfig

Description : function to reset Biss config to client default value
******************************************************************************/
void NvReset_BissConfig(void);

#ifdef FEATURE_PLUGGABLE_DEVICE
/******************************************************************************
Function    : NvReset_StorageDeviceInfo

Description : function to reset storage info to client default value
******************************************************************************/
void NvReset_StorageDeviceInfo (void);

/******************************************************************************
Function    : NvReset_StorageDeviceControl

Description : function to reset storage device control stucture to client default value
******************************************************************************/
void NvReset_StorageDeviceControl(void);
#endif

void NvReset_ThemeInfo(void);

/******************************************************************************
Function    : NvReset_FrontEndType

Description : function to reset front type to client default value
******************************************************************************/
 void NvReset_FrontEndType(void);

/******************************************************************************
Function    : NvReset_InstallationMode

Description : function to reset Installation mode to client default value
******************************************************************************/
void NvReset_InstallationMode(void);

#ifdef FEATURE_PASSIVE_STANDBY
/******************************************************************************
Function    : NvReset_PassiveStandbySettings

Description : function to reset passive standby to client default value
******************************************************************************/
 void NvReset_PassiveStandbySettings(ULONG field_reset_mask);
#endif

#ifdef FEATURE_AUTO_FAVOURITES
 STATUS NvReset_AutoFavSuppressedServices(void);
 STATUS NvReset_AutoFavSuppressedGenres(void);
#endif /*FEATURE_AUTO_FAVOURITES*/

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)

/******************************************************************************
Function    : NvReset_ReturnPathConfiguration

Description : function to reset ReturnPath Configuration to client default value
******************************************************************************/
 void NvReset_ReturnPathConfiguration(void);
#endif

/******************************************************************************
Function    : NvReset_RegionInfo

Description : function to reset region info to client default value
******************************************************************************/
 void NvReset_RegionInfo(void);

/******************************************************************************
Function    : NvReset_startupService

Description : function to reset User info to client default value
******************************************************************************/
void NvReset_UserProfileList(ULONG field_reset_mask);

/******************************************************************************
Function    : NvReset_AudioControl

Description : function to reset audio control to client default value
******************************************************************************/
 void NvReset_AudioControl(STORAGE_DIGITAL_AUDIO_DEVICE audiodevicetype);

/******************************************************************************
Function    : NvReset_PinControl

Description : function to reset pin control to client default value
******************************************************************************/
 void NvReset_PinControl(void);

/******************************************************************************
Function    : NvReset_ScreenSaverSettings

Description : function to reset screen saver setting to client default value
******************************************************************************/
 void NvReset_ScreenSaverSettings(void);

#ifdef FEATURE_AUTO_STANDBY
/******************************************************************************
Function    : NvReset_AutoStandbySettings

Description : function to reset auto standby setting to client default value
******************************************************************************/
 void NvReset_AutoStandbySettings(ULONG field_reset_mask);
#endif

/******************************************************************************
Function    : NvReset_NvHeaderInfo

Description : function to reset header Info  to client default value
******************************************************************************/
 void NvReset_NvHeaderInfo(void);

/******************************************************************************
Function    : NvReset_LastTunedChannel

Description : function to reset last tuned channel to client default value
******************************************************************************/
 void  NvReset_LastTunedChannel(void);

/******************************************************************************
Function    : NvReset_DolbySettings

Description : function to reset dolby setting to client default value
******************************************************************************/
 void NvReset_DolbySettings(STORAGE_DIGITAL_AUDIO_DEVICE audioDeviceType);

/******************************************************************************
Function    : NvReset_XtvSettings

Description : function to reset xtv setting to client default value
******************************************************************************/
 void NvReset_XtvSettings(ULONG field_reset_mask);

/******************************************************************************
Function    : NvReset_startupService

Description : function to reset general settingse to client default value and also
                intiate with core
******************************************************************************/
void NvReset_GeneralSettingsInCore(ULONG field_reset_mask);

/******************************************************************************
Function    : NvReset_GeneralSettings

Description : function to reset general settingse to client default value
******************************************************************************/
 void NvReset_GeneralSettings(ULONG field_reset_mask);

/* Reset the entry points held in the NVRAM to client default values.
 * NOTE: this function should be moved out of the NVRAM module when a module to
 * handle entry points is created */
 void NvReset_TuningParamsToDefault(_in_ NVRAM_RESET_SETTINGS *NvReset_item_list);

 void NvReset_LNBConfigParamsToDefault(void);

/******************************************************************************
Function    : NvReset_EPGBufferSetings

Description : function to reset EPG buffer to client default value
******************************************************************************/
 void NvReset_EPGBufferSetings(void);

/******************************************************************************
Function    : NvReset_startupService

Description : function to reset startup  Service to client default value
******************************************************************************/
/* Resets the Scart settings in to NVRAM*/
 void NvReset_ScartSettings(void);

/******************************************************************************
Function    : NvReset_startupService

Description : function to reset startup  Service to client default value
******************************************************************************/
/* Initialize the non active LNB's settings with CORE */
 void NvReset_NonActiveConfigLNBExToNoneWithCore(void);

/******************************************************************************
Function    : NvReset_SATCRSettings

Description : function to reset specific SATCR to client default value
******************************************************************************/
void NvReset_SATCRSettings(_in_ USHORT item_loop);

/******************************************************************************
Function    : NvReset_SecondaryPinControl

Description : function to reset Secondary pin control to client default value
******************************************************************************/
 void NvReset_SecondaryPinControl(void);

/******************************************************************************
Function    : NvReset_ResetActiveUser

Description : function to reset Active user to client default value
******************************************************************************/
void NvReset_ResetActiveUser(void);

/******************************************************************************
Function    : NvReset_HDSettings

Description : function to reset HD setting to client default value
******************************************************************************/
 void NvReset_HDSettings(ULONG field_reset_mask);

/******************************************************************************
Function    : NvReset_MediaControl Media control  to client default value
******************************************************************************/
 void NvReset_MediaControl(void);

/******************************************************************************
Function    : NvReset_EPGServiceListInfo

Description : function to reset EPG service info  to client default value
******************************************************************************/
 void NvReset_EPGServiceListInfo(void);

/******************************************************************************
Function    : NvReset_StartupService

Description : function to reset startup  Service to client default value
******************************************************************************/
void NvReset_StartupService(void);

/******************************************************************************
Function    : NvReset_StartupServiceEx

Description : function to reset startup service ex to client default value
******************************************************************************/
void NvReset_StartupServiceEx(void);

#ifdef FEATURE_GLOBAL_SEARCH
/******************************************************************************
Function    : NvReset_StartupService

Description : function to reset global history to client default value
******************************************************************************/
void NvReset_GlobalSearchHistory(void);
#endif

/******************************************************************************
Function    : NvReset_SubscriptionExpirationInfo

Description : function to reset subscription expiration info to client default value
******************************************************************************/
void NvReset_SubscriptionExpirationInfo(void);

void NvReset_GirgitEMMSettings(void);


void NvReset_BoxInfo(void);
STATUS NvReset_UserMonitoring(void);

/**************************************************************************************
Function    : NvReset_AutoFavConfiguration

Description : function to reset auto favorite configuration info to client default value
***************************************************************************************/
void NvReset_AutoFavConfiguration(void);

/******************************************************************************
Function    : NvReset_WifiInformation

Description : function to reset wifi information to the default value
*****************************************************************************/
void NvReset_WifiInformation(void);

/******************************************************************************
Function    : NvReset_WifiInfo

Description : function to reset wifi information to the default value for given
                index.

Parameters  : IN - wifi_info_index :- wifi info index to be reset.
*****************************************************************************/
void NvReset_WifiInfo(_in_ USHORT wifi_info_index);

/******************************************************************************
Function    : NvReset_WifiAccessPointParams

Description : function to reset wifi Access point config params to the default value
*****************************************************************************/
void NvReset_WifiAccessPointParams(_in_ ULONG field_reset_mask);

/******************************************************************************
Function    : NvReset_PrepaidServiceExpirationInfo

Description : function to reset prepaid service expiration info to client default value
******************************************************************************/
void NvReset_PrepaidServiceExpirationInfo(void);

/**************************************************************************************
Function    : NvReset_UpnpDeviceSettings

Description : function to reset upnp device settings based on the field reset mask

Parameters  : IN - field_reset_mask :- It is used to check which field needs to be reset
***************************************************************************************/
void NvReset_UpnpDeviceSettings(_in_ ULONG field_reset_mask);

/**************************************************************************************
Function    : NvReset_BTAdapterDeviceSettings

Description : function to reset BT Adapter device settings based on the field reset mask

Parameters  : IN - field_reset_mask :- It is used to check which field needs to be reset
***************************************************************************************/
void NvReset_BTAdapterDeviceSettings(_in_ ULONG field_reset_mask);


/**************************************************************************************
Function    : NvReset_RecommendationSettings

Description : function to reset Recommendation settings based on the field reset mask

Parameters  : IN - field_reset_mask :- It is used to check which field needs to be reset
***************************************************************************************/
void NvReset_RecommendationSettings(_in_ ULONG field_reset_mask);

/**************************************************************************************
Function    : NvReset_EULASettings

Description : function to reset End User License Agreement settings
***************************************************************************************/
void NvReset_EULASettings(void);

/**************************************************************************************
Function    : NvReset_MOCASettings

Description : function to reset MOCA settings based on the field reset mask

Parameters  : IN - field_reset_mask :- It is used to check which field needs to be reset
***************************************************************************************/
void NvReset_MOCASettings(_in_ ULONG field_reset_mask);

/**************************************************************************************
Function    : NvReset_NUANCESettings

Description : function to reset NUANCE settings
***************************************************************************************/
void NvReset_NUANCESettings(_in_ ULONG field_reset_mask);
/****************************************************************************
Function    : NvReset_WishListItems

Description : function to reset wish list items to the default value
*****************************************************************************/
void NvReset_WishListItems(void);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/**************************************************************************************
Function    : NvReset_NVRAMCorruptionInfo

Description : function to reset NVRAM corruption info to default values
***************************************************************************************/
void NvReset_NVRAMCorruptionInfo(void);

/******************************************************************************
Function    : NvReset_FrontEndConfiguration

Description : function to reset Front end configuration information
******************************************************************************/
void NvReset_FrontEndConfiguration( void ) ;

/******************************************************************************
Function    : NvReset_NetworkConnectionPath

Description : function to reset Front end configuration information
******************************************************************************/
void NvReset_NetworkConnectionPath( void );

#endif

/******************************************************************************
Function    : NvReset_LNBConnectionConfig

Description : Function to reset the connection configuration of LNB with STB
******************************************************************************/
void NvReset_LNBConnectionConfig(void);

/******************************************************************************
Function    : NvReset_GeneralSettingsEx

Description : function to reset general settingse ex to client default value
******************************************************************************/
void NvReset_GeneralSettingsEx(ULONG field_reset_mask);

/******************************************************************************
Function    : NvReset_CUGEpgInfo

Description : function to reset CUG EPG information
******************************************************************************/
void NvReset_CUGEpgInfo(void);

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
/******************************************************************************
Function    : NvReset_QrcodeURLInformation

Description : function to reset qrcode URL information
******************************************************************************/
void NvReset_QrcodeURLInformation(void);
#endif

/******************************************************************************
Function    : NvReset_ServerURLInformation

Description : function to reset server URL informations to client default value
******************************************************************************/
void NvReset_ServerURLInformation(void);

/******************************************************************************
Function    : NvReset_CustomOSDSettings

Description : function to reset custom osd settings
******************************************************************************/
void NvReset_CustomOSDSettings(void);

/******************************************************************************
Function    : NvReset_AppMenuBlockConfig

Description : function to reset application menu block config to zero
******************************************************************************/
void NvReset_AppMenuBlockConfig(void);

#ifdef FEATURE_HDSUPPORT
/******************************************************************************
Function    : NvReset_ActiveVideoOutputPorts

Description : function to reset active video output ports
******************************************************************************/
void NvReset_ActiveVideoOutputPorts(void);
/******************************************************************************
Function    : NvReset_PbitDCVideoMode

Description : function to reset Pbit based Video Mode value
******************************************************************************/
void NvReset_PbitDCVideoMode(void);
#endif
/******************************************************************************
Function    : NvReset_CustomPlaybackControlSettings

Description : function to reset Playback Control settings
******************************************************************************/
void NvReset_CustomPlaybackControlSettings(ULONG field_reset_mask);

void NvReset_InitGlobal(void);

/******************************************************************************
*  Function Name : NvReset_ResetBlockedToDefault
*****************************************************************************/
/*!
*  @brief    This funtion is used to initialise BookedProgramData to default
*
*  @param    void
*
*  @return    void
******************************************************************************/
void NvReset_ResetBlockedToDefault(void);

/******************************************************************************
*  Function Name : NvReset_ResetFavouritesToDefault
*****************************************************************************/
/*!
*  @brief    This funtion is used to initialise Favourites to default
*
*  @param    ULONG field_reset_mask
*
*  @return    void
******************************************************************************/
void NvReset_ResetFavouritesToDefault(ULONG field_reset_mask);

/******************************************************************************
*  Function Name : NvReset_SetLNBConfigExWithCore
*****************************************************************************/
/*!
*  @brief        This funtion is used to set LNBConfigEx
*
*  @param[_in_]  USHORT ts_index
*  @param[_in_]  LNB_CONFIG *lnb
*  @param[_in_]  USHORT orbital_position
*  @param[_in_]  UBYTE west_east_flag
*  @param[_in_]  UBYTE diseqc_port_mapped
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -If the request is processed successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS NvReset_SetLNBConfigExWithCore(_in_ USHORT ts_index,
                                   _in_ LNB_CONFIG_EX *lnb, _in_ USHORT orbital_position,
                                   _in_ UBYTE west_east_flag, _in_ UBYTE diseqc_port_mapped, USHORT satcr_no);

/**************************************************************************************
Function    : NvReset_InitializeCardSlotPPVDataToDefault

Description : fuction to reset CardSlotPPVDataToDefault
***************************************************************************************/
XSTATUS NvReset_InitializeCardSlotPPVDataToDefault(NVRAM_CARD_SLOT_PPVDATA* card_slot_data);

/**************************************************************************************
Function    : NvReset_RemoteBookResetCmdIdToDefault

Description : Set all the elements of CMD ID array of NVRAM
***************************************************************************************/
void NvReset_RemoteBookResetCmdIdToDefault(void);

/**************************************************************************************
Function    : NvReset_GetResetItemList

Description : This function returns the reset item list
***************************************************************************************/
APPLICATION_NV_RESET_LIST* NvReset_GetResetItemList(void);

/**************************************************************************************
Function    : NvReset_AddItem

Description : This function used to add nv item list for Configuring application
**************************************************************************************/
STATUS NvReset_AddItem(E_NVRAM_ITEM_ID nv_item_id, ULONG filed_mask);

/**************************************************************************************
Function    : NvReset_SetPreferenceLanguage

Description : This function used to set preference language with core
**************************************************************************************/
STATUS NvReset_SetPreferenceLanguage(LANG_TYPE langType, LANG_PREF pref, ISO639* lang);

/******************************************************************************
*  Function Name : NvReset_ResetBookedEventFromPPVHistory
*****************************************************************************/
/*!
*  @brief         This funtion is used to clears the Booked Event of given Slot
*
*  @param[_in_] XPROGHANDLE program_handle
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -If the request is processed successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
XSTATUS NvReset_ResetBookedEventFromPPVHistory(_in_ XPROGHANDLE program_handle);

#ifdef FEATURE_HDSUPPORT
/******************************************************************************
*  Function Name : NvReset_HDSettings
*****************************************************************************/
/*!
*  @brief         This funtion is used to reset HD settings
*
*  @param[_in_] field_reset_mask mask value for HD settings
*
*  @return    Returns none
******************************************************************************/
void NvReset_HDSettings(ULONG field_reset_mask);


/******************************************************************************
*  Function Name : NvReset_EDIDConfig
*****************************************************************************/
/*!
*  @brief         This funtion is used to reset EDID settings
*
*  @return    Returns none
******************************************************************************/
void NvReset_EDIDConfig(void);

#endif

/******************************************************************************
Function    : NvReset_SystemSettings

param[_in_]   field_reset_mask mask value for System settings

Description : function to reset system settings
******************************************************************************/
void NvReset_SystemSettings(_in_ ULONG field_reset_mask);

#ifdef FEATURE_EPG_ADS
/******************************************************************************
Function    : NvReset_EpgAdsConfig

Description : function to reset Epg Ads Config
******************************************************************************/
void NvReset_EpgAdsConfig(void);

/******************************************************************************
Function    : NvReset_BootupAdConfig

Description : function to reset BootupAd Config
******************************************************************************/
void NvReset_BootupAdConfig(void);
#endif

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
/******************************************************************************
Function    : NvReset_AccountBalanceInfoEx

Description : function to reset account balance info.
******************************************************************************/
void NvReset_AccountBalanceInfoEx(void);
#endif /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/
/******************************************************************************
Function    : NvReset_AccountBalanceInfo

Description : function to reset account balance info.
******************************************************************************/
void NvReset_AccountBalanceInfo(void);
#endif /* FEATURE_ACCOUNT_BALANCE */

/******************************************************************************
Function    : NvReset_LowBalanceInfo

Description : function to reset low balance info.
******************************************************************************/
void NvReset_LowBalanceInfo(void);

#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
/******************************************************************************
Function    : NvReset_UnifiedContentIdentifier

Description : function to reset content identifier for group purchase history
******************************************************************************/
void NvReset_UnifiedContentIdentifier(void);
#endif

/******************************************************************************
Function    : NvReset_CustomServices

Description : Function to reset CustomService info
******************************************************************************/
void NvReset_CustomServices(void);

/******************************************************************************
Function    : NvReset_BoxPurchaseMode

Description : Function to reset Box purchase Mode
******************************************************************************/
void NvReset_BoxPurchaseMode(void);

/******************************************************************************
Function    : NvReset_SDOSDSafeArea

Description : function to reset SD OSD SafeArea
******************************************************************************/
void NvReset_SDOSDSafeArea(void);

#ifdef ENABLE_ADV_REMIND_SUPPORT
/******************************************************************************
Function    : NvReset_ReminderAttributes

Description : function to reset reminder attributes.
******************************************************************************/
void NvReset_ReminderAttributes(void);
#endif /* ENABLE_ADV_REMIND_SUPPORT */

#ifdef FEATURE_TIME_BASED_BLOCK
/******************************************************************************
Function    : NvReset_TimeBasedBlockConfig

Description : fuction to reset time based config
******************************************************************************/
void NvReset_TimeBasedBlockConfig();
#endif/*FEATURE_TIME_BASED_BLOCK*/

#ifdef FEATURE_SKIPPED_SERVICE
/******************************************************************************
Function    : NvReset_SkippedChannels

Description : This funtion is used to initialise skipped to default
******************************************************************************/
void NvReset_SkippedChannels(void);
#endif /* FEATURE_SKIPPED_SERVICE */

void NvReset_DynamicFontDownloadCfg(void);

/****************************************************************************
Function    : NvReset_WishListExItems

Description : function to reset wish list ext items to the default value
*****************************************************************************/
void NvReset_WishListExItems(void);

/****************************************************************************
Function    : NvReset_EpgPrefLangSettings

Description : function to reset EPG preferred language settings to the default value
*****************************************************************************/
void NvReset_EpgPrefLangSettings(void);
/****************************************************************************
Function    : NvReset_StartUpServiceRef

Description : function to reset default service triplet to default value
*****************************************************************************/
void NvReset_StartUpServiceRef(void);

/****************************************************************************
Function    : NvReset_StartUpServiceRefEnableStatus

Description : function to reset default service triplet usage info to default value
*****************************************************************************/
void NvReset_StartUpServiceRefEnableStatus(void);

/****************************************************************************
Function    : NvReset_PrimeTimeSettings

Description : function to reset default values of Prime Time Feature Settings.
*****************************************************************************/
void NvReset_PrimeTimeSettings(void);

/****************************************************************************
Function    : NvReset_PIPSettings

Description : function to reset default values of PIP Settings.
*****************************************************************************/
void NvReset_PIPSettings(void);

/****************************************************************************
Function    : NvReset_ParentalSettings

Description : function to reset default values of parental Settings.
*****************************************************************************/
void NvReset_ParentalSettings(void);

/****************************************************************************
Function    : NvReset_SatCRExtendedSettings

Description : function to reset default values of SATCR Extended Settings.
*****************************************************************************/
void NvReset_SatCRExtendedSettings(void);

/****************************************************************************
Function    : NvReset_AdultFilterSetting

Description : function to reset default values of Adult Filtering Settings.
*****************************************************************************/
void NvReset_AdultFilterSetting(void);

/****************************************************************************
Function    : NvReset_HouseholdInfo

Description : function to reset default values of DRM domain id.
*****************************************************************************/
void NvReset_HouseholdInfo(void);

/****************************************************************************
Function    : NvReset_ResetBlockedServiceCategoryToDefault

Description : function to reset default values of blocked service category Settings.
*****************************************************************************/
void NvReset_ResetBlockedServiceCategoryToDefault(void);

/****************************************************************************
Function    : NvReset_IpcSwImageInfoToDefault

Description : function to reset ipc software image info to default values.
*****************************************************************************/
void NvReset_IpcSwImageInfoToDefault(void);

/****************************************************************************
Function    : NvReset_LocalPVREnabledStatus

Description : function to reset local pvr enabled status info to default values.
*****************************************************************************/
void NvReset_LocalPVREnabledStatus(void);

/****************************************************************************
Function    : NvReset_DAIInfo

Description : function to reset Dynamic Ad Insertion info to default values.
*****************************************************************************/
void NvReset_DAIInfo(void);

/****************************************************************************
Function    : NvReset_OAuthInfo

Description : function to reset OAuth info to default values.
*****************************************************************************/
void NvReset_OAuthInfo(void);

/****************************************************************************
Function    : NvReset_RTNInfo

Description : function to reset RTN info to default values.
*****************************************************************************/
void NvReset_RTNInfo(void);

/****************************************************************************
Function    : NvReset_DCSSLNBInfo

Description : function to reset DCSS LNB info to default values.
*****************************************************************************/
void NvReset_DCSSLNBInfo(void);

/****************************************************************************
Function    : NvReset_OnScreenLangEnable

Description : function to reset On Screen lanaguage enable info to default values.
*****************************************************************************/
void NvReset_OnScreenLangEnable(void);

/****************************************************************************
Function    : NvReset_NoSignalDescData

Description : function to reset no signal QR code ASCII data to default values.
*****************************************************************************/
void NvReset_NoSignalDescData(void);

/****************************************************************************
Function    : NvReset_PeriodicRebootInfo

Description : function to reset Periodic Reboot info to default values.
*****************************************************************************/
void NvReset_PeriodicRebootInfo(void);

/****************************************************************************
Function    : NvReset_ChannelSegmentationInfo

Description : function to reset channel segmentation info to default values.
*****************************************************************************/
void NvReset_ChannelSegmentationInfo(void);

/****************************************************************************
Function    : NvReset_PAITTransponderListVersionInfo

Description : function to reset Transponder List version info to default
              values.
*****************************************************************************/
void NvReset_PAITTransponderListVersionInfo(void);

#endif /*_NV_RESET_H_*/

