/*******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file NvUtil.h
*   \brief  Util method  to deal with Nvram .
*
*   \module name STORAGE_UTIL
*   \author Kunal Kishor
*
*******************************************************************************/
#ifndef _NV_UTIL_H_
#define _NV_UTIL_H_

/* Enumerations */
typedef enum _NVRAM_ACTION
{
    NV_PUT,
    NV_GET,
    NV_CLEAR
} NVRAM_ACTION;

/*Macro to free the memory and mark as NULL*/
#define API_MEM_FREE(mem)\
    do \
{ \
    if (*mem != NULL) \
{ \
    APIFree(*mem);\
    *mem = NULL;\
    } \
    }while(0)

/*MAX NV ITEMS*/
#define MAX_NV_ITEM 256

#define SINGLE_ITEM_SIZE    (1)

#define BASE_INDEX (0)

#define IS_CHECKSUM_VALID(src, size) (GET_CHECKSUM((src)) == CheckSum((src), (size)))

#define MIN(a,b) (a)<(b)?(a):(b)

/***********************************************************************************
    The NVRAM_DU_CFG_REF_SZ macro will carry (NVRAM_SHORT*3) for all those project
    that are not using DU over IP.
    For all other projects, NVRAM_DU_CFG_REF_SZ will carry the length of the URI
    that is , (NVRAM_BYTE *(EPGE_NV_MAX_DU_URI_SIZE)).  In this case, an NVRAM
    MAPPER is a must to keep the data integrity.
***********************************************************************************/

#define NVRAM_SERVICE_REF_SZ                            (NVRAM_SHORT*3)
#define NVRAM_URI_REF_SZ                                (NVRAM_BYTE *(EPGE_NV_MAX_DU_URI_SIZE))

#if ( NVRAM_URI_REF_SZ > NVRAM_SERVICE_REF_SZ )
    #define NVRAM_DU_CFG_REF_SZ   (NVRAM_URI_REF_SZ)
#else
    #define NVRAM_DU_CFG_REF_SZ   (NVRAM_SERVICE_REF_SZ)
#endif

typedef enum _FILE_TYPE
{
    FILE_TYPE_TLV,
    FILE_TYPE_NON_TLV,
    FILE_TYPE_TLV_ROLLBACK
} FILE_TYPE;

#define MAX_BACKUP_FILE_NAME_SIZE         (15)

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
#define NVRAM_FFS_TLV_FILE_NAME                       ("NvRAMFFS2.bin")
#define NVRAM_FFS_TLV_ROLLBACK_FILE_NAME              ("NvRAMFFS1.bin")
#else
#define NVRAM_FFS_TLV_FILE_NAME                       ("NvRAMFFS1.bin")
#endif

#define NVRAM_FFS_NON_TLV_FILE_NAME                   ("NONTLVFFS1.bin")


/******************************************************************************
Function    :   NvUtil_IsMapperNeedsToRun

Description :   Compare the box version and client version and checks whether mapper needs to run
******************************************************************************/
STATUS NvUtil_IsMapperNeedsToRun(_in_ BOOLEAN is_header_corrupted,_in_ BOOLEAN is_data_size_invalid,_out_ NV_TLV_MAPPER_MASK *mapper_to_run );

/* Update the box version with client version */
void NvUtil_UpdateNVRAMVersion(void);

/******************************************************************************
Function    :   NvUtil_UpdateHeader

Description :   Update the NVRAM header with Checksum
******************************************************************************/
void NvUtil_UpdateHeader(_in_ UBYTE * new_nvram_area ,_in_out_ USHORT * new_nvram_offset ,_in_ TABLE_HEADER_T *nv_hdr );


STATUS NvUtil_GetPinControlNvIndex(PIN_CONTROL_TYPE pin_item_type, USHORT *nv_index);

/******************************************************************************
Function    : NvUtil_ConvertIPv6AddrToByteArray

Description : UTIL function to  Convert ULONG address (IPv6) to IP Address (byte array)
******************************************************************************/
void NvUtil_ConvertIPv6AddrToByteArray(_in_ const UBYTE* ubyte_array_address, _out_ UBYTE* byte_array);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
/******************************************************************************
Function    : NvUtil_BufferToVersion

Description : UTIL function to  Convert buffer to Version structure
******************************************************************************/
void NvUtil_BufferToVersion(BYTE *data, NVRAM_VERSION *version);

/******************************************************************************
Function    : NvUtil_VersionToBuffer

Description : UTIL function to  Convert Version Structure to buffer
******************************************************************************/
void NvUtil_VersionToBuffer(BYTE *data,const NVRAM_VERSION *version);
#endif

/******************************************************************************
Function    : CheckSum

Description : Function to  compute the CheckSum
******************************************************************************/
UBYTE CheckSum(_in_ const void *data, _in_ USHORT len);

/******************************************************************************
Function    : NvUtil_BufferToNVRAMHeaderInfo

Description : UTIL function to  Convert buffer to header structure
******************************************************************************/
void NvUtil_BufferToNVRAMHeaderInfo(BYTE *data, NVRAM_HEADER_INFO *nv_hdr);

/******************************************************************************
Function    : NvUtil_NVRAMHeaderInfoToBuffer

Description : UTIL function to nv header to buffer
******************************************************************************/
void NvUtil_NVRAMHeaderInfoToBuffer(BYTE *data, NVRAM_HEADER_INFO *nv_hdr);

/******************************************************************************
Function    : BufferToGeneralSettings

Description : UTIL function to  Convert buffer to general setting structure
******************************************************************************/
void NvUtil_BufferToGeneralSettings(BYTE *data, NVRAM_GENERAL_SETTINGS *general_settings);

/******************************************************************************
Function    : NvUtil_GeneralSettingsToBuffer

Description : UTIL function to  Convert general setting structure to buffer
******************************************************************************/
void NvUtil_GeneralSettingsToBuffer(BYTE *data,const NVRAM_GENERAL_SETTINGS *general_settings);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/******************************************************************************
Function    : NvUtil_FavoriteToBuffer

Description : UTIL function to  Convert favorite structure to buffer
******************************************************************************/
void NvUtil_FavoriteToBuffer(BYTE *data, const NVRAM_FAVORITE_CHANNEL *favorite_list,
    USHORT rec_size);

/******************************************************************************
Function    : NvUtil_BufferToFavorite

Description : UTIL function to  Convert buffer to favorite structure
******************************************************************************/
void NvUtil_BufferToFavorite(BYTE *data, NVRAM_FAVORITE_CHANNEL *favorite_list, USHORT rec_size);

/******************************************************************************
Function    : NvUtil_RecoverNvRamVersionCorruption

Description : UTIL function to  recover the version information structure
******************************************************************************/
STATUS NvUtil_RecoverNvRamVersionCorruption(void);

#else

/******************************************************************************
Function    : NvUtil_FavoriteToBufferList

Description : UTIL function to  Convert favorite structure to buffer
******************************************************************************/
void NvUtil_FavoriteToBufferList(BYTE *data, const NVRAM_FAVORITE_CHANNEL *favorite_list);

/******************************************************************************
Function    : NvUtil_BufferToFavoriteList

Description : UTIL function to  Convert buffer to favorite structure
******************************************************************************/
void NvUtil_BufferToFavoriteList(BYTE *data, NVRAM_FAVORITE_CHANNEL *favorite_list);
#endif

/*****************************************************************************
Function    : NvUtil_BufferToUser

Description : UTIL function to  Convert buffer to user structure
******************************************************************************/
void NvUtil_BufferToUser(BYTE *data, NVRAM_USER *user);

/******************************************************************************
Function    : UserToBuffer

Description : UTIL function to  Convert user structure to buffer
******************************************************************************/
void NvUtil_UserToBuffer(BYTE *data, const NVRAM_USER *user);

/******************************************************************************
Function    : NvUtil_BufferToNVRAMHeaderInfo

Description : UTIL function to  Convert structure to buffer
******************************************************************************/
void NvUtil_HeaderToBuffer(UBYTE *data , TABLE_HEADER_T *head);

/******************************************************************************
Function    : NvUtil_BufferToHeader

Description : UTIL function to  Convert  buffer to header structure
******************************************************************************/
STATUS NvUtil_BufferToHeader(UBYTE *data, TABLE_HEADER_T *nv_header);

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
/******************************************************************************
Function    : NvUtil_BufferToLegacyHeader

Description : UTIL function to  Convert  buffer to Legacy header structure
******************************************************************************/
STATUS NvUtil_BufferToLegacyHeader(UBYTE *data, TABLE_HEADER_T *nv_header);

#endif
/******************************************************************************
Function    : NvUtil_BufferToActiveUser

Description : UTIL function to  Convert buffer to active user structure
******************************************************************************/
void NvUtil_BufferToActiveUser(BYTE *data, NVRAM_ACTIVE_USER *active_user);

/******************************************************************************
Function    : NvUtil_ActiveUserToBuffer

Description : UTIL function to  Convert structure to buffer
******************************************************************************/
void NvUtil_ActiveUserToBuffer(BYTE *data, NVRAM_ACTIVE_USER *active_user);

/******************************************************************************
Function    : NvUtil_BufferToDolbyDigitalSettings

Description : UTIL function to  Convert buffer to dolby digital structure
******************************************************************************/
void NvUtil_BufferToDolbyDigitalSettings(BYTE *data, NVRAM_DOLBY_DIGITAL_SETTINGS *ddSettings);

/******************************************************************************
Function    : NvUtil_DolbyDigitalSettingsToBuffer

Description : UTIL function to  Convert dolby digital structure to buffer
******************************************************************************/
void NvUtil_DolbyDigitalSettingsToBuffer(BYTE *data, NVRAM_DOLBY_DIGITAL_SETTINGS *ddSettings);

/******************************************************************************
Function    : BufferToLastTunedChannel

Description : UTIL function to  Convert last tuned structure to buffer
******************************************************************************/
void NvUtil_BufferToLastTunedChannel(BYTE *data, NVRAM_LAST_TUNED_CHANNEL *lastTunedChannel);

/******************************************************************************
Function    : NvUtil_LastTunedChannelToBuffer


Description : UTIL function to  Convert buffer to last tuned structure
******************************************************************************/
void NvUtil_LastTunedChannelToBuffer(BYTE *data, NVRAM_LAST_TUNED_CHANNEL *lastTunedChannel);

/******************************************************************************
Function    : NvUtil_BufferToXtvSettings

Description : UTIL function to  Convert buffer to xtv setting structure
******************************************************************************/
void NvUtil_BufferToXtvSettings(BYTE *data, NVRAM_XTV_GENERAL_SETTINGS *xtv_settings);

/******************************************************************************
Function    : NvUtil_XtvSettingsToBuffer

Description : UTIL function to  Convert xtv setting structure to buffer
******************************************************************************/
void NvUtil_XtvSettingsToBuffer(BYTE *data, const NVRAM_XTV_GENERAL_SETTINGS *xtv_settings);

/******************************************************************************
Function    : EpgBufferToBuffer

Description : UTIL function to  Convert EpgBuffer structure to buffer
******************************************************************************/
void NvUtil_EpgBufferToBuffer(BYTE *data, const NVRAM_EPG_BUFFER *epg_buffer);

/******************************************************************************
Function    : BufferToEpgBuffer

Description : UTIL function to  Convert buffer to EpgBuffer structure
******************************************************************************/
void NvUtil_BufferToEpgBuffer(BYTE *data, NVRAM_EPG_BUFFER *epg_buffer);

/******************************************************************************
Function    : NvUtil_CurrencyFormatToBuffer

Description : UTIL function to  Convert currency format structure to buffer
******************************************************************************/
void NvUtil_CurrencyFormatToBuffer(BYTE *data, const NVRAM_CURRENCY_FORMAT *currency_format);

/******************************************************************************
Function    : NvUtil_BufferToCurrencyFormat

Description : UTIL function to  Convert buffer to currency format  structure
******************************************************************************/
void NvUtil_BufferToCurrencyFormat(BYTE *data, NVRAM_CURRENCY_FORMAT *currency_format);

