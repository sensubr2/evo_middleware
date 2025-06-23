/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  Dynamic Lite Main                                   *
*  File Name           :  dynamiclite.c                                       *
*  Author              :  Venkata G                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                   *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   venkatag   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/

#include <string.h>

/* General includes */
#include "systemstring.h"
#include "system_common.h"
#include "systemconfig.h"

/* Dynamic Lite Includes */
#include "dltypes.h"
#include "dltask.h"
#include "dlevent.h"
#include "dlparser.h"
#include "dlutil.h"
#include "dlmhc.h"
#include "dynamiclite.h"
#include "dldatabase.h"
#include "dlfile.h"
#include "dlpersist.h"
#include "dllog.h"
#include "dlip.h"

/* Core Includes */
#include "apixdbg.h"

#if (defined _DEBUG || defined WIN32)
    #define DL_DBG(params)  DL_DYNAMICLITE_DBG(params)
#else
    #define DL_DBG(params)
#endif

#ifdef FEATURE_TMPFS_SUPPORT
/* Defines for system config */
#define COMPONENT_CONFIG_FILE_NAME      "dynamic_lite.cfg"
#define DL_STORAGE_INFO                 "STORAGE_INFO"

#define DL_MOUNT_PATH                   "MOUNT_PATH"
#define DL_MEM_SIZE                     "MEM_SIZE"

#define DL_DEFAULT_TMPFS_PATH           "/mnt/tmp/"
#define DL_DEFAULT_MEM_SIZE             "size=1m"

DL_STORAGE_INFO_CONFIG g_storage_info = {0};
#endif /* FEATURE_TMPFS_SUPPORT */

UBYTE g_dl_comp_id = INVALID_COMP_ID;

/*------------------------ Static Variables ----------------------*/

/* Dl info */
static DL_INFO f_dl_info;

/* Array of function pointer to parse all the control modules */
static DL_STATUS
        (*fpParseControlModule[DL_CONTROL_MODULE_TYPE_MAX])(UBYTE* file_data, ULONG file_size)
                                    = {DLPARSER_ProcessTargetProfileModule,
                                        DLPARSER_ProcessCampaignManifest,
                                        DLPARSER_ProcessTemplateManifest,
                                        DLPARSER_ProcessICIFile};

/* Array of Strings of control module names */
static UBYTE f_control_module_name[DL_CONTROL_MODULE_TYPE_MAX][DL_MAX_FILENAME_LENGTH] =
                {"ADT", "CMP", "temp", "ICI"};

/*------------------------ Static Declarations ----------------------*/
/* Function to handle Module acquire found notification */
static DL_STATUS HandleModuleAcquire(ULONG event, void *payload);

/* Function to handle Module version changed notification */
static DL_STATUS HandleVersionChanged(ULONG event, void *payload);

/* Function to handle Stand By event */
static DL_STATUS HandleStandBy(ULONG event, void *payload);

/* Function to handle new language event */
static DL_STATUS HandleLanguageChange(ULONG event, void *payload);

/* Function to handle after Initialization */
static DL_STATUS HandleAcquisitionInit(ULONG event, void *payload);

/* Function to Intialize globals */
static void InitializeGlobals(void);

/* Function to Intialize Control Module data from FFS or with Default Values*/
static void InitializeControlModule(DL_CONTROL_MODULE *control_module);

/* Function to acquire all control modules */
static DL_STATUS AcquireControlModules(void);

static DL_STATUS AcquireResources(BOOLEAN acquire_video, BOOLEAN acquire_persistable_iframe);

/* Function to process control module */
static DL_STATUS ProcessControlModuleAcquire(DL_PAYLOAD_MODULE *module_info);

/* Function to process control module acquistion complete */
static DL_STATUS ProcessControlModuleAcquireComplete(void);

/* Function to create ad database by parsing all control modules */
static DL_STATUS CreateAdDatabaseFromFFS(void);

/* Function to create ad database by parsing all control modules */
static DL_STATUS CreateAdDatabase(DL_CONTROL_MODULE *control_module);

/* Function to destroy ad database*/
static void DestroyAdDatabase(void);

/* Function to free the memory of control Module */
static void FreeInvalidControlModuleData(DL_CONTROL_MODULE *control_module_old,
                                DL_CONTROL_MODULE *control_module_update);

/* Function to process Resource module */
static DL_STATUS ProcessResourceModuleAcquire(DL_PAYLOAD_MODULE *module_info);

/* Function to Intialize current Module */
static void InitializeCurrentModule(DL_MODULE_TYPE module_type);


/* Function to set DL State */
static void SetState(DL_STATE dl_state);

/* Function to get MHCP/IP function ptr */


/* Start Popup Ad Timer */
static void UpdatePopupAdNode(USHORT zone_id, LONG ad_repeat_time);
static void StartPopupAdTimer(void);
static DL_STATUS PopupAdTimerCallback(void);

/* Function to handle resolution change */
static DL_STATUS HandleResolutionChange(ULONG event, void *payload);

static DL_STATUS HandleAdDataPersistence(ULONG event, void *payload);

/* Function to handle smart card bit change */
static DL_STATUS HandleCardDataChange(ULONG event, void *payload);

/* Function to recreate the Given Ad DB.
 * Will be called for Language or Resolution change
 */
static DL_STATUS RecreateDatabase(void);

/* Function to create the resident database with the ADs available
 * in the asset folder.
 */
static void CreateResidentAdDatabse(void);

static DL_STATUS InitAdAcquisition(DL_MODULE_TYPE module_type);

static DL_STATUS HandlePostponedJob(ULONG event, void *payload);

static DL_STATUS HandleCreateClient(ULONG event, void *payload);

static void DeleteAsset(UBYTE *path, UBYTE *file_name);

#ifdef FEATURE_TMPFS_SUPPORT
/*To Read the config file */
static DL_STATUS ReadConfigFile(void);
#endif /* FEATURE_TMPFS_SUPPORT */

extern DL_STATUS ActionCreateClient(DL_MODULE_TYPE module_type);

/* Event handler to handle events of Dynammic Lite */
static const EVENTHDL evnt_hndl_start[] = {
#ifdef FEATURE_MHC_SUPPORT
    {DL_EV_MHC_CLIENT_AC_FOUND,             DL_EVENT_MASK_NONE, DLMHC_HandleClientACFound},
    {DL_EV_MHC_SESSION_AC_ACQUIRED,         DL_EVENT_MASK_NONE, DLMHC_HandleMHCSessionACAcquire},
    {DL_EV_MHC_SESSION_SUSPEND,             DL_EVENT_MASK_NONE, DLMHC_HandleSessionSuspend},
#endif /* FEATURE_MHC_SUPPORT */
    {DL_EV_VERSION_CHANGED,                 DL_EVENT_MASK_NONE, HandleVersionChanged},
    {DL_EV_MODULE_ACQUIRE,                  DL_EVENT_MASK_NONE, HandleModuleAcquire},
    {DL_EV_STANDBY,                         DL_EVENT_MASK_NONE, HandleStandBy},
    {DL_EV_NEW_LANGUAGE,                    DL_EVENT_MASK_NONE, HandleLanguageChange},
    {DL_EV_ACQUISITION_INIT,             DL_EVENT_MASK_NONE, HandleAcquisitionInit},
    {DL_EV_RESOLUTION_CHANGED,              DL_EVENT_MASK_NONE, HandleResolutionChange},
    {DL_EV_PERSIST_AD_DATA,              DL_EVENT_MASK_NONE, HandleAdDataPersistence},
    {DL_EV_CARD_DATA_CHANGE,              DL_EVENT_MASK_NONE, HandleCardDataChange},
    {DL_EV_RESUME_POSTPONED_JOB,             DL_EVENT_MASK_NONE, HandlePostponedJob},
    {DL_EV_CREATE_CLIENT,                   DL_EVENT_MASK_NONE, HandleCreateClient},

    /* catch all 'un-terminated' events */
    {DL_EV_NONE,                            DL_EVENT_MASK_NONE,     NULL}
};

/*------------------------ Function Definations ----------------------*/
void DL_Init(void)
{
    DLDebugRegisterCompXDebug("DyLt",&g_dl_comp_id);

    DL_ENTRY_DBG(("DL_Init"));

    DL_DBG(("DL_Init"));

#ifdef FEATURE_TMPFS_SUPPORT
    /* Read all the config values */
    (void)ReadConfigFile();
#endif  /* FEATURE_TMPFS_SUPPORT */

    /* Set the DL state to Init */
    SetState(DL_STATE_INIT);

    InitializeGlobals();

    DLUTIL_Init(); 

    f_dl_info.DataSource_Init();

    DLPERSIST_Init();

    DL_DBG(("DL_Init ... Done"));

    DL_EXIT_DBG(("DL_Init ... Done"));
}
DL_STATUS DLAPIDeletePersistedAdData(void)
{
	DL_STATUS status = DL_STATUS_NOT_HANDLED;
#ifdef FEATURE_ADS_DIRECTORY_SUPPORT
	status = DL_OK; 
	DLPERSIST_DeletePersistedAdData();
#endif
	return status;
}

DL_STATUS DLAPISetConfigParam(_in_ DL_CONFIG_PARAM config_param,
                    _in_ void* config_data)
{
    DL_STATUS status = DL_ERROR;

    DL_ENTRY_DBG(("DLAPISetConfigParam"));

    switch (config_param)
    {
        case DL_CONFIG_BOOTUP_IFRAME_ZONE_ID:
            status  = DLPERSIST_SetPersistedIframeZoneID((USHORT)(ULONG)config_data);
            break;

        case DL_CONFIG_BOOTUP_VIDEO_ZONE_ID:
            status  = DLPERSIST_SetPersistedVideoZoneID((USHORT)(ULONG)config_data);
            break;

        case DL_CONFIG_CURRENT_EPG_LANGUAGE:
            if(config_data != NULL)
            {
                f_dl_info.current_language = *((ISO639*)config_data);
                DL_DBG(("DLAPISetConfigParam, DL_CONFIG_CURRENT_EPG_LANGUAGE language = [%c%c%c]",
                        f_dl_info.current_language.lang[0],f_dl_info.current_language.lang[1],f_dl_info.current_language.lang[2]));
                status = DL_OK;
            }
            break;
        default:
            DL_DBG(("DLAPISetConfigParam : Invalid Config Param"));
            break;
    }
    DL_DBG(("DLAPISetConfigParam, status = [%d]",status));
    DL_EXIT_DBG(("DLAPISetConfigParam"));
    return status;
}

