/*******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file nvram.c
*  \brief This module validates data for each item by validating the checksum
*   and if the checksum is incorrect then reset the item
*
*  \author Kunal Kishor
*
*******************************************************************************/
/* System includes */
#include <string.h>
#include <stdlib.h>

/* Core includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apinvram.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "nvram.h"
#include "nvutil.h"
#include "nvreset.h"
#include "nvrecover.h"
#include "storage_config.h"
#include "storage_debug.h"
#include "client_cfg.h"
#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#define SINGLE_FRONT_END 1

typedef enum _ITEM_RECOVERED_LIST{
    ALL_ITEMS_OK        = 0,
    FEW_ITEMS_RECOVERED = 1,
    ALL_ITEMS_RECOVERED = 2
} ITEM_RECOVERED_LIST;

typedef struct _NVRAM_DISASTER_LIST
{
    ITEM_RECOVERED_LIST item_recovered;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    UBYTE nv_reset_item[E_NV_ALL_ITEM];
#else
    UBYTE nv_reset_item[NV_ALL_ITEM];
#endif
} NVRAM_DISASTER_LIST;


static NVRAM_DISASTER_LIST f_nvram_recovery_list;
static USHORT f_total_recovery = 0;

/* Reset the corrupted Favourite channel with default index*/
static void RecoverFavouritesChannels(void);
static void RecoverGeneralSettings(void);

static void RecoverActiveUser(void);

static void RecoverLastTunedChnanel(void);

static void RecoverXtvGeneralSettings(void);

static void RecoverScartSettings(void);

static void RecoverSATCRConfig(void);

#ifdef FEATURE_HDSUPPORT
static void RecoverHDSettings(void);
static void RecoverPbitDCVideoMode(void);
#endif

#ifdef FEATURE_AUTO_STANDBY
static void RecoverAutoStandbySettings(void);
#endif

static void RecoverIPConfigControl(void);

#ifdef FEATURE_REMOTE_BOOKING
static void RecoverRemoteConfig(void);
#endif

static void RecoverBissConfig(void);

#ifdef FEATURE_CALLER_ID_SUPPORT
static void RecoverCallerIDSettings(void);
#endif

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
static void RecoverOtherNetworkServices(void);
static void RecoverSubscriptionExpirationInfo(void);
static void RecoverLowBalanceInfo(void);
static void RecoverPrepaidServiceExpirationInfo(void);
static void ResetGeneralSettingsOnNvRamCorruption(void);
static void RecoverCustomOSDSettings(void);
static void RecoverAppMenuBlockConfig(void);
static void RecoverPPVConfiguration(void);
#ifdef FEATURE_HDSUPPORT
static void RecoverActiveVideoOutputPorts(void);
#endif /* FEATURE_HDSUPPORT */
static void RecoverCustomPlaybackControlSettings(void);
static void RecoverNVRAMCorruptionInfo(void);
static void RecoverNvRamVersionCorruption (void);

#ifdef FEATURE_TIME_BASED_BLOCK
static void RecoverTimeBasedBlockConfig(void);
#endif/*FEATURE_TIME_BASED_BLOCK*/
#ifdef ENABLE_ADV_REMIND_SUPPORT
static void RecoverReminderAttributes(void);
#endif /* ENABLE_ADV_REMIND_SUPPORT */
static void RecoverStartupServiceEx(void);
#endif
static void RecoverLNBConnectionConfig(void);


static void RecoverSystemSettings(void);

static void RecoverUserMonitering(void);

static void RecoverGirgitEMMSettings(void);

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
static void RecoverDUCfg(void);

static void RecoverDUDiagnostics(void);
#endif

static void RecoverScreenSaverSettings(void);

#ifdef FEATURE_PLUGGABLE_DEVICE
static void RecoverStorageDeviceInfo(void);

static void RecoverStorageDeviceControl(void);
#endif

static void RecoverThemeInfo(void);

static void RecoverFrontEndType(void);

static void RecoverInstallationMode(void);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
static void RecoverFrontEndConfiguration(void) ;
static void RecoverNetworkConnectionPath(void) ;
#endif

#ifdef FEATURE_PASSIVE_STANDBY
 static void RecoverPassiveStandbySetting(void);
#endif

#ifdef FEATURE_AUTO_FAVOURITES

 static void RecoverAutoSuppressedServices(void);

 static void RecoverFavGenreSuppressionList(void);
#endif

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
 static void RecoverReturnPathConfiguration(void);
#endif

 static void RecoverRegionInfo(void);

 static void MarkSetupNotDone (void);

#ifdef FEATURE_IP_PDL
static void RecoverPPCConfigControl(void);
#endif

static void RecoverEPGServiceListInfo(void);

static void RecoverMediaControl(void);

static void RecoverStartupService(void);

#ifdef FEATURE_GLOBAL_SEARCH
static void RecoverGlobalSearchHistory(void);
#endif

#ifdef FEATURE_AUTO_FAVOURITES
static void RecoverAutoFavConfiguration(void);
#endif

static void RecoverWifiInformation(void);
static void RecoverWifiAccessPointParams(void);

static void RecoverWishListItems(void);

static void RecoverUpnpDeviceSettings(void);

static void RecoverBTAdapterDeviceSettings(void);

static void RecoverRecommendationSettings(void);

static void RecoverEULASettings(void);

static void RecoverMOCASettings(void);

static void RecoverNUANCESettings(void);

static void RecoverGeneralSettingsEx(void);

#ifdef FEATURE_IP_SUPPORT
static STATUS RecoverOctServerInfo(void);
#endif
static void RecoverCUGEpgInfo(void);

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
static void RecoverQrcodeURLInformation(void);
#endif

static void RecoverServerURLInformation(void);

#ifdef FEATURE_EPG_ADS
static void RecoverEpgAdsConfig(void);
static void RecoverBootupAdConfig(void);
#endif

static void RecoverCustomServices(void);
static void RecoverBoxPurchaseMode(void);

#ifdef FEATURE_ACCOUNT_BALANCE
static void RecoverAccountBalanceInfo(void);
#endif /* FEATURE_ACCOUNT_BALANCE */

static void RecoverSDOSDSafeArea(void);
static STATUS GetFrontEndInfo(_out_ USHORT *num_of_front_end, _out_ ULONG *front_end_types);
static BOOLEAN IsOnlyIPFrontEndConfigured(void);
#ifdef FEATURE_SKIPPED_SERVICE
static void RecoverSkippedChannels(void);
#endif /* FEATURE_SKIPPED_SERVICE */

static void RecoverDynamicFontDownloadCfg(void);

#ifdef ERROR_PERSIST_MEDIUM_NVRAM
static void RecoverCriticalError(void);
#endif /* ERROR_PERSIST_MEDIUM_NVRAM */

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
static void RecoverMediaServerSettings(void);
#endif

static void RecoverWishListExItems(void);
static void RecoverStartUpServiceRef(void);
static void RecoverStartUpServEnableStatus(void);
static void RecoverPrimeTimeSettings(void);
static void RecoverEDIDConfig(void);
static void RecoverPIPSettings(void);
static void RecoverParentalSettings(void);
static void RecoverSatCRExtendedSettings(void);
static void RecoverAdultFiterSetting(void);
static void RecoverHouseholdInfo(void);
static void RecoverLocalPVRInfo(void);
static void RecoverDAIInfo(void);
static void RecoverOAuthInfo(void);
static void RecoverODUReprogramInfo(void);
static void RecoverRtnInfo(void);
static void RecoverDCSSLNBInfo(void);
static void RecoverOnScreenLangEnabled(void);
static void RecoverPeriodicRebootInfo(void);
static void RecoverNoSignalDescData(void);
static void RecoverChannelSegmentationInfo(void);
static void RecoverPAITTransponderListVersionInfo(void);
#ifdef FEATURE_HDMI_CEC_SUPPORT
static void RecoverCECSettings(void);
#endif /* FEATURE_HDMI_CEC_SUPPORT */
/*********************************************************************/

 void NvRecover_InitGlobal(void)
{
    memset(&f_nvram_recovery_list,0xFF,(size_t)sizeof(NVRAM_DISASTER_LIST));
    f_nvram_recovery_list.item_recovered = ALL_ITEMS_OK;
}


 void NvRecover_Run( void )
{
    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_Run :","Entry"));

    RecoverGeneralSettings();
    RecoverActiveUser();
    RecoverXtvGeneralSettings();
    NvRecover_DolbyDigitalSettings();
    RecoverLastTunedChnanel();
    NvRecover_EntryPoints();
    NvRecover_BlockedChannels();
    /* NV_FAVORITE_CHANNEL & NV_USER */
    RecoverFavouritesChannels();

    if (OK == NvRecover_BookedProgram())
    {
        NvRecover_AddItem(E_NV_BOOKED_PROGRAM);
    }

    NvRecover_CurrencyFormat();
    NvRecover_EPGBufferSettings();
    NvRecover_LNBConfigNetworkInfoNetworkConfig();
 #ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    RecoverOtherNetworkServices();
#endif
    RecoverScartSettings();
#ifdef FEATURE_HDSUPPORT
    RecoverHDSettings();
#endif
    RecoverSATCRConfig();
    NvRecover_AudioControl();
    RecoverIPConfigControl();
#ifdef FEATURE_AUTO_STANDBY
    RecoverAutoStandbySettings();
#endif
#ifdef FEATURE_REMOTE_BOOKING
    RecoverRemoteConfig();
#endif
    if (OK == NvRecover_BookedProgramHistory())
    {
        NvRecover_AddItem(E_NV_BOOKED_PROGRAM_HISTORY);
    }

    RecoverBissConfig();
#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
    RecoverDUCfg();
    RecoverDUDiagnostics();
#endif

#ifdef FEATURE_CALLER_ID_SUPPORT
    RecoverCallerIDSettings();
#endif
    if (OK == NvRecover_NvramCardSlotPPVData())
    {
        NvRecover_AddItem(E_NV_CARD_SLOT_PPVDATA);
    }

    RecoverUserMonitering();
    NvRecover_HomeTSRef();
    NvRecover_PinControl();
    NvRecover_SecondaryPinControl();

#ifdef FEATURE_IP_PDL
    RecoverPPCConfigControl();
#endif

#ifdef FEATURE_IP_SUPPORT
    if (OK == RecoverOctServerInfo())
    {
        NvRecover_AddItem(E_NV_OCT_SERVER_INFO);
    }
#endif

    RecoverThemeInfo();
    RecoverScreenSaverSettings();
#ifdef FEATURE_PLUGGABLE_DEVICE
    RecoverStorageDeviceInfo();
    RecoverStorageDeviceControl();
#endif
    RecoverFrontEndType();
    RecoverInstallationMode();

#ifdef FEATURE_PASSIVE_STANDBY
    RecoverPassiveStandbySetting();
#endif

    NvRecover_NITPassphrase();
    NvRecover_BATPassphrase();

#ifdef FEATURE_AUTO_FAVOURITES
    RecoverAutoSuppressedServices();
    RecoverFavGenreSuppressionList();
#endif

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
    RecoverReturnPathConfiguration();
#endif

    RecoverRegionInfo();
    NvRecover_UserProfileSettings();
    RecoverStartupService();
    RecoverMediaControl();
    RecoverEPGServiceListInfo();
#ifdef FEATURE_GLOBAL_SEARCH
    RecoverGlobalSearchHistory();
#endif
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    RecoverSubscriptionExpirationInfo();

    RecoverLowBalanceInfo();

    RecoverFrontEndConfiguration();

	RecoverNetworkConnectionPath();

    RecoverPrepaidServiceExpirationInfo();

    RecoverAppMenuBlockConfig();

    RecoverPPVConfiguration();
#endif

    RecoverGirgitEMMSettings();
    NvRecover_ProfileServiceList();
#ifdef FEATURE_AUTO_FAVOURITES
    RecoverAutoFavConfiguration();
#endif

    RecoverWifiInformation();
    RecoverWishListItems();
    RecoverWifiAccessPointParams();
    RecoverUpnpDeviceSettings();

    RecoverBTAdapterDeviceSettings();

    RecoverRecommendationSettings();

    RecoverEULASettings();

    RecoverMOCASettings();

    RecoverGeneralSettingsEx();

    RecoverCUGEpgInfo();

    RecoverServerURLInformation();

    RecoverSystemSettings();

    RecoverLNBConnectionConfig();

#ifdef FEATURE_EPG_ADS
    RecoverEpgAdsConfig();
    RecoverBootupAdConfig();
#endif

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    RecoverNVRAMCorruptionInfo();

#ifdef FEATURE_TIME_BASED_BLOCK
    RecoverTimeBasedBlockConfig();
#endif

    RecoverNvRamVersionCorruption ();

    RecoverCustomOSDSettings();
#ifdef FEATURE_HDSUPPORT
    RecoverActiveVideoOutputPorts();
#endif /* FEATURE_HDSUPPORT */
    RecoverCustomPlaybackControlSettings();

#ifdef FEATURE_ACCOUNT_BALANCE
    RecoverAccountBalanceInfo();
#endif /* FEATURE_ACCOUNT_BALANCE */

#ifdef ENABLE_ADV_REMIND_SUPPORT
    RecoverReminderAttributes();
#endif /* ENABLE_ADV_REMIND_SUPPORT */

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
    RecoverQrcodeURLInformation();
#endif

    RecoverStartupServiceEx();

    /* Keep this RESET always at END.
     * reset Entery point Index and GSA index if there is corruption has
     * happened in Entry point / Global search Structure */
    ResetGeneralSettingsOnNvRamCorruption();
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
    if (OK == NvRecover_UnifiedContentIdentifier())
    {
        NvRecover_AddItem(E_NV_UNIFIED_CONTENT_IDENTIFIER);
    }
#endif
    RecoverSDOSDSafeArea();
    RecoverCustomServices();
    RecoverBoxPurchaseMode();

#ifdef FEATURE_SKIPPED_SERVICE
    RecoverSkippedChannels();
#endif /* FEATURE_SKIPPED_SERVICE */
    RecoverDynamicFontDownloadCfg();

#ifdef ERROR_PERSIST_MEDIUM_NVRAM
	RecoverCriticalError();
#endif /* ERROR_PERSIST_MEDIUM_NVRAM */

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
RecoverMediaServerSettings();
#endif
    RecoverNUANCESettings();

    RecoverWishListExItems();
    RecoverStartUpServiceRef();
    RecoverStartUpServEnableStatus();
#ifdef FEATURE_HDSUPPORT
	RecoverPbitDCVideoMode();
#endif
    RecoverPrimeTimeSettings();
    RecoverPIPSettings();
    RecoverParentalSettings();
    RecoverSatCRExtendedSettings();
    RecoverEDIDConfig();
    RecoverAdultFiterSetting();
    RecoverHouseholdInfo();
    NvRecover_BlockedServiceCategoryList();
    NvRecover_IpcSwImageInfo();
    RecoverLocalPVRInfo();
    RecoverDAIInfo();
    RecoverOAuthInfo();
    RecoverODUReprogramInfo();
    RecoverRtnInfo();
    RecoverDCSSLNBInfo();
    RecoverOnScreenLangEnabled();
    RecoverPeriodicRebootInfo();
    RecoverNoSignalDescData();
    RecoverChannelSegmentationInfo();
    RecoverPAITTransponderListVersionInfo();
#ifdef FEATURE_HDMI_CEC_SUPPORT
    RecoverCECSettings();
#endif /* FEATURE_HDMI_CEC_SUPPORT */
}