/******************************************************************************
Function    : NvUtil_BlockedToBuffer

Description : UTIL function to  Convert blocked structure to buffer
******************************************************************************/
void NvUtil_BlockedToBuffer(BYTE *data, const NVRAM_BLOCKED_CHANNEL *blocked ,
    USHORT rec_size);

/******************************************************************************
Function    : NvUtil_BufferToBlocked

Description : UTIL fuction to  Convert buffer to blocked structure
******************************************************************************/
void NvUtil_BufferToBlocked(BYTE *data, NVRAM_BLOCKED_CHANNEL *blocked,
    USHORT rec_size);

/******************************************************************************
Function    : NvUtil_StorageDeviceControlToBuffer

Description : UTIL function to  Convert Storage device Control structure to buffer
******************************************************************************/
void NvUtil_StorageDeviceControlToBuffer(BYTE *data,
    const NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control);

/******************************************************************************
Function    : NvUtil_BufferToStorageDeviceControl

Description : UTIL function to  Convert buffer to Storage device Control  structure
******************************************************************************/
void NvUtil_BufferToStorageDeviceControl(BYTE *data,
    NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/******************************************************************************
Function    : NvUtil_StorageDeviceInfoToBuffer

Description : UTIL function to  Convert storage device Info structure to buffer
******************************************************************************/
void NvUtil_StorageDeviceInfoToBuffer(BYTE *data,
    const NVRAM_STORAGE_DEVICE *nv_storage_device , USHORT rec_size);

/******************************************************************************
Function    : NvUtil_BufferToStorageDeviceinfo

Description : UTIL function to  Convert buffer to storage device Info  structure
******************************************************************************/
void NvUtil_BufferToStorageDeviceinfo(BYTE *data,
    NVRAM_STORAGE_DEVICE *nv_storage_device , USHORT rec_size);

#else

/******************************************************************************
Function    : NvUtil_StorageDeviceInfoToBuffer

Description : UTIL function to  Convert storage device Info structure to buffer
******************************************************************************/
void NvUtil_StorageDeviceInfoToBuffer(BYTE *data,
    const NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list);

/******************************************************************************
Function    : NvUtil_BufferToStorageDeviceinfo

Description : UTIL function to  Convert buffer to storage device Info  structure
******************************************************************************/
void NvUtil_BufferToStorageDeviceinfo(BYTE *data,
    NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list);
#endif

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

/******************************************************************************
Function    : NvUtil_BissConfigToBuffer

Description : UTIL function to  Convert biss structure to buffer
******************************************************************************/
void NvUtil_BissConfigToBuffer(BYTE *data, NVRAM_BISS_CONFIG *nvram_biss_config ,
    USHORT rec_size);

/******************************************************************************
Function    : BufferToBissConfig

Description : UTIL function to  Convert buffer to biss structure
******************************************************************************/
void NvUtil_BufferToBissConfig(BYTE *data, NVRAM_BISS_CONFIG *nvram_biss_config ,
    USHORT rec_size);

#else

/******************************************************************************
Function    : NvUtil_BissConfigToBuffer

Description :   UTIL fuction to  Convert biss structure to buffer
******************************************************************************/
void NvUtil_BissConfigToBuffer(BYTE *data, NVRAM_BISS_CONFIG *biss_config);

/******************************************************************************
Function    : BufferToBissConfig

Description :   UTIL fuction to  Convert buffer to biss structure
******************************************************************************/
void NvUtil_BufferToBissConfig(BYTE *data, NVRAM_BISS_CONFIG *biss_config);

#endif

/******************************************************************************
Function    : NvUtil_GirgitEMMToBuffer

Description : UTIL function to  Convert girgit EMM structure to buffer
******************************************************************************/
void NvUtil_GirgitEMMToBuffer(BYTE *data, NVRAM_GIRGIT_EMM * du_cfg);

/******************************************************************************
Function    : BufferToGirgitEMM

Description : UTIL function to  Convert buffer to girgit EMM structure
******************************************************************************/
void NvUtil_BufferToGirgitEMM(BYTE *data, NVRAM_GIRGIT_EMM *du_cfg);

/******************************************************************************
Function    : NvUtil_DUCfgToBuffer

Description : UTIL function to  Convert Du cfg  structure to buffer
******************************************************************************/
void NvUtil_DUCfgToBuffer(BYTE *data, NVRAM_DU_CFG *du_cfg);

/******************************************************************************
Function    : NvUtil_BufferToDUCfg

Description : UTIL function to  Convert buffer to Du cfg structure
******************************************************************************/
void NvUtil_BufferToDUCfg(BYTE *data, NVRAM_DU_CFG *du_cfg);

/******************************************************************************
Function    : NvUtil_DUDiagnosticsToBuffer

Description : UTIL function to  Convert Du diagnostic structure to buffer
******************************************************************************/
void NvUtil_DUDiagnosticsToBuffer(BYTE *data, NVRAM_DU_DIAGNOSTICS *du_diag);

/******************************************************************************
Function    : NvUtil_BufferToDUDiagnostics

Description : UTIL function to  Convert   buffer to Du diagnostic structure
******************************************************************************/
void NvUtil_BufferToDUDiagnostics(BYTE *data, NVRAM_DU_DIAGNOSTICS *du_diag);

#ifdef FEATURE_CALLER_ID_SUPPORT
/******************************************************************************
Function    : NvUtil_CallerIDSettingsToBuffer

Description : UTIL function to Convert Caller ID Setting to Buffer
******************************************************************************/
void NvUtil_CallerIDSettingsToBuffer(BYTE *data, NVRAM_CALLER_ID_SETTINGS *nv_caller_id_settings);

/******************************************************************************
Function    : NvUtil_BufferToDUDiagnostics

Description : UTIL function to  Convert Buffer to Caller ID Settings structure
******************************************************************************/
void NvUtil_BufferToCallerIDSettings(BYTE *data, NVRAM_CALLER_ID_SETTINGS *nv_caller_id_settings);
#endif

void NvUtil_CardPPVDataToBuffer(BYTE *data, NVRAM_CARD_SLOT_PPVDATA *nv_card_slot_ppvdata);
/******************************************************************************
Function    : NvUtil_BufferToCardPPVData

Description : UTIL function to  Convert buffer to header structure
******************************************************************************/
void NvUtil_BufferToCardPPVData(BYTE *data, NVRAM_CARD_SLOT_PPVDATA *nv_card_slot_ppvdata);

/******************************************************************************
Function    : NvUtil_HomeTSRefToBuffer

Description : UTIL function to  Convert home ts  structure to buffer
******************************************************************************/
void NvUtil_HomeTSRefToBuffer(BYTE *data, NVRAM_HOME_TS_REF *ts_ref);

/******************************************************************************
Function    : NvUtil_BufferToHomeTSRef

Description : UTIL function to  Convert buffer to home ts  structure
******************************************************************************/
void NvUtil_BufferToHomeTSRef(BYTE *data, NVRAM_HOME_TS_REF *ts_ref);

/******************************************************************************
Function    : NvUtil_BufferToPinControl

Description : UTIL function to  Convert buffer to pin control structure
******************************************************************************/
void NvUtil_BufferToPinControl(BYTE *data, NVRAM_PIN_CONTROL *parental_config);

/******************************************************************************
Function    : NvUtil_PinControlToBuffer

Description : UTIL function to  Convert pin control structure to buffer
******************************************************************************/
void NvUtil_PinControlToBuffer(BYTE *data, NVRAM_PIN_CONTROL *parental_config);

/******************************************************************************
Function    : NvUtil_BufferToSecondaryPinControl

Description : UTIL function to  Convert buffer to secondary pin control structure
******************************************************************************/
void NvUtil_BufferToSecondaryPinControl(BYTE *data,
    NVRAM_SECONDARY_PIN_CONTROL *nv_sec_pin_control);

/******************************************************************************
Function    : NvUtil_SecondaryPinControlToBuffer

Description : UTIL function to Convert secondary pin control structure to buffer
******************************************************************************/
void NvUtil_SecondaryPinControlToBuffer(BYTE *data,
    NVRAM_SECONDARY_PIN_CONTROL *nv_sec_pin_control);

#ifdef FEATURE_IP_SUPPORT
/******************************************************************************
Function    : NvUtil_OCTserverInfoToBuffer

Description : UTIL function to  Convert buffer to header structure
******************************************************************************/
void NvUtil_OCTserverInfoToBuffer(BYTE *data, NVRAM_OCT_SERVER_INFO *serverInfo);

/******************************************************************************
Function    : NvUtil_BufferToOCTserverInfo

Description : UTIL function to  Convert buffer to oct server info  structure
******************************************************************************/
void NvUtil_BufferToOCTserverInfo(BYTE *data, NVRAM_OCT_SERVER_INFO *serverInfo);
#endif /* FEATURE_IP_SUPPORT */


/******************************************************************************
Function    : NvUtil_BufferToThemeInfo

Description : UTIL function to  Convert buffer to theme info  structure
******************************************************************************/
void NvUtil_BufferToThemeInfo(BYTE *data, NVRAM_THEME_INFO *nv_theme_info);

/******************************************************************************
Function    : NvUtil_ThemeInfoToBuffer

Description : UTIL function to  Convert theme info structure to buffer
******************************************************************************/
void NvUtil_ThemeInfoToBuffer(BYTE *data, const NVRAM_THEME_INFO *nv_theme_info);

/******************************************************************************
Function    : NvUtil_BufferToNVRAMHeaderInfo

Description : UTIL function to  Convert buffer to screen saver setting structure
******************************************************************************/
void NvUtil_BufferToScreenSaverSettings(BYTE *data, NVRAM_SCREENSAVER_SETTINGS *nv_scr_saver_settings);

/******************************************************************************
Function    : NvUtil_BufferToNVRAMHeaderInfo

Description : UTIL function to  Convert screen saver setting structure to buffer
******************************************************************************/
void NvUtil_ScreenSaverSettingsToBuffer(BYTE *data, NVRAM_SCREENSAVER_SETTINGS *nv_scr_saver_settings);

/******************************************************************************
Function    : NvUtil_BufferToFrontEndType

Description : UTIL fuction to  Convert buffer to front end type structure
******************************************************************************/
void NvUtil_BufferToFrontEndType(BYTE *data, NVRAM_FRONT_END_TYPE *nv_front_end_type);

/******************************************************************************
Function    : NvUtil_FrontEndTypeToBuffer

Description : UTIL fuction to  Convert front end type structure to buffer
******************************************************************************/
void NvUtil_FrontEndTypeToBuffer(BYTE *data, const NVRAM_FRONT_END_TYPE *nv_front_end_type);

/******************************************************************************
Function    : NvUtil_BufferToInstalledMode

Description : UTIL fuction to  Convert buffer to Installation mode structure
******************************************************************************/
void NvUtil_BufferToInstalledMode( BYTE *data, NVRAM_INSTALLATION_MODE *installed_mode);

/******************************************************************************
Function    : NvUtil_InstalledModeToBuffer

Description : UTIL fuction to  Convert Installation mode structure to buffer
******************************************************************************/
void NvUtil_InstalledModeToBuffer( BYTE *data, NVRAM_INSTALLATION_MODE *installed_mode);


#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/******************************************************************************
Function    : NvUtil_BufferToFrontEndConfiguration

Description : UTIL fuction to  Convert buffer to front end type structure
*******************************************************************************/
void NvUtil_BufferToFrontEndConfiguration(BYTE *data, NVRAM_FRONTEND_CONFIGURATION *nv_frontend_config);

/******************************************************************************
Function    : NvUtil_FrontEndConfigurationToBuffer

Description : UTIL fuction to  Convert front end type structure to buffer
******************************************************************************/
void NvUtil_FrontEndConfigurationToBuffer(BYTE *data, const NVRAM_FRONTEND_CONFIGURATION *nv_frontend_config);

/******************************************************************************
Function    : NvUtil_BufferToNetworkConnectionPath

Description : UTIL fuction to  Convert buffer to network connection type structure
*******************************************************************************/
void NvUtil_BufferToNetworkConnectionPath( BYTE *data, NVRAM_NETWORK_CONNECTION_PATH *nv_path_config);

/******************************************************************************
Function    : NvUtil_NetworkConnectionPathToBuffer

Description : UTIL fuction to  Convert network connection type structure to buffer
******************************************************************************/
void NvUtil_NetworkConnectionPathToBuffer( BYTE *data, const NVRAM_NETWORK_CONNECTION_PATH *nv_path_config);
#endif

/******************************************************************************
Function    : NvUtil_BufferToPassphrase

Description : UTIL fuction to  Convert buffer to Passphrase structure
******************************************************************************/
void NvUtil_BufferToPassphrase(BYTE *data, NVRAM_PASSPHRASE *passphrase);

/******************************************************************************
Function    : NvUtil_PassphraseToBuffer

Description : UTIL fuction to  Convert Passphrase structure to buffer
******************************************************************************/
void NvUtil_PassphraseToBuffer(BYTE *data, NVRAM_PASSPHRASE *passphrase);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/******************************************************************************
Function    : NvUtil_AutoFavSuppressServiceToBuffer

Description : UTIL fuction to  Convert Auto Fav SuppressService structure to buffer
******************************************************************************/
void NvUtil_AutoFavSuppressServiceToBuffer(BYTE *data,
    const NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc, USHORT rec_size);

/******************************************************************************
Function    : NvUtil_BufferToNVRAMHeaderInfo

Description : UTIL fuction to  Convert buffer to Auto Fav SuppressService structure
******************************************************************************/
void NvUtil_BufferToAutoFavSuppressService(BYTE *data,
    NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc , USHORT rec_size);
#else
/******************************************************************************
Function    : NvUtil_AutoFavSuppressServiceToBuffer

Description : UTIL fuction to  Convert Auto Fav SuppressService structure to buffer
******************************************************************************/
void NvUtil_AutoFavSuppressServiceToBuffer(BYTE *data,
    const NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list, USHORT rec_size);

/******************************************************************************
Function    : NvUtil_BufferToNVRAMHeaderInfo

Description : UTIL fuction to  Convert buffer to Auto Fav SuppressService structure
******************************************************************************/
void NvUtil_BufferToAutoFavSuppressService(BYTE *data,
    NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list , USHORT rec_size);
#endif

/******************************************************************************
Function    : NvUtil_BufferToAutoFavGenreSuppressionList

Description : UTIL fuction to  Convert buffer to AutoFavGenre structure
******************************************************************************/
void NvUtil_BufferToAutoFavGenreSuppressionList(_in_ BYTE *data,
        _out_ NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list);

/******************************************************************************
Function    : NvUtil_AutoFavGenreSuppressionListToBuffer

Description : UTIL fuction to  Convert AutoFavGenre structure to buffer
******************************************************************************/
void NvUtil_AutoFavGenreSuppressionListToBuffer(_out_ BYTE *data,
    _in_ const NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list);

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
/******************************************************************************
Function    : NvUtil_BufferToReturnPathConfiguration

Description : UTIL fuction to Initialise the ReturnPath Configuration on  box
                restart
******************************************************************************/
STATUS NvUtil_InitReturnPathConfiguration(void);

/******************************************************************************
Function    : NvUtil_BufferToReturnPathConfiguration

Description : UTIL fuction to  Convert buffer to Return Path structure
******************************************************************************/
void NvUtil_BufferToReturnPathConfiguration(BYTE *data, NVRAM_RETURNPATH_CONFIG *nv_rpath_config);

/******************************************************************************
Function    : NvUtil_ReturnPathConfigurationToBuffer


Description : UTIL fuction to  Convert Return Path structure to buffer
******************************************************************************/
void NvUtil_ReturnPathConfigurationToBuffer(BYTE *data, NVRAM_RETURNPATH_CONFIG *nvrpath_config);
#endif

#ifdef FEATURE_PASSIVE_STANDBY
/******************************************************************************
Function    : NvUtil_BufferToNVRAMHeaderInfo

Description : UTIL fuction to  Convert buffer to Passive Standby Settingsstructure structure
******************************************************************************/
void NvUtil_BufferToPassiveStandbySettings(_in_ BYTE * data, _out_ NVRAM_PSB_SETTINGS * psb_settings);

/******************************************************************************
Function    : NvUtil_BufferToNVRAMHeaderInfo

Description : UTIL fuction to  Convert Passive Standby Settingsstructure to buffer
******************************************************************************/
void NvUtil_PassiveStandbySettingsToBuffer(_out_ BYTE * data, _in_ NVRAM_PSB_SETTINGS * psb_settings);
#endif

/******************************************************************************
Function    : NvUtil_BufferToRegionInfo

Description : UTIL fuction to  Convert buffer to RegionInfo structure
******************************************************************************/
 void NvUtil_BufferToRegionInfo(BYTE *data, NVRAM_REGION_INFO *region_info);

/******************************************************************************
Function    : NvUtil_RegionInfoToBuffer

Description : UTIL fuction to  Convert RegionInfo structure to buffer
******************************************************************************/
 void NvUtil_RegionInfoToBuffer(BYTE *data, NVRAM_REGION_INFO *region_info);

void NvUtil_UserProfileSettingToBuffer(BYTE *data, NVRAM_USER_PROFILE *user_profile);
void NvUtil_BufferToUserProfileSetting(BYTE *data, NVRAM_USER_PROFILE *user_profile);

/******************************************************************************
Function    : NvUtil_FrontEndTypeToBuffer

Description : UTIL fuction to  Convert Front End type  structure to buffer
******************************************************************************/
void NvUtil_FrontEndTypeToBuffer(BYTE *data, const NVRAM_FRONT_END_TYPE *nv_front_end_type);

/******************************************************************************
Function    : NvUtil_BufferToFrontEndType

Description : UTIL fuction to  Convert buffer to Front End type  structure
******************************************************************************/

void NvUtil_BufferToFrontEndType(BYTE *data, NVRAM_FRONT_END_TYPE *nv_front_end_type);

STATUS NvUtil_AllocateAndReadNVRAM(UBYTE **data,_in_ USHORT offset ,_in_ USHORT size);

void NvUtil_GetVarSizeAndVarElementSize(TABLE_HEADER_T *head , USHORT *var_size,
    USHORT *var_array_len);

/******************************************************************************
Function    : NvUtil_BufferToNVRAMHeaderInfo

Description : UTIL fuction to  Convert buffer to header structure
******************************************************************************/
void NvUtil_BufferToSATCRConfig(BYTE *data, NVRAM_SATCR_CONFIG *serv_info);

/******************************************************************************
Function    : NvUtil_SATCRConfigToBuffer

Description : UTIL fuction to  Convert SatCr structure to buffer
******************************************************************************/
void NvUtil_SATCRConfigToBuffer(BYTE *data, NVRAM_SATCR_CONFIG *serv_info);

/******************************************************************************
Function    : NvUtil_BufferToScartSettings

Description : UTIL fuction to  Convert buffer to scart setting structure
******************************************************************************/

void NvUtil_BufferToScartSettings(BYTE *data, NVRAM_SCART_SETTINGS *scartSettings);
/******************************************************************************
Function    : NvUtil_ScartSettingsToBuffer

Description : UTIL fuction to  Convert scart setting structure to buffer
******************************************************************************/
void NvUtil_ScartSettingsToBuffer(BYTE *data, NVRAM_SCART_SETTINGS *scartSettings);

/******************************************************************************
Function    : NvUtil_BufferToEntryPoint

Description : UTIL fuction to  Convert buffer to Enry point  structure
******************************************************************************/
void NvUtil_BufferToEntryPoint(BYTE *data, NVRAM_ENTRY_POINT *entry);

/******************************************************************************
Function    : NvUtil_EntryPointToBuffer

Description : UTIL fuction to  Convert Enry point structure to buffer
******************************************************************************/
void NvUtil_EntryPointToBuffer(BYTE *data, const NVRAM_ENTRY_POINT *entry);

/******************************************************************************
Function    : NvUtil_BufferToNVRAMHeaderInfo

Description : UTIL fuction to  Convert buffer to LNB config structure
******************************************************************************/
void NvUtil_BufferToLNBConfig(BYTE *data, NVRAM_LNB_CONFIG *serv_info);

/******************************************************************************
Function    : NvUtil_LNBConfigToBuffer


Description : UTIL fuction to  Convert LNB config structure to buffer
******************************************************************************/
void NvUtil_LNBConfigToBuffer(BYTE *data, NVRAM_LNB_CONFIG *serv_info);

/******************************************************************************
Function    : NvUtil_BufferToNetworkConfig

Description : UTIL fuction to  Convert buffer to network config structure
******************************************************************************/
void NvUtil_BufferToNetworkConfig(BYTE *data, NVRAM_NETWORK_CONFIG *serv_info);

/******************************************************************************
Function    : BufferToNVRAMHeaderInfo

Description : UTIL fuction to  Convert network config structure to buffer
******************************************************************************/
void NvUtil_NetworkConfigToBuffer(BYTE *data, NVRAM_NETWORK_CONFIG *serv_info);

/******************************************************************************
Function    : NvUtil_BufferToNVRAMHeaderInfo


Description : UTIL fuction to  Convert buffer to network Info structure
******************************************************************************/

void NvUtil_BufferToNetworkInfo(BYTE *data, NVRAM_NETWORK_INFO *serv_info);

/******************************************************************************
Function    : NvUtil_NetworkInfoToBuffer


Description : UTIL fuction to Convert other network Info to buffer
******************************************************************************/
void NvUtil_NetworkInfoToBuffer(BYTE *data, NVRAM_NETWORK_INFO *serv_info);

/******************************************************************************
Function    : NvUtil_BufferToOtherNetworkServiceInfo


Description : UTIL fuction to  Convert buffer to other network structure
******************************************************************************/
void NvUtil_BufferToOtherNetworkServiceInfo(_in_ BYTE* data,
      _out_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info, _in_ USHORT no_of_rec);

/******************************************************************************
Function    : OtherNetworkServiceInfoToBuffer


Description : UTIL fuction to Convert other network structure to buffer
******************************************************************************/
void NvUtil_OtherNetworkServiceInfoToBuffer( _out_ BYTE *data ,
    _in_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info, _in_ USHORT no_of_rec);

/******************************************************************************
Function    : NvUtil_BufferToHDSettings

Description : UTIL fuction to  Convert buffer to hd setting  structure
******************************************************************************/
void NvUtil_BufferToHDSettings(BYTE *data, NVRAM_HD_SETTINGS *nvram_hd_settings);

/******************************************************************************
Function    : NvUtil_HDSettingsToBuffer

Description : UTIL fuction to  Convert Hd setting structure to buffer
******************************************************************************/
void NvUtil_HDSettingsToBuffer(BYTE *data, NVRAM_HD_SETTINGS *nvram_hd_settings);

/******************************************************************************
Function    : NvUtil_BufferToAudioControl

Description : UTIL fuction to  Convert buffer to audio control structure
******************************************************************************/
void NvUtil_BufferToAudioControl(BYTE *data, NVRAM_AUDIO_CONTROL * nvram_audio_control);

/******************************************************************************
Function    : NvUtil_AudioControlToBuffer

Description : UTIL fuction to  Convert audio control structure to buffer
******************************************************************************/
void NvUtil_AudioControlToBuffer(BYTE *data, NVRAM_AUDIO_CONTROL * nvram_audio_control);

/******************************************************************************
Function    : NvUtil_BufferToIPConfigControl

Description : UTIL fuction to  Convert buffer to IPConfigControl structure
******************************************************************************/
void NvUtil_BufferToIPConfigControl(BYTE *data, NVRAM_IPCONFIG_CONTROL *nvram_ip_config);

/******************************************************************************
Function    : NvUtil_IPConfigControlToBuffer

Description : UTIL fuction to  Convert IPConfigControl structure to buffer
******************************************************************************/
void NvUtil_IPConfigControlToBuffer(BYTE *data, NVRAM_IPCONFIG_CONTROL *nvram_ip_config);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/******************************************************************************
Function    : BufferToRemoteBookConfig

Description : UTIL fuction to  Convert buffer to remote booking  structure
******************************************************************************/
void NvUtil_BufferToRemoteBookConfig(BYTE *data, NVRAM_REMOTE_BOOK_CONFIG *nvram_remote_config,
      USHORT rec_size);

/******************************************************************************
Function    : NvUtil_RemoteBookConfigToBuffer

Description : UTIL fuction to Convert remote booking structure to buffer
******************************************************************************/
void NvUtil_RemoteBookConfigToBuffer(BYTE *data, NVRAM_REMOTE_BOOK_CONFIG *nvram_remote_config,
     USHORT rec_size);
#else
/******************************************************************************
Function    : BufferToRemoteBookConfig

Description : UTIL fuction to  Convert buffer to remote booking  structure
******************************************************************************/
void NvUtil_BufferToRemoteBookConfig(BYTE *data, NVRAM_REMOTE_BOOK_CONFIG *remote_config);


/******************************************************************************
Function    : NvUtil_RemoteBookConfigToBuffer

Description : UTIL fuction to Convert remote booking structure to buffer
******************************************************************************/
void NvUtil_RemoteBookConfigToBuffer(BYTE *data, NVRAM_REMOTE_BOOK_CONFIG *remote_config);
#endif

/******************************************************************************
Function    : NvUtil_BufferToMediaControl

Description : UTIL fuction to  Convert buffer to media contol structure
******************************************************************************/
void NvUtil_BufferToMediaControl(BYTE *data, NVRAM_MEDIA_CONTROL *media_control);

/******************************************************************************
Function    : NvUtil_MediaControlToBuffer

Description : UTIL fuction to  Convert media contol structure to buffer
******************************************************************************/
void NvUtil_MediaControlToBuffer(BYTE *data, const NVRAM_MEDIA_CONTROL *media_control);

/******************************************************************************
Function    : NvUtil_BufferToEPGServiceListInfo

Description : UTIL fuction to  Convert buffer to  EPGServiceListInfo  structure
******************************************************************************/
void NvUtil_BufferToEPGServiceListInfo(BYTE *data, NVRAM_EPG_SERVICE_LIST_INFO *list_info);

/******************************************************************************
Function    : NvUtil_EPGServiceListInfoToBuffer

Description : UTIL fuction to  Convert   EPGServiceListInf0 structure to buffer
******************************************************************************/
void NvUtil_EPGServiceListInfoToBuffer(BYTE *data, NVRAM_EPG_SERVICE_LIST_INFO *list_info);

#ifdef FEATURE_AUTO_STANDBY
/******************************************************************************
Function    : NvUtil_AutoStandbySettingsToBuffer

Description : UTIL fuction to  Convert buffer to auto satndby  structure
******************************************************************************/
void NvUtil_BufferToAutoStandbySettings(BYTE * data,
    NVRAM_AUTO_STANDBY_SETTINGS* nvram_auto_standby_settings);

/******************************************************************************
Function    : NvUtil_AutoStandbySettingsToBuffer

Description : UTIL fuction to  Convert auto satndby structure to buffer
******************************************************************************/
void NvUtil_AutoStandbySettingsToBuffer(BYTE * data,
    NVRAM_AUTO_STANDBY_SETTINGS* nvram_auto_standby_settings);
#endif /* FEATURE_AUTO_STANDBY */

/******************************************************************************
Function    : NvUtil_BufferToBookedProgramHistory

Description : UTIL fuction to  Convert buffer to booked program history structure
******************************************************************************/
void NvUtil_BufferToBookedProgramHistory(BYTE *data, NVRAM_BOOKED_PROGRAM_HISTORY *booked);

/******************************************************************************
Function    : NvUtil_BookedProgramHistoryToBuffer

Description : UTIL fuction to  Convert booked program history structure to buffer
******************************************************************************/
void NvUtil_BookedProgramHistoryToBuffer(BYTE *data, const NVRAM_BOOKED_PROGRAM_HISTORY *booked);

/******************************************************************************
Function    : NvUtil_BufferToBookedProgram

Description : UTIL fuction to  Convert buffer to  booked program structure
******************************************************************************/

void NvUtil_BufferToBookedProgram(BYTE *data, NVRAM_BOOKED_PROGRAM *booked);
/******************************************************************************
Function    : NvUtil_BookedProgramToBuffer

Description : UTIL fuction to  Convert booked program structure to buffer
******************************************************************************/
void NvUtil_BookedProgramToBuffer(BYTE *data,const NVRAM_BOOKED_PROGRAM *booked);

/******************************************************************************
Function    : NvUtil_BufferToUserMonitoring

Description : UTIL fuction to  Convert buffer to user monitering structure
******************************************************************************/
void NvUtil_BufferToUserMonitoring(BYTE *data, NVRAM_USER_MONITORING_DATA* user_monitoring);

/******************************************************************************
Function    : NvUtil_UserMonitoringToBuffer


Description : UTIL fuction to  Convert user monitering  structure to buffer
******************************************************************************/
void NvUtil_UserMonitoringToBuffer(BYTE *data, NVRAM_USER_MONITORING_DATA* user_monitoring);

/******************************************************************************
Function    : NvUtil_BufferToPPCConfigParams

Description : UTIL fuction to  Convert buffer to PPC configeration  structure
******************************************************************************/
void NvUtil_BufferToPPCConfigParams(BYTE *data, NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params);

/******************************************************************************
Function    : NvUtil_PPCConfigParamsToBuffer

Description : UTIL fuction to  Convert PPC configeration structure to buffer
******************************************************************************/
void NvUtil_PPCConfigParamsToBuffer(BYTE *data, NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params);

/******************************************************************************
Function    : NvUtil_BufferToStartupService

Description : UTIL fuction to  Convert buffer to startup  structure
******************************************************************************/
void NvUtil_BufferToStartupService(_in_ BYTE *data, _out_ NVRAM_STARTUP_SERVICE *starup_service);

/******************************************************************************
Function    : NvUtil_PPCConfigParamsToBuffer

Description : UTIL fuction to  Convert startup structure to buffer
******************************************************************************/

void NvUtil_StartupServiceToBuffer(_in_ NVRAM_STARTUP_SERVICE *starup_service, _out_ BYTE *data);

/******************************************************************************
Function    : NvUtil_BufferToStartupServiceEx

Description : UTIL fuction to Convert buffer to startup ex structure
******************************************************************************/
void NvUtil_BufferToStartupServiceEx(_in_ BYTE *data, _out_ NVRAM_STARTUP_SERVICE_EX *startup_service_ex);

/******************************************************************************
Function    : NvUtil_StartupServiceExToBuffer

Description : UTIL fuction to  Convert startup ex structure to buffer
******************************************************************************/

void NvUtil_StartupServiceExToBuffer(_in_ NVRAM_STARTUP_SERVICE_EX *startup_service_ex, _out_ BYTE *data);

#ifdef FEATURE_GLOBAL_SEARCH
/******************************************************************************
Function    : NvUtil_BufferToGlobalSearchHistory

Description : UTIL fuction to  Convert buffer to global search  structure
******************************************************************************/
void NvUtil_BufferToGlobalSearchHistory(_in_ BYTE *data, _out_ NVRAM_SEARCH_HISTORY *search_history);

/******************************************************************************
Function    : NvUtil_GlobalSearchHistoryToBuffer

Description : UTIL fuction to  Convert global search structure to buffer
******************************************************************************/
void NvUtil_GlobalSearchHistoryToBuffer(_out_ BYTE *data, _in_ const NVRAM_SEARCH_HISTORY *search_history);
#endif

/******************************************************************************
Function    : NvUtil_BufferToSubscriptionExpirationInfo

Description : UTIL fuction to Convert buffer to subscription expiration info
******************************************************************************/
void NvUtil_BufferToSubscriptionExpirationInfo(_in_ BYTE *data,
    _out_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *info);

/******************************************************************************
Function    : NvUtil_SubscriptionExpirationInfoToBuffer

Description : UTIL fuction to  Convert subscription expiration info to buffer
******************************************************************************/
void NvUtil_SubscriptionExpirationInfoToBuffer(_in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *info,
    _out_ BYTE *data);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
/******************************************************************************
Function    : NvUtil_BufferToBoxinfo

Description : UTIL fuction to  Convert buffer Box Info Structure
******************************************************************************/
void NvUtil_BufferToBoxinfo(BYTE *data, NVRAM_BOX_INFO *box_info);

/******************************************************************************
Function    : NvUtil_BoxInfoToBuffer

Description : UTIL fuction to  Convert Box Info Structure to buffer
******************************************************************************/
void NvUtil_BoxInfoToBuffer(BYTE *data, NVRAM_BOX_INFO *box_info);
#endif

/******************************************************************************
Function    : NvUtil_BufferToProfileServiceList

Description :   Util fuction to Convert buffer to profile service list
******************************************************************************/
void  NvUtil_BufferToProfileServiceList(_in_ BYTE *data,
    _out_ NVRAM_PROFILE_SERVICE_LIST *profile_service_list);

/******************************************************************************
Function    : NvUtil_ProfileServiceListToBuffer

Description :   UTIL fuction to  Convert profile service list to buffer
******************************************************************************/
void NvUtil_ProfileServiceListToBuffer(_out_ BYTE *data,
    _in_ const NVRAM_PROFILE_SERVICE_LIST *profile_service_list);

/******************************************************************************
Function    : NvUtil_WriteChecksumInBuffer

Description : UTIL function to  generate the checksum and write on first byte of structure
******************************************************************************/
void NvUtil_WriteChecksumInBuffer(_in_out_ void *data, _in_ USHORT len);

/******************************************************************************
Description : Conversion APIs to convert TLV to/from NON-TLV
******************************************************************************/
E_NVRAM_ITEM_ID NvUtil_GetTLVItemIdFromNonTLVItemId(_in_ NVRAM_ITEM_ID nv_item_id);
NVRAM_ITEM_ID NvUtil_GetNonTLVItemIdFromTLVItemId(_in_ E_NVRAM_ITEM_ID nv_item_id);

/******************************************************************************
Description : UTIL APIs to name of Item Id
******************************************************************************/
#ifdef ENABLE_NVM_DEBUG_PROFILE
void NvUtil_GetItemNameFromNonTLVItemId(_in_ NVRAM_ITEM_ID nv_item_id , UBYTE *nv_string);
#endif

#ifdef FEATURE_FFS
/******************************************************************************
Function    : NvUtil_BackUpNvRAMData

Description : UTIL function to stores the current Nvram data in FFS
******************************************************************************/
FFS_ERROR NvUtil_BackUpNvRAMData(FILE_TYPE file_type ,UBYTE *nv_data, _in_ USHORT nv_size );

/******************************************************************************
Function    : NvUtil_RestoreNVRAMBackUp

Description : UTIL function to dump the FFS file data back to Nvram
******************************************************************************/
void NvUtil_RestoreNVRAMBackUp(FILE_TYPE file_type );

#if defined(FEATURE_EPGE_NVRAM_TLV_FORMAT) && !defined(FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT)
/******************************************************************************
Function    : NvUtil_CreateNVRAMBackUpForRollback

Description : UTIL function to take NVRAM backup for roll back scenario
******************************************************************************/
STATUS NvUtil_CreateNVRAMBackUpForRollback(void);

#endif

/******************************************************************************
Function    : NvUtil_CheckAndDeleteTLVRollbackFile

Description : UTIL function to check and delete TLV RollBack file
******************************************************************************/
FFS_ERROR NvUtil_CheckAndDeleteRollbackFile(_in_ USHORT old_nvram_size, _in_ FILE_TYPE file_type);

/*******************************************************************************
 *
 *  Function Name : NvUtil_IsRollBackBackupInFFSRequired
 *
 *  Parameters    : void
 *  Returns       : True : If client CLIENT_ROLLBACK_BACKUP_IN_FFS is defined True and
 *                   no RollBack file present in FFS else
 *                 :FALSE :If client CLIENT_ROLLBACK_BACKUP_IN_FFS is defined False or file is allready present
 ******************************************************************************/

BOOLEAN NvUtil_IsRollBackBackupInFFSRequired(void);


#endif  /*FEATURE_FFS*/

#ifdef FEATURE_AUTO_FAVOURITES

/**************************************************************************************
Function    : NvUtil_InitializeAutoFavConfig

Description : UTIL fuction to Initialize auto favorite configuration in byte buffer
****************************************************************************************/
void NvUtil_InitializeAutoFavConfig(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset);

/**************************************************************************************
Function    : NvUtil_BufferToAutoFavConfig

Description : UTIL fuction to Convert buffer to auto favorite configuration  structure
****************************************************************************************/
void NvUtil_BufferToAutoFavConfig( _in_ BYTE *data, _out_ NVRAM_AUTO_FAV_CONFIG *nvram_auto_fav_config);

/*********************************************************************************
Function    : AutoFavConfigToBuffer

Description :   UTIL fuction to Convert auto favorite configuration info to buffer
**********************************************************************************/
void NvUtil_AutoFavConfigToBuffer( _out_ BYTE *data, _in_ const NVRAM_AUTO_FAV_CONFIG *nvram_auto_fav_config);
#endif /* FEATURE_AUTO_FAVOURITES */

/******************************************************************************
Function    : NvUtil_InitializeWifiInformation

Description :
******************************************************************************/
void NvUtil_InitializeWifiInformation(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset);

/******************************************************************************
Function    : NvUtil_BufferToWifiInformation

Description :  This function converts packed buffer to NVRAM_WIFI_INFO structure
******************************************************************************/
void NvUtil_BufferToWifiInformation( _in_ BYTE *data, _out_ NVRAM_WIFI_INFO *wifi_info);

/******************************************************************************
Function    : NvUtil_WifiInformationToBuffer

Description : This function converts NVRAM_WIFI_INFO structure to packed buffer
******************************************************************************/
void NvUtil_WifiInformationToBuffer( _out_ BYTE *data, _in_ const NVRAM_WIFI_INFO *wifi_info);

/******************************************************************************
Function    : NvUtil_BufferToWifiAcessPointParams

Description :  This function converts packed buffer to NVRAM_WIFI_ACCESS_POINT_PARAMS structure
******************************************************************************/
void NvUtil_BufferToWifiAcessPointParams( _in_ BYTE *data, _out_ NVRAM_WIFI_ACCESS_POINT_PARAMS *wifi_info);

/******************************************************************************
Function    : NvUtil_WifiAcessPointParamsToBuffer

Description : This function converts NVRAM_WIFI_ACCESS_POINT_PARAMS structure to packed buffer
******************************************************************************/
void NvUtil_WifiAcessPointParamsToBuffer( _out_ BYTE *data, _in_ const NVRAM_WIFI_ACCESS_POINT_PARAMS *wifi_info);

/******************************************************************************
Function    : NvUtil_BufferToPrepaidServiceExpirationInfo

Description : UTIL fuction to Convert buffer to Prepaid service expiration info
******************************************************************************/
void NvUtil_BufferToPrepaidServiceExpirationInfo(_in_ BYTE *data,
    _out_ NVRAM_PREPAID_SERVICE_EXPIRATION *info);

/******************************************************************************
Function    : NvUtil_PrepaidServiceExpirationInfoToBuffer

Description : UTIL fuction to  Convert prepaid service expiration info to buffer
******************************************************************************/
void NvUtil_PrepaidServiceExpirationInfoToBuffer(
        _in_ NVRAM_PREPAID_SERVICE_EXPIRATION *info, _out_ BYTE *data);

/**************************************************************************************
Function    : NvUtil_BufferToUpnpDeviceSettings

Description : UTIL fuction to Convert buffer to upnp device settings structure
****************************************************************************************/
void NvUtil_BufferToUpnpDeviceSettings( _in_ BYTE *data, _out_ NVRAM_UPNP_DEVICE_SETTINGS *upnp_settings);

/*********************************************************************************
Function    : NvUtil_UpnpDeviceSettingsToBuffer

Description :   UTIL fuction to Convert upnp device settings info to buffer
**********************************************************************************/
void NvUtil_UpnpDeviceSettingsToBuffer( _out_ BYTE *data, _in_ const NVRAM_UPNP_DEVICE_SETTINGS *upnp_settings);

/**************************************************************************************
Function    : NvUtil_BufferToBTAdapterDeviceSettings

Description : UTIL fuction to Convert buffer to BT Adapter device settings structure
****************************************************************************************/
void NvUtil_BufferToBTAdapterDeviceSettings( _in_ BYTE *data, _out_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *bt_adapter_device_settings);

/*********************************************************************************
Function    : NvUtil_BTAdapterDeviceSettingsToBuffer

Description :   UTIL fuction to Convert BT Adapter device settings info to buffer
**********************************************************************************/
void NvUtil_BTAdapterDeviceSettingsToBuffer( _out_ BYTE *data, _in_ const NVRAM_BT_ADAPTER_DEVICE_SETTINGS *bt_adapter_device_settings);

/**************************************************************************************
Function    : NvUtil_BufferToPPVConfiguration

Description : UTIL fuction to Convert buffer to ppv configuration
****************************************************************************************/
void NvUtil_BufferToPPVConfiguration(_in_ BYTE *data,_out_ NVRAM_PPV_CONFIGURATION *nv_csb_reset_date);

/*********************************************************************************
Function    : NvUtil_PPVConfigurationToBuffer

Description :   UTIL fuction to Convert ppv configuration info to buffer
**********************************************************************************/
void NvUtil_PPVConfigurationToBuffer(_out_ BYTE *data,_in_ const NVRAM_PPV_CONFIGURATION *nv_csb_reset_date);

/******************************************************************************
Function    : NvUtil_InitializeWishList

Description : Thif Function initializes Wish List items in NVRAM_WISH_LIST
******************************************************************************/
void NvUtil_InitializeWishList(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset);

/******************************************************************************
Function    : NvUtil_BufferToWishListItem

Description : This function converts packed buffer to NVRAM_WISH_LIST structure
******************************************************************************/
void NvUtil_BufferToWishListItem( _in_ BYTE *data, _out_ NVRAM_WISH_LIST_ITEM *wish_list_item, _in_ USHORT rec_size);

/******************************************************************************
Function    : NvUtil_WishListItemToBuffer

Description : This function converts NVRAM_WISH_LIST structure to packed buffer
******************************************************************************/
void NvUtil_WishListItemToBuffer( _out_ BYTE *data, _in_ const NVRAM_WISH_LIST_ITEM *wish_list_item, _in_ USHORT rec_size);

/*******************************************************************************
Function    : NvUtil_BufferToNVRAMCorruptionInfo

Description : UTIL fuction to Convert buffer to NVRAM_CORRUPTION_INFO structure
*******************************************************************************/
void NvUtil_BufferToNVRAMCorruptionInfo(_in_ BYTE *data,
    _out_ NVRAM_CORRUPTION_INFO *corruption_info);

/*******************************************************************************
Function    : NvUtil_NVRAMCorruptionfoToBuffer

Description : UTIL fuction to Convert NVRAM_CORRUPTION_INFO  structure to buffer
*******************************************************************************/
void NvUtil_NVRAMCorruptionInfoToBuffer(
    _in_ NVRAM_CORRUPTION_INFO *corruption_info, _out_ BYTE *data);

/******************************************************************************
Function    : NvUtil_BufferToGeneralSettingsEx

Description : UTIL function to  Convert buffer to general setting ex structure
******************************************************************************/
void NvUtil_BufferToGeneralSettingsEx(BYTE *data, NVRAM_GENERAL_SETTINGS_EX *general_settings);

/******************************************************************************
Function    : NvUtil_GeneralSettingsExToBuffer

Description : UTIL function to  Convert general setting ex structure to buffer
******************************************************************************/
void NvUtil_GeneralSettingsExToBuffer(BYTE *data,const NVRAM_GENERAL_SETTINGS_EX *general_settings);

/******************************************************************************
Function    : NvUtil_InitGeneralSettingsEx

Description : UTIL function to initialize setting ex structure with default
******************************************************************************/
void NvUtil_InitGeneralSettingsEx(_in_ NVRAM_GENERAL_SETTINGS_EX *general_settings_ex,
        _in_ ULONG field_reset_mask);

/******************************************************************************
Function    : NvUtil_BufferToCUGGroupInfo

Description : UTIL function to Convert buffer to Closed user group Information
******************************************************************************/
void NvUtil_BufferToCUGGroupInfo(BYTE *data, NVRAM_CUG_EPG_INFO *nv_cug_epg_info);

/******************************************************************************
Function    : NvUtil_CUGGroupInfoToBuffer

Description : UTIL function to Convert Closed user group information to buffer
******************************************************************************/
void NvUtil_CUGGroupInfoToBuffer(BYTE *data, NVRAM_CUG_EPG_INFO *nv_cug_epg_info);

/******************************************************************************
Function    : NvUtil_ServerURLInfoToBuffer

Description : UTIL function to  Convert NVRAM_SERVER_URL_INFO structure to buffer
******************************************************************************/
void NvUtil_ServerURLInfoToBuffer( _out_ BYTE *data, _in_ NVRAM_SERVER_URL_INFO *url_info);

/******************************************************************************
Function    : NvUtil_BufferToServerURLInfo

Description : UTIL function to  Convert packed buffer to NVRAM_SERVER_URL_INFO
******************************************************************************/
void NvUtil_BufferToServerURLInfo( _in_ BYTE *data, _out_ NVRAM_SERVER_URL_INFO *url_info);

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
/******************************************************************************
Function    : NvUtil_QrcodeURLInfoToBuffer

Description : UTIL function to  Convert NVRAM_QRCODE_URL_INFO structure to buffer
******************************************************************************/
void NvUtil_QrcodeURLInfoToBuffer( _out_ BYTE *data, _in_ NVRAM_QRCODE_URL_INFO *url_info);

/******************************************************************************
Function    : NvUtil_BufferToQrcodeURLInfo

Description : UTIL function to  Convert packed buffer to NVRAM_QRCODE_URL_INFO
******************************************************************************/
void NvUtil_BufferToQrcodeURLInfo( _in_ BYTE *data, _out_ NVRAM_QRCODE_URL_INFO *url_info);
#endif

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/******************************************************************************
Function    : NvUtil_BufferToCustomOSDSettings

Description : UTIL function to Convert buffer to custom osd settings
******************************************************************************/
void NvUtil_BufferToCustomOSDSettings(_in_ BYTE *data, _out_ NVRAM_CUSTOM_OSD_SETTINGS *osd_settings);

/******************************************************************************
Function    : NvUtil_CustomOSDSettingsToBuffer

Description : UTIL function to Convert custom osd settings to buffer
******************************************************************************/
void NvUtil_CustomOSDSettingsToBuffer(_out_ NVRAM_CUSTOM_OSD_SETTINGS *osd_settings, _in_ BYTE *data);

#ifdef FEATURE_HDSUPPORT
/******************************************************************************
Function:  NvUtil_VideoOutputPortsToBuffer

Description : UTIL function to active video output ports to buffer
******************************************************************************/
void NvUtil_VideoOutputPortsToBuffer(_in_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *videoPorts, _out_ BYTE *data);

/******************************************************************************
Function    : NvUtil_BufferToVideoOutputPorts

Description : UTIL function to Convert buffer to active video output ports
******************************************************************************/
void NvUtil_BufferToVideoOutputPorts(_in_ BYTE *data, _out_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *videoPorts);


/******************************************************************************
Function    : NvUtil_BufferToEDIDConfig

Description : UTIL function to convert edid settings structure to buffer.
******************************************************************************/
void NvUtil_BufferToEDIDConfig (BYTE *data, NVRAM_EDID_CONFIG *edidSettings);

/******************************************************************************
Function    : NvUtil_EDIDConfigToBuffer

Description : UTIL function to convert edid settings structure to buffer.
******************************************************************************/
void NvUtil_EDIDConfigToBuffer (BYTE *data, NVRAM_EDID_CONFIG *edidSettings);


/******************************************************************************
Function    : NvUtil_PbitDCVideoModeToBuffer

Description : UTIL function to Convert video mode to buffer.
******************************************************************************/
void NvUtil_PbitDCVideoModeToBuffer(_out_ BYTE *data, _in_ NVRAM_PBIT_DC_VIDEO_MODE *video_mode);

/******************************************************************************
Function    : NvUtil_BufferToPbitDCVideoMode

Description : UTIL function to Convert buffer to video mode.
******************************************************************************/
void NvUtil_BufferToPbitDCVideoMode(_in_ BYTE *data, _out_ NVRAM_PBIT_DC_VIDEO_MODE *video_mode);

#endif/*FEATURE_HDSUPPORT*/
/******************************************************************************
Function    : NvUtil_BufferToPlaybackControlSettings

Description : UTIL function to Convert buffer to  playback control settings
******************************************************************************/
void NvUtil_BufferToPlaybackControlSettings(_in_ BYTE *data, _out_ NVRAM_PLAYBACK_CONTROL_SETTINGS *playbackControlSettings);

/******************************************************************************
Function    : NvUtil_PlaybackControlSettingsToBuffer

Description : UTIL function to Convert  playback control settings to buffer
******************************************************************************/
void NvUtil_PlaybackControlSettingsToBuffer( _out_ BYTE *data, _in_ NVRAM_PLAYBACK_CONTROL_SETTINGS *playbackControlSettings);

#ifdef FEATURE_TIME_BASED_BLOCK
/******************************************************************************
Function    : NvUtil_TimeBasedBlockConfigToBuffer

Description : UTIL function to Convert time based block config to buffer
******************************************************************************/
void NvUtil_TimeBasedBlockConfigToBuffer(_in_ BYTE *data, _out_
    NVRAM_TIME_BASED_BLOCKED_CONFIG *time_based_block_config);

/******************************************************************************
Function    : NvUtil_BufferToTimeBasedBlockConfig

Description : UTIL function to Convert buffer to time based block config
******************************************************************************/
void NvUtil_BufferToTimeBasedBlockConfig(_in_ NVRAM_TIME_BASED_BLOCKED_CONFIG *time_based_block_config,
    _out_ BYTE *data);

#endif/*FEATURE_TIME_BASED_BLOCK*/
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

/******************************************************************************
Function    : NvUtil_BufferToLNBConnectionConfig

Description : UTIL function to store lnbconnection info from buffer to the
              respective structure.
******************************************************************************/
void NvUtil_BufferToLNBConnectionConfig(_in_ BYTE* data,_out_ NVRAM_LNB_CONNECTION_CONFIG *nv_connection_config);

/********************************************************************************
Function    : NvUtil_LNBConnectionConfigToBuffer

Description : UTIL function to store LNBconnection info into buffer
*********************************************************************************/
void NvUtil_LNBConnectionConfigToBuffer(_in_ BYTE* data,_out_ NVRAM_LNB_CONNECTION_CONFIG *nv_connection_config);

/******************************************************************************
Function    : NvUtil_BufferToAppMenuBlockConfig

Description : UTIL function to Convert buffer to application menu config data
******************************************************************************/
void NvUtil_BufferToAppMenuBlockConfig(_in_ BYTE *data,
    _out_ NVRAM_APP_MENU_BLOCK_CONFIG *block_conig);

/******************************************************************************
Function    : NvUtil_AppMenuBlockConfigToBuffer

Description : UTIL function to Convert application menu config data to buffer
******************************************************************************/
void NvUtil_AppMenuBlockConfigToBuffer(_in_ NVRAM_APP_MENU_BLOCK_CONFIG *block_conig,
    _out_ BYTE *data);

/******************************************************************************
*  Function Name : NvUtil_IsValidServiceRef
*****************************************************************************/
/*!
*  @brief    This funtion is used to validate service reference
*
*  @param    SERVICE_REF* serv_ref
*
*  @return    BOOLEAN
******************************************************************************/
BOOLEAN NvUtil_IsValidServiceRef(_in_ SERVICE_REF* serv_ref);

/******************************************************************************
*  Function Name : NvUtil_SetAudioOutputPreference
*****************************************************************************/
/*!
*  @brief    This funtion is used to Set the preference given by user for the
*            desired audio Output
*
*  @param[_in_]DIGITAL_AUDIO_DEVICE audio_device
*  @param[_in_]UBYTE audio_preference
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS NvUtil_SetAudioOutputPreference(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,
    _in_ UBYTE audio_preference);

/******************************************************************************
*  Function Name : NvUtil_SetAudioOutputDelay
*****************************************************************************/
/*!
*  @brief    This funtion is used to Set the audio delay to the given value.
*
*  @param[_in_] DIGITAL_AUDIO_DEVICE audio_device
*  @param[_in_] USHORT delay
*
*  Returns:
*   OK - If delay set is success.Otherwise Not.
******************************************************************************/
STATUS NvUtil_SetAudioOutputDelay(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,_in_ USHORT delay);

/******************************************************************************
*  Function Name : NvUtil_GetDolbyDecoderSupport
*****************************************************************************/
/*!
*  @brief    This funtion is used to Return the capability of the audio port selected
*
*  @param[_in_] DIGITAL_AUDIO_DEVICE audio_device
*        [_out_]BOOLEAN *dd_decoder_present
*        [_out_]DIGITAL_AUDIO_OUTPUT_FORMAT *audio_device_support
*        [_out_]OPMODE_SUPPORT *op_mode_switching
*
* @return   STATUS
*           OK  on success.
*           ILLEGAL_PARAMETER     If the given prefernce is not valid.
******************************************************************************/
STATUS NvUtil_GetDolbyDecoderSupport(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,
    _out_  BOOLEAN *dd_decoder_present,_out_ DIGITAL_AUDIO_OUTPUT_FORMAT *audio_device_support,
    _out_ OPMODE_SUPPORT *op_mode_switching);

/******************************************************************************
Function    : NvUtil_SystemSettingsToBuffer

Description : UTIL function to  Convert system settings structure to buffer
******************************************************************************/
void NvUtil_SystemSettingsToBuffer(_out_ BYTE *data,
    _in_ const NVRAM_SYSTEM_SETTINGS *nvram_system_settings);

/******************************************************************************
Function    : NvUtil_BufferToSystemSettings

Description : UTIL function to  Convert packed buffer to NVRAM_SYSTEM_SETTINGS
******************************************************************************/
void NvUtil_BufferToSystemSettings(_in_ BYTE *data,
    _out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings);

#ifdef FEATURE_EPG_ADS
/******************************************************************************
Function    : NvUtil_BufferToEpgAdsConfig

Description : UTIL function to Convert packed buffer to NVRAM_EPG_ADS_CONFIG structure
******************************************************************************/
void NvUtil_BufferToEpgAdsConfig(_in_ BYTE *data, _out_ NVRAM_EPG_ADS_CONFIG *epg_ads_config);

/******************************************************************************
Function    : NvUtil_EpgAdsConfigToBuffer

Description : UTIL function to Convert NVRAM_EPG_ADS_CONFIG structure to packed buffer
******************************************************************************/
void NvUtil_EpgAdsConfigToBuffer (_out_ BYTE *data, _in_ NVRAM_EPG_ADS_CONFIG *epg_ads_config);

/******************************************************************************
Function    : NvUtil_BufferToBootupAdConfig

Description : UTIL function to Convert packed buffer to NVRAM_BOOTUP_AD_CONFIG structure
******************************************************************************/
void NvUtil_BufferToBootupAdConfig(_in_ BYTE *data, _out_  NVRAM_BOOTUP_AD_CONFIG *bootup_ad_config);

/******************************************************************************
Function    : NvUtil_BootupAdConfigToBuffer

Description : UTIL function to Convert NVRAM_BOOTUP_AD_CONFIG structure to packed buffer
******************************************************************************/
void NvUtil_BootupAdConfigToBuffer (_out_ BYTE *data, _in_ NVRAM_BOOTUP_AD_CONFIG *bootup_ad_config);

#endif

/******************************************************************************
Function    : NvUtil_BufferToFontDownloadCfg

Description : UTIL function to Convert packed buffer to NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG structure
******************************************************************************/
void NvUtil_BufferToFontDownloadCfg(_in_ BYTE *data, _out_ NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_config);

/******************************************************************************
Function    : NvUtil_FontDownlaodCfgToBuffer

Description : UTIL function to Convert NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG structure to packed buffer
******************************************************************************/
void NvUtil_FontDownlaodCfgToBuffer(_in_ BYTE *data, _out_ NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_config);

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
/***********************************************************************************
Function    : NvUtil_BufferToAccountBalanceInfoEx

Description : UTIL function to  Convert packed buffer to NVRAM_ACCOUNT_BALANCE_INFO_EX
***********************************************************************************/
void NvUtil_BufferToAccountBalanceInfoEx(_in_ BYTE *data,
    _out_ NVRAM_ACCOUNT_BALANCE_INFO_EX *nvram_balance_info);


/*********************************************************************************
Function    : NvUtil_AccountBalanceInfoToBufferEx

Description : UTIL function to  Convert account balance info structure to buffer
*********************************************************************************/
void NvUtil_AccountBalanceInfoToBufferEx(_out_ BYTE *data,
    _in_ const NVRAM_ACCOUNT_BALANCE_INFO_EX *nvram_balance_info);
#endif /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/

/***********************************************************************************
Function    : NvUtil_BufferToAccountBalanceInfo

Description : UTIL function to  Convert packed buffer to NVRAM_ACCOUNT_BALANCE_INFO
***********************************************************************************/
void NvUtil_BufferToAccountBalanceInfo(_in_ BYTE *data,
    _out_ NVRAM_ACCOUNT_BALANCE_INFO *nvram_balance_info);

/*********************************************************************************
Function    : NvUtil_AccountBalanceInfoToBuffer

Description : UTIL function to  Convert account balance info structure to buffer
*********************************************************************************/
void NvUtil_AccountBalanceInfoToBuffer(_out_ BYTE *data,
    _in_ const NVRAM_ACCOUNT_BALANCE_INFO *nvram_balance_info);
#endif /* FEATURE_ACCOUNT_BALANCE */

/***********************************************************************************
Function    : NvUtil_LowBalanceInfoToBuffer

Description : UTIL function to  Convert low balance info structure to buffer
***********************************************************************************/
void NvUtil_LowBalanceInfoToBuffer(_out_ BYTE *data,
        _in_ const NVRAM_LOW_BALANCE_INFO *low_balance_info);

/*********************************************************************************
Function    : NvUtil_BufferToLowBalanceInfo

Description : UTIL function to  Convert packed buffer to NVRAM_LOW_BALANCE_INFO
*********************************************************************************/
void NvUtil_BufferToLowBalanceInfo(_in_ BYTE *data,
        _out_ NVRAM_LOW_BALANCE_INFO *low_balance_info);

#ifdef ENABLE_ADV_REMIND_SUPPORT
/***********************************************************************************
Function    : NvUtil_BufferToReminderAttributes

Description : UTIL function to Convert packed buffer to NVRAM_REMINDER_ATTRIBUTES
***********************************************************************************/
void NvUtil_BufferToReminderAttributes(_in_ BYTE *data,
    _out_ NVRAM_REMINDER_ATTRIBUTES *reminder_attributes);

/*********************************************************************************
Function    : NvUtil_ReminderAttributesToBuffer

Description : UTIL function to Convert reminder attributes structure to buffer
*********************************************************************************/
void NvUtil_ReminderAttributesToBuffer(_out_ BYTE *data,
    _in_ const NVRAM_REMINDER_ATTRIBUTES *reminder_attributes);
#endif /* ENABLE_ADV_REMIND_SUPPORT */

#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
/******************************************************************************
Function    : NvUtil_UnifiedContentIdentifierToBuffer

Description : UTIL function to  Convert NVRAM_UNIFIED_CONTENT_IDENTIFIER structure to buffer
******************************************************************************/
void NvUtil_UnifiedContentIdentifierToBuffer(_out_ BYTE *data,
    _in_ NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id);

/******************************************************************************
Function    : NvUtil_BufferToUnifiedContentIdentifier

Description : UTIL function to  Convert packed buffer to NVRAM_UNIFIED_CONTENT_IDENTIFIER
******************************************************************************/
void NvUtil_BufferToUnifiedContentIdentifier(_in_ BYTE *data,
    _out_ NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id);
#endif

/******************************************************************************
Function    : NvUtil_BufferToCustomService

Description : UTIL function to  Convert packed buffer to NVRAM_CUSTOM_SERVICE
******************************************************************************/
void NvUtil_BufferToCustomService(_in_ BYTE *data,_in_ UBYTE indx, _out_ NVRAM_CUSTOM_SERVICE *nv_custom_serv);

/******************************************************************************
Function    : NvUtil_CustomServiceToBuffer

Description : UTIL function to  Convert NVRAM_CUSTOM_SERVICE structure to buffer
******************************************************************************/
void NvUtil_CustomServiceToBuffer(_out_ BYTE *data, _in_ UBYTE indx, _in_ NVRAM_CUSTOM_SERVICE *nv_custom_serv);

/******************************************************************************
Function    : NvUtil_BufferToBoxPurchaseMode

Description : UTIL function to  Convert packed buffer to NVRAM_BOX_PURCHASE_MODE
******************************************************************************/
void NvUtil_BufferToBoxPurchaseMode(_in_ BYTE *data, _out_ NVRAM_BOX_PURCHASE_MODE *nv_box_mode);

/******************************************************************************
Function    : NvUtil_BoxPurchaseModeToBuffer

Description : UTIL function to  Convert NVRAM_BOX_PURCHASE_MODE structure to buffer
******************************************************************************/
void NvUtil_BoxPurchaseModeToBuffer(_out_ BYTE *data, _in_ NVRAM_BOX_PURCHASE_MODE *nv_box_mode);

/******************************************************************************
Function    : NvUtil_BufferToSDOSDSafeArea

Description : UTIL function to Convert packed buffer to NVRAM_SD_OSD_SAFE_AREA structure
******************************************************************************/
void NvUtil_BufferToSDOSDSafeArea(_in_ BYTE *data, _out_ NVRAM_SD_OSD_SAFE_AREA *sd_osd_area);

/******************************************************************************
Function    : NvUtil_SDOSDSafeAreaToBuffer

Description : UTIL function to Convert NVRAM_SD_OSD_SAFE_AREA structure to packed buffer
******************************************************************************/
void NvUtil_SDOSDSafeAreaToBuffer(_out_ BYTE *data, _in_ NVRAM_SD_OSD_SAFE_AREA *sd_osd_area);

#ifdef FEATURE_SKIPPED_SERVICE
/******************************************************************************
Function    : NvUtil_BufferToSkipped

Description : Util fuction to Convert buffer to skipped list
******************************************************************************/
void  NvUtil_BufferToSkipped(_in_ const BYTE *data, _out_ NVRAM_SKIPPED_CHANNEL *skipped_channel_list,
    _in_ USHORT size);

/******************************************************************************
Function    : NvUtil_SkippedToBuffer

Description :   UTIL fuction to Convert skipped list to buffer
******************************************************************************/
void NvUtil_SkippedToBuffer(_out_ BYTE *data, _in_ const NVRAM_SKIPPED_CHANNEL *skipped_channel_list,
    _in_ USHORT size);
#endif /* FEATURE_SKIPPED_SERVICE */

/******************************************************************************
Function    : NvUtil_MapFrontEndType

Description : UTIL function to map old front end types to new front end type structure
******************************************************************************/
STATUS NvUtil_MapFrontEndType(_in_out_ NVRAM_FRONT_END_TYPE *nv_front_end_type);

/******************************************************************************
Function    : NvUtil_NvFETypesToFEArray

Description : UTIL function to convert NVRAM front end type value to array of front ends.
******************************************************************************/
STATUS NvUtil_NvFETypesToFEArray(_in_ NVRAM_FRONT_END_TYPE nv_front_end_type,
    _out_ ULONG *front_end_types, _out_ USHORT *num_of_front_end);


#ifdef ERROR_PERSIST_MEDIUM_NVRAM

/******************************************************************************
Function    : NvUtil_BufferToCriticalError

Description : UTIL function to convert buffer to critical error NVRAM structure
******************************************************************************/
void NvUtil_BufferToCriticalError( _in_ BYTE *data, _out_ NVRAM_CRITICAL_ERROR *critical_error);

/******************************************************************************
Function    : NvUtil_CriticalErrorToBuffer

Description : UTIL function to convert NVRAM critical error structure to buffer.
******************************************************************************/
void NvUtil_CriticalErrorToBuffer( _out_ BYTE *data, _in_ const NVRAM_CRITICAL_ERROR *critical_error);

#endif /*ERROR_PERSIST_MEDIUM_NVRAM*/

/******************************************************************************
Function    : NvUtil_InitializeWishListEx

Description : This Function initializes Wish List Ext items in NVRAM_WISH_LIST_EX_ITEM
******************************************************************************/
void NvUtil_InitializeWishListEx(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset);

/******************************************************************************
Function    : NvUtil_BufferToWishListExItem

Description : This function converts packed buffer to NVRAM_WISH_LIST_EX_ITEM structure
******************************************************************************/
void NvUtil_BufferToWishListExItem( _in_ BYTE *data,
    _out_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item, _in_ USHORT rec_size);

/******************************************************************************
Function    : NvUtil_WishListExItemToBuffer

Description : This function converts NVRAM_WISH_LIST_EX_ITEM structure to packed buffer
******************************************************************************/
void NvUtil_WishListExItemToBuffer( _out_ BYTE *data,
    _in_ const NVRAM_WISH_LIST_EX_ITEM *wish_list_item, _in_ USHORT rec_size);

/******************************************************************************
Function    : NvUtil_BufferToEpgPrefLangSettings

Description : This function converts packed buffer to NVRAM_EPG_PREF_LANG_SETTINGS structure
******************************************************************************/
void NvUtil_BufferToEpgPrefLangSettings( _in_ BYTE *data, _out_ NVRAM_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings);

/******************************************************************************
Function    : NvUtil_WishListExItemToBuffer

Description : This function converts NVRAM_EPG_PREF_LANG_SETTINGS structure to packed buffer
******************************************************************************/
void NvUtil_EpgPrefLangSettingsToBuffer( _out_ BYTE *data, _in_ const NVRAM_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings);

/******************************************************************************
Function    : NvUtil_BufferToStartupServiceRef

Description : This function converts packed buffer to NVRAM_STARTUP_SERVICE_REF structure
******************************************************************************/
void NvUtil_BufferToStartupServiceRef( _in_ BYTE *data,
    _out_ NVRAM_STARTUP_SERVICE_REF *default_service);

/******************************************************************************
Function    : NvUtil_StartupServiceRefToBuffer

Description : This function converts NVRAM_STARTUP_SERVICE_REF structure to packed buffer
******************************************************************************/
void NvUtil_StartupServiceRefToBuffer( _out_ BYTE *data,
	_in_ const NVRAM_STARTUP_SERVICE_REF *default_service);

/******************************************************************************
Function    : NvUtil_BufferToStartupServiceRefEx

Description : This function converts packed buffer to NVRAM_STARTUP_SERVICE_ENABLE_STATUS structure
******************************************************************************/
void NvUtil_BufferToStartupServRefEnableStatus(_in_ BYTE *data,
	_out_ NVRAM_STARTUP_SERVICE_ENABLE_STATUS *startup_serv_status);

/******************************************************************************
Function    : NvUtil_StartupServRefEnableStatusToBuffer

Description : This function converts NVRAM_STARTUP_SERVICE_ENABLE_STATUS structure to packed buffer
******************************************************************************/
void NvUtil_StartupServRefEnableStatusToBuffer(_out_ BYTE *data,
	_in_ NVRAM_STARTUP_SERVICE_ENABLE_STATUS *startup_serv_status);

/******************************************************************************
Function    : NvUtil_BufferToPrimeTimeSettings

Description : This function converts packed buffer to NVRAM_PRIMETIME_SETTINGS structure
******************************************************************************/
void NvUtil_BufferToPrimeTimeSettings(_in_ BYTE *data,
    _out_ NVRAM_PRIMETIME_SETTINGS *nv_primetime_settings);

/******************************************************************************
Function    : NvUtil_PrimeTimeSettingsToBuffer

Description : This function converts NVRAM_PRIMETIME_SETTINGS structure to packed buffer
******************************************************************************/
void NvUtil_PrimeTimeSettingsToBuffer(_out_ BYTE *data,
    _in_ NVRAM_PRIMETIME_SETTINGS *nv_primetime_settings);

/******************************************************************************
Function    : NvUtil_BufferToPipTimeSettings

Description : This function converts packed buffer to NVRAM_PIP_SETTINGS structure
******************************************************************************/
void NvUtil_BufferToPipTimeSettings(_in_ BYTE *data,
    _out_ NVRAM_PRIMETIME_SETTINGS *nv_pip_settings);

/******************************************************************************
Function    : NvUtil_PipSettingsToBuffer

Description : This function converts NVRAM_PIP_SETTINGS structure to packed buffer
******************************************************************************/
void NvUtil_PipSettingsToBuffer(_out_ BYTE *data,
    _in_ NVRAM_PIP_SETTINGS *nv_pip_settings);

/******************************************************************************
Function    : NvUtil_ParentalSettingsToBuffer

Description : This function converts NVRAM_PARENTAL_SETTINGS structure to packed buffer
******************************************************************************/
void NvUtil_ParentalSettingsToBuffer(_out_ BYTE *data,
    _in_ NVRAM_PARENTAL_SETTINGS *nv_parental_settings);

/******************************************************************************
Function    : NvUtil_BufferToParentalSettings

Description : This function converts packed buffer to NVRAM_PARENTAL_SETTINGS structure
******************************************************************************/
void NvUtil_BufferToParentalSettings(_in_ BYTE *data,
    _out_ NVRAM_PARENTAL_SETTINGS *nv_parental_settings);

/******************************************************************************
Function    : NvUtil_SatCRExtendedSettingsToBuffer

Description : This function converts NVRAM_SATCR_EXTENDED_SETTINGS structure to packed buffer
******************************************************************************/
void NvUtil_SatCRExtendedSettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_SATCR_EXTENDED_SETTINGS *nv_satcr_extended_settings);