DL_STATUS DLAPIGetAdAsset(_in_ USHORT zone_id,_out_ DL_AD_ASSET_INFO* asset_info)
{
    LONG ad_repeat_time = DL_INVALID_TIME;  /* Popup Ad in Seconds */
    DL_STATUS status = DL_ERROR;
    DL_ENTRY_DBG(("DLAPIGetAdAsset"));

    if (asset_info != NULL)
    {
        DL_DBG(("\n\n DLAPIGetAdAsset asset_info [0x%x] zone_id [0x%x] dl_state[0x%x]",
            asset_info,zone_id,f_dl_info.dl_state));

        if ((zone_id == DLPERSIST_GetPersistedVideoZoneID()) || (zone_id == DLPERSIST_GetPersistedIframeZoneID()))
        {
            status = DLPERSIST_GetPersistedAssetInfo(zone_id, asset_info);
        }

        if (status == DL_ERROR)
        {
            if(f_dl_info.dl_state != DL_STATE_BUSY)
            {
                DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_NETWORK);
                status = DLDATABASE_GetAdAsset(zone_id, asset_info, &ad_repeat_time);

                if (status != OK)
                {
                    DLDATABASE_GetNextPopupAdAsset(zone_id, &ad_repeat_time);

                    /* Get the asset from resident DB if the asset is not available in
                       network DB*/
                    DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_RESIDENT);
                    status = DLDATABASE_GetAdAsset(zone_id, asset_info, &ad_repeat_time);
                    DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_NETWORK);
                }

                /* Popup Ad */
                if (ad_repeat_time > DL_INVALID_TIME)
                {
                    UpdatePopupAdNode(zone_id, ad_repeat_time);
                }
            }
            else
            {
                DL_DBG(("DLAPIGetAdAsset :: dl state is busy"));
            }
        }
    }
    else
    {
        DL_ERROR_DBG(("DLAPIGetAdAsset asset is NULL"));
    }
    DL_DBG(("DLAPIGetAdAsset, status = [%d]\n\n",status));
    DL_EXIT_DBG(("DLAPIGetAdAsset"));
    return status;
}

DL_STATUS DLAPIGetAdAssetByAssetID(_in_ ULONG asset_id,_out_ DL_AD_ASSET_INFO* asset_info)
{
    DL_STATUS status = DL_ERROR;
    DL_ENTRY_DBG(("DLAPIGetAdAssetByAssetID"));

    if (asset_info != NULL)
    {
        DL_DBG(("\n\n DLAPIGetAdAssetByAssetID asset_info [0x%x] asset_id [0x%x] dl_state[0x%x]",asset_info,asset_id,f_dl_info.dl_state));

        if(f_dl_info.dl_state != DL_STATE_BUSY)
        {
            DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_NETWORK);
            status = DLDATABASE_GetAdAssetByAssetID(asset_id, asset_info);

            if (status != OK)
            {
                /* Get the asset from resident DB if the asset is not available in
                   network DB*/
                DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_RESIDENT);
                status = DLDATABASE_GetAdAssetByAssetID(asset_id, asset_info);
                DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_NETWORK);
            }
        }
        else
        {
            DL_DBG(("DLAPIGetAdAssetByAssetID :: dl state is busy"));
        }
    }
    else
    {
        DL_ERROR_DBG(("DLAPIGetAdAssetByAssetID asset is NULL"));
    }
    DL_DBG(("DLAPIGetAdAssetByAssetID, status = [%d]\n\n",status));
    DL_EXIT_DBG(("DLAPIGetAdAssetByAssetID"));
    return status;
}

void DLAPIHandleStandBy()
{
    DL_PAYLOAD_STANDBY payload = {0};

    DL_ENTRY_DBG(("DLAPIHandleStandBy"));

    if(f_dl_info.dl_state != DL_STATE_INIT)
    {
        payload.mode = DLUTIL_GetSTBOperatingMode();

        DL_DBG(("DLAPIHandleStandBy STBOperatingMode [0x%x]",payload.mode));

        DL_DBG(("DLAPIHandleStandBy Self Posting DL_EV_STANDBY"));

        DLTASK_SendSelfEvent(DL_EV_STANDBY, &payload, sizeof(DL_PAYLOAD_STANDBY));
    }
    DL_EXIT_DBG(("DLAPIHandleStandBy"));

}

void DLAPISetEPGLangauge(ISO639* language)
{
    DL_PAYLOAD_LANGUAGE payload = {{{0}}};

    DL_ENTRY_DBG(("DLAPISetEPGLangauge"));

    if (NULL != language)
    {
        payload.language = *language;
        DL_DBG(("DLAPISetEPGLangauge, new language = [%c%c%c]",payload.language.lang[0],
                                            payload.language.lang[1],payload.language.lang[2]));

        DL_DBG(("DLAPISetEPGLangauge Self Posting DL_EV_NEW_LANGUAGE"));

        DLTASK_SendSelfEvent(DL_EV_NEW_LANGUAGE, &payload, sizeof(DL_PAYLOAD_LANGUAGE));
    }
    DL_EXIT_DBG(("DLAPISetEPGLangauge"));
}

void DLAPICardDataChanged(void)
{
    ULONG is_changed = TRUE;

    DL_ENTRY_DBG(("DLAPICardDataChanged"));

    if (f_dl_info.dl_state != DL_STATE_INIT)
    {
        DL_DBG(("DLAPICardDataChanged Self Posting DL_EV_CARD_DATA_CHANGE"));
        DLTASK_SendSelfEvent(DL_EV_CARD_DATA_CHANGE, &is_changed, sizeof(ULONG));
    }
    DL_EXIT_DBG(("DLAPICardDataChanged"));
}

void DLAPIResolutionChanged(void)
{
    ULONG resolution_type = DL_SD_RESOLUTION;
    DL_ENTRY_DBG(("DLAPIResolutionChanged"));

    DLUTIL_GetEPGResolutionType(&resolution_type);
    if (resolution_type != DL_GetResolutionType())
    {
        DL_DBG(("DLAPIResolutionChanged : Self Posting DL_EV_RESOLUTION_CHANGED"));
        DLTASK_SendSelfEvent(DL_EV_RESOLUTION_CHANGED, &resolution_type, sizeof(ULONG));
    }

    DL_EXIT_DBG(("DLAPIResolutionChanged"));
}

DL_STATUS DLAPIStartAdAcquisition(_in_ void *app_info)
{
    DL_STATUS status = DL_ERROR;

    DL_ENTRY_DBG(("DLAPIStartAdAcquisition"));
    DL_DBG(("DLAPIStartAdAcquisition"));

    if (app_info != NULL)
    {
        /* More than once Init is called, then recreate the DB */
        if(f_dl_info.ad_acquisition_initiated == FALSE)
        {
			DLTASK_SetHandlerList(evnt_hndl_start);
            f_dl_info.DataSource_SetDataInfo((void *)app_info);
            f_dl_info.ad_acquisition_initiated  = TRUE;
            status = InitAdAcquisition(DL_MODULE_TYPE_CONTROL);
        }
        else
        {
            DL_DBG(("More than once Init is called from EPG. Recreate the Ads DB"));
            RecreateDatabase();
        }
    }
    DL_DBG(("DLAPIStartAdAcquisition status[0x%x]",status));
    DL_EXIT_DBG(("DLAPIStartAdAcquisition"));

    return status;
}

DL_STATUS DLAPIStartAdPersistence(void)
{
    DL_STATUS status = DL_ERROR;
    ULONG is_persist = TRUE;

    DL_ENTRY_DBG(("DLAPIStartAdPersistence"));
    DL_DBG(("DLAPIStartAdPersistence"));

    if(DLPERSIST_IsAdDataUpdated(f_dl_info.control_module_base) == TRUE)
    {
        DL_DBG(("DLAPIStartAdPersistence : Self Posting DL_EV_PERSIST_AD_DATA"));
        DLTASK_SendSelfEvent(DL_EV_PERSIST_AD_DATA, &is_persist, sizeof(ULONG));
    }
    else
    {
        DL_DBG(("DLAPIStartAdPersistence :: New version of ad data is not availble to persist"));
    }

    DL_DBG(("DLAPIStartAdPersistence status[0x%x]",status));
    DL_EXIT_DBG(("DLAPIStartAdPersistence"));

    return status;
}


void DLAPIInitializeAdManager(void)
{
    DLUTIL_GetEPGResolutionType(&f_dl_info.resolution_type);
    DLUTIL_GetCurrentLanguage(&f_dl_info.current_language);

    DL_DBG(("DLAPIInitializeAdManager : DLUTIL_GetEPGResolutionType Resolution[%d]",f_dl_info.resolution_type));

    CreateResidentAdDatabse();
    CreateAdDatabaseFromFFS();
}

ISO639 DL_GetCurrentLanguage()
{
    return f_dl_info.current_language;
}

DL_STATE DL_GetState()
{
    return f_dl_info.dl_state;
}

ULONG DL_GetResolutionType(void)
{
    return f_dl_info.resolution_type;
}

BOOLEAN DLAPIIsCampaignAvailalbe(_in_ USHORT zone_id)
{
    BOOLEAN is_campaign_available = FALSE;
    DL_ENTRY_DBG(("DLAPIIsCampaignAvailalbe"));

    DL_DBG(("DLAPIIsCampaignAvailalbe, zone_id = [0x%x] dl_state[0x%x]\n\n",zone_id,f_dl_info.dl_state));

    if(f_dl_info.dl_state != DL_STATE_BUSY)
    {
        DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_NETWORK);
        is_campaign_available =  DLDATABASE_IsCampaignAvailalbe(zone_id);
        if(is_campaign_available == FALSE)
        {
            DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_RESIDENT);
            is_campaign_available =  DLDATABASE_IsCampaignAvailalbe(zone_id);
            DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_NETWORK);
        }
    }
    DL_DBG(("DLAPIIsCampaignAvailalbe, is_campaign_available = [%d]\n\n",is_campaign_available));
    DL_EXIT_DBG(("DLAPIIsCampaignAvailalbe"));

    return is_campaign_available;
}