STATUS NvRecover_GetItemList(ULONG *recovery_list, ULONG list_size)
{
    UBYTE tag = 0;

    memset(recovery_list, 0, (size_t)list_size);
    recovery_list[0] = f_nvram_recovery_list.item_recovered;

    for (tag = 1; tag < list_size -1; tag++)
        recovery_list[tag] = (ULONG)f_nvram_recovery_list.nv_reset_item[tag];

    return OK;
}

/* Recovered NVRAM_ItemId is Added in Disaster Recovery List.
  later on this list will be notified to Epg.					*/

 STATUS NvRecover_AddItem(E_NVRAM_ITEM_ID nv_item_id)
{
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT all_items = E_NV_ALL_ITEM;
#else
    USHORT all_items = NV_ALL_ITEM;

    /* Convert TLV Item ID to NON-TLV Item Id */
    nv_item_id = NvUtil_GetNonTLVItemIdFromTLVItemId(nv_item_id);
#endif

    if (nv_item_id > all_items)
        return ERROR;

    if (nv_item_id != all_items)
    {
        if ((f_nvram_recovery_list.nv_reset_item[nv_item_id] != (UBYTE)nv_item_id)
            && (f_nvram_recovery_list.item_recovered != CHECK_ALL_ITEMS_RECOVERED))
        {
        f_nvram_recovery_list.nv_reset_item[nv_item_id] = (UBYTE)nv_item_id;
        f_total_recovery++;
        f_nvram_recovery_list.item_recovered = (f_total_recovery == all_items)?
        CHECK_ALL_ITEMS_RECOVERED : CHECK_FEW_ITEMS_RECOVERED;
        }
    }
    else
    {
        f_nvram_recovery_list.item_recovered = CHECK_ALL_ITEMS_RECOVERED;
        f_total_recovery = all_items;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvRecover_AddItem "," nv_item_id %d", nv_item_id));
    return OK;
}

BOOLEAN NvRecover_IsAutoScanRequiredOnCorruption(void)
{
    BOOLEAN is_auto_scan_required = FALSE;
    UBYTE tag = E_NV_HEADER_INFO;

    if (f_nvram_recovery_list.item_recovered == CHECK_FEW_ITEMS_RECOVERED)
    {
       for (tag = 0; ((tag < E_NV_ALL_ITEM -1) &&
        (is_auto_scan_required == FALSE)) ; tag++)
       {
             switch (f_nvram_recovery_list.nv_reset_item[tag])
             {
            case E_NV_HEADER_INFO :             /*NoBreak - Fall Through*/
            case E_NV_GENERAL_SETTINGS :        /*NoBreak - Fall Through*/
            case E_NV_ENTRY_POINT :             /*NoBreak - Fall Through*/
            case E_NV_LNB_CONFIG :              /*NoBreak - Fall Through*/
            case E_NV_NETWORK_CONFIG :          /*NoBreak - Fall Through*/
            case E_NV_NETWORK_INFO :            /*NoBreak - Fall Through*/
            case E_NV_SATCR_CONFIG :            /*NoBreak - Fall Through*/
            case E_NV_ALL_ITEM :
                is_auto_scan_required = TRUE;
                break;
            default :
                break;
            }
       }
    }
    else if (f_nvram_recovery_list.item_recovered == CHECK_ALL_ITEMS_RECOVERED)
    {
        is_auto_scan_required = TRUE;
    }


   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvRecover_IsAutoScanRequiredOnCorruption",
    " is_auto_scan_required %d", is_auto_scan_required));
    return is_auto_scan_required;

}

BOOLEAN NvRecover_IsItemMarkedForRecovery(_in_ UBYTE tag)
{
    BOOLEAN item_marked_for_recovery = FALSE;

    if (f_nvram_recovery_list.item_recovered == CHECK_FEW_ITEMS_RECOVERED)
    {
        if (f_nvram_recovery_list.nv_reset_item[tag] == tag)
        {
            item_marked_for_recovery = TRUE;
        }
    }
    else if (f_nvram_recovery_list.item_recovered == CHECK_ALL_ITEMS_RECOVERED)
    {
        item_marked_for_recovery = TRUE;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvRecover_IsItemMarkedForRecovery",
     " tag %d item_marked_for_recovery %d", tag, item_marked_for_recovery));

    return item_marked_for_recovery;
}

BOOLEAN NvRecover_IsItemRecoved(void)
{
    BOOLEAN is_item_recoverd = FALSE;

    if (f_nvram_recovery_list.item_recovered != CHECK_ALL_ITEMS_OK)
    {
        is_item_recoverd = TRUE;
    }
    return is_item_recoverd;
}

static void RecoverODUReprogramInfo(void)
{
    STATUS status = ERROR;
    NV_ODU_REPROGRAM_INFO odu_reprogram_info = {0};

    status = NVRAM_GetODUReprogramInfo(&odu_reprogram_info);
    if((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverODUReprogramInfo","Item recovered"));
        NvReset_ODUReprogramInfo();
        NvRecover_AddItem(E_NV_ODU_REPROGRAM_INFO);
    }
}

static void RecoverRtnInfo(void)
{
    STATUS          status = ERROR;
    NVRAM_RTN_INFO  rtn_info = {0};

    status = NVRAM_GetRTNInfo(&rtn_info);
    if((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverRtnInfo","Item recovered"));
        NvReset_RTNInfo();
        NvRecover_AddItem(E_NV_RTN_INFO);
    }
}

static void RecoverDCSSLNBInfo(void)
{
    STATUS          status = ERROR;
    NVRAM_DCSS_LNB_INFO  dcss_info = {0};

    status = NVRAM_GetDCSSLNBINFO(&dcss_info);
    if((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverDCSSLNBInfo","Item recovered"));
        NvReset_DCSSLNBInfo();
        NvRecover_AddItem(E_NV_DCSS_LNB_INFO);
    }
}

static void RecoverPeriodicRebootInfo(void)
{
    STATUS status = ERROR;
    NVRAM_PERIODIC_REBOOT_INFO  periodic_reboot_info = {0};

    status = NVRAM_GetPeriodicRebootInfo(&periodic_reboot_info);

    if((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverPeriodicRebootInfo","Item recovered"));
        NvReset_PeriodicRebootInfo();
        NvRecover_AddItem(E_NV_PERIODIC_REBOOT_INFO);
    }
}

USHORT NvRecover_GetRecoveredListSize(void)
{
    return f_total_recovery;
}

static void RecoverGeneralSettings()
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    status = NVRAM_GetGeneralSettings(&general_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverGeneralSettings()", "Item Recovered"));
        NvReset_GeneralSettings(E_NV_ALL_FIELD_MASK);
        MarkSetupNotDone();
        NvRecover_AddItem(E_NV_GENERAL_SETTINGS);
    }
}

static void RecoverLNBConnectionConfig()
{
    STATUS status = ERROR;
    NVRAM_LNB_CONNECTION_CONFIG conn_config = {0};

    status = NVRAM_GetLNBConnectionConfig(&conn_config);

    if((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
         NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverLNBConnectionConfig()","Item Recovered"));
         NvReset_LNBConnectionConfig();
         NvRecover_AddItem(E_NV_LNB_CONNECTION_CONFIG);
    }
}

static void RecoverActiveUser()
{
    STATUS status = ERROR;
    NVRAM_ACTIVE_USER activeUser = {0};

    status = NVRAM_GetActiveUser(&activeUser);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverActiveUser()","Item Recovered"));
        NvReset_ResetActiveUser();
        NvRecover_AddItem(E_NV_ACTIVE_USER);
    }
}

static void RecoverXtvGeneralSettings()
{
    STATUS status = ERROR;
    NVRAM_XTV_GENERAL_SETTINGS xtv_settings = {0};

    status = NVRAM_GetXtvGeneralSettings(&xtv_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverXtvGeneralSettings() ","Item Recovered"));
        NvReset_XtvSettings(E_NV_ALL_FIELD_MASK);
        NvRecover_AddItem(E_NV_XTV_GENERAL_SETTINGS);
    }
}

 void NvRecover_DolbyDigitalSettings(void)
{
    STATUS status = ERROR;
    USHORT max_doly_dgtl_setting = 0;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings = {0};

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    max_doly_dgtl_setting = EPGE_NV_MAX_DOLBY_DIGITAL_SETTINGS;
#else
    if (CLIENT_Multi_Digital_Audio_Ports_Supported() == TRUE)
    {
        max_doly_dgtl_setting = 2;
    }
    else if (CLIENT_Dolby_Digital_Settings_Supported() == TRUE)
    {
        max_doly_dgtl_setting = 1;
    }
#endif

    if (max_doly_dgtl_setting > 0)
    {
        status = NVRAM_GetDolbyDigitalSettings(&dolby_digital_settings,
            (USHORT)STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NvRecover_DolbyDigitalSettings() ","Item Recovered"));
            NvReset_DolbySettings(STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
            NvRecover_AddItem(E_NV_DOLBY_DIGITAL_SETTINGS);
        }
    }

    if (max_doly_dgtl_setting > 1)
    {
        status = NVRAM_GetDolbyDigitalSettings(&dolby_digital_settings,
            (USHORT)STORAGE_DIGITAL_AUDIO_DEVICE_HDMI);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NvRecover_DolbyDigitalSettings()","Item Recovered"));
            NvReset_DolbySettings(STORAGE_DIGITAL_AUDIO_DEVICE_HDMI);
            NvRecover_AddItem(E_NV_DOLBY_DIGITAL_SETTINGS);
        }
    }
}

static void RecoverLastTunedChnanel()
{
    STATUS status = ERROR;
    NVRAM_LAST_TUNED_CHANNEL last_tuned_channel = {0};

    status = NVRAM_GetLastTunedChannel(&last_tuned_channel);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverLastTunedChnanel()","Item Recovered"));
        NvReset_LastTunedChannel();
        NvRecover_AddItem(E_NV_LAST_TUNED_CHANNEL);
    }
}

static void RecoverStartUpServiceRef(void)
{
    STATUS status = ERROR;
    NVRAM_STARTUP_SERVICE_REF default_service = {0};

    status = NVRAM_GetStartUpServiceRef(&default_service);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverStartUpServiceRef()","Item Recovered"));
            NvReset_StartUpServiceRef();
            NvRecover_AddItem(E_NV_STARTUP_SERVICE_REF);
    }
}

static void RecoverStartUpServEnableStatus(void)
{
    STATUS status = ERROR;
    NVRAM_STARTUP_SERVICE_ENABLE_STATUS startup_serv_status = {0};

    status = NVRAM_GetStartUpServRefEnableStatus(&startup_serv_status);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverStartUpServEnableStatus()","Item Recovered"));
            NvReset_StartUpServiceRefEnableStatus();
            NvRecover_AddItem(E_NV_STARTUP_SERVICE_ENABLE_STATUS);
    }
}

static void RecoverScartSettings()
{
    STATUS status = ERROR;
    NVRAM_SCART_SETTINGS scart_settings = {0};

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT max_scart_settings = EPGE_NV_SCART_SETTINGS;

    if (max_scart_settings > 0)
#endif
    {
        status = NVRAM_GetScartSettings(&scart_settings);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverScartSettings()","Item Recovered"));
            NvReset_ScartSettings();
            NvRecover_AddItem(E_NV_SCART_SETTINGS);
        }
    }
}

#ifdef FEATURE_HDSUPPORT
static void RecoverHDSettings()
{
    STATUS status = ERROR;
    NVRAM_HD_SETTINGS nvram_hd_settings = {0};

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT max_hd_setting = EPGE_NV_HD_SETTINGS;
    if (max_hd_setting > 0)
#endif
    {
        status = NVRAM_GetHDSettings(&nvram_hd_settings);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverHDSettings()","Item Recovered"));
            NvReset_HDSettings(E_NV_HD_SETTINGS);
            NvReset_AddItem(E_NV_HD_SETTINGS,0);
            NvRecover_AddItem(E_NV_HD_SETTINGS);
        }
    }
}
static void RecoverPbitDCVideoMode(void)
{
	STATUS status = ERROR;
	NVRAM_PBIT_DC_VIDEO_MODE video_mode = {0};

	status = NVRAM_GetPbitDCVideoMode(&video_mode);

	if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
	{
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverPbitDCVideoMode()","Item Recovered"));
			NvReset_PbitDCVideoMode();
			NvRecover_AddItem(E_NV_PBIT_DC_VIDEO_MODE);
	}
}
#endif