/******************************************************************************
Function    : NvUtil_BufferToSatCRExtendedSettings

Description : This function converts packed buffer to NVRAM_SATCR_EXTENDED_SETTINGS structure
******************************************************************************/
void NvUtil_BufferToSatCRExtendedSettings(_in_ BYTE *data, _out_ NVRAM_SATCR_EXTENDED_SETTINGS *nv_satcr_extended_settings);

/******************************************************************************
Function    : NvUtil_BufferToRecommendationSettings

Description : This function converts NVRAM_RECOMMENDATION_SETTINGS structure to packed buffer
******************************************************************************/
void NvUtil_BufferToRecommendationSettings(_in_ BYTE *data, _out_ NVRAM_RECOMMENDATION_SETTINGS *recommendation_settings);

/******************************************************************************
Function    : NvUtil_RecommendationSettingsToBuffer

Description : This function converts packed buffer to NVRAM_RECOMMENDATION_SETTINGS structure
******************************************************************************/
void NvUtil_RecommendationSettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_RECOMMENDATION_SETTINGS *recommendation_settings);

/******************************************************************************
Function    : NvUtil_BufferToEULASettings

Description : This function converts NVRAM_EULA_SETTINGS structure to packed buffer
******************************************************************************/
void NvUtil_BufferToEULASettings(_in_ BYTE *data, _out_ NVRAM_EULA_SETTINGS *eula_settings);