ULONG DLAPIGetNumOfAdAssets(_in_ USHORT zone_id)
{
    ULONG num_ads = 0;
    DL_ENTRY_DBG(("DLAPIGetNumOfAdAssets"));

    DL_DBG(("DLAPIGetNumOfAdAssets, zone_id = [0x%x] dl_state[0x%x]\n\n",zone_id,f_dl_info.dl_state));

    if(f_dl_info.dl_state != DL_STATE_BUSY)
    {
        DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_NETWORK);
        num_ads =  DLDATABASE_GetNumOfAdAssets(zone_id);
        if(num_ads == 0)
        {
            DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_RESIDENT);
            num_ads =  DLDATABASE_GetNumOfAdAssets(zone_id);
            DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_NETWORK);
        }
    }
    DL_DBG(("DLAPIGetNumOfAdAssets, num_ads = [%d]\n\n",num_ads));
    DL_EXIT_DBG(("DLAPIGetNumOfAdAssets"));

    return num_ads;
}


DL_STATUS DLAPIGetAdAssetList(_in_ USHORT zone_id,_in_out_ DL_AD_ASSET_LIST* asset_list)
{
    DL_STATUS status = DL_ERROR;

    DL_ENTRY_DBG(("DLAPIGetAdAssetList"));

    if ((asset_list != NULL) && (asset_list->ad_asset_info != NULL))
    {
        DL_DBG(("\n\n DLAPIGetAdAssetList asset_list [0x%x] zone_id [0x%x] list_size[0x%x] dl_state[0x%x]",
            asset_list,zone_id,asset_list->ad_asset_list_size,f_dl_info.dl_state));

        if(f_dl_info.dl_state != DL_STATE_BUSY)
        {
            DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_NETWORK);
            status = DLDATABASE_GetAdAssetList(zone_id, asset_list);
            if(status != OK)
            {
                DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_RESIDENT);
                status = DLDATABASE_GetAdAssetList(zone_id, asset_list);
                DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_NETWORK);
            }
        }
    }

    DL_DBG(("DLAPIGetAdAssetList, status = [%d]\n\n",status));
    DL_EXIT_DBG(("DLAPIGetAdAssetList"));
    return status;
}

BOOLEAN DLAPIIsAmsEnabled(ULONG campaign_id)
{
   DL_CAMPAIGN* campaign = NULL;
   BOOLEAN is_ams_enabled = FALSE;
   DL_ENTRY_DBG(("DLAPIIsAmsEnabled"));

    campaign =  DLDATABASE_GetCampaignFromCampaignDatabase(campaign_id);
    if(campaign != NULL)
    {
        is_ams_enabled = campaign->is_ams_enabled;
    }

   DL_DBG(("DLAPIIsAmsEnabled:[%d]",is_ams_enabled));
   DL_EXIT_DBG(("DLAPIIsAmsEnabled"));
   return is_ams_enabled;
}

void* DYNAMICLITE_GetModule(ULONG module_handle)
{
    int count= 0;
    void *module = NULL;
    if (f_dl_info.current_module.module_type == DL_MODULE_TYPE_CONTROL)
    {
        for(count=0;count<DL_CONTROL_MODULE_TYPE_MAX;count++)
        {
            if(f_dl_info.current_module.module.control_module[count].module_handle == module_handle)
            {
                module = (void*)&f_dl_info.current_module.module.control_module[count];
            }
        }
    }
    else if(f_dl_info.current_module.module_type == DL_MODULE_TYPE_RESOURCE)
    {
        for(count=0;count<DL_MAX_MODULE_ACQUIRE;count++)
        {
            if(f_dl_info.current_module.module.resource_module[count].module_handle == module_handle)
            {
                module = (void*)&f_dl_info.current_module.module.resource_module[count];
            }
        }
    }
    return module;
}

DL_MODULE_TYPE DL_GetCurrentModuleType(void)
{
    return f_dl_info.current_module.module_type;
}

DL_STATUS DLAPISetAdDisplayStatus(_in_ DL_AD_ASSET_INFO* asset_info, _in_ DL_ASSET_DISPLAY_STATUS display_status)
{
    DL_STATUS status = DL_OK;
    ULONG payload = 0;
    DL_ENTRY_DBG(("DLAPISetAdDisplayStatus"));

    if (NULL != asset_info)
    {
        DL_DBG(("DLAPISetAdDisplayStatus: display_status[%d],asset_type[%d],zone_id[%d],campaign_id[%d],asset_id[%d]", \
            display_status, asset_info->asset_type, asset_info->zone_id, asset_info->campaign_id, asset_info->asset_id));
        switch (asset_info->asset_type)
        {
            case DL_ASSET_TYPE_VIDEO:
                DL_DBG(("DLAPISetAdDisplayStatus: video_asset_path[%s]", asset_info->asset_data.video_asset_path));
                if (DL_ASSET_DISPLAY_STATUS_FINISHED == display_status)
                {
                    DLPERSIST_SetLockCount(FALSE);

                    if (0 == DLPERSIST_GetLockCount())
                    {
                        DL_DBG(("DLAPISetAdDisplayStatus Self Posting DL_EV_RESUME_POSTPONED_JOB"));
                        DLTASK_SendSelfEvent(DL_EV_RESUME_POSTPONED_JOB, &payload, sizeof(ULONG));
                    }
                }
                else if (DL_ASSET_DISPLAY_STATUS_STARTED == display_status)
                {
                    DLPERSIST_SetLockCount(TRUE);
                }

                break;
            case DL_ASSET_TYPE_IMAGE:
                DL_DBG(("DLAPISetAdDisplayStatus: image_asset_path[%s]", asset_info->asset_data.image_asset_path));
                break;
            case DL_ASSET_TYPE_TEXT:
                DL_DBG(("DLAPISetAdDisplayStatus: text_asset_data[%s]", asset_info->asset_data.text_asset_data));
                break;
            default:
                status = DL_ERROR;
                break;
        }

        if ((DL_OK == status) && (DL_ASSET_DISPLAY_STATUS_FINISHED == display_status))
        {
            DL_DBG(("\n\n DLAPISetAdDisplayStatus dl_state[0x%x]", f_dl_info.dl_state));

            if(f_dl_info.dl_state != DL_STATE_BUSY)
            {
                status = DLDATABASE_SetAdAssetShowed(asset_info->campaign_id, asset_info->asset_id);
                if(status != DL_OK)
                {
                    DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_RESIDENT);
                    status = DLDATABASE_SetAdAssetShowed(asset_info->campaign_id, asset_info->asset_id);
                    DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_NETWORK);
                }
            }
            DL_DBG(("DLAPISetAdDisplayStatus, status = [%d]\n\n",status));
        }
    }
    else
    {
        status = DL_ERROR;
        DL_ERROR_DBG(("DLAPISetAdDisplayStatus: Invalid param"));
    }

    DL_EXIT_DBG(("DLAPISetAdDisplayStatus"));
    return status;
}

/*------------------------ Static Function ----------------------*/
#ifdef FEATURE_TMPFS_SUPPORT
/* Done as part of EPG Ads, to read tmpfs configs */
static DL_STATUS ReadConfigFile(void)
{
    SYSTEMCONFIG_HANDLE config_handle = 0;
    ULONG               storage_type_len = DL_MAX_FILENAME_LENGTH;
    ULONG               mem_size_len = DL_MAX_SIZE_LENGTH;
    DL_STATUS           status = DL_ERROR;

    DL_ENTRY_DBG(("DL_ReadConfigFile"));

    if (SYSTEMCONFIG_OpenFile(COMPONENT_CONFIG_FILE_NAME, &config_handle) != SYSTEMCONFIG_STATUS_OK)
    {
        DL_ERROR_DBG(("SYSTEMCONFIG_OpenFile failed"));
        strcpy((char*)g_storage_info.path_name, (char*)DL_DEFAULT_TMPFS_PATH);
        strcpy((char*)g_storage_info.mem_size, (char*)DL_DEFAULT_MEM_SIZE); /* Default value set is 1MB*/
    }
    else
    {
        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                            (const char *)DL_STORAGE_INFO,
                                                            (const char *)DL_MOUNT_PATH,
                                                            &storage_type_len,
                                                            (char *)g_storage_info.path_name))
        {
            DL_ERROR_DBG(("Failed to get storage path"));
            strcpy((char *)g_storage_info.path_name, (char*)DL_DEFAULT_TMPFS_PATH);
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                            (const char *)DL_STORAGE_INFO,
                                                            (const char *)DL_MEM_SIZE,
                                                            &mem_size_len,
                                                            (char *)g_storage_info.mem_size))
        {
            DL_ERROR_DBG(("SYSTEMCONFIG_GetIntegerValue failed while reading max skip count"));
            strcpy((char *)g_storage_info.mem_size, (char *)DL_DEFAULT_MEM_SIZE); /* Default value set is 1MB*/
        }

            /* --- Close up... --- */
            /* We're done here - Close up the file */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
            DL_ERROR_DBG(("Inside SYSTEMCONFIG_CloseFile\n"));
            status = DL_ERROR;
        }
    }

    DL_EXIT_DBG(("DL_ReadConfigFile ----- DONE"));
    return(status);
}
#endif /* FEATURE_TMPFS_SUPPORT */

static DL_STATUS HandleModuleAcquire(ULONG event, void *payload)
{
    DL_STATUS status = DL_ERROR;

    DL_ENTRY_DBG(("HandleModuleAcquire"));

    if (payload != NULL)
    {
        if(((DL_PAYLOAD_MODULE *)payload)->module_type == DL_MODULE_TYPE_CONTROL)
        {
            status = ProcessControlModuleAcquire((DL_PAYLOAD_MODULE *)payload);
        }
        else if(((DL_PAYLOAD_MODULE *)payload)->module_type == DL_MODULE_TYPE_RESOURCE)
        {
            status = ProcessResourceModuleAcquire((DL_PAYLOAD_MODULE *)payload);
        }
        else
        {
            DL_ERROR_DBG(("HandleModuleAcquire: Invalid Process"));
        }
    }
    else
    {
        DL_ERROR_DBG(("HandleModuleAcquire : payload is NULL"));
    }

    DL_DBG(("HandleModuleAcquire : status[%d]", status));

    DL_EXIT_DBG(("HandleModuleAcquire... Done"));

    return status;
}