static void RecoverSATCRConfig()
{
    STATUS status = ERROR;
    USHORT idx = 0;
    NVRAM_SATCR_CONFIG nvram_satcr_settings = {0};

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    for(idx = 0 ; idx < EPGE_NV_SATCR_CONFIG; idx++)
#endif
    {
        status = NVRAM_GetSATCRConfig(&nvram_satcr_settings, idx);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverSATCRConfig()","Item Recovered"));
            NvReset_SATCRSettings(idx);
            MarkSetupNotDone();
            NvRecover_AddItem(E_NV_SATCR_CONFIG);
        }
    }
}

void NvRecover_AudioControl(void)
{
    STATUS status = ERROR;
    USHORT max_audio_ports = 0;
    NVRAM_AUDIO_CONTROL nvram_audio_control = {0};

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    max_audio_ports = EPGE_NV_MAX_AUDIO_PORTS;
#else
    if (CLIENT_Multi_Digital_Audio_Ports_Supported() == TRUE)
    {
        max_audio_ports = 2;
    }
    else if (CLIENT_Audio_Control_Supported() == TRUE)
    {
        max_audio_ports = 1;
    }
#endif

    if (max_audio_ports > 0)
    {
        status = NVRAM_GetAudioControl(&nvram_audio_control,(USHORT)STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NvRecover_AudioControl() ","Item Recovered"));
            NvReset_AudioControl(STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
            NvRecover_AddItem(E_NV_AUDIO_CONTROL);
        }
    }

    if (max_audio_ports > 1)
    {
        status = NVRAM_GetAudioControl(&nvram_audio_control, (USHORT)STORAGE_DIGITAL_AUDIO_DEVICE_HDMI);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NvRecover_AudioControl() ","Item Recovered"));
            NvReset_AudioControl(STORAGE_DIGITAL_AUDIO_DEVICE_HDMI);
            NvRecover_AddItem(E_NV_AUDIO_CONTROL);
        }
    }
}

#ifdef FEATURE_AUTO_STANDBY
static void RecoverAutoStandbySettings()
{
    STATUS status = ERROR;
    USHORT max_autostanby_config = EPGE_NV_MAX_AUTOSTANDBY_CONFIG;
    NVRAM_AUTO_STANDBY_SETTINGS nvram_auto_standby_settings = {0};

    if (max_autostanby_config > 0)
    {
        status = NVRAM_GetAutoStandbySettings(&nvram_auto_standby_settings);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverAutoStandbySettings()","Item Recovered"));
            NvReset_AutoStandbySettings(E_NV_ALL_FIELD_MASK);
            NvRecover_AddItem(E_NV_AUTO_STANDBY_SETTINGS);
        }
    }
}
#endif

static void RecoverIPConfigControl()
{
    STATUS status = ERROR;
    NVRAM_IPCONFIG_CONTROL nvram_ip_config = {0};
    USHORT nv_idx = 0;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT max_ip_config = EPGE_NV_IP_CONFIG;

    if (max_ip_config > 0)
#endif
    {
        for (nv_idx = 0; nv_idx < EPGE_NV_IP_CONFIG; nv_idx++)
        {
            status = NVRAM_GetIPConfigControl(&nvram_ip_config,nv_idx);
            if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverIPConfigControl()","Item Recovered"));
                NvReset_IPConfigControl();
                NvRecover_AddItem(E_NV_IPCONFIG_CONTROL);
            }
        }
    }
}

#ifdef FEATURE_REMOTE_BOOKING
static void RecoverRemoteConfig()
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT count = 0;
    USHORT num_remote_book = EPGE_NV_MAX_REMOTE_BOOKING;
    NVRAM_REMOTE_BOOK_CONFIG nv_remote_config = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverRemoteConfig "," num_remote_book [%d]",num_remote_book));
    for (count = 0 ; count < num_remote_book; count++)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverRemoteConfig "," count [%d]",count));
        status = NVRAM_GetRemoteConfig(&nv_remote_config , count);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverRemoteConfig ","index [%d]",count));
            nv_remote_config.cmd_id = 0;
            nv_remote_config.expiry_date = 0;
            NVRAM_PutRemoteConfig (&nv_remote_config , count);
            NvRecover_AddItem(E_NV_REMOTE_BOOKING);
        }
    }

#else

    NVRAM_REMOTE_BOOK_CONFIG nv_remote_config[SAFE_ARRAY_SIZE(EPGE_NV_MAX_REMOTE_BOOKING)] = {{0}};

    status = NVRAM_GetRemoteBookConfigList(nv_remote_config);
    if((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverRemoteConfig()","Item Recovered"));
        NvReset_RemoteBookResetCmdIdToDefault();
        NvRecover_AddItem(E_NV_REMOTE_BOOKING);
    }
#endif
}
#endif

static void RecoverBissConfig()
{
    STATUS status = ERROR;
    NVRAM_BISS_CONFIG  nvram_biss_config[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BISS_WORDS)] = {{0}};

    status = NVRAM_GetBissConfigList(nvram_biss_config);
    if((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverBissConfig()","Item Recovered"));
        NvReset_BissConfig();
        NvRecover_AddItem(E_NV_BISS_CONFIG);
    }
}

#ifdef FEATURE_CALLER_ID_SUPPORT
static void RecoverCallerIDSettings()
{
    STATUS status = ERROR;
    NVRAM_CALLER_ID_SETTINGS nvram_caller_id_settings = {0};

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT max_caller_id_setting = EPGE_NV_CALLER_ID_CONFIG;

    if (max_caller_id_setting > 0)
#endif

    {
        status = NVRAM_GetCallerIDSettings(&nvram_caller_id_settings);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," ResetCallerIDSettingsToDefault() ","Item Recovered"));
            NvReset_CallerIDSettingsToDefault();
            NvRecover_AddItem(E_NV_CALLER_ID);
        }
    }
}
#endif


#ifdef FEATURE_IP_PDL
static void RecoverPPCConfigControl(void)
{
    STATUS status = ERROR;
    NVRAM_PPCCONFIG_PARAMS nvram_ppc_config_params = {0};

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT max_ppcconfig_param = EPGE_NV_PPC_CONFIG;

    if (max_ppcconfig_param > 0)
#endif
    {
        status = NVRAM_GetPPCConfigParams( &nvram_ppc_config_params);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," ResetPPCConfigControl() ","Item Recovered"));
            NvReset_PPCConfigControl();
            NvRecover_AddItem(E_NV_PPCCONFIG_PARAMS);
        }
    }
}
#endif

#ifdef FEATURE_IP_SUPPORT
static STATUS RecoverOctServerInfo(void)
{
    STATUS nvram_status	= ERROR;
    STATUS status 		= ERROR;
    USHORT oct_server_index	= 0;
    USHORT max_oct_server_info = EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO;
    NVRAM_OCT_SERVER_INFO nvram_oct_server_info	= {0};
    NVRAM_OCT_SERVER_INFO def_nv_oct_server_info = {0};

    for (oct_server_index = 0; oct_server_index < max_oct_server_info; oct_server_index++)
    {
        nvram_status = NVRAM_GetOCTserverInfo(&nvram_oct_server_info, oct_server_index);
        if ((nvram_status == NSTATUS_ERROR_CSUM) || (nvram_status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverOctServerInfo() ","Item Recovered"));
            STORAGECONFIG_GetOCTServerInfo(oct_server_index, &def_nv_oct_server_info);
            nvram_status = NVRAM_PutOCTserverInfo(&def_nv_oct_server_info, oct_server_index);
            status = OK;
        }
    }

    return status;
}
#endif

static void RecoverUserMonitering()
{
    STATUS status = ERROR;
    NVRAM_USER_MONITORING_DATA nvram_user_monitoring = {0};

    status = NVRAM_GetUserMonitoring(&nvram_user_monitoring);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverUserMonitering","Item Recovered"));
        NvReset_UserMonitoring();
        NvRecover_AddItem(E_NV_USER_MONITORING);
    }
}

static void RecoverGirgitEMMSettings()
{
    STATUS status = ERROR;
    USHORT nv_idx = 0;
    USHORT emm_cfg_num = EPGE_NV_NUM_GIRGIT_EMM_CFG;
    NVRAM_GIRGIT_EMM nvram_girgit_emm = {0};

    for (nv_idx=0; nv_idx < emm_cfg_num; nv_idx++)
    {
        status = NVRAM_GetGirgitEMM(&nvram_girgit_emm, nv_idx);

        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverGirgitEMMSettings() ","Item Recovered"));
            NvReset_GirgitEMMSettings();
            NvRecover_AddItem(E_NV_GIRGIT_EMM_CFG);
        }
    }
}

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
static void RecoverDUCfg()
{
    STATUS status = ERROR;
    NVRAM_DU_CFG nvram_du_cfg = {0};

    status = NVRAM_GetDUCfg(&nvram_du_cfg);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverDUCfg() ","Item Recovered"));
        NvReset_DUSettings();
        NvRecover_AddItem(E_NV_DU_CFG);
    }
}

static void RecoverDUDiagnostics()
{
    STATUS status = ERROR;
    NVRAM_DU_DIAGNOSTICS nvram_du_diag  = {0};

    status = NVRAM_GetDUDiagnostics(&nvram_du_diag);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverDUDiagnostics() ","Item Recovered"));
        NvReset_DUDiagnostics( );
        NvRecover_AddItem(E_NV_DU_DIAGNOSTICS);
    }
}
#endif



static void RecoverScreenSaverSettings()
{
    STATUS status = ERROR;
    USHORT max_ss_setting = EPGE_NV_NUM_SCREENSAVER_SETTINGS;
    NVRAM_SCREENSAVER_SETTINGS nv_ss_settings = {0};

    if (max_ss_setting > 0)
    {
        status = NVRAM_GetScreenSaverSettings(&nv_ss_settings);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverScreenSaverSettings()","Item Recovered"));
            NvReset_ScreenSaverSettings();
            NvRecover_AddItem(E_NV_SCREENSAVER_SETTINGS);
        }
    }
}

#ifdef FEATURE_PLUGGABLE_DEVICE

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

static void RecoverStorageDeviceInfo()
{
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT num_st_device = EPGE_NV_MAX_STORAGE_DEVICE;
    NVRAM_STORAGE_DEVICE nv_storage_device = {0};

    for (count = 0; count < num_st_device; count++)
    {
        status = NVRAM_GetStorageDevice(&nv_storage_device , count);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," ResetStorageDevice()","Item Recovered"));
            nv_storage_device.product_id = NVRAM_ILLEGAL_LONG_VALUE;
            nv_storage_device.vendor_id = NVRAM_ILLEGAL_LONG_VALUE;
            nv_storage_device.time= NVRAM_ILLEGAL_LONG_VALUE;
            NVRAM_SetStorageDevice(&nv_storage_device ,count );
            NvRecover_AddItem(E_NV_STORAGE_DEVICE_INFO);
        }
    }
}

#else

static void RecoverStorageDeviceInfo(void)
{
    STATUS status = ERROR;
    UBYTE device_index = 0;
    NVRAM_STORAGE_DEVICE_LIST nv_storage_device_list = {0};

    if (CLIENT_IsStorageDeviceInfoEnabled() == TRUE)
    {

        status = NVRAM_GetStorageDeviceList(&nv_storage_device_list);
        if((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverStorageDeviceInfo()","Item Recovered"));
            for(device_index = 0; device_index < EPGE_NV_MAX_STORAGE_DEVICE; device_index++)
            {
                nv_storage_device_list.device[device_index].product_id = NVRAM_ILLEGAL_LONG_VALUE;
                nv_storage_device_list.device[device_index].vendor_id = NVRAM_ILLEGAL_LONG_VALUE;
                nv_storage_device_list.device[device_index].time = NVRAM_ILLEGAL_LONG_VALUE;
            }
            NVRAM_SetStorageDeviceList(&nv_storage_device_list);
            NvRecover_AddItem(E_NV_STORAGE_DEVICE_INFO);
        }
    }
}
#endif

static void RecoverStorageDeviceControl()
{
    STATUS status = ERROR;

    USHORT max_storage_device_cntrl = EPGE_NV_ENABLE_STORAGE_DEVICE_CONTROL;
    NVRAM_STORAGE_DEVICE_CONTROL nvram_storage_device_control = {0};

    if (max_storage_device_cntrl > 0)
    {
        status = NVRAM_GetStorageDeviceControl(&nvram_storage_device_control);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," ResetStorageDeviceControl()","Item Recovered"));
            NvReset_StorageDeviceControl();
            NvRecover_AddItem(E_NV_STORAGE_DEVICE_CONTROL);
        }
    }
}
#endif/* FEATURE_PLUGGABLE_DEVICE */

static void RecoverThemeInfo()
{
    STATUS status = ERROR;
    NVRAM_THEME_INFO nvram_theme_info = {0};

    status = NVRAM_GetThemeInfo(&nvram_theme_info);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverThemeInfo()","Item Recovered"));
        NvReset_ThemeInfo();
        NvRecover_AddItem(E_NV_THEME_INFO);
    }
}

static void RecoverFrontEndType()
{
    STATUS status = ERROR;
    USHORT max_front_type = EPGE_NV_ENABLE_FRONT_END_TYPE;
    NVRAM_FRONT_END_TYPE nvram_front_end_type = {0};

    if (max_front_type > 0)
    {
        status = NVRAM_GetFrontEndType(&nvram_front_end_type);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," ResetFrontEndType()","Item Recovered"));
            NvReset_FrontEndType();
            NvRecover_AddItem(E_NV_FRONT_END_TYPE);
        }
    }
}