/******************************************************************************
Function    : NvUtil_EULASettingsToBuffer

Description : This function converts packed buffer to NVRAM_EULA_SETTINGS structure
******************************************************************************/
void NvUtil_EULASettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_EULA_SETTINGS *eula_settings);

/******************************************************************************
Function    : NvUtil_BufferToMOCASettings

Description : This function converts NVRAM_MOCA_SETTINGS structure to packed buffer
******************************************************************************/
void NvUtil_BufferToMOCASettings(_in_ BYTE *data, _out_ NVRAM_MOCA_SETTINGS *moca_settings);

/******************************************************************************
Function    : NvUtil_MOCASettingsToBuffer

Description : This function converts packed buffer to NVRAM_MOCA_SETTINGS structure
******************************************************************************/
void NvUtil_MOCASettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_MOCA_SETTINGS *moca_settings);

/******************************************************************************
Function    : NvUtil_BufferToEULASettings

Description : This function converts NVRAM_NUANCE_SETTINGS structure to packed buffer
******************************************************************************/
void NvUtil_BufferToNUANCESettings(_in_ BYTE *data, _out_ NVRAM_NUANCE_SETTINGS *nuance_settings);

/******************************************************************************
Function    : NvUtil_NUANCESettingsToBuffer

Description : This function converts packed buffer to NVRAM_NUANCE_SETTINGS structure
******************************************************************************/
void NvUtil_NUANCESettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_NUANCE_SETTINGS *nuance_settings);