static DL_STATUS HandleVersionChanged(ULONG event, void *payload)
{
    DL_STATUS status = DL_ERROR;
    UBYTE module_index = 0;

    DL_ENTRY_DBG(("HandleVersionChanged"));

    if(f_dl_info.current_module.module_type == DL_MODULE_TYPE_CONTROL)
    {
        for (module_index = 0; module_index < f_dl_info.DataSource_GetMaxOpenFile(DL_MODULE_TYPE_CONTROL); module_index++)
        {
            f_dl_info.DataSource_CloseModule(f_dl_info.current_module.module.control_module[module_index].module_handle,
                                                DL_MODULE_TYPE_CONTROL);
        }
        FreeInvalidControlModuleData(f_dl_info.current_module.module.control_module,
                        f_dl_info.control_module_base);
    }
    InitializeCurrentModule(DL_MODULE_TYPE_CONTROL);
    status = AcquireControlModules();

    DL_EXIT_DBG(("HandleVersionChanged"));
    return status;
}

static DL_STATUS HandleAcquisitionInit(ULONG event, void *payload)
{
    DL_STATUS status = DL_ERROR;
    DL_PAYLOAD_ACQUISITION_INIT *payload_acquisition_init = (DL_PAYLOAD_ACQUISITION_INIT*)payload;

    DL_ENTRY_DBG(("HandleAcquisitionInit"));

    if((payload_acquisition_init != NULL) && (payload_acquisition_init->request_status == TRUE))
    {
        if(payload_acquisition_init->module_type == DL_MODULE_TYPE_CONTROL)
        {
            InitializeCurrentModule(DL_MODULE_TYPE_CONTROL);
            status = AcquireControlModules();
        }
        else if(payload_acquisition_init->module_type == DL_MODULE_TYPE_RESOURCE)
        {
            status = AcquireResources(TRUE, TRUE);
        }
    }
    else
    {
        SetState(DL_STATE_READY);
    }

    DL_DBG(("HandleAcquisitionInit, status = [%d]",status));
    DL_EXIT_DBG(("HandleAcquisitionInit"));
    return status;
}

static DL_STATUS HandleStandBy(ULONG event, void *payload)
{
    DL_STATUS status = DL_ERROR;
    DL_PAYLOAD_STANDBY *standby_payload = (DL_PAYLOAD_STANDBY*)payload;

    DL_DBG(("HandleStandBy, event = [0x%x] dl_state[0x%x]",event,f_dl_info.dl_state));

    if(standby_payload != NULL)
     {
        if(standby_payload->mode == STANDBY_MODE)
        {
            status = DLPERSIST_PersistAdData(f_dl_info.control_module_base);
        }
     }

    DL_DBG(("HandleStandBy, status = [%d]",status));
    return status;
}

static DL_STATUS HandleLanguageChange(ULONG event, void *payload)
{
    DL_STATUS status = DL_OK;
    DL_PAYLOAD_LANGUAGE *payload_lang = (DL_PAYLOAD_LANGUAGE*)payload;
    UBYTE db_type = DL_DATABASE_TYPE_RESIDENT;

    DL_DBG(("HandleLanguageChange, event = [%x]",event));

    if(payload_lang != NULL)
    {
        f_dl_info.current_language = payload_lang->language;
        for (; db_type < DL_DATABASE_MAX; db_type++)
        {
            DLDATABASE_SetActiveAdDataBaseType(db_type);
            status |= RecreateDatabase();
        }
    }
    DL_DBG(("HandleLanguageChange, status = [%d]",status));
    return status;
}

static DL_STATUS HandleCardDataChange(ULONG event, void *payload)
{
    DL_STATUS status = DL_OK;
    UBYTE db_type = DL_DATABASE_TYPE_RESIDENT;

    DL_DBG(("HandleCardDataChange, event = [%x]",event));

    if(payload != NULL)
    {
        for (; db_type < DL_DATABASE_MAX; db_type++)
        {
            DLDATABASE_SetActiveAdDataBaseType(db_type);
            status |= RecreateDatabase();
        }
    }
    DL_DBG(("HandleCardDataChange, status = [%d]",status));
    return status;
}

static void InitializeGlobals(void)
{
#ifdef FEATURE_TMPFS_SUPPORT
    STORAGE_PARTITIONS_INFO partition_info;
    FS_MOUNT_OPTIONS_INFO mount_data;
    ULONG mount_flag = FS_MOUNT_OPTION_NONE;
    DL_STATUS status = DL_ERROR;
#endif /* FEATURE_TMPFS_SUPPORT */

    f_dl_info.current_module.module_type = DL_MODULE_TYPE_INVALID;
    f_dl_info.ad_timer.timer_id = DL_INVALID_TIMER_ID;
    f_dl_info.ad_acquisition_initiated = FALSE;

#ifdef FEATURE_MHC_SUPPORT
    if(DL_MEDIUM_MHC == DLUTIL_GetAdDataSource())
    {
        f_dl_info.DataSource_Init = DLMHC_Init;
        f_dl_info.DataSource_SetDataInfo = DLMHC_SetAdMHCAppInfo;
        f_dl_info.DataSource_GetMaxOpenFile = DLMHC_GetMaxOpenFile;
        f_dl_info.DataSource_AcquisitionInit  = DLMHC_CreateClient;
        f_dl_info.DataSource_AcquireControlModule = DLMHC_AcquireControlModule;
        f_dl_info.DataSource_AcquireResourceModule  = DLMHC_AcquireResourcesModule;
        f_dl_info.DataSource_CloseModule = DLMHC_DeleteModule;
        f_dl_info.DataSource_AcquisitionUnInit = DLMHC_DestroyClient;
    }
#endif /* FEATURE_MHC_SUPPORT */
#ifdef FEATURE_IP_SUPPORT
    if(DL_MEDIUM_IP == DLUTIL_GetAdDataSource())
    {
        f_dl_info.DataSource_Init = DLIP_Init;
        f_dl_info.DataSource_SetDataInfo = DLIP_SetAdInfo;
        f_dl_info.DataSource_GetMaxOpenFile = DLIP_GetMaxOpenFile;
        f_dl_info.DataSource_AcquisitionInit = DLIP_InitAdAcquisition;
        f_dl_info.DataSource_AcquireControlModule = DLIP_AcquireControlModules;
        f_dl_info.DataSource_AcquireResourceModule = DLIP_AcquireImageResources;
        f_dl_info.DataSource_CloseModule = DLIP_ClearModule;
        f_dl_info.DataSource_AcquisitionUnInit = DLIP_DestroyClient;
    }
#endif /* FEATURE_IP_SUPPORT */
    InitializeControlModule(f_dl_info.control_module_base);

#ifdef FEATURE_TMPFS_SUPPORT
    /* Initialising all the local variables */
    memset(&partition_info, 0, sizeof(STORAGE_PARTITIONS_INFO));
    memset(&mount_data, 0, sizeof(FS_MOUNT_OPTIONS_INFO));
    /* Need to intialize the storage path, means to create the path and mount the storage */

    /* as of now only device type is sufficient, so other fields are not updated */
    /* partition_info.dev_name_info.device_name =
            partition_info.dev_name_info.dev_name_len =
            partition_info.features =
            partition_info.power_state =
            partition_info.sector_count =
            partition_info.sector_size = */

    partition_info.fs_type = OFS_STORAGE_TYPE_TMP_FS;   /* Storage type is TMPFS */
    mount_flag = FS_MOUNT_READ_WRITE;                   /* Read and write flag for mount */

    strcpy((char *)mount_data.size, (char *)g_storage_info.mem_size);   /* Setting the size to mount data */
    mount_data.options = FS_MOUNT_OPTION_MEM_SIZE;      /* As we are setting only size as option, i am setting flag to mem size */

    status = (DL_STATUS)APIMountStoragePartition(g_storage_info.path_name, &partition_info, mount_flag, &mount_data);

    DL_DBG(("InitializeGlobals, mount path = [%s] : memory size = [%s] status = [%d]",
            g_storage_info.path_name, g_storage_info.mem_size, status));
    if(DL_OK != status)
    {
        /* Incase of mount failure, this shall be considered as warning instead of error */
        //strcpy((char*)g_storage_info.path_name, (char*)DL_DEFAULT_TMPFS_PATH);
        DL_ERROR_DBG(("APIMountStoragePartition has failed. status = [%d]",status));
    }
#endif /* FEATURE_TMPFS_SUPPORT */
}

static void InitializeControlModule(DL_CONTROL_MODULE *control_module)
{
    UBYTE module_type = DL_CONTROL_MODULE_TYPE_ADT;

    for (module_type = 0; module_type < DL_CONTROL_MODULE_TYPE_MAX; module_type++)
    {
        control_module[module_type].module_type = module_type;
        control_module[module_type].module_handle = DL_INVALID_MODULE_HANDLE;
        strcpy((char *)control_module[module_type].module_name,
                (char *)f_control_module_name[module_type]);
        control_module[module_type].parseModule = fpParseControlModule[module_type];

        control_module[module_type].module_version = DL_INVALID_MODULE_VERSION;
        control_module[module_type].module_size = 0;
        control_module[module_type].module_data = NULL;
        DL_DBG(("InitializeControlModule, module-type = [%d] : module_version = [%x]",
                module_type, control_module[module_type].module_version));
    }
}