static void RecoverInstallationMode()
{
    STATUS status = ERROR;
    NVRAM_INSTALLATION_MODE installation_mode = {0};

    status = NVRAM_GetInstallationMode(&installation_mode);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverInstallationMode()","Item Recovered"));
        NvReset_InstallationMode();
        NvRecover_AddItem(E_NV_INSTALLATION_MODE);
    }
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
static void RecoverFrontEndConfiguration(void)
{
    STATUS status = ERROR;
    USHORT count = 0 ;
    USHORT config_type = EPGE_NV_FRONTEND_CONFIG_TYPE;
    NVRAM_FRONTEND_CONFIGURATION nvram_frontend_config = {0};

    for ( count = 0 ; count < config_type ; count++ )
    {
        status = NVRAM_GetFrontEndConfiguration(count, &nvram_frontend_config);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverFrontEndConfiguration()","Item Recovered"));
            NvReset_FrontEndConfiguration() ;
            NvRecover_AddItem( E_NV_FRONTEND_CONFIGURATION );
        }
    }
}

static void RecoverNetworkConnectionPath(void)
{
    STATUS status = ERROR;
    USHORT count = 0 ;
    USHORT idx = 0;
    USHORT max_port = EPGE_NV_MAX_PORT;
    USHORT config_type = EPGE_NV_MAX_NETWORK_CONNECTION_PATH;
    NVRAM_NETWORK_CONNECTION_PATH nvram_path = {0};
    STORAGE_NETWORK_CONNECTION_PATH storage_config[EPGE_NV_MAX_NETWORK_CONNECTION_PATH] ;

    memset(storage_config, 0, (sizeof(STORAGE_NETWORK_CONNECTION_PATH)*EPGE_NV_MAX_NETWORK_CONNECTION_PATH));

    for ( count = 0 ; count < config_type ; count++ )
    {
        status = NVRAM_GetNetworkConnectionPath(count, &nvram_path);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM Recovery - RecoverNetworkConnectionPath()"," "));
            STORAGECONFIG_GetNetworkConnectionPath(storage_config);
            for(idx = 0; idx < max_port; idx++)
            {
                nvram_path.connection_type[idx] = storage_config[count].port_info[idx].connection_type;
            }
            NVRAM_SetNetworkConnectionPath(count,&nvram_path);
            NvRecover_AddItem( E_NV_NETWORK_CONNECTION_PATH );
        }
    }
}

#endif

#ifdef FEATURE_PASSIVE_STANDBY
static void RecoverPassiveStandbySetting()
{
    STATUS status = ERROR;
    NVRAM_PSB_SETTINGS psb_settings = {0};

    status = NVRAM_GetPassiveStandbySettings(&psb_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverPassiveStandbySetting()","Item Recovered"));
        NvReset_PassiveStandbySettings(E_NV_ALL_FIELD_MASK);
        NvRecover_AddItem(E_NV_PSB_SETTINGS);
    }
 }
#endif


#ifdef FEATURE_AUTO_FAVOURITES
static void RecoverAutoSuppressedServices()
{
    STATUS status = ERROR;
    USHORT svc_idx = 0;
    USHORT max_supp_servc = EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES;
    SERVICE_REF invalid_ser_ref = {0};

    if (max_supp_servc > 0)
    {
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
        NVRAM_AUTO_FAV_SUPPRESED_SERVICE nv_suppressed_svc = {0};

        for (svc_idx = 0 ; svc_idx < max_supp_servc; svc_idx++)
        {
            status = NVRAM_GetAutoFavSuppressService(&nv_suppressed_svc, svc_idx);
            if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverAutoSuppressedServices()","Item Recovered"));
                nv_suppressed_svc.service_id = invalid_ser_ref.service_id;
                nv_suppressed_svc.original_network_id = invalid_ser_ref.original_network_id;
                nv_suppressed_svc.transport_stream_id = invalid_ser_ref.transport_stream_id;
                NVRAM_PutAutoFavSuppressService(&nv_suppressed_svc ,svc_idx);
                NvRecover_AddItem(E_NV_AUTOFAV_SUPPRESSED_SVCS);
            }
        }
#else
        NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST  nv_suppressed_svc_list = {0, {{0}}};

        status = NVRAM_GetAutoFavServiceSuppressionList(&nv_suppressed_svc_list);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverAutoSuppressedServices()","Item Recovered"));

            for (svc_idx = 0; svc_idx < max_supp_servc; svc_idx++)
            {
                nv_suppressed_svc_list.svc_list[svc_idx] = invalid_ser_ref;
            }
            status = NVRAM_PutAutoFavServiceSuppressionList(&nv_suppressed_svc_list);
            NvRecover_AddItem(E_NV_AUTOFAV_SUPPRESSED_SVCS);
        }
#endif
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverAutoSuppressedServices"," status[%d]", status));

}

static void  RecoverFavGenreSuppressionList()
{
    STATUS status = ERROR;
    USHORT max_supp_genres = EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES;
    NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST nv_suppressed_genre_list = {0, 0, {0}};

    if (max_supp_genres > 0)
    {
        status = NVRAM_GetAutoFavGenreSuppressionList(&nv_suppressed_genre_list);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverFavGenreSuppressionList","Item Recovered"));
            NvReset_AutoFavSuppressedGenres();
            NvRecover_AddItem(E_NV_AUTOFAV_SUPPRESSED_GENRES);
        }
    }
}
#endif

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
static void RecoverReturnPathConfiguration()
{
    STATUS status = ERROR;
    NVRAM_RETURNPATH_CONFIG nvram_rpath_config_params = {0};

    status = NVRAM_GetReturnPathConfiguration(&nvram_rpath_config_params);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverReturnPathConfiguration","Item Recovered"));
        NvReset_ReturnPathConfiguration();
        NvRecover_AddItem(E_NV_RETURNPATH_CONFIG);
    }
}
#endif

static void RecoverRegionInfo()
{
    STATUS status = ERROR;
    NVRAM_REGION_INFO region_info = {0, 0, {{0}}};

    if (FALSE == CLIENT_IsOverrideCardRegionID())
        return;

    status = NVRAM_GetRegionInfo(&region_info);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverRegionInfo","Item Recovered"));
        NvReset_RegionInfo();
        NvRecover_AddItem(E_NV_REGION_INFO);
    }
}

/* Reset the corrupted Favourite channel with default index*/
void NvRecover_HomeTSRef(void)
{
    STATUS status = ERROR;
    BOOLEAN recovered = FALSE;
    USHORT ts_index = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT num_ts_ref = EPGE_NV_NUM_HOME_TS_REF;
#else
    USHORT num_ts_ref = EPGE_NV_MAX_ENTRY_POINTS;
#endif
    NVRAM_HOME_TS_REF nvram_ts_ref = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_HomeTSRef","Entry"));

    for (ts_index = 0; ts_index < num_ts_ref; ts_index++)
    {
        status = NVRAM_GetHomeTSRef(&nvram_ts_ref, ts_index);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            nvram_ts_ref._inuse_and_checksum = 0;
            nvram_ts_ref.nw_id = INVALID_NW_ID;
            nvram_ts_ref.ts_id = INVALID_TS_ID;
            status = NVRAM_PutHomeTSRef(&nvram_ts_ref, ts_index);
            recovered = TRUE;
        }
    }
    if (recovered == TRUE)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverHomeTSRef()","Item Recovered"));
        NvRecover_AddItem(E_NV_HOME_TS_REF);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_HomeTSRef ","Exit"));
}

/* Reset the corrupted Favourite channel with default index*/
static void RecoverFavouritesChannels(void)
{
    STATUS status = ERROR;
    USHORT user_index = 0;
    USHORT user_size = 0;
    NVRAM_USER user = {0};
    NVRAM_USER nv_user = {0};

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT fav_idx = 0;
    NVRAM_FAVORITE_CHANNEL fav_chanl= {0};

    for (fav_idx = 0; fav_idx < EPGE_NV_MAX_FAV_SERVICES; fav_idx++)
    {
        status = NVRAM_GetFavouriteChannel(&fav_chanl, fav_idx);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverFavouritesChannels","index[%d]", fav_idx));
            fav_chanl.pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
            fav_chanl.user_id = (UBYTE)ILLEGAL_USER_ID;
            /* Commit changes made to local variable, into NVRAM   */
            NVRAM_PutFavouriteChannel(&fav_chanl, fav_idx);
            NvRecover_AddItem(E_NV_FAVORITE_CHANNEL);
        }
    }

#else

    NVRAM_FAVORITE_CHANNEL fav_chanl[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    status = NVRAM_GetFavoriteList(fav_chanl);
    if((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverFavouritesChannels","Item Recovered"));
        NvReset_ResetFavouritesToDefault(E_NV_ALL_FIELD_MASK);
        NvRecover_AddItem(E_NV_FAVORITE_CHANNEL);
    }
#endif

    /* if favourite is reset, then check for users */
    if ((status != NSTATUS_ERROR_CSUM) && (status != NSTATUS_ERROR_EMPTY))
    {
        user_size = (USHORT) EPGE_NV_MAX_NUM_USERS;

        for (user_index = 0; user_index < user_size; user_index++)
        {
            status = NVRAM_GetUser(&user, user_index );
            if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NVRAM_PutUser" ,"index[%d]", user_index));
                STORAGECONFIG_GetUserConfig(user_index, &nv_user);
                NVRAM_PutUser(&nv_user, user_index );
            }
        }
    }
}

/* Reset the corrupted Blocked Channel */
void NvRecover_BlockedChannels(void)
{
    STATUS status = ERROR;
    USHORT idx = 0;
    NVRAM_BLOCKED_CHANNEL blocked_channel = {0};
    USHORT max_blocked_service = EPGE_NV_MAX_BLOCKED_SERVICES;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_BlockedChannels","Entry"));

    for (idx = 0; idx < max_blocked_service; idx++)
    {
        status = NVRAM_GetBlockedChannel(&blocked_channel, idx);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM Blocked Recovery "," LCN:%d status:%d", blocked_channel.pseudo_channel, status));
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NVRAM_PutBlockedChannel","index[%d]", idx));
            blocked_channel.pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
            /* Commit changes made to local variable, into NVRAM   */
            NVRAM_PutBlockedChannel(&blocked_channel, idx);
            NvRecover_AddItem(E_NV_BLOCKED_CHANNEL);
        }
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_BlockedChannels ","Exit"));
}

/* Reset the corrupted Blocked service category list */
void NvRecover_BlockedServiceCategoryList(void)
{
    STATUS status = ERROR;
    NVRAM_SERVICE_CATEGORY blocked_srv_cat[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES)] = {{0}};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_BlockedServiceCategoryList","Entry"));

    status = NVRAM_GetBlockedServiceCategoryList(blocked_srv_cat);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NvReset_ResetBlockedServiceCategoryToDefault();
        NvRecover_AddItem(E_NV_BLOCKED_SERVICE_CATEGORY);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_BlockedServiceCategoryList ","Exit"));
}

/* Reset the entry points which is corrupted*/
void NvRecover_EntryPoints(void)
{
    USHORT entrypoint_index = 0;
    BOOLEAN is_IP_FE_only_config = FALSE;
    STATUS status = ERROR;
    USHORT entry_point_count = EPGE_NV_MAX_ENTRY_POINTS;
    NVRAM_ENTRY_POINT default_entry_point = {0};
    NVRAM_ENTRY_POINT def_sat_entry_point = {0};
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_EntryPoints","Entry"));

    NVRAM_GetGeneralSettings(&general_settings);
    is_IP_FE_only_config = IsOnlyIPFrontEndConfigured();

    for (entrypoint_index = 0; (FALSE == is_IP_FE_only_config) &&
        (entrypoint_index < entry_point_count); entrypoint_index++)
    {
        /* write on the NVRAM the default satellite tuning data */
        status = NVRAM_GetEntryPoint (&default_entry_point, entrypoint_index);

        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            STORAGECONFIG_GetDefTuningParams(entrypoint_index, &def_sat_entry_point);
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NvRecover_EntryPoints","index[%d]", entrypoint_index));

            /* write on the NVRAM the default satellite tuning data */
            status = NVRAM_PutEntryPoint (&def_sat_entry_point, entrypoint_index);

            if (general_settings.startup_entry_point_index == entrypoint_index)
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NvRecover_EntryPoints","Item Recovered"));
                general_settings.startup_entry_point_index = CLIENT_DefaultStartupEntryPointIndex();
                NvReset_LNBConfigParamsToDefault();
                MarkSetupNotDone();
                NvRecover_AddItem(E_NV_ENTRY_POINT);
            }
        }
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_EntryPoints ","Exit"));
}

void NvRecover_EPGBufferSettings( void )
{
    STATUS status = ERROR;
    UBYTE *client_buffer = NULL ;
    USHORT idx = 0;
    USHORT num_epg_buff = EPGE_NV_MAX_EPG_BUFFER_SIZE;
    NVRAM_EPG_BUFFER  nv_epg_buffer = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_EPGBufferSettings","Entry"));
	client_buffer = CLIENT_GetDefaultEpgBuffer();

    for (idx = 0; idx < num_epg_buff; idx++)
    {
        status = NVRAM_GetEPGBuffer (&nv_epg_buffer, idx);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NVRAM_PutEPGBuffer()", "index[%d]",idx));
            nv_epg_buffer.epg_buff = client_buffer[idx];
            NVRAM_PutEPGBuffer(&nv_epg_buffer, idx);
            NvRecover_AddItem(E_NV_EPG_BUFFER);
        }
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_EPGBufferSettings ","Exit"));
}