/******************************************************************************
Function    : NvUtil_BufferToHouseHoldInfo

Description : This function converts packed buffer to NVRAM_HOUSEHOLD_INFO structure
******************************************************************************/
void NvUtil_BufferToHouseHoldInfo(_in_ BYTE *data, _out_ NVRAM_HOUSEHOLD_INFO *hh_info);

/******************************************************************************
Function    : NvUtil_HouseHoldInfoToBuffer

Description : This function converts NVRAM_HOUSEHOLD_INFO structure to packed buffer
******************************************************************************/
void NvUtil_HouseHoldInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_HOUSEHOLD_INFO *hh_info);

/******************************************************************************
Function    : NvUtil_BufferToBlockedServiceCategory

Description : This function converts NVRAM_SERVICE_CATEGORY structure to packed buffer
******************************************************************************/
void NvUtil_BufferToBlockedServiceCategory(BYTE *data, NVRAM_SERVICE_CATEGORY *blocked, USHORT rec_size);


/******************************************************************************
Function    : NvUtil_BlockedServiceCategoryToBuffer

Description : This function converts packed buffer to NVRAM_SERVICE_CATEGORY structure
******************************************************************************/
void NvUtil_BlockedServiceCategoryToBuffer(BYTE *data, const NVRAM_SERVICE_CATEGORY *blocked, USHORT rec_size);