static DL_STATUS AcquireControlModules()
{
    DL_STATUS status = DL_OK;
    UBYTE module_type = DL_CONTROL_MODULE_TYPE_ADT;

    for (; (status != DL_ERROR) && (module_type < f_dl_info.DataSource_GetMaxOpenFile(DL_MODULE_TYPE_CONTROL));
        module_type++)
    {
        /* If version of Control module is modified then only acquire control module */
        status = f_dl_info.DataSource_AcquireControlModule(&f_dl_info.current_module.module.control_module[module_type]);
        if(status == DL_OK)
        {
            /* Increment the module requested */
            f_dl_info.current_module.num_of_modules_requested++;
            DL_DBG(("AcquireControlModules : module_type = [%d] , module_version = [%x]",
            module_type, f_dl_info.current_module.module.control_module[module_type].module_version));
        }
        else if(status == DL_STATUS_CONTINUE)
        {
            DL_DBG(("AcquireControlModules : Version not changed for module_type = [%d]", module_type));
        }
        else
        {
            DL_ERROR_DBG(("AcquireControlModules : DL_CoreAcquireControlModule failed  module_type = [%d]", module_type));
        }
    }

    if((status != DL_OK) || (f_dl_info.current_module.num_of_modules_requested == 0))
    {
        /* SetState(DL_STATE_READY) is removed, as there is a scenario in which Meta data has got persisted and
           actual asset data is not acquired and the BOX reboots. Since the DB will be created with the same
           persisted meta data and hence the status becomes as ERROR here and the DB state will become as READY.
           Here on every bootup without going to stand by, eventhough box acquires the asset, the same cant be persisted
           and hence the IFrame wont be available in any of the boot up till the box goes to stand by. */
        if(f_dl_info.current_module.num_of_modules_requested == 0)
        {
            f_dl_info.current_module.module_type = DL_MODULE_TYPE_INVALID;
        }
        InitAdAcquisition(DL_MODULE_TYPE_RESOURCE);
    }

    DL_DBG(("AcquireControlModules : status = [%d]",status));
    return status;
}

static DL_STATUS AcquireResources(BOOLEAN acquire_video, BOOLEAN acquire_persistable_iframe)
{
    DL_STATUS status = DL_OK;
    UBYTE module_index = 0;
    DL_ASSET *asset = NULL;
    UBYTE  num_of_resource_modules = 0;
    DL_ASSET_FETCH_STATUS fetch_status = DL_ASSET_FETCH_STATUS_NOT_ACQUIRED;
    UBYTE file_name[DL_MAX_FILENAME_LENGTH] = {0};
    BOOLEAN resource_acquisition_start = FALSE;

    InitializeCurrentModule(DL_MODULE_TYPE_RESOURCE);

    if (acquire_video == TRUE)
    {
        num_of_resource_modules++;
    }

    if (acquire_persistable_iframe == TRUE)
    {
        num_of_resource_modules++;
    }

    if ((acquire_video == TRUE) && (acquire_persistable_iframe == TRUE))
    {
        resource_acquisition_start = TRUE;
    }

    if ((acquire_video == FALSE) && (acquire_persistable_iframe == FALSE))
    {
        num_of_resource_modules = f_dl_info.DataSource_GetMaxOpenFile(DL_MODULE_TYPE_RESOURCE);
    }
    else if (f_dl_info.dl_state != DL_STATE_INIT)
    {
        /* CQ#ULive01733307 Don't wait for the iframe to be acquired other than boot-up scenario */
        SetState(DL_STATE_READY);
    }

    while(module_index < num_of_resource_modules)
    {
        memset ((char *)file_name, 0x00, DL_MAX_FILENAME_LENGTH);

        if (TRUE == acquire_video)
        {
            asset = DLDATABASE_GetPersistableAsset(DL_ASSET_TYPE_VIDEO, DL_ASSET_FETCH_STATUS_NOT_ACQUIRED);
            if(asset != NULL)
            {
                acquire_video = FALSE;
            }
        }
        else if (TRUE == acquire_persistable_iframe)
        {
            asset = DLDATABASE_GetPersistableImageAsset(DL_IMAGE_TYPE_MPEG_I_FRAME,DL_ASSET_FETCH_STATUS_NOT_ACQUIRED);
            if(asset != NULL)
            {
                acquire_persistable_iframe = FALSE;
            }
        }
        else
        {
            /* Get all Image(persist/non perist) asset which is not acquired.
             * This will be called continously till acquire all images */
            asset = DLDATABASE_GetAdAssetByFetchStatus(DL_ASSET_TYPE_IMAGE,fetch_status);
            if (NULL == asset)
            {
                /* No image assets to acquire,acquire video ad*/
                asset = DLDATABASE_GetAdAssetByFetchStatus(DL_ASSET_TYPE_VIDEO, fetch_status);
            }
        }

        if (asset != NULL)
        {
            if ((DL_ASSET_TYPE_IMAGE == asset->asset_type) && (asset->asset.image_asset != NULL))
            {
                strncpy((char*)file_name, (char*)asset->asset.image_asset->file_name,
                        asset->asset.image_asset->file_name_length);
            }
            else if ((DL_ASSET_TYPE_VIDEO == asset->asset_type) && (asset->asset.video_asset != NULL))
            {
                strncpy((char*)file_name, (char*)asset->asset.video_asset->file_name,
                        asset->asset.video_asset->file_name_length);
            }
            else
            {
                DL_ERROR_DBG(("AcquireResources: get asset file name failed "));
            }

            DL_DBG(("AcquireResources : Acquiring resource with ID = [%d]",
                    asset->asset_id));

#ifdef FEATURE_TMPFS_SUPPORT /*sunilsas: for epg ads*/
            strcpy((char*)f_dl_info.current_module.module.resource_module[module_index].storage_path,
                    (char *)g_storage_info.path_name);
#else
            strcpy((char*)f_dl_info.current_module.module.resource_module[module_index].storage_path,
                    (char *)DL_BFS_PARTITION);
#endif /* FEATURE_TMPFS_SUPPORT */

            strcat((char*)f_dl_info.current_module.module.resource_module[module_index].storage_path,
                    (char*)file_name);

            status = f_dl_info.DataSource_AcquireResourceModule(&f_dl_info.current_module.module.resource_module[module_index], file_name);

            if(status == DL_OK)
            {
                status = DLDATABASE_UpdateAssetInfo(asset->asset_id,DL_ASSET_FETCH_STATUS_ACQUIRING,NULL);
                f_dl_info.current_module.module.resource_module[module_index].asset_id = asset->asset_id;
                /* Increment the number of modules requested */
                f_dl_info.current_module.num_of_modules_requested++;
            }
            else
            {
                status = DLDATABASE_UpdateAssetInfo(asset->asset_id,DL_ASSET_FETCH_STATUS_ACQUIRE_FAIL,NULL);
                DL_ERROR_DBG(("AcquireResources : Not able request for asset ID = [%d] asset name [%s]",asset->asset_id, file_name));
                SetState(DL_STATE_READY);
            }
        }
        else if (TRUE == acquire_video)
        {
            /* If there is no video to be acquired set DL state Ready and start
             * acquiring other resource modules
             */
           DL_DBG(("AcquireResources : no video to be acquired"));
           acquire_video = FALSE;
           num_of_resource_modules--;
           if(acquire_persistable_iframe == FALSE)
           {
               SetState(DL_STATE_READY);
               f_dl_info.current_module.module_type = DL_MODULE_TYPE_RESOURCE;
               num_of_resource_modules = f_dl_info.DataSource_GetMaxOpenFile(DL_MODULE_TYPE_RESOURCE);
           }
           continue;
        }
        else if(acquire_persistable_iframe == TRUE)
        {
            /* If there is no Iframe to be acquired set DL state Ready and start
             * acquiring other resource modules
             */
           DL_DBG(("AcquireResources : no iframe to be acquired"));
           acquire_persistable_iframe = FALSE;
           num_of_resource_modules--;
           if(acquire_video == FALSE)
           {
               SetState(DL_STATE_READY);
               f_dl_info.current_module.module_type = DL_MODULE_TYPE_RESOURCE;
               num_of_resource_modules = f_dl_info.DataSource_GetMaxOpenFile(DL_MODULE_TYPE_RESOURCE);
           }
           continue;
        }
        else if(fetch_status == DL_ASSET_FETCH_STATUS_NOT_ACQUIRED)
        {
            DL_DBG(("AcquireResources() ReAcquring Failed assets"));
            fetch_status = DL_ASSET_FETCH_STATUS_ACQUIRE_FAIL;
            continue;
        }
        else if(f_dl_info.current_module.num_of_modules_requested == 0)
        {
            DL_DBG(("AcquireResources : All the resources are acquired"));
            DL_DBG(("AcquireResources : Destroying Resource Module App..."));
            f_dl_info.current_module.module_type = DL_MODULE_TYPE_INVALID;
            status = f_dl_info.DataSource_AcquisitionUnInit(DL_MODULE_TYPE_RESOURCE);
            DL_DBG(("AcquireResources : Send Event DL_ACQUISITION_STATUS_UPDATED"));

            if(resource_acquisition_start == FALSE)
            {
                /*Started to acquire the resouces but there are no ads to acqurie... All are uptodate.
                As there were no updates done to the ad DB... There is need to notify EPG*/
            DLUTIL_NotifyApplication(DL_EV_AD_ACQUISITION_EVENT,(void*)DL_ACQUISITION_STATUS_UPDATED);
            }
            break;
        }
        module_index++;
    }
    DL_DBG(("AcquireResources : status = [%d]",status));
    return status;
}