/* check & recover NV_LNB_CONFIG/NETWORK INFO/NETWORK CONFIG */
void NvRecover_LNBConfigNetworkInfoNetworkConfig(void)
{
    UBYTE dd_tag = 0;
    UBYTE  mark_setupnotdone = FALSE;
    USHORT max_num = EPGE_NV_MAX_NETWORK_INFO ;
    USHORT nvram_index = 0 ;
    STATUS lnb_status = ERROR ;
    STATUS networkinfo_status = ERROR ;
    STATUS networkconfig_status = ERROR ;
    NVRAM_NETWORK_INFO nv_network_info = {0} ;
    NVRAM_NETWORK_CONFIG nv_network_config = {0} ;
    NVRAM_LNB_CONFIG nv_lnb_config = {0} ;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_LNBConfigNetworkInfoNetworkConfig","Entry"));

    /* Check if its a satellite box, then perform the default LNB config */

    dd_tag  = (UBYTE) CLIENT_EntryPointType();
    if ((FALSE == IsOnlyIPFrontEndConfigured()) && (dd_tag == SATELLITE_DELIVERY_TAG))
    {
        for (nvram_index=0; nvram_index < max_num; nvram_index++)
        {
            networkconfig_status = NVRAM_GetNetworkConfig(&nv_network_config, nvram_index);
            lnb_status = NVRAM_GetLNBConfig(&nv_lnb_config, nvram_index);
            networkinfo_status = NVRAM_GetNetworkInfo(&nv_network_info, nvram_index);

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," RecoverLNBConfigNetworkInfoNetworkConfig()"
                " lnb_status[0x%x] networkconfig_status[0x%x]", lnb_status, networkconfig_status));

            if ((lnb_status == NSTATUS_ERROR_CSUM) || (lnb_status == NSTATUS_ERROR_EMPTY)
                || (networkconfig_status == NSTATUS_ERROR_CSUM) || (networkconfig_status == NSTATUS_ERROR_EMPTY)
                || (networkinfo_status == NSTATUS_ERROR_CSUM) || (networkinfo_status == NSTATUS_ERROR_EMPTY))
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverLNBConfigNetworkInfoNetworkConfig() ","Item Recovered"));
                mark_setupnotdone = TRUE;
                break;
            }
        }
        if (mark_setupnotdone == TRUE)
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverLNBConfigNetworkInfoNetworkConfig()",
                "Reset LNBConfig/NetworkInfo/NetworkConfig() "));
            NvReset_LNBConfigParamsToDefault();
            MarkSetupNotDone();
            NvRecover_AddItem(E_NV_LNB_CONFIG);
            NvRecover_AddItem(E_NV_NETWORK_CONFIG);
            NvRecover_AddItem(E_NV_NETWORK_INFO);
        }
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_LNBConfigNetworkInfoNetworkConfig ","Exit"));
}

void NvRecover_CurrencyFormat(void)
{
    STATUS  status = ERROR;
    UBYTE currency_format_index = 0;
    UBYTE max_num = (UBYTE)EPGE_NV_NUM_CURRENCY_FORMAT;
    NVRAM_CURRENCY_FORMAT currency_format   = {0};

    for (currency_format_index = 0; currency_format_index < max_num; currency_format_index++)
    {
        status = NVRAM_GetCurrencyFormat(&currency_format,currency_format_index);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NvRecover_CurrencyFormat()","index[%d]",currency_format_index));
            STORAGECONFIG_CurrencyFormatInfoToDefault(&currency_format);
            NVRAM_PutCurrencyFormat(&currency_format,currency_format_index);
            NvRecover_AddItem(E_NV_CURRENCY_FORMAT);
        }
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_CurrencyFormat ","Exit"));
}

 void NvRecover_NITPassphrase(void)
{
    STATUS status = ERROR;
    UBYTE loop_count = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    UBYTE max_passphrase = (UBYTE)EPGE_NV_NUM_NIT_PASSPHRASE;
#else
    UBYTE max_passphrase = (UBYTE)EPGE_NV_MAX_PASS_PHRASE_COUNT;
#endif
    NVRAM_PASSPHRASE nv_passphrase = {0};
    NVRAM_PASSPHRASE passphrase = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_NITPassphrase","Entry"));

    if (FALSE == CLIENT_IsDynamicNITSigningEnabled())
        return;

    for (loop_count = 0; loop_count < max_passphrase; loop_count++)
    {
        status = NVRAM_GetNITPassphrase(&nv_passphrase, loop_count);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NVRAM_PutNITPassphrase()","index[%d]",loop_count));
            status = NVRAM_PutNITPassphrase(&passphrase, loop_count);
            NvRecover_AddItem(E_NV_NIT_PASSPHRASE);
        }
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_NITPassphrase ","Exit"));
}

void NvRecover_BATPassphrase(void)
{
    STATUS status = ERROR;
    UBYTE loop_count = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    UBYTE max_passphrase = (UBYTE)EPGE_NV_BAT_NUM_PASSPHRASE;
#else
    UBYTE max_passphrase = (UBYTE)EPGE_NV_MAX_PASS_PHRASE_COUNT;
#endif
    NVRAM_PASSPHRASE nv_passphrase = {0};
    NVRAM_PASSPHRASE passphrase = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_BATPassphrase","Entry"));

    if (FALSE == CLIENT_IsDynamicBATSigningEnabled())
        return;

    for (loop_count = 0; loop_count < max_passphrase; loop_count++)
    {
        status = NVRAM_GetBATPassphrase(&nv_passphrase, loop_count);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NVRAM_PutBATPassphrase()","index[%d]", loop_count));
            status = NVRAM_PutBATPassphrase(&passphrase, loop_count);
            NvRecover_AddItem(E_NV_BAT_PASSPHRASE);
        }
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_BATPassphrase ","Exit"));
}

/* Method to recover userprofile settings */
void NvRecover_UserProfileSettings()
{
    STATUS status = ERROR;
    USHORT user_index = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT max_user_profile = EPGE_NV_NUM_USER_PROFILE;
#else
    USHORT max_user_profile = EPGE_NV_MAX_NUM_USERS;
#endif
    NVRAM_USER_PROFILE nvram_user_profile = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_UserProfileSettings","Entry"));

    if (CLIENT_IsUserProfileEnabled() == TRUE)
    {
        for (user_index = 0; user_index < max_user_profile; user_index++)
        {
            status = NVRAM_GetUserProfileSetting(&nvram_user_profile, user_index);
            if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
            {
                status = NvReset_UserProfile(user_index, E_NV_ALL_FIELD_MASK);
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverUserProfileSettings ","user_index[%d] status[%d]", user_index, status));
                NvRecover_AddItem(E_NV_USER_PROFILE);
            }
        }
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverUserProfileSettings ","status[%d]",status));
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"Invalid UserProfile Setting ","status=[%d]",status));
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_UserProfileSettings ","Exit"));
}

void NvRecover_PinControl(void)
{
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT nv_index = 0;
    NVRAM_PIN_CONTROL nvram_pin_control = {0};
    STORAGE_NVRAM_PIN_CONTROL storage_nv_pin_control = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_PinControl","Entry"));
    storage_nv_pin_control.status =
    CLIENT_GetDefaultPinControl(&(storage_nv_pin_control.nvram_pin_control.num_tries_left),
    &(storage_nv_pin_control.nvram_pin_control.num_time_left));
    CLIENT_GetPinControlTypeOrder(&storage_nv_pin_control.no_of_items, (void**)&storage_nv_pin_control.item_type);

    if (storage_nv_pin_control.status == OK)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"RecoverPinControl"," no_of_items %d", storage_nv_pin_control.no_of_items));
        for (count = 0; count < storage_nv_pin_control.no_of_items; count++)
        {
            status = NvUtil_GetPinControlNvIndex(storage_nv_pin_control.item_type[count], &nv_index);
            if (status == OK)
            {
                status = NVRAM_GetPinControl(nv_index, &nvram_pin_control);
                if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverPinControl()",""));
                    if (storage_nv_pin_control.status == OK)
                    {
                        status = NVRAM_PutPinControl(nv_index, &storage_nv_pin_control.nvram_pin_control);
                        if (status == OK)
                        {
                            NvRecover_AddItem(E_NV_PIN_CONTROL);
                        }
                        else
                        {
                            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverPinControl ","NVRAM_PutPinControl returned ERROR"));
                        }
                    }
                    else
                    {
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverPinControl"," GetDefaultPinControl returned ERROR"));
                    }
                }
            }
            else
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverPinControl ","GetPinControlNVIndex returned ERROR"));
            }
        }
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverPinControl ","GetPinControlTypeOrder returned ERROR"));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_PinControl ","Exit"));
}

void NvRecover_SecondaryPinControl(void)
{
    USHORT counter = 0;
    USHORT max_entry = EPGE_NV_MAX_SECONDARY_PIN_CONTROL;
    STATUS status = ERROR;
    NVRAM_SECONDARY_PIN_CONTROL  nv_pin_control = {0};
    SEC_PIN_CONTROL_DATA sec_pin_control_data = {{0}};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_SecondaryPinControl","Entry"));
    for (counter = 0; counter < max_entry; ++counter)
    {
        status = NVRAM_GetSecondaryPinControl(&nv_pin_control, counter);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvRecover_SecondaryPinControl "," checksum status[%d]",
            status));

        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            STORAGECONFIG_GetSecPinControl (counter, &sec_pin_control_data);
            if (sec_pin_control_data.status[counter] == OK)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvRecover_SecondaryPinControl "," client[%d:%d:%d:%d][%d]",
                    sec_pin_control_data.nv_pin_info->password[0],
                    sec_pin_control_data.nv_pin_info->password[1],
                    sec_pin_control_data.nv_pin_info->password[2],
                    sec_pin_control_data.nv_pin_info->password[3],
                    sec_pin_control_data.nv_pin_info->pin_control_state));
                status = NVRAM_PutSecondaryPinControl(&sec_pin_control_data.nv_pin_info[counter], counter);
                NvRecover_AddItem(E_NV_SECONDARY_PIN_CONTROL);

            }
            else
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvRecover_SecondaryPinControl ",
                    " GetSecondaryPinControl fail "));
            }

        }
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_SecondaryPinControl ","Exit"));
}
/* To mark setup not done flag in nvram */
static void MarkSetupNotDone ( void )
{
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

    NVRAM_HEADER_INFO nv_hdr = { 0 };

    NVRAM_GetNvHeaderInfo(&nv_hdr);
    if(CLIENT_IsFirstTimeInstallationNeeded() == FALSE)
    {
        nv_hdr.setup_done = TRUE;
    }
    else
    {
        nv_hdr.setup_done = FALSE;
    }

    NVRAM_PutNvHeaderInfo(&nv_hdr);

#else

    NVRAM_VERSION nv_version = { 0 };

    NVRAM_GetVersion( &nv_version );
    if(CLIENT_IsFirstTimeInstallationNeeded() == FALSE)
    {
        nv_version.setup_done = TRUE;
    }
    else
    {
        nv_version.setup_done = FALSE;
    }

    NVRAM_PutVersion( &nv_version );

#endif
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM Recovery ","MarkSetupNotDone "));
}

static void RecoverEPGServiceListInfo(void)
{
    STATUS status = ERROR;
    USHORT max_epglist = EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT;
    NVRAM_EPG_SERVICE_LIST_INFO list_info = {0};

    if (max_epglist > 0)
    {
        status = NVRAM_GetEPGServiceListInfo(&list_info, max_epglist - 1);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverEPGServiceListInfo() ","Item Recovered"));
            NvReset_EPGServiceListInfo();
            NvRecover_AddItem(E_NV_EPG_SRV_LIST_INFO);
        }
    }
}

static void RecoverMediaControl(void)
{
    STATUS status= ERROR;
    USHORT max_medio_control = EPGE_NV_NUM_MEDIA_CONTROL;
    NVRAM_MEDIA_CONTROL media_control = {0};

    if (max_medio_control == 0)
        return;

    status = NVRAM_GetMediaControl(&media_control);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," ResetMediaControl() ","Item Recovered"));
        NvReset_MediaControl();
        NvRecover_AddItem(E_NV_MEDIA_CONTROL);
    }
}

static void RecoverStartupService(void)
{
    STATUS status= ERROR;
    USHORT max_startup_serv = EPGE_NV_NUM_STARTUP_SERVICE;
    NVRAM_STARTUP_SERVICE nv_startup_srv = {0};

    if (0 == max_startup_serv)
    {
        return;
    }

    status = NVRAM_GetStartUpService(&nv_startup_srv);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverStartupService()","Item Recovered"));
        NvReset_StartupService();
        NvRecover_AddItem(E_NV_STARTUP_SERVICE);
    }
}

#ifdef FEATURE_GLOBAL_SEARCH
static void RecoverGlobalSearchHistory(void)
{
    STATUS status = ERROR;
    USHORT count = 0;
    NVRAM_SEARCH_HISTORY search_history = {0,};
    NVRAM_GENERAL_SETTINGS general_settings = {0,};
    BOOLEAN is_reset_needed = FALSE;

    for (count = 0; count < EPGE_MAX_SEARCH_HISTORY_INFO; count++)
    {
        status = NVRAM_GetSearchHistory(&search_history, count);
        if((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," NVRAM_GetSearchHistory()"," index[%d]", count));
            memset(&search_history, 0, sizeof(NVRAM_SEARCH_HISTORY));
            NVRAM_PutSearchHistory(&search_history, count);
            NvRecover_AddItem(E_NV_GLOBAL_SEARCH_HISTORY);
            is_reset_needed = TRUE;
        }
    }

    if (is_reset_needed == TRUE)
    {
        /* Reset the list top index also, present in GENERAL_SETTINGS. */
        status = NVRAM_GetGeneralSettings(&general_settings);
        if (status == OK)
        {
            general_settings.top_of_search_history = NVRAM_ILLEGAL_HISTORY_TOP_INDEX;
            NVRAM_PutGeneralSettings(&general_settings);
        }
    }
}
#endif