/******************************************************************************
Function    : NvUtil_BufferToIpcSwImageInfo

Description : This function converts packed buffer to NVRAM_IPC_SW_IMAGE_INFO structure
******************************************************************************/
void NvUtil_BufferToIpcSwImageInfo(BYTE *data, NVRAM_IPC_SW_IMAGE_INFO *ipc_image_info, USHORT rec_size);

/******************************************************************************
Function    : NvUtil_IpcSwImageInfoToBuffer

Description : This function converts NVRAM_IPC_SW_IMAGE_INFO structure to packed buffer
******************************************************************************/
void NvUtil_IpcSwImageInfoToBuffer(BYTE *data, NVRAM_IPC_SW_IMAGE_INFO *ipc_image_info, USHORT rec_size);

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
void NvUtil_MediaServerSettingsToBuffer(BYTE *data, NVRAM_MEDIASERVER_SETTINGS*mediaserver_settings_data);
void NvUtil_BufferToMediaServerSettings(BYTE *data, NVRAM_MEDIASERVER_SETTINGS *mediaserver_settings_data);
#endif

/******************************************************************************
Function    : NvUtil_BufferToLocalPVRInfo

Description : This function converts packed buffer to NVRAM_LOCAL_PVR_INFO structure
******************************************************************************/
void NvUtil_BufferToLocalPVRInfo( _in_ BYTE *data, _out_ NVRAM_LOCAL_PVR_INFO *local_pvr_info);