static DL_STATUS ProcessControlModuleAcquire(DL_PAYLOAD_MODULE *module_info)
{
    DL_STATUS status = DL_ERROR;
    UBYTE module_type = DL_CONTROL_MODULE_TYPE_ADT;

    DL_DBG(("ProcessControlModuleAcquire : request status = [%d]",
            module_info->request_status));

    if (f_dl_info.current_module.module_type == DL_MODULE_TYPE_CONTROL)
    {
        for (; module_type < DL_CONTROL_MODULE_TYPE_MAX; module_type++)
        {
            if (f_dl_info.current_module.module.control_module[module_type].module_handle == module_info->handle)
            {
                /* Check for request status, if module is acquired then status
                would be TRUE else FALSE */
                if (module_info->request_status == TRUE && module_info->data != NULL)
                {
                    DL_DBG(("ProcessControlModuleAcquire : module Name = [%s], module version = [%d]",
                            f_dl_info.current_module.module.control_module[module_type].module_name,module_info->version));
                    f_dl_info.current_module.num_of_modules_acquired++;

                    /* Delete Module */
                    status = f_dl_info.DataSource_CloseModule(
                        f_dl_info.current_module.module.control_module[module_type].module_handle,
                        DL_MODULE_TYPE_CONTROL);
                }
                else
                {
                    DL_DBG(("ProcessControlModuleAcquire : module acquisition failed for module Name = [%s]",
                            f_dl_info.current_module.module.control_module[module_type].module_name));
                    DL_DBG(("ProcessControlModuleAcquire : dl state %d and Nvram flag %d", f_dl_info.dl_state,
                        DLUTIL_GetAcquisitionNvramFlag()));

                    if((f_dl_info.dl_state == DL_STATE_INIT) && (DLUTIL_GetAcquisitionNvramFlag() == TRUE))
                    {
                        f_dl_info.current_module.num_of_modules_failed++;
                    }
                    else
                    {
                        DL_DBG(("ProcessControlModuleAcquire : Trigger re-acquisition of Control Module"));
                        status = f_dl_info.DataSource_AcquireControlModule(&f_dl_info.current_module.module.control_module[module_type]);

                        if(status != DL_OK)
                        {
                            f_dl_info.current_module.num_of_modules_failed++;
                            DL_ERROR_DBG(("ProcessControlModuleAcquire : DL_CoreAcquireControlModule failed  module_type = [%d]", module_type));
                        }
                    }
                }

                if ((f_dl_info.current_module.num_of_modules_acquired +
                    f_dl_info.current_module.num_of_modules_failed) == f_dl_info.current_module.num_of_modules_requested)
                {
	             f_dl_info.current_module.module_type = DL_MODULE_TYPE_INVALID;
                    status |= ProcessControlModuleAcquireComplete();
                }
                break;
            }
        }
    }
    else
    {
        DL_ERROR_DBG(("ProcessControlModuleAcquire : Current Module is not DL_MODULE_TYPE_CONTROL"));
    }
    DL_DBG(("ProcessControlModuleAcquire : status = [%d]",status));
    return status;
}

static DL_STATUS ProcessResourceModuleAcquire(DL_PAYLOAD_MODULE *module_info)
{
    DL_STATUS status = DL_ERROR;
    UBYTE module_index = 0;
#ifdef FEATURE_PERSIST_ADS_IN_AV_SUPPORT
    DL_ASSET *asset = NULL;
#endif /* FEATURE_PERSIST_ADS_IN_AV_SUPPORT */

    DL_DBG(("ProcessResourceModuleAcquire : request status = [%d]",
            module_info->request_status));
    if (f_dl_info.current_module.module_type == DL_MODULE_TYPE_RESOURCE)
    {
        for (; module_index < f_dl_info.DataSource_GetMaxOpenFile(DL_MODULE_TYPE_RESOURCE); module_index++)
        {
            /* Check module handle is matching for which resource */
            if (f_dl_info.current_module.module.resource_module[module_index].module_handle == module_info->handle)
            {
                /* Check for request status, if module is acquired then status
                would be TRUE else FALSE */
                if (module_info->request_status == TRUE && module_info->data != NULL)
                {
                    DL_DBG(("ProcessResourceModuleAcquire Module Acquired asset ID: %d",
                                    f_dl_info.current_module.module.resource_module[module_index].asset_id));

                    f_dl_info.current_module.num_of_modules_acquired++;

                    status = DLDATABASE_UpdateAssetInfo(f_dl_info.current_module.module.resource_module[module_index].asset_id,
                                                    DL_ASSET_FETCH_STATUS_ACQUIRED,NULL);
#ifdef FEATURE_PERSIST_ADS_IN_AV_SUPPORT
                    /* If this feature is enabled, assets will be persisted after acquisition.
                        else, assets will be persisted based on EPG call.*/
                    asset = DLDATABASE_GetAssetFromAssetDatabase(f_dl_info.current_module.module.resource_module[module_index].asset_id);
                    if (asset != NULL)
                    {
                        if (((DL_ASSET_TYPE_VIDEO == asset->asset_type) && (TRUE == asset->asset.video_asset->is_persistable)) || \
                            ((DL_ASSET_TYPE_IMAGE == asset->asset_type) && (TRUE == asset->asset.image_asset->is_persistable)))
                        {
                            status |= DLPERSIST_PersistAdData(f_dl_info.control_module_base);
                        }
                    }
#endif /* FEATURE_PERSIST_ADS_IN_AV_SUPPORT */
                }
                else
                {
                    DL_ERROR_DBG(("ProcessResourceModuleAcquire Module Acquisition Failed asset ID: %d",
                                    f_dl_info.current_module.module.resource_module[module_index].asset_id));

                    status = DLDATABASE_UpdateAssetInfo(f_dl_info.current_module.module.resource_module[module_index].asset_id,
                                                DL_ASSET_FETCH_STATUS_ACQUIRE_FAIL,NULL);

                    f_dl_info.current_module.num_of_modules_failed++;
                    /* Delete the failed module/file */
                    DeleteAsset(NULL, f_dl_info.current_module.module.resource_module[module_index].storage_path);
                }

                /* Delete Module after processing Data */
                 status |= f_dl_info.DataSource_CloseModule(
                                        f_dl_info.current_module.module.resource_module[module_index].module_handle,
                                        DL_MODULE_TYPE_RESOURCE);

                /* If all the requested modules are requested then set the module
                type to invalid and state to READY */
                if ((f_dl_info.current_module.num_of_modules_acquired +
                        f_dl_info.current_module.num_of_modules_failed) ==
                        (f_dl_info.current_module.num_of_modules_requested))
                {
                    SetState(DL_STATE_READY);
                    status = AcquireResources(FALSE, FALSE);
                }
                break;
            }
        }
    }
    else
    {
        DL_ERROR_DBG(("ProcessResourceModuleAcquire : Current Module is NOT DL_MODULE_TYPE_RESOURCE"));
    }

    DL_DBG(("ProcessResourceModuleAcquire : status = [%d]",status));
    return status;
}

static DL_STATUS ProcessControlModuleAcquireComplete(void)
{
    DL_STATUS status = DL_ERROR;

    DL_DBG(("ProcessControlModuleAcquireComplete : num_of_modules_requested = [%d],"
            " num_of_modules_acquired = [%d] num_of_modules_failed = [%d]",
            f_dl_info.current_module.num_of_modules_requested,
            f_dl_info.current_module.num_of_modules_acquired,
            f_dl_info.current_module.num_of_modules_failed));

   /* Create Database only if all the Control modules are acquired */
    if (f_dl_info.current_module.num_of_modules_failed == 0)
    {
        DL_DBG(("\n\nAd metadata Acquired Successfully......\n\n"));

        status = CreateAdDatabase(f_dl_info.current_module.module.control_module);
        if (status == DL_OK)
        {
            /* Free the previous module data if carete database with new data is success*/
            FreeInvalidControlModuleData(f_dl_info.control_module_base,
                                f_dl_info.current_module.module.control_module);
            DLUTIL_MemCpy(f_dl_info.control_module_base,
                        f_dl_info.current_module.module.control_module,
                        (DL_CONTROL_MODULE_TYPE_MAX * sizeof(DL_CONTROL_MODULE)));
#ifdef FEATURE_PERSIST_ADS_IN_AV_SUPPORT
            /* If this feature is enabled, Metadata will be persited if there is a change.
                else, Metadata will be persisted based on EPG call.*/
                DLPERSIST_PersistAdData(f_dl_info.control_module_base);
#endif /* FEATURE_PERSIST_ADS_IN_AV_SUPPORT */
        }
        else
        {
            /* Free the new module data if carete database with new data failed*/
            FreeInvalidControlModuleData(f_dl_info.current_module.module.control_module,
                                f_dl_info.control_module_base);
            /* Create databse with previous info */
            status = CreateAdDatabase(f_dl_info.control_module_base);
        }

        if (status == DL_OK)
        {
            status = InitAdAcquisition(DL_MODULE_TYPE_RESOURCE);
        }
        else
        {
            SetState(DL_STATE_READY);
        }
    }
    else
    {
        DL_DBG(("\n\nAd metadata Acquision Failed......\n\n"));

        FreeInvalidControlModuleData(f_dl_info.current_module.module.control_module,
                                f_dl_info.control_module_base);

        status = InitAdAcquisition(DL_MODULE_TYPE_RESOURCE);
    }
    DL_DBG(("ProcessControlModuleAcquireComplete : status = [%d]",status));
    return status;
}

static DL_STATUS CreateAdDatabaseFromFFS(void)
{
    DL_STATUS status = DL_ERROR;

    DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_NETWORK);
    status = DLPERSIST_GetAdMetaData(f_dl_info.control_module_base);
    if(status == DL_OK)
    {
        status = CreateAdDatabase(f_dl_info.control_module_base);
        if(status == DL_OK)
        {
            status = DLPERSIST_UpdateAdDatabaseWithPersistedAssetInfo();
        }
        /*Since we are persisting only the persitable campaigns on boot up irrespective of the module 
                  version new campain metadata has to be acquire */
        f_dl_info.control_module_base[DL_CONTROL_MODULE_TYPE_CAMPAIGN].module_version = DL_INVALID_MODULE_VERSION;
    }

    return status;
}

static DL_STATUS CreateAdDatabase(DL_CONTROL_MODULE *control_module)
{
    DL_STATUS status = DL_ERROR;
    UBYTE module_type = DL_CONTROL_MODULE_TYPE_ADT;

    if (control_module != NULL)
    {
        /* Set the DL state to Busy before creating database */
        SetState(DL_STATE_BUSY);
        status = DL_OK;
        for (; (status == DL_OK) && (module_type < DL_CONTROL_MODULE_TYPE_MAX); module_type++)
        {
            /* Parse all the control modules */
          
            
                status = control_module[module_type].parseModule(control_module[module_type].module_data,
                                control_module[module_type].module_size);
                DL_DBG(("CreateAdDatabase :parseModule :  module type = [%d] status = [%d]",
                        module_type, status));
            
        }

        if(status != DL_OK)
        {
            DestroyAdDatabase();
        }
        else
        {
            /* ICMS Phase-1, does not specify peristence falg for ad assets.
            If the persisted zone Id is configured then DL should persist the assets belongs to that zone.
            Projects using > ICMS Phase2, need not configure persisted zone ID */
            if(DLPERSIST_GetPersistedIframeZoneID() != DL_INVALID_ZONE_ID)
            {
                DLDATABASE_MakeAssetsPersistableByZoneID(DLPERSIST_GetPersistedIframeZoneID());
            }
        }
    }
    DL_DBG(("CreateAdDatabase : status = [%d]",status));
    return status;
}