/* Reset the corrupted Profile Service List */
void NvRecover_ProfileServiceList(void)
{
    BOOLEAN is_list_enabled = FALSE;
    STATUS status      = ERROR;
    USHORT nvram_index = 0;
    USHORT ch_index    = 0;
    BOOLEAN is_recovered  = FALSE;
    NVRAM_PROFILE_SERVICE_LIST profile_serv_list = {0};
    USHORT property_index = 0;
    UBYTE num_elements  = 0;
    PROFILE_PROPERTY_INFO* property_list = NULL;
    USHORT user_index = 0;
    USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

    status = CLIENT_GetUserPropertyList(&num_elements, (void**)&property_list);

    if (status == OK)
    {
        for (property_index = 0 ; property_index < num_elements; property_index++)
        {
            if (property_list[property_index].property_id == PROPERTY_ID_PROFILE_SERVICES)
            {
                is_list_enabled = TRUE;
                break;
            }
        }

        if (is_list_enabled == TRUE)
        {
            for (user_index = 0; user_index < EPGE_NV_MAX_NUM_USERS; user_index++)
            {
                if (property_list[property_index].default_value[user_index] != 0)
                {
                    status = NVRAM_GetProfileServiceList(&profile_serv_list, nvram_index );
                    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
                    {
                        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"Nvram Recovery - NVRAM_PutProfileServiceList", "index[%d]", nvram_index));
                        profile_serv_list.user_id =(UBYTE)user_index;
                        for (ch_index = 0; ch_index < max_num_profile_services; ch_index++)
                        {
                            profile_serv_list.pseudo_ch[ch_index] = ILLEGAL_CHANNEL_NUMBER;
                        }
                        status = NVRAM_PutProfileServiceList(&profile_serv_list, nvram_index );
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverProfileServiceList"," NVRAM_PutProfileServiceList status[%d]",status));
                        is_recovered = TRUE;
                    }
                    nvram_index++;
                }
            }
        }
    }

    if (is_recovered == TRUE)
    {
        NvRecover_AddItem(E_NV_PROFILE_SERVICE_LIST);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_ProfileServiceList ","Exit"));
}

STATUS NvRecover_BookedProgram(void)
{
#ifndef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    return ILLEGAL_FEATURE;
#else
    STATUS xstatus                      = XSTATUS_ERROR;
    STATUS bookedstatus                 = XSTATUS_ERROR;
    USHORT booked_program_index         = 0;
    NVRAM_BOOKED_PROGRAM booked_program = {0};

    for(booked_program_index = 0; booked_program_index< (UBYTE)EPGE_NV_NUM_ALLOWED_BOOKINGS ;booked_program_index++)
    {
        bookedstatus = NVRAM_GetBookedProgram(&booked_program, booked_program_index);
        if((bookedstatus == NSTATUS_ERROR_CSUM) || (bookedstatus == NSTATUS_ERROR_EMPTY))
        {
            xstatus = STORAGECONFIG_BookedProgramDataToDefault(&booked_program);
            bookedstatus = NVRAM_PutBookedProgram(&booked_program, booked_program_index);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NvRecover_RecoverNvramBookedProgram "," bookedstatus = %d \n",bookedstatus));
            xstatus = XSTATUS_OK;
        }

    }
    return xstatus;
#endif

}

STATUS NvRecover_BookedProgramHistory(void)
{
    STATUS bookedstatus                                 = XSTATUS_ERROR;
    STATUS xstatus                                      = XSTATUS_ERROR;
    USHORT booked_program_index                         = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT max_allowed_ppv_booking                      = TOTAL_BOOKED_PROGRAMS_HISTORY;
#else
    USHORT max_allowed_ppv_booking                      = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS;
#endif
    DVB_EVENT_REF dvb_event_ref                         = {0};
    NVRAM_BOOKED_PROGRAM_HISTORY booked_program_history = {0};

    for(booked_program_index = FIRST_NVRAM_PPV_SLOT; (booked_program_index - FIRST_NVRAM_PPV_SLOT) < max_allowed_ppv_booking ;booked_program_index++)
    {
        bookedstatus = NVRAM_GetBookedProgramHistory(&booked_program_history,booked_program_index);
        if((bookedstatus == NSTATUS_ERROR_CSUM) || (bookedstatus == NSTATUS_ERROR_EMPTY))
        {
            STORAGECONFIG_InitializeBookedProgramHistoryDataToDefault(&booked_program_history);
            bookedstatus = NVRAM_PutBookedProgramHistory(&booked_program_history,booked_program_index, &dvb_event_ref);
            xstatus = XSTATUS_OK;
        }
    }
    return xstatus;
}

STATUS NvRecover_NvramCardSlotPPVData(void)
{
    STATUS card_slot_status                     = XSTATUS_ERROR;
    STATUS xstatus                              = XSTATUS_ERROR;
    USHORT ppv_card_slot_index                  = 0;
    USHORT max_card_ppv_slot                    = (EPGE_NV_NUM_CARD_PPV_SLOT + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS);
    NVRAM_CARD_SLOT_PPVDATA card_ppv_data   = {0};

    for(ppv_card_slot_index = 0; ppv_card_slot_index < max_card_ppv_slot ;ppv_card_slot_index++)
    {
        card_slot_status = NVRAM_GetCardPPVData(&card_ppv_data,ppv_card_slot_index);

        if((card_slot_status == NSTATUS_ERROR_CSUM) || (card_slot_status == NSTATUS_ERROR_EMPTY))
        {
            NvReset_InitializeCardSlotPPVDataToDefault(&card_ppv_data);
            card_slot_status = NVRAM_PutCardPPVData(&card_ppv_data,ppv_card_slot_index);
            xstatus = XSTATUS_OK;
        }
    }
    return xstatus;
}

#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
STATUS NvRecover_UnifiedContentIdentifier(void)
{
    STATUS status                         = ERROR;
    USHORT slot_index                      = 0;
    USHORT total_slots    = TOTAL_CONTENT_IDENTIFIER;
    NVRAM_UNIFIED_CONTENT_IDENTIFIER nv_content_id  = {0};

    for(slot_index = 0; slot_index < total_slots ;slot_index++)
    {
        status = NVRAM_GetUnifiedContentIdentifier(&nv_content_id,slot_index);

        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            memset(&nv_content_id,0, sizeof(NVRAM_UNIFIED_CONTENT_IDENTIFIER));
            status = NVRAM_PutUnifiedContentIdentifier(&nv_content_id,slot_index);
        }
    }
    return status;
}
#endif

STATUS NvRecover_GetDisasterRecoveryItemList(_out_ LONG* recovery_item ,_in_ USHORT length)
{
    STATUS status = ERROR;
    USHORT idx = 0;
    ULONG item_id = 0;
    ULONG list_size = (ULONG)(length);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT all_items = E_NV_ALL_ITEM;
#else
    USHORT all_items = NV_ALL_ITEM;
#endif

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_GetDisasterRecoveryItemList","Entry"));

    if (recovery_item != NULL)
    {
        NvRecover_GetItemList((ULONG *)recovery_item , list_size);

        for (idx = 0; idx < length && idx < all_items; idx++)
        {
            item_id = recovery_item[idx];
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
            recovery_item[idx] = NvUtil_GetNonTLVItemIdFromTLVItemId(item_id);
#else
            recovery_item[idx] = item_id;
#endif
        }
        status = OK;
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NvRecover_GetDisasterRecoveryItemList","Exit"));

    return status;
}




#ifdef FEATURE_AUTO_FAVOURITES
static void RecoverAutoFavConfiguration(void)
{
    STATUS status= ERROR;
    NVRAM_AUTO_FAV_CONFIG nvram_auto_config_data = {0};

    if (EPGE_NV_NUM_AUTO_FAV_CONFIG == 0)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverAutoFavConfiguration"," Structure Not Supported"));
        return;
    }

    status = NVRAM_GetAutoFavConfig(&nvram_auto_config_data);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverAutoFavConfiguration()","Item Recovered"));
        NvReset_AutoFavConfiguration();
        NvRecover_AddItem(E_NV_AUTOFAV_CONFIG);
    }
}
#endif
static void RecoverWifiInformation(void)
{
    STATUS status = ERROR;
    NVRAM_WIFI_INFO nvram_wifi_info = { 0, };
    USHORT nv_index = 0;

    for(nv_index = 0; nv_index < EPGE_NV_WIFI_INFO_COUNT; nv_index++)
    {
        status = NVRAM_GetWifiInformation(&nvram_wifi_info, nv_index);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NvReset_WifiInfo(nv_index);
            NvRecover_AddItem(E_NV_WIFI_INFORMATION);
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ResetWifiInformation"," status[%d]", status));
}

static void RecoverWifiAccessPointParams(void)
{
    STATUS status = ERROR;
    NVRAM_WIFI_ACCESS_POINT_PARAMS nvram_wifi_ap_params = { 0, };

    status = NVRAM_GetWifiAccessPointParams(&nvram_wifi_ap_params);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NvReset_WifiAccessPointParams(E_NV_ALL_FIELD_MASK);
        NvRecover_AddItem(E_NV_WIFI_AP_SETTINGS);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverWifiAccessPointParams"," status[%d]", status));
}

static void RecoverWishListItems(void)
{
    STATUS status = ERROR;
    NVRAM_WISH_LIST_ITEM nvram_wish_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_WISH_LIST_SIZE)] = {{0}};

    status = NVRAM_GetWishList(nvram_wish_list);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NvReset_WishListItems();
        NvRecover_AddItem(E_NV_WISH_LIST);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverWishListItems"," status[%d]", status));
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
static void RecoverOtherNetworkServices(void)
{
    STATUS status = ERROR;
    USHORT serv_idx = 0;
    USHORT num_other_svc = EPGE_NV_MAX_OTHER_NETWORK_SERVICES;
    NVRAM_OTHER_NETWORK_SERVICE_INFO serv_info = {0};

    for (serv_idx = 0; serv_idx < num_other_svc; serv_idx++)
    {
        memset(&serv_info, 0, sizeof(NVRAM_OTHER_NETWORK_SERVICE_INFO));
        status = NVRAM_GetOtherNetworkService( &serv_info, serv_idx);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverOtherNetworkServices","index[%d]", serv_idx));
            NVRAM_PutOtherNetworkService(&serv_info,serv_idx);
            NvRecover_AddItem(E_NV_OTHER_NETWORK_SERVICE_INFO);
        }
    }
}

static void RecoverSubscriptionExpirationInfo(void)
{
    STATUS status= ERROR;
    USHORT max_subscrption_expiry = EPGE_NV_ENABLE_SUBSCRIPTION_EXPIRY;
    NVRAM_SUBSCRIPTION_EXPIRATION_INFO info = {0};

    if (max_subscrption_expiry == 0)
        return;

    status = NVRAM_GetSubscriptionExpirationInfo(&info);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverSubscriptionExpirationInfo()","Item Recovered"));
        NvReset_SubscriptionExpirationInfo();
        NvRecover_AddItem(E_NV_SUBSCRIPTION_EXPIRATION_INFO);
    }
}

static void RecoverLowBalanceInfo(void)
{
    STATUS status = ERROR;
    USHORT max_low_balance_info = EPGE_NV_MAX_LOW_BALANCE_INFO;
    NVRAM_LOW_BALANCE_INFO low_balance_info = {0};

    if (max_low_balance_info == 0)
        return;

    status = NVRAM_GetLowBalanceInfo(&low_balance_info);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverLowBalanceInfo()","Item Recovered"));
        NvReset_LowBalanceInfo();
        NvRecover_AddItem(E_NV_LOW_BALANCE_INFO);
    }
}

static void RecoverPrepaidServiceExpirationInfo(void)
{
    STATUS status = ERROR;
    USHORT max_expiry = EPGE_NV_ENABLE_PREPAID_SERVICE_EXPIRY;
    NVRAM_PREPAID_SERVICE_EXPIRATION info = {0};

    if (max_expiry == 0)
        return;

    status = NVRAM_GetPrepaidServiceExpirationInfo(&info);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverPrepaidServiceExpirationInfo()","Item Recovered"));
        NvReset_SubscriptionExpirationInfo();
        NvRecover_AddItem(E_NV_PREPAID_SERVICE_EXPIRATION_INFO);
    }
}

static void RecoverNVRAMCorruptionInfo(void)
{
    STATUS status= ERROR;
    NVRAM_CORRUPTION_INFO corruption_info = {0};

    if (EPGE_NV_NUM_DATA_CORRUPTION > 0)
    {
        status = NVRAM_GetCorruptionInfo(&corruption_info);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverNVRAMCorruptionInfo()","Item Recovered"));
            NvReset_NVRAMCorruptionInfo();
            NvRecover_AddItem(E_NV_DATA_CORRUPTION);
        }
    }
}

static void ResetGeneralSettingsOnNvRamCorruption(void)
{
    UBYTE tag = 0;
    ULONG field_reset_mask = 0;
    ULONG recovery_item[E_NV_ALL_ITEM -1] = {0};
    ULONG list_size = E_NV_ALL_ITEM -1;

    NvRecover_GetItemList(recovery_item , list_size);

    /*First ULONG value of recovery item is used to store the status
     of recovery items */
    if (recovery_item[tag] != CHECK_ALL_ITEMS_OK)
    {
        for (tag = 1; tag < E_NV_ALL_ITEM -1; tag++)
        {
            if (recovery_item[tag] == E_NV_ENTRY_POINT)
                field_reset_mask |= E_NV_GS_ENTRY_POINT_FIELD_MASK;

            if (recovery_item[tag] == E_NV_GLOBAL_SEARCH_HISTORY)
                field_reset_mask |= E_NV_GS_TOP_OF_SEARCH_HISTORY_MASK;
        }

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ResetGeneralSettingsOnNvRamCurruption ",
            "field_reset_mask=[%d]", field_reset_mask));
        NvReset_GeneralSettings(field_reset_mask);
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ResetGeneralSettingsOnNvRamCurruption ","All Item are proper"));
    }
}