/******************************************************************************
Function    : NvUtil_LocalPVRInfoToBuffer

Description : This function converts NVRAM_LOCAL_PVR_INFO structure to packed buffer
******************************************************************************/
void NvUtil_LocalPVRInfoToBuffer( _out_ BYTE *data, _in_ const NVRAM_LOCAL_PVR_INFO *local_pvr_info);

/******************************************************************************
Function    : NvUtil_BufferToOAuthInfo

Description : This function converts packed buffer to NVRAM_OAUTH_INFO structure
******************************************************************************/
void NvUtil_BufferToOAuthInfo(_in_ BYTE *data, _out_ NVRAM_OAUTH_INFO *oauth_info);

/******************************************************************************
Function    : NvUtil_OAuthInfoToBuffer

Description : This function converts NVRAM_OAUTH_INFO structure to packed buffer
******************************************************************************/
void NvUtil_OAuthInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_OAUTH_INFO *oauth_info);

/******************************************************************************
Function    : NvUtil_BufferToODUReprogramInfo

Description : UTIL function to  Convert packed buffer to NV_ODU_REPROGRAM_INFO
******************************************************************************/
void NvUtil_BufferToODUReprogramInfo(_in_ BYTE *data, _out_ const NV_ODU_REPROGRAM_INFO *odu_reprogram_info);