static void DestroyAdDatabase(void)
{
    /* destroy profile data base */
    DLDATABASE_ResetProfileDatabase();

    /* destroy campaign &asset data base */
    DLDATABASE_MakeCampaignDatabaseInvalid();
    DLDATABASE_RemoveInvalidNodesFromCampaignDatabase();
    /* destroy Template data base */
    DLDATABASE_MakeTemplateDatabaseInvalid();
    DLDATABASE_RemoveInvalidNodesFromTemplateDatabase();
}

static void FreeInvalidControlModuleData(DL_CONTROL_MODULE *control_module_old,
                                DL_CONTROL_MODULE *control_module_update)
{
    UBYTE module_type = DL_CONTROL_MODULE_TYPE_ADT;

    for (; module_type < DL_CONTROL_MODULE_TYPE_MAX; module_type++)
    {
        /* free the data only for those modules for which version has changed  */
        if (control_module_old[module_type].module_version !=
            control_module_update[module_type].module_version)
        {
            DL_DBG(("FreeInvalidControlModuleData :module type = [%d], Old Version = [%d], New Version = [%d]",
                    module_type, control_module_old[module_type].module_version,
                    control_module_update[module_type].module_version));
            DLUTIL_Free((void **)&control_module_old[module_type].module_data);
        }
    }
}

static void InitializeCurrentModule(DL_MODULE_TYPE module_type)
{
    UBYTE module_index = 0;
    DL_ASSET *asset = NULL;

    asset = DLDATABASE_GetAdAssetByFetchStatus(DL_ASSET_TYPE_IMAGE,DL_ASSET_FETCH_STATUS_ACQUIRING);
    while(asset != NULL)
    {
        /* Delete the acquiring file */
#ifndef FEATURE_TMPFS_SUPPORT
        DeleteAsset(DL_BFS_PARTITION, asset->asset.image_asset->file_name);
#else
        DeleteAsset(g_storage_info.path_name, asset->asset.image_asset->file_name);
#endif /* FEATURE_TMPFS_SUPPORT */
        asset->fetch_status = DL_ASSET_FETCH_STATUS_NOT_ACQUIRED;
        asset = DLDATABASE_GetAdAssetByFetchStatus(DL_ASSET_TYPE_IMAGE,DL_ASSET_FETCH_STATUS_ACQUIRING);
    }

    asset = DLDATABASE_GetAdAssetByFetchStatus(DL_ASSET_TYPE_VIDEO,DL_ASSET_FETCH_STATUS_ACQUIRING);
    while(asset != NULL)
    {
        /* Delete the acquiring file */
#ifndef FEATURE_TMPFS_SUPPORT
        DeleteAsset(DL_BFS_PARTITION, asset->asset.video_asset->file_name);
#else
        DeleteAsset(g_storage_info.path_name, asset->asset.video_asset->file_name);
#endif /* FEATURE_TMPFS_SUPPORT */
        asset->fetch_status = DL_ASSET_FETCH_STATUS_NOT_ACQUIRED;
        asset = DLDATABASE_GetAdAssetByFetchStatus(DL_ASSET_TYPE_VIDEO,DL_ASSET_FETCH_STATUS_ACQUIRING);
    }

    if (module_type == DL_MODULE_TYPE_CONTROL)
    {
            DL_DBG(("InitializeCurrentModule : Aborting Resource Module Fetch ... New version of Metadata arrived"));
            DL_DBG(("InitializeCurrentModule : Destroying Resource Module App..."));

        /* CQ:ULive01467117
         * Client destruction has to happen irrespective of the current module type and
         * status of the function DataSource_AcquisitionUnInit() is not need to be validated.
         */
        f_dl_info.DataSource_AcquisitionUnInit(DL_MODULE_TYPE_RESOURCE);

        DLUTIL_MemSet(&f_dl_info.current_module,0,sizeof(f_dl_info.current_module));
        /* Copy the current module information into Updated module information
        information of only changed modules will be modified */
        DLUTIL_MemCpy(f_dl_info.current_module.module.control_module,
                    f_dl_info.control_module_base,
                    (DL_CONTROL_MODULE_TYPE_MAX * sizeof(DL_CONTROL_MODULE)));
    }
    else if(module_type == DL_MODULE_TYPE_RESOURCE)
    {
        for (module_index = 0; module_index < f_dl_info.DataSource_GetMaxOpenFile(module_type); module_index++)
        {
            f_dl_info.current_module.module.resource_module[module_index].module_handle = DL_INVALID_MODULE_HANDLE;
            f_dl_info.current_module.module.resource_module[module_index].asset_id = DL_INVALID_ASSET_ID;
        }
    }

    /* Set the current module type to Control */
    f_dl_info.current_module.module_type = module_type;
    f_dl_info.current_module.num_of_modules_requested = 0;
    f_dl_info.current_module.num_of_modules_acquired = 0;
    f_dl_info.current_module.num_of_modules_failed = 0;
}

static void SetState(DL_STATE dl_state)
{
    if (f_dl_info.dl_state != dl_state)
    {
        switch(dl_state)
        {
        case DL_STATE_INIT:
            f_dl_info.dl_state = dl_state;
            break;

        case DL_STATE_BUSY:
            if (f_dl_info.dl_state != DL_STATE_INIT)
            {
                f_dl_info.dl_state = dl_state;
            }
            break;

        case DL_STATE_READY:
            if(f_dl_info.dl_state == DL_STATE_INIT)
            {
                if(DLUTIL_GetAcquisitionNvramFlag() == TRUE)
                {
                    DLPERSIST_PersistAdData(f_dl_info.control_module_base);
                }
                else
                {
                    DL_UpdateEPGAdsNvramData();
                }

                DL_DBG(("SetState : Notify DL_EV_AD_ACQUISITION_EVENT"));
                DLUTIL_NotifyApplication(DL_EV_AD_ACQUISITION_EVENT,(void*)DL_ACQUISITION_STATUS_COMPLETED);
            }
            f_dl_info.dl_state = dl_state;
            break;
        }
    }
    DL_DBG(("SetState : dl_state = [%d]", dl_state));
}

static void UpdatePopupAdNode(USHORT zone_id, LONG ad_repeat_time)
{
    DL_POPUP_AD_NODE *time_node = f_dl_info.ad_timer.time_node;
    DL_POPUP_AD_NODE *last_time_node = NULL;

    while(time_node != NULL)
    {
        if (time_node->zone_id == zone_id)
        {
            DL_DBG(("UpdatePopupAdNode : Timer found zone_id[0x%x]", zone_id));
            break;
        }
        last_time_node = time_node;
        time_node = time_node->next;
    }

    /* If doesnt exist, create new pool which is fixed memory */
    if ((time_node == NULL) && (ad_repeat_time != 0))
    {
        DL_DBG(("UpdatePopupAdNode : Timer already not exist for zone_id[0x%x]", zone_id));

        if (DL_OK == DLUTIL_Malloc(sizeof(DL_POPUP_AD_NODE), (void **)&time_node))
        {
            time_node->zone_id = zone_id;

            if (last_time_node == NULL)
            {
                f_dl_info.ad_timer.time_node = time_node; /* Add in Root Node */
            }
            else
            {
                last_time_node->next = time_node; /* Append in Last Node */
            }
        }
        else
        {
            DL_ERROR_DBG(("UpdatePopupAdNode : Node not created "));
        }
    }

    if (time_node != NULL)
    {
        if (ad_repeat_time == 0)
        {
            /* Stop if any timer is running for the zone ID */
            time_node->notify_time.mutc = (ULONG)DL_INVALID_TIME;
            time_node->notify_time.mjd = (USHORT)DL_INVALID_TIME;
            StartPopupAdTimer();
        }
        else if (DL_OK == DLUTIL_GetCurrentTime(&time_node->notify_time))
        {
            if (DL_OK == DLUTIL_AddSecondsToNdsTime(&time_node->notify_time, ad_repeat_time))
            {
                StartPopupAdTimer();
            }
        }
    }

    DL_DBG(("UpdatePopupAdNode()"));
    DL_EXIT_DBG(("UpdatePopupAdNode()"));
}

static void StartPopupAdTimer(void)
{
    DL_POPUP_AD_NODE *minimum_time = f_dl_info.ad_timer.time_node;
    NDS_TIME current_time = {0};
    NDS_TIME notify_time = {0};
    LONG time_diff = DL_INVALID_TIME;
    LONG diff = DL_INVALID_TIME;
    DL_STATUS status = DL_ERROR;

    DL_ENTRY_DBG(("StartPopupAdTimer()"));

    if (DL_OK == DLUTIL_GetCurrentTime(&current_time))
    {
        /* Get least timer */
        while(minimum_time != NULL)
        {
            if ((minimum_time->notify_time.mutc != (ULONG)DL_INVALID_TIME) &&
                (minimum_time->notify_time.mjd != (USHORT)DL_INVALID_TIME))
            {
                diff = DLUTIL_TimeDiff(&minimum_time->notify_time, &current_time);
                if ((ULONG)time_diff > (ULONG)diff)
                {
                    time_diff = diff;
                    notify_time.mjd = minimum_time->notify_time.mjd;
                    notify_time.mutc = minimum_time->notify_time.mutc;
                    DL_DBG(("StartPopupAdTimer: time_diff[%d] zone_id[0x%x] cur_mutc[0x%x]",time_diff,minimum_time->zone_id,current_time.mutc));
                }
            }
            minimum_time = minimum_time->next;
        }

        /* Stop if already runing */
        if ((f_dl_info.ad_timer.timer_id != DL_INVALID_TIMER_ID) &&
            (DLUTIL_TimeDiff(&notify_time, &f_dl_info.ad_timer.exist_alarm_time) != 0))
        {
            DL_StopTimer(f_dl_info.ad_timer.timer_id);
            f_dl_info.ad_timer.timer_id = DL_INVALID_TIMER_ID;
        }

        /* Start timer */
        if ((time_diff > 0) && (f_dl_info.ad_timer.timer_id == DL_INVALID_TIMER_ID))
        {
            status = DLUTIL_StartTimer((ULONG)time_diff, &f_dl_info.ad_timer.timer_id, &PopupAdTimerCallback,NULL);
            if (status == DL_OK)
            {
                f_dl_info.ad_timer.exist_alarm_time.mjd = notify_time.mjd;
                f_dl_info.ad_timer.exist_alarm_time.mutc= notify_time.mutc;
            }
            DL_DBG(("StartPopupAdTimer : time_diff[0x%x] cur.mutc[%d] status[%d]",time_diff,current_time.mutc,status));
        }
    }
    else
    {
        DL_ERROR_DBG(("StartPopupAdTimer : Current Time Not available"));
    }
    DL_EXIT_DBG(("StartPopupAdTimer()"));
}