static void RecoverNvRamVersionCorruption (void)
{
    NVRAM_HEADER_INFO nv_hdr = {0};
    STATUS status = OK;

    if (OK != NVRAM_GetNvHeaderInfo (&nv_hdr))
    {
        status = NvUtil_RecoverNvRamVersionCorruption ();
        NvRecover_AddItem(E_NV_HEADER_INFO);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverNvRamVersionCorruption ","status = [0x%x]", status));
}

static void RecoverCustomOSDSettings(void)
{
    STATUS status = ERROR;
    NVRAM_CUSTOM_OSD_SETTINGS osd_settings = {0};

    status = NVRAM_GetCustomOSDSettings(&osd_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"Nvram Recovery - RecoverCustomOSDSettings()","status[%d]",status));
        NvReset_CustomOSDSettings();
        NvRecover_AddItem(E_NV_CUSTOM_OSD_SETTINGS);
    }
}
static void RecoverAppMenuBlockConfig(void)
{
    STATUS status= ERROR;
    NVRAM_APP_MENU_BLOCK_CONFIG block_config = {0};

    status = NVRAM_GetAppMenuBlockConfig(&block_config);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverAppMenuBlockConfig()","Item Recovered"));
        NvReset_AppMenuBlockConfig();
        NvRecover_AddItem(E_NV_APP_MENU_BLOCK_CONFIG);
    }
}
static void RecoverPPVConfiguration(void)
{
    STATUS status = ERROR;
    NVRAM_PPV_CONFIGURATION nvram_ppv_config = {0};

    status = NVRAM_GetPPVConfiguration(&nvram_ppv_config);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverPPVConfiguration()","Item Recovered"));
        NvReset_PPVConfig();
        NvRecover_AddItem(E_NV_PPV_CONFIGURATION);
    }
}

static void RecoverEpgPrefLangSettings(void)
{
    STATUS status = ERROR;
    NVRAM_EPG_PREF_LANG_SETTINGS epg_pref_lang_settings = {0};

    status = NVRAM_GetEPGPrefLangSettings(&epg_pref_lang_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"Nvram Recovery - RecoverCustomOSDSettings()","status[%d]",status));
        NvReset_EpgPrefLangSettings();
        NvRecover_AddItem(E_NV_EPG_PREF_LANG_SETTINGS);
    }
}

#ifdef FEATURE_HDSUPPORT
static void RecoverActiveVideoOutputPorts(void)
{
    STATUS status = ERROR;
    NVRAM_ACTIVE_VIDEO_OUTPUT_PORT video_ports = {0};

    status = NVRAM_GetActiveVideoOutputPorts(&video_ports);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverActiveVideoOutputPorts()","Item Recovered"));
        NvReset_ActiveVideoOutputPorts();
        NvRecover_AddItem(E_NV_ACTIVE_VIDEO_OUTPUT_PORT);
    }
}
#endif /* FEATURE_HDSUPPORT */
static void RecoverCustomPlaybackControlSettings(void)
{
    STATUS status = ERROR;
    NVRAM_PLAYBACK_CONTROL_SETTINGS playback_control_settings = {0};

    status = NVRAM_GetPlaybackControlSettings(&playback_control_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverCustomPlaybackControlSettings","Item Recovered"));
        NvReset_CustomPlaybackControlSettings(E_NV_ALL_FIELD_MASK);
        NvRecover_AddItem(E_NV_PLAYBACK_CONTROL);
    }
}
#ifdef FEATURE_TIME_BASED_BLOCK
static void RecoverTimeBasedBlockConfig(void)
{
    STATUS status = ERROR;
    NVRAM_TIME_BASED_BLOCKED_CONFIG time_based_block_config = {0};
    USHORT slot_index = 0;

    for(slot_index = 0; slot_index < EPGE_NV_NUM_TIME_BASED_BLOCK_CONFIG ;slot_index++)
    {
        status = NVRAM_GetTimeBasedBlockConfig(&time_based_block_config,slot_index);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverTimeBasedBlockConfig()",""));
            NvReset_TimeBasedBlockConfig();
            NvRecover_AddItem(E_NV_TIME_BASED_BLOCK_CONFIG);
            break;
        }
    }
}
#endif/*FEATURE_TIME_BASED_BLOCK*/

#ifdef FEATURE_ACCOUNT_BALANCE
static void RecoverAccountBalanceInfo(void)
{
    STATUS status = ERROR;
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
    NVRAM_ACCOUNT_BALANCE_INFO_EX nvram_balance_info = {0};
    status = NVRAM_GetAccountBalanceInfoEx(&nvram_balance_info);
	if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverAccountBalanceInfoEx","Item Recovered"));
        NvReset_AccountBalanceInfoEx();
        NvRecover_AddItem(E_NV_ACCOUNT_BALANCE_INFO_EX);
    }
#else
    NVRAM_ACCOUNT_BALANCE_INFO nvram_balance_info = {0};

    status = NVRAM_GetAccountBalanceInfo(&nvram_balance_info);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverAccountBalanceInfo","Item Recovered"));
        NvReset_AccountBalanceInfo();
        NvRecover_AddItem(E_NV_ACCOUNT_BALANCE_INFO);
    }
#endif
}
#endif /* FEATURE_ACCOUNT_BALANCE */

#ifdef ENABLE_ADV_REMIND_SUPPORT
static void RecoverReminderAttributes(void)
{
    STATUS status = ERROR;
    NVRAM_REMINDER_ATTRIBUTES reminder_attributes = {0};

    status = NVRAM_GetReminderAttributes(&reminder_attributes);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverReminderAttributes","Item Recovered"));
        NvReset_ReminderAttributes();
        NvRecover_AddItem(E_NV_REMINDER_ATTRIBUTES);
    }
}
#endif /* ENABLE_ADV_REMIND_SUPPORT */
static void RecoverStartupServiceEx(void)
{
    STATUS status= ERROR;
    USHORT max_startup_serv = EPGE_NV_NUM_STARTUP_SERVICE_EX;
    NVRAM_STARTUP_SERVICE_EX nv_startup_srv = {0};

    if (0 == max_startup_serv)
    {
        return;
    }

    status = NVRAM_GetStartUpServiceEx(&nv_startup_srv);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
            "Nvram Recovery - RecoverStartupServiceEx()","Item Recovered"));
        NvReset_StartupServiceEx();
        NvRecover_AddItem(E_NV_STARTUP_SERVICE_EX);
    }
}
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT*/

static void RecoverSystemSettings(void)
{
    STATUS status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    status = NVRAM_GetSystemSettings(&nvram_system_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverSystemSettings() ","Item Recovered"));
        NvReset_SystemSettings(E_NV_ALL_FIELD_MASK);
        NvRecover_AddItem(E_NV_SYSTEM_SETTINGS);
    }
}

static void RecoverUpnpDeviceSettings(void)
{
    STATUS status= ERROR;
    NVRAM_UPNP_DEVICE_SETTINGS upnp_settings = {0};

    if (EPGE_NV_NUM_UPNP_DEVICE_CFG == 0)
        return;

    status = NVRAM_GetUpnpDeviceSetings(&upnp_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," ResetMediaControl() ","Item Recovered"));
        NvReset_UpnpDeviceSettings(E_NV_ALL_FIELD_MASK);
        NvRecover_AddItem(E_NV_UPNP_DEVICE_SETTINGS);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverUpnpDeviceSettings ","status[%d]", status));
}


static void RecoverBTAdapterDeviceSettings(void)
{
    STATUS status= ERROR;
    NVRAM_BT_ADAPTER_DEVICE_SETTINGS bt_adapter_device_settings = {0};

    if (EPGE_NV_NUM_BT_ADAPTER_DEVICE_CFG == 0)
        return;

    status = NVRAM_GetBTAdapterDeviceSettings(&bt_adapter_device_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," ResetMediaControl() ","Item Recovered"));
        NvReset_BTAdapterDeviceSettings(E_NV_ALL_FIELD_MASK);
        NvRecover_AddItem(E_NV_BT_ADAPTER_DEVICE_SETTINGS);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverBTAdapterDeviceSettings ","status[%d]", status));
}

static void RecoverRecommendationSettings(void)
{
    STATUS status= ERROR;
    NVRAM_RECOMMENDATION_SETTINGS recommendation_settings = {0};

    if (EPGE_NV_NUM_RECOMMENDATION_SETTINGS == 0)
        return;

    status = NVRAM_GetRecommendationSettings(&recommendation_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverRecommendationSettings() ","Item Recovered"));
        NvReset_RecommendationSettings(E_NV_ALL_FIELD_MASK);
        NvRecover_AddItem(E_NV_RECOMMENDATION_SETTINGS);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverRecommendationSettings ","status[%d]", status));
}

/* EULA - End User License Agreement */
static void RecoverEULASettings(void)
{
    STATUS nvram_status= ERROR;
    USHORT eula_settings_index= 0;
    USHORT num_eula_settings = EPGE_NV_NUM_EULA_SETTINGS;
    NVRAM_EULA_SETTINGS eula_settings= {0};

    if (EPGE_NV_NUM_EULA_SETTINGS == 0)
        return;

    for (eula_settings_index = 0; eula_settings_index < num_eula_settings; eula_settings_index++)
    {
        nvram_status = NVRAM_GetEULASettings(eula_settings_index, &eula_settings);
        if ((nvram_status == NSTATUS_ERROR_CSUM) || (nvram_status == NSTATUS_ERROR_EMPTY))
        {
            memset(&eula_settings, 0x00, sizeof(NVRAM_EULA_SETTINGS));
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
                    " RecoverEULASettings() ","Item Recovered eula_settings_index[%d]", eula_settings_index));
            STORAGECONFIG_EULASettings(eula_settings_index, &eula_settings);
            nvram_status = NVRAM_PutEULASettings(eula_settings_index, &eula_settings);
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
           "RecoverEULASettings ","status[%d]", nvram_status));

}

static void RecoverMOCASettings(void)
{
    STATUS status= ERROR;
    NVRAM_MOCA_SETTINGS moca_settings = {0};

    if (EPGE_NV_NUM_MOCA_SETTINGS == 0)
        return;

    status = NVRAM_GetMOCASettings(&moca_settings);

    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverMOCASettings() ","Item Recovered"));
        NvReset_MOCASettings(E_NV_ALL_FIELD_MASK);
        NvRecover_AddItem(E_NV_MOCA_SETTINGS);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverMOCASettings ","status[%d]", status));
}

static void RecoverNUANCESettings(void)
{
    STATUS status = ERROR;
    NVRAM_NUANCE_SETTINGS nvram_nuance_settings     = {0,{0},{0}};

    if (EPGE_NV_NUM_NUANCE_SETTINGS == 0)
        return;

    status = NVRAM_GetNUANCESettings(&nvram_nuance_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverNUANCESettings() ","Item Recovered"));
        NvReset_NUANCESettings(E_NV_ALL_FIELD_MASK);
        NvRecover_AddItem(E_NV_NUANCE_SETTINGS);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverNUANCESettings ","status[%d]", status));

}
static void RecoverGeneralSettingsEx(void)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};

    status = NVRAM_GetGeneralSettingsEx(&general_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverGeneralSettingsEx()","Item Recovered"));
        NvReset_GeneralSettingsEx(E_NV_ALL_FIELD_MASK);
        NvRecover_AddItem(E_NV_GENERAL_SETTINGS_EX);
    }
}

static void RecoverCUGEpgInfo(void)
{
    STATUS status = ERROR;
    NVRAM_CUG_EPG_INFO nv_cug_epg_info = {0};

    status = NVRAM_GetCUGGroupInfo(&nv_cug_epg_info);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverCUGEpgInfo()","Item Recovered"));
        NvReset_CUGEpgInfo();
        NvRecover_AddItem(E_NV_CUG_EPG_INFO);
    }
}

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
static void RecoverQrcodeURLInformation(void)
{
    STATUS status = ERROR;
    NVRAM_QRCODE_URL_INFO nv_qrcode_url_info = {0};

    status = NVRAM_GetQrcodeURL(&nv_qrcode_url_info);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverQrcodeURLInformation()","Item Recovered"));
        NvReset_QrcodeURLInformation();
        NvRecover_AddItem(E_NV_QRCODE_URL_INFO);
    }
}
#endif

static void RecoverServerURLInformation(void)
{
    STATUS status = ERROR;
    USHORT config_size = 0;
    USHORT server_url_index = 0;
    SERVER_URL_INFO *server_url_config = NULL;
    NVRAM_SERVER_URL_INFO nv_server_url_info = {0};
    USHORT url_len = EPGE_MAX_SERVER_URL_LEN;

    status = CLIENT_GetDefaultServerURLConfig((void**)&(server_url_config), &(config_size));

    if ((status == OK) && (config_size <= EPGE_NV_MAX_SERVER_URL_INFO_COUNT))
    {
        for (server_url_index =0; server_url_index < config_size; server_url_index ++)
        {
            status = NVRAM_GetServerURL(&nv_server_url_info, server_url_index);
            if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverServerURLInformation()","Item Recovered"));
                memcpy(nv_server_url_info.url,server_url_config[server_url_index].url,url_len);
                status = NVRAM_PutServerURL(&nv_server_url_info,server_url_index);
                NvRecover_AddItem(E_NV_SERVER_URL_INFO);
            }
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverServerURLInformation ","status = [0x%x]", status));
}

#ifdef FEATURE_EPG_ADS
static void RecoverEpgAdsConfig(void)
{
    STATUS status = ERROR;
    NVRAM_EPG_ADS_CONFIG  epg_ads_config = {0};

    status = NVRAM_GetEpgAdsConfig(&epg_ads_config);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverEpgAdsConfig() ","Item Recovered"));
        NvReset_EpgAdsConfig();
        NvRecover_AddItem(E_NV_EPG_ADS_CONFIG);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverEpgAdsConfig ","status[%d]", status));
}

static void RecoverBootupAdConfig(void)
{
    STATUS status = ERROR;
    NVRAM_BOOTUP_AD_CONFIG  bootup_ad_config = {0};

    status = NVRAM_GetBootupAdConfig(&bootup_ad_config);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverBootupAdConfig() ","Item Recovered"));
        NvReset_BootupAdConfig();
        NvRecover_AddItem(E_NV_BOOTUP_AD_CONFIG);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverBootupAdConfig ","status[%d]", status));
}
#endif

static void RecoverDynamicFontDownloadCfg(void)
{
    STATUS status = ERROR;
    NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG font_download_config = {0};

    status = NVRAM_GetDynamicFontDownloadCfg(&font_download_config);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVram Recovery - NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG() "," "));
        NvReset_DynamicFontDownloadCfg();
        NvRecover_AddItem(E_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG ","status[%d]", status));
}

static void RecoverCustomServices(void)
{
    STATUS status = ERROR;
    CUSTOM_SERVICE *custom_serv = NULL;
    NVRAM_CUSTOM_SERVICE nv_custom_serv = {0};
    UBYTE indx = 0;
    UBYTE max_custom_serv = EPGE_NV_MAX_CUSTOM_SERVICES;

    for (indx = 0; indx < max_custom_serv; indx++)
    {
        status = NVRAM_GetCustomService(indx, &nv_custom_serv);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverCustomServices() ","Item Recovered" ));
            custom_serv = (CUSTOM_SERVICE *)CLIENT_GetCustomService(indx);
            if (NULL != custom_serv)
            {
                nv_custom_serv.purpose = custom_serv->purpose;
                nv_custom_serv.id_type = custom_serv->id_type;
                nv_custom_serv.service_identifier = custom_serv->service_identifier;

                NVRAM_PutCustomService(indx, &nv_custom_serv);
                NvRecover_AddItem(E_NV_CUSTOM_SERVICE);
            }
        }
    }
     NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverCustomServices ","status[%d]", status));
}

static void RecoverBoxPurchaseMode(void)
{
    STATUS status = ERROR;
    NVRAM_BOX_PURCHASE_MODE nv_box_mode = {0};

    status = NVRAM_GetBoxPurchaseMode(&nv_box_mode);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverBoxPurchaseMode() ","Item Recovered"));
        NvReset_BoxPurchaseMode();
        NvRecover_AddItem(E_NV_BOX_PURCHASE_MODE);
    }
}