/******************************************************************************
Function    : NvUtil_ODUReprogramInfoToBuffer

Description : UTIL function to  Convert packed NV_ODU_REPROGRAM_INFO to buffer
******************************************************************************/
void NvUtil_ODUReprogramInfoToBuffer(_out_ BYTE *data, _in_ const NV_ODU_REPROGRAM_INFO *odu_reprogram_info);

/******************************************************************************
Function    : NvUtil_BufferToRTNInfo

Description : UTIL function to  Convert packed buffer to NVRAM_RTN_INFO
******************************************************************************/
void NvUtil_BufferToRTNInfo(_in_ BYTE *data, _out_ NVRAM_RTN_INFO *rtn_info);

/******************************************************************************
Function    : NvUtil_RTNInfoToBuffer

Description : UTIL function to  Convert packed NVRAM_RTN_INFO to buffer
******************************************************************************/
void NvUtil_RTNInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_RTN_INFO *rtn_info);

/******************************************************************************
Function    : NvUtil_BufferToDCSSLNBInfo

Description : UTIL function to  Convert packed buffer to NVRAM_DCSS_LNB_INFO
******************************************************************************/
void NvUtil_BufferToDCSSLNBInfo(_in_ BYTE *data, _out_ NVRAM_DCSS_LNB_INFO *dcss_lnb_info);

/******************************************************************************
Function    : NvUtil_DCSSLNBInfoToBuffer

Description : UTIL function to  Convert packed NVRAM_DCSS_LNB_INFO to buffer
******************************************************************************/
void NvUtil_DCSSLNBInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_DCSS_LNB_INFO *dcss_lnb_info);

/******************************************************************************
Function    : NvUtil_BufferToOnScreenLang

Description : UTIL function to  Convert packed buffer to NVRAM_ON_SCREEN_LANG
******************************************************************************/
void NvUtil_BufferToOnScreenLang(_in_ BYTE *data, _out_ NVRAM_ON_SCREEN_LANG *lang);

/******************************************************************************
Function    : NvUtil_OnScreenLangToBuffer

Description : UTIL function to  Convert packed NVRAM_ON_SCREEN_LANG to buffer
******************************************************************************/
void NvUtil_OnScreenLangToBuffer(_out_ BYTE *data, _in_ NVRAM_ON_SCREEN_LANG *lang);

/******************************************************************************
Function    : NvUtil_BufferToNoSignalDescData

Description : UTIL function to  Convert packed buffer to NVRAM_NOSIGNAL_DESC_DATA
******************************************************************************/
void NvUtil_BufferToNoSignalDescData(_in_ BYTE *data, _out_ NVRAM_NOSIGNAL_DESC_DATA *nosignal_desc_data);

/******************************************************************************
Function    : NvUtil_NoSignalDescDataToBuffer

Description : UTIL function to  Convert packed NVRAM_NOSIGNAL_DESC_DATA to buffer
******************************************************************************/
void NvUtil_NoSignalDescDataToBuffer(_out_ BYTE *data, _in_ NVRAM_NOSIGNAL_DESC_DATA *nosignal_desc_data);

/******************************************************************************
Function    : NvUtil_BufferToPeriodicRebootInfo

Description : UTIL function to  Convert packed buffer to NVRAM_PERIODIC_REBOOT_INFO
******************************************************************************/
void NvUtil_BufferToPeriodicRebootInfo(_in_ BYTE *data, _out_ NVRAM_PERIODIC_REBOOT_INFO *periodic_reboot_info);

/******************************************************************************
Function    : NvUtil_PeriodicRebootInfoToBuffer

Description : UTIL function to  Convert packed NVRAM_PERIODIC_REBOOT_INFO to buffer
******************************************************************************/
void NvUtil_PeriodicRebootInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_PERIODIC_REBOOT_INFO *periodic_reboot_info);

/******************************************************************************
Function    : NvUtil_BufferToChannelSegmentationInfo

Description : UTIL function to  Convert packed buffer to NVRAM_CHANNEL_SEGMENTATION_INFO
******************************************************************************/
void NvUtil_BufferToChannelSegmentationInfo(_in_ BYTE *data, _out_ NVRAM_CHANNEL_SEGMENTATION_INFO *channel_seg_info);

/******************************************************************************
Function    : NvUtil_ChannelSegmentationInfoToBuffer

Description : UTIL function to  Convert packed NVRAM_CHANNEL_SEGMENTATION_INFO to buffer
******************************************************************************/
void NvUtil_ChannelSegmentationInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_CHANNEL_SEGMENTATION_INFO *channel_seg_info);

#ifdef FEATURE_HDMI_CEC_SUPPORT
/******************************************************************************
Function    : NvUtil_BufferToHDMICECSettings

Description : UTIL function to convert packed buffer to
              NVRAM_HDMI_CEC_SETTINGS
******************************************************************************/
void NvUtil_BufferToHDMICECSettings(_in_ BYTE *data,
    _out_ NVRAM_HDMI_CEC_SETTINGS *cec_settings);

/******************************************************************************
Function    : NvUtil_HDMICECSettingsToBuffer

Description : UTIL function to convert NVRAM_HDMI_CEC_SETTINGS to packed
              buffer
******************************************************************************/
void NvUtil_HDMICECSettingsToBuffer(_out_ BYTE *data,
    _in_ const NVRAM_HDMI_CEC_SETTINGS *cec_settings);
#endif /* FEATURE_HDMI_CEC_SUPPORT */

/******************************************************************************
Function    : NvUtil_BufferToPAITTransponderListVersionInfo

Description : UTIL function to Convert packed buffer to NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO
******************************************************************************/
void NvUtil_BufferToPAITTransponderListVersionInfo(_in_ BYTE *data,
    _out_ NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info);

/******************************************************************************
Function    : NvUtil_PAITTransponderListVersionInfoToBuffer

Description : UTIL function to Convert packed NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO to buffer
******************************************************************************/
void NvUtil_PAITTransponderListVersionInfoToBuffer(_out_ BYTE *data,
    _in_ NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info);

#endif /* _NV_UTIL_H_*/