static DL_STATUS PopupAdTimerCallback(void)
{
    DL_POPUP_AD_NODE *minimum_time = f_dl_info.ad_timer.time_node;
    NDS_TIME current_time = {0};
    DL_ENTRY_DBG(("PopupAdTimerCallback()"));

    f_dl_info.ad_timer.timer_id = DL_INVALID_TIMER_ID;
    if (DL_OK == DLUTIL_GetCurrentTime(&current_time))
    {
        while(minimum_time != NULL)  /* Notify expired timers */
        {
            if (DLUTIL_TimeDiff(&minimum_time->notify_time, &current_time) <= 0)
            {
                DL_DBG(("PopupAdTimerCallback: Time expired for Zone_ID[%d] DL_STATE[%d] cur.mutc[0x%x]",
                        minimum_time->zone_id,DL_GetState(),current_time.mutc));

                if (DL_GetState() == DL_STATE_READY)
                {
                    DL_DBG(("PopupAdTimerCallback() Notify DL_EV_AUTO_AD_EVENT zone_id[%d] cur_mutc[0x%x]",minimum_time->zone_id,current_time.mutc));
                    minimum_time->notify_time.mutc = (ULONG)DL_INVALID_TIME;
                    minimum_time->notify_time.mjd = (USHORT)DL_INVALID_TIME;
                    DLUTIL_NotifyApplication(DL_EV_AUTO_AD_EVENT, (void*)&minimum_time->zone_id);
                }
            }
            minimum_time = minimum_time->next;
        }
    }
    else
    {
        DL_ERROR_DBG(("PopupAdTimerCallback : Current Time Not available"));
    }

    StartPopupAdTimer();

    DL_DBG(("PopupAdTimerCallback()"));
    DL_EXIT_DBG(("PopupAdTimerCallback()"));
    return DL_OK;
}

static DL_STATUS HandleResolutionChange(ULONG event, void *payload)
{
    DL_STATUS status = DL_OK;
    UBYTE db_type    = DL_DATABASE_TYPE_RESIDENT;

    DL_DBG(("HandleResolutionChange, event = [%x]",event));

    if (payload != NULL)
    {
        f_dl_info.resolution_type = *((ULONG *)payload);
        for (; db_type < DL_DATABASE_MAX; db_type++)
        {
            DLDATABASE_SetActiveAdDataBaseType(db_type);
            status |= RecreateDatabase();
        }
    }

    DL_DBG(("HandleResolutionChange, status = [%d]",status));
    return status;
}

static DL_STATUS HandleAdDataPersistence(ULONG event, void *payload)
{
    DL_STATUS status = DL_ERROR;
    DL_DBG(("HandleAdDataPersistence, event = [%x]",event));

    if (payload != NULL)
    {
        status = DLPERSIST_PersistAdData(f_dl_info.control_module_base);
        DLUTIL_NotifyApplication(DL_EV_AD_ACQUISITION_EVENT,(void*)DL_ACQUISITION_STATUS_PERSISTED);
    }

    DL_DBG(("HandleAdDataPersistence, status = [%d]",status));
    return status;
}

static DL_STATUS RecreateDatabase(void)
{
    DL_STATUS status    = DL_ERROR;
    DL_DB_TYPE db_type  = DLDATABASE_GetActiveAdDataBaseType();

    DL_DBG(("RecreateDatabase"));

    if (db_type == DL_DATABASE_TYPE_RESIDENT)
    {
        SetState(DL_STATE_BUSY);
        CreateResidentAdDatabse();
        SetState(DL_STATE_READY);
        status = DL_OK;
    }
    else if (db_type == DL_DATABASE_TYPE_NETWORK)
    {
        SetState(DL_STATE_BUSY);
        status = CreateAdDatabase(f_dl_info.control_module_base);

        if (f_dl_info.dl_state != DL_STATE_INIT)
        {
            SetState(DL_STATE_READY);
        }

        if (status == DL_OK)
        {
            status = InitAdAcquisition(DL_MODULE_TYPE_RESOURCE);
        }
    }

    DL_DBG(("RecreateDatabase,db_type[%d] status = [%d]", db_type, status));
    return status;
}

static void CreateResidentAdDatabse(void)
{
    DL_STATUS           dl_status                                   = DL_ERROR;
    DL_CONTROL_MODULE   control_module[DL_CONTROL_MODULE_TYPE_MAX]  = {{0}};

    DLDATABASE_SetActiveAdDataBaseType(DL_DATABASE_TYPE_RESIDENT);
    InitializeControlModule(control_module);

    dl_status = DLPERSIST_GetResidentAdMetaData(control_module);
    DL_DBG(("CreateResidentAdDatabse : DLPERSIST_GetResidentAdMetaData status = [%d]",dl_status));

    if (dl_status == DL_OK)
    {
        dl_status = CreateAdDatabase(control_module);
        DL_DBG(("CreateResidentAdDatabse : CreateAdDatabase status = [%d]",dl_status));

        if (dl_status == DL_OK)
        {
            DLDATABASE_UpdateResidentImageAssetInfo(DL_ASSET_FETCH_STATUS_PERSISTED);
        }
    }
}

/* Check for persistable asset in database and update the NVRAM flag accorndingly*/
void DL_UpdateEPGAdsNvramData(void)
{
    DL_ASSET *asset = NULL;

    DL_ENTRY_DBG(("DL_UpdateEPGAdsNvramData"));

    asset = DLDATABASE_GetPersistableAsset(DL_ASSET_TYPE_IMAGE,~DL_ASSET_FETCH_STATUS_PERSISTED);
    if (NULL == asset)
    {
        asset = DLDATABASE_GetPersistableAsset(DL_ASSET_TYPE_VIDEO,~DL_ASSET_FETCH_STATUS_PERSISTED);
    }

    if (asset != NULL)
    {
        DL_DBG(("DL_UpdateEPGAdsNvramData, setting NVRAM flag to TRUE"));
        DLUTIL_SetAcquisitionNvramFlag(TRUE);
    }
    else
    {
        DL_DBG(("DL_UpdateEPGAdsNvramData, setting NVRAM flag to FALSE"));
        DLUTIL_SetAcquisitionNvramFlag(FALSE);
    }

    DL_EXIT_DBG(("DL_UpdateEPGAdsNvramData"));
}


static DL_STATUS InitAdAcquisition(DL_MODULE_TYPE module_type)
{
    DL_STATUS status = DL_OK;

    DL_DBG(("InitAdAcquisition current_module_type= %d newt_module_type= %d\n",f_dl_info.current_module.module_type,module_type));

    if(module_type == DL_MODULE_TYPE_RESOURCE)
    {
        if(f_dl_info.dl_state != DL_STATE_INIT)
        {
            DL_UpdateEPGAdsNvramData();
        }

        if(f_dl_info.current_module.module_type != DL_MODULE_TYPE_CONTROL)
        {
            f_dl_info.current_module.module_type = module_type;
            status =  f_dl_info.DataSource_AcquisitionInit(module_type);
        }
    }
    else if(module_type == DL_MODULE_TYPE_CONTROL)
    {
        f_dl_info.current_module.module_type = module_type;
        status =  f_dl_info.DataSource_AcquisitionInit(module_type);
    }

    return status;
}

static DL_STATUS HandlePostponedJob(ULONG event, void *payload)
{
    DL_STATUS status = DL_ERROR;
    DL_DBG(("HandlePostponedJob, event = [0x%x]", event));

    DLPERSIST_DeleteInvalidAdAssets();
    status = DLPERSIST_PersistAdData(f_dl_info.control_module_base);

    return status;
}

static DL_STATUS HandleCreateClient(ULONG event, void *payload)
{
    DL_STATUS status = DL_OK;
    DL_MODULE_TYPE  module_type = DL_MODULE_TYPE_INVALID;

    DL_DBG(("HandleCreateClient, event = [0x%x]", event));
    DL_DBG(("HandleCreateClient current_module_type= %d newt_module_type= %d\n",f_dl_info.current_module.module_type,module_type));

    module_type = *((ULONG *)payload);
    status = ActionCreateClient(module_type);

    return status;
}

static void DeleteAsset(UBYTE *path, UBYTE *file_name)
{
    UBYTE file_path[DL_MAX_FILENAME_LENGTH] = {0};

    if(file_name != NULL)
    {
        DL_DBG(("DeleteAsset, file_name = [%s]", file_name));
#ifndef FEATURE_TMPFS_SUPPORT
        strcpy((char*)file_path,(char *)DL_BFS_SCHEMA);
#else
        strcpy((char*)file_path,(char *)DL_TMPFS_SCHEMA);
#endif /* FEATURE_TMPFS_SUPPORT */
        if(path != NULL)
        {
            strcat((char*)file_path,(char *)path);
        }
        strcat((char*)file_path, (char*)file_name);
        DLFILE_OFSDelete(file_path);
    }
}