static void RecoverSDOSDSafeArea(void)
{
    STATUS status = ERROR;
    NVRAM_SD_OSD_SAFE_AREA sd_osd_area = {0};

    status = NVRAM_GetSDOSDSafeArea(&sd_osd_area);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverSDOSDSafeArea() ","Item Recovered"));
        NvReset_SDOSDSafeArea();
        NvRecover_AddItem(E_NV_SD_OSD_SAFE_AREA);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverSDOSDSafeArea ","status[%d]", status));
}

#ifdef FEATURE_SKIPPED_SERVICE
/* Reset the corrupted skipped channel to default*/
static void RecoverSkippedChannels(void)
{
    STATUS status = ERROR;
    USHORT idx = 0;
    NVRAM_SKIPPED_CHANNEL skipped_channel= {0};
    USHORT max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;

    for (; idx < max_skipped_services; ++idx)
    {
        status = NVRAM_GetSkippedChannel(&skipped_channel, idx);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvRecover_SkippedChannels","index[%d]", idx));
            skipped_channel.user_id = (UBYTE)ILLEGAL_USER_ID;
            skipped_channel.pseudo_ch = ILLEGAL_CHANNEL_NUMBER;

            /* Commit changes made to local variable, into NVRAM   */
            NVRAM_PutSkippedChannel(&skipped_channel, idx);
            NvRecover_AddItem(E_NV_SKIPPED_CHANNEL);
        }
    }
}
#endif /* FEATURE_SKIPPED_SERVICE */

static STATUS GetFrontEndInfo(_out_ USHORT *num_of_front_end, _out_ ULONG *front_end_types)
{
    STATUS status = ERROR;
    NVRAM_FRONT_END_TYPE nv_front_end_type = {0};

    status = NVRAM_GetFrontEndType(&nv_front_end_type);
    if (OK == status)
    {
        (void)NvUtil_MapFrontEndType(&nv_front_end_type);
        status = NvUtil_NvFETypesToFEArray(nv_front_end_type, front_end_types, num_of_front_end);
    }
    return status;
}

static BOOLEAN IsOnlyIPFrontEndConfigured(void)
{
    USHORT num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    BOOLEAN is_ip_fe_only_config = FALSE;

    if (OK == GetFrontEndInfo(&num_of_front_end, front_end_types))
    {
        if ((SINGLE_FRONT_END == num_of_front_end) && (front_end_types[0] == IP_FRONTEND))
        {
            /* If front end type is greater than 1 it means one of the front end type
             will have entry points. So if entry points are corrupted needs to reset */
            is_ip_fe_only_config = TRUE;
        }
    }
    else if (IP_DELIVERY_TAG == CLIENT_EntryPointType())
    {
        is_ip_fe_only_config = TRUE;
    }
    return is_ip_fe_only_config;
}


#ifdef ERROR_PERSIST_MEDIUM_NVRAM
/* Reset the corrupted critical error to default*/
static void RecoverCriticalError(void)
{
    STATUS status 								= ERROR;
	NVRAM_CRITICAL_ERROR nvram_critical_error 	= {0, {0}};
	USHORT slot_index                      		= 0;

    for(slot_index = 0; slot_index < EPGE_NV_MAX_CRITICAL_ERRORS ;slot_index++)
    {
        status = NVRAM_GetCriticalError(&nvram_critical_error, slot_index);
	    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
	    {
	   		NvReset_CriticalError();
			NvRecover_AddItem(E_NV_CRITICAL_ERROR);
	    }
    }
}
#endif /* ERROR_PERSIST_MEDIUM_NVRAM */

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
/* Reset the corrupted media server settings to default*/
static void RecoverMediaServerSettings(void)
{
    	STATUS status 								= ERROR;
	NVRAM_MEDIASERVER_SETTINGS nvram_mediaserver_settings 	= {0};

        status = NVRAM_GetMediaServerSettings(&nvram_mediaserver_settings);
	    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
	    {
	   		NvReset_MediaServerSettings();
			NvRecover_AddItem(E_NV_MEDIASERVER_SETTINGS);
	    }

}
#endif

static void RecoverWishListExItems(void)
{
    STATUS status = ERROR;
    NVRAM_WISH_LIST_EX_ITEM nvram_wish_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_WISH_LIST_EX_ITEMS)] = {{0}};

    status = NVRAM_GetWishListEx(nvram_wish_list);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NvReset_WishListExItems();
        NvRecover_AddItem(E_NV_WISH_LIST_EX);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverWishListExItems"," status[%d]", status));
}

static void RecoverPrimeTimeSettings(void)
{
    STATUS status = ERROR;
    NVRAM_PRIMETIME_SETTINGS nv_primetime_settings = {0};

    status = NVRAM_GetPrimeTimeSettings(&nv_primetime_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverPrimeTimeSettings()","Item Recovered"));
        NvReset_PrimeTimeSettings();
        NvRecover_AddItem(E_NV_PRIMETIME_SETTINGS);
    }
}

static void RecoverPIPSettings(void)
{
    STATUS status = ERROR;
    NVRAM_PIP_SETTINGS nv_pip_settings = {0};

    status = NVRAM_GetPIPSettings(&nv_pip_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverPIPSettings()","Item Recovered"));
        NvReset_PIPSettings();
        NvRecover_AddItem(E_NV_PIP_SETTINGS);
    }
}

static void RecoverEDIDConfig(void)
{
    STATUS status                               = ERROR;
    NVRAM_EDID_CONFIG  edid_settings= {0};
#ifdef FEATURE_HDSUPPORT
    status = NVRAM_GetEDIDConfig(&edid_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NvReset_EDIDConfig();
        NvRecover_AddItem(E_NV_EDID_CONFIG);
    }
#endif
}

static void RecoverParentalSettings(void)
{
    STATUS status = ERROR;
    NVRAM_PARENTAL_SETTINGS nv_parental_settings = {0};

    status = NVRAM_GetParentalSettings(&nv_parental_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverParentalSettings()","Item Recovered"));
        NvReset_ParentalSettings();
        NvRecover_AddItem(E_NV_PARENTAL_SETTINGS);
    }
}

static void RecoverSatCRExtendedSettings(void)
{
    STATUS status = ERROR;
    NVRAM_SATCR_EXTENDED_SETTINGS nv_satcr_boxtype_settings = {0};

    status = NVRAM_GetSatCRExtendedSettings(&nv_satcr_boxtype_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverSatCRExtendedSettings()","Item Recovered"));
        NvReset_SatCRExtendedSettings();
        NvRecover_AddItem(E_NV_SATCR_EXTENDED_SETTINGS);
    }
}

static void RecoverAdultFiterSetting(void)
{
    STATUS status= ERROR;
    NVRAM_ADULT_FILTER_SETTINGS* nv_adult_filter_settings = {0};

    if (EPGE_NV_ADULT_FILTERING_SETTINGS == 0)
        return;

    status = NVRAM_GetAdultFilterSetting(&nv_adult_filter_settings);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverAdultFiterSetting() ","Item Recovered"));
        NvReset_AdultFilterSetting();
        NvRecover_AddItem(E_NV_ADULT_FILTERING_SETTINGS);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverAdultFiterSetting ","status[%d]", status));
}

static void RecoverHouseholdInfo(void)
{
    STATUS status= ERROR;
    NVRAM_HOUSEHOLD_INFO nv_hh_info = {0};

    status = NVRAM_GetHouseholdInfo(&nv_hh_info);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverHouseholdInfo() ","Item Recovered"));
        NvReset_HouseholdInfo();
        NvRecover_AddItem(E_NV_HOUSEHOLD_INFO);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverHouseholdInfo ","status[%d]", status));
}

static void RecoverLocalPVRInfo(void)
{
    STATUS status= ERROR;
    NVRAM_LOCAL_PVR_INFO nv_local_pvr_info = {0};

    status = NVRAM_GetLocalPVRInfo(&nv_local_pvr_info);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverLocalPVRInfo() ","Item Recovered"));
        NvReset_LocalPVREnabledStatus();
        NvRecover_AddItem(E_NV_LOCAL_PVR_INFO);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverLocalPVRInfo ","status[%d]", status));
}

static void RecoverDAIInfo(void)
{
    STATUS status= ERROR;
    NVRAM_DAI_INFO dai_info = {0};

    status = NVRAM_GetDAIInfo(&dai_info);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverDAIInfo() ","Item Recovered"));
        NvReset_DAIInfo();
        NvRecover_AddItem(E_NV_DAI_INFO);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverDAIInfo ","status[%d]", status));
}


/* fuction to reset the corrupted ipc software image info */
void NvRecover_IpcSwImageInfo(void)
{
    STATUS status = ERROR;
    NVRAM_IPC_SW_IMAGE_INFO ipc_image_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_IPC_SW_IMAGES)] = {{0}};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NvRecover_IpcSwImageInfo","Entry"));

    status = NVRAM_GetIpcSwImageInfo(ipc_image_info);
    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NvReset_IpcSwImageInfoToDefault();
        NvRecover_AddItem(E_NV_IPC_SW_IMAGE_INFO);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NvRecover_IpcSwImageInfo ","Exit"));
}

static void RecoverOAuthInfo(void)
{
    STATUS status = ERROR;
    NVRAM_OAUTH_INFO *oauth_info = NULL;

    oauth_info = (NVRAM_OAUTH_INFO *)APIMalloc(sizeof(NVRAM_OAUTH_INFO));
    if (NULL != oauth_info)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(oauth_info, sizeof(NVRAM_OAUTH_INFO), 0, sizeof(NVRAM_OAUTH_INFO));
#else
        memset(oauth_info, 0, sizeof(NVRAM_OAUTH_INFO));
#endif
        status = NVRAM_GetOAuthInfo(oauth_info);
        if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," RecoverOAuthInfo() ","Item Recovered"));
            NvReset_OAuthInfo();
            NvRecover_AddItem(E_NV_OAUTH_INFO);
        }
        APIFree(oauth_info);
        oauth_info = NULL;
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverOAuthInfo ","status[%d]", status));
}

static void RecoverOnScreenLangEnabled(void)
{
    STATUS          status = ERROR;
    NVRAM_ON_SCREEN_LANG  lang_enabled = {0};

    status = NVRAM_GetOnScreenLangEnable(&lang_enabled);
    if((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverOnScreenLangEnabled","Item recovered"));
        NvReset_OnScreenLangEnable();
        NvRecover_AddItem(E_NV_ON_SCREEN_LANGUAGE);
    }
}

static void RecoverNoSignalDescData(void)
{
    STATUS status = ERROR;
    NVRAM_NOSIGNAL_DESC_DATA nosignal_desc_data = {0};

    status = NVRAM_GetNoSignalDescData(&nosignal_desc_data);

    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverNoSignalDescData","Item recovered"));

        NvReset_NoSignalDescData();
        NvRecover_AddItem(E_NV_NOSIGNAL_DESC_DATA);
    }
}

static void RecoverChannelSegmentationInfo(void)
{
    STATUS status = ERROR;
    NVRAM_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0};

    status = NVRAM_GetChannelSegmentationInfo(&channel_seg_info);

    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"RecoverChannelSegmentationInfo","Item recovered"));

        NvReset_ChannelSegmentationInfo();
        NvRecover_AddItem(E_NV_CHANNEL_SEG_INFO);
    }
}

static void RecoverPAITTransponderListVersionInfo(void)
{
    STATUS status = ERROR;
    NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO transponder_list_version_info = {0};

    status = NVRAM_GetPAITTransponderListVersionInfo(&transponder_list_version_info);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecoverPAITTransponderListVersionInfo",
        " status=[%d] ", status));

    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
            "RecoverPAITTransponderListVersionInfo","Item recovered"));

        NvReset_PAITTransponderListVersionInfo();
        NvRecover_AddItem(E_NV_PAIT_TRANSPONDER_LIST_UPDATE_VERSION_INFO);
    }
}

#ifdef FEATURE_HDMI_CEC_SUPPORT
static void RecoverCECSettings(void)
{
    STATUS status = ERROR;
    NVRAM_HDMI_CEC_SETTINGS nv_cec = {0};

    status = NVRAM_GetHDMICECSettings(&nv_cec);

    if ((status == NSTATUS_ERROR_CSUM) || (status == NSTATUS_ERROR_EMPTY))
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "RecoverCECSettings", "Item recovered"));

        NvReset_CECSettings();
        NvRecover_AddItem(E_NV_HDMI_CEC_SETTINGS);
    }
}
#endif /* FEATURE_HDMI_CEC_SUPPORT */
