/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  GirgitManager                                       *
*  Task/Module Name    :  UpdateManager                                       *
*  File Name           :  updatemanager.c                                     *
*  Author              :  Pranay J                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. Clear Case for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:           $$Author:                   $$Date:                 $ *
*                                                                             *
*******************************************************************************/
#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"

#include "resourcepool.h"

#include "girgitcontrol.h"
#include "girgitconfig.h"
#include "urlretriever.h"
#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "skinloader.h"
#include "girgitresource.h"
#include "girgitparser.h"
#include "triggerhandler.h"
#include "girgitmanager.h"
#include "updatemanager.h"
#include "skinscheduler.h"
#include "skincatalogloader.h"

#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_UPDATEMANAGER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

static ULONG f_trigger_handler_client_id = 0;

static UPDATE_STATE f_current_update_state;

static ULONG f_emmWaitTimerId = GiM_INVALID_TIMER_ID;

static ULONG f_nitWaitTimerId = GiM_INVALID_TIMER_ID;

/* used to identify DU for which notification to App was ramdomized*/
static ULONG f_pending_emm_version = 0;

static UPDATE f_failed_update = {0};

static ULONG f_GimUpdateTimeOutId = GiM_INVALID_TIMER_ID;

static ULONG f_current_skin_catalog_skin_type = SKIN_MAX_CATEGORIES;

static BOOLEAN f_enable_pvr = TRUE;

static BOOLEAN  f_handling_pending_lp = FALSE;

static GiM_LOADER*  f_lp_loader = NULL;

static HOUSEKEEPING_ACTIVITY f_temp_activity;

static void (*languagePackCatalogLoaderStatusCallback)(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfLanguagepacks);
/******************************************************************************
*                               Static Function Prototypes                    *
*******************************************************************************/

static GiM_STATUS loaderStatusCallback(_in_ ULONG loader_handle, _in_ E_GiM_LOADER_STATE loader_state);

static GiM_STATUS triggerHandlerCallback(_in_ E_GiM_TRIGGER_ACTION trigger_action, _in_ TRIGGER_CONTROL* trigger_control);

static GiM_STATUS persistencecontroller_statusCbk(_in_ PERSISTENCE_NOTIFICATION event,_in_ ULONG payload);

static GiM_STATUS handleSkinLoaderStatus(_in_ ULONG loader_handle, _in_ E_GiM_LOADER_STATE loader_state);

static GiM_STATUS handleSkinCatalogLoaderStatus(_in_ ULONG loader_handle, _in_ E_GiM_LOADER_STATE loader_state);

static GiM_STATUS getSkinCatalogFetchStatus(_out_ E_GiM_STATUS* catalog_fetch_status, _out_ ULONG* total_num_skins);

static GiM_STATUS handleLoaderStatusFailure(_in_ ULONG loader_handle);

static GiM_STATUS executeScheduledLoaders(void);

static void resetScheduledLoadersList(void);

static BOOLEAN isNotifyEMMTrigger(TRIGGER_CONTROL* trigger_control);

static GiM_STATUS NotifyEMMTrigger(TRIGGER_CONTROL* trigger_control);

static E_UPDATE_ACTION getUpdateActionFromLoaderAction(_in_ ULONG loader_handle);

static void resetUpdateState(void);

static void processSkinLoaderStatus(ULONG loader_handle, BOOLEAN is_success);

static BOOLEAN isTunerRequiredForHandlingPendingUpdates(void);

static void DumpCurrentUpdateState(void);

static GiM_STATUS createSkinCatalogLoaders(ULONG skin_type);

static GiM_STATUS createGirgitThemefromThemeInfo(_in_ THEME_INFO *theme_info,_out_ GIRGIT_THEME* girgit_theme,_in_ GiM_LOADER *applied_theme_loader);

static GiM_STATUS createGirgitLanguagePackfromLanguagePackInfo(_in_ LANGUAGEPACK_INFO *languagepack_info,_out_ GIRGIT_LANGUAGEPACK* girgit_languagepack,_in_ GiM_LOADER *applied_lp_loader);

static GiM_STATUS requestExecuteUpdate(UPDATE* update);

static GiM_STATUS executeUpdate(UPDATE* update);
#if 0
static GiM_STATUS executeLanguageChangeUpdate(GiM_ISO639 new_language, UBYTE new_image_mirror_type);

static GiM_STATUS changeLanguage(BOOLEAN update_string_font, BOOLEAN update_image_assets);

static GiM_STATUS loadNewLanguage(SKIN_LOADER *skin_loader, BOOLEAN update_string_font, BOOLEAN update_image_assets);
#endif

static BOOLEAN isValidUpdate(UPDATE* update);

static void RandomizeEMMNotification(void);

static GiM_STATUS ProcessEmmWaitTimerProc(TAG user_data);

GiM_STATUS getAppliedSkinDiagnostics(GiM_SKIN_DIAGNOSTICS *applied_skin_diags,UBYTE *num_of_skins);

GiM_STATUS getPendingSkinDiagnostics(GiM_SKIN_DIAGNOSTICS *pending_skin_diags,UBYTE *num_of_skins);

static GiM_STATUS HandleUpdateExecuteTimeOut(TAG user_data);

static void PerformPostLoadOperations(BOOLEAN *notify);

static GiM_STATUS HandleNITWaitTimeOut(TAG user_data);

void registerLanguagePackCatalogLoaderStatusHandler(_in_ void (*handler)(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfLanguagepacks));

static GiM_STATUS HandleLanguageLoadError(void);

static void
    HandleLPCatalogLoaderStatus_HandleSkinUpdates(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfLanguagepacks);

static void
    HandleLPCatalogLoaderStatus_HandleLanguageLoadError(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfLanguagepacks);

/*******************************************************************************************************
                                External Functions
********************************************************************************************************/

/*******************************************************************************************************
    Function    : GIRGITMANAGER_Init

    Description : Initialises the Girgit Manager

    Parameters  :

    Returns     : GiM_OK on successfull completion
                GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS UPDATEMANAGER_Init(void)
{
    GiM_STATUS status = GiM_ERROR;

    GiM_ENTRY_DBG(("UPDATEMANAGER_Init"));

    GiM_DBG(("UPDATEMANAGER_Init ::"));

    resetUpdateState();

    /* Loader Factory Initialization ... register callback func*/
    status = LOADERFACTORY_Init(loaderStatusCallback);

    /* Trigger Handler Initialization*/
    status |= TRIGGERHANDLER_Init();

    status |= TRIGGERHANDLER_RegisterClient(&f_trigger_handler_client_id);

    /* Register for Tiggers with Trigger Handler */
    status |= TRIGGERHANDLER_RegisterTrigger(f_trigger_handler_client_id ,
                    triggerHandlerCallback, E_GiM_TRIGGER_ACTION_ALL);

    /* Persistence Controller Initialization*/
    status |= PERSISTENCECONTROLLER_Init(persistencecontroller_statusCbk);

    GiM_DBG(("UPDATEMANAGER_Init :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("GIRGITMANAGER_Init"));
    return status;
}

/*******************************************************************************************************
    Function    : GiM_Callback_Handler

    Description : Handles the event notifications from Middleware

    Parameters  : _in_ ULONG event
                _in_ void * payload

    Returns     : GiM_OK on successfull completion
                GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS UPDATEMANAGER_HandleGirgitEvent(ULONG event,void * payload)
{
    GiM_STATUS  status      = GiM_ERROR;

    GiM_ENTRY_DBG(("UPDATEMANAGER_HandleGirgitEvent"));

    GiM_DBG(("UPDATEMANAGER_HandleGirgitEvent :: Recieved %s event",GiMLOG_GirgitEvent(event)));

    switch (event)
    {
        case GiM_EV_GIRGIT_EMM:
            status = TRIGGERHANDLER_HandleGirgitEMM(payload);
        break;

        case GiM_EV_GIRGIT_URL:
            status = TRIGGERHANDLER_HandleGirgitURL(payload);
            break;

        case GiM_EV_NEW_TDT_SUB_TABLE:
            status = TRIGGERHANDLER_HandleTimeNotification();
#ifdef FEATURE_GIRGIT_PERSISTENCE
            status |= PERSISTENCECONTROLLER_HandleTimeNotification();
#endif
            break;

        case GiM_EV_EXECUTE_UPDATE:
            status = executeUpdate((UPDATE*)payload);
        break;

        default:
            status  = GiM_ERROR;
            break;
    }

    GiM_DBG(("UPDATEMANAGER_HandleGirgitEvent :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_HandleGirgitEvent"));

    return status;

}

/*******************************************************************************************************
    Function    : GiMAPIUpdateManagerLoadUpdates

    Description : Loads an update

    Parameters  : _in_ ULONG update_handle

    Returns     : GiM_OK on successfull completion
                GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS UPDATEMANAGER_LoadUpdate(ULONG update_handle)
{
    GiM_STATUS      status  = GiM_ERROR;
    GiM_LOADER      *loader = NULL;
    UPDATE_LIST update_list = {0};
    SKIN_LOADER *skin_loader = NULL;

    GiM_ENTRY_DBG(("UPDATEMANAGER_LoadUpdate()"));

    GiM_DBG(("UPDATEMANAGER_LoadUpdate :: update_handle = 0x%x",update_handle));

    status = LOADERFACTORY_GetLoader(update_handle, &loader);
    if((status == GiM_OK) && (loader != NULL))
    {
        GiM_DBG(("UPDATEMANAGER_LoadUpdate :: Valid update_handle... loader_type = %s",GiMLOG_LoaderType(loader->loader_type)));

        resetUpdateState();

        f_current_update_state.current_update.action = ACTION_LOAD;

        f_current_update_state.current_update.data.update_handle = update_handle;

        if(loader->loader_type == LOADER_SKIN)
        {
            update_list.update_list = &(f_current_update_state.current_update);
            update_list.size++;

            GiM_DBG(("UPDATEMANAGER_LoadUpdate :: Scheduling Update for ACTION_LOAD"));

            status = SKINSCHEDULER_ScheduleUpdates(&update_list, f_current_update_state.scheduled_loaders_list);
            if(status == GiM_OK)
            {
                skin_loader = (SKIN_LOADER*)loader->loader;
                if(skin_loader->skin_category == SKIN_LANGUAGE_PACK)
                {
                    GiM_DBG(("UPDATEMANAGER_LoadUpdate :: Language Pack Loader ... setting language[%c%c%c] and mirror type[0x%x]",
                        skin_loader->skin_control.lang_code.lang[0],skin_loader->skin_control.lang_code.lang[1],skin_loader->skin_control.lang_code.lang[2],skin_loader->skin_control.image_mirror_type));
                    GIRGITMANAGER_SetLanguage(skin_loader->skin_control.lang_code);
                    GIRGITMANAGER_SetImageMirrorType(skin_loader->skin_control.image_mirror_type);
                    GiM_SetLanguagePackUpdateFlag(FALSE);
                }
            
                if(((SKIN_LOADER*)loader->loader)->skin_category == SKIN_BASE_EPG_UPDATE)
                {
                    f_current_update_state.reboot_flag = TRUE;
                }
                GiM_DBG(("UPDATEMANAGER_LoadUpdate :: Scheduling Done... Requesting to execute update"));
                status = requestExecuteUpdate(&f_current_update_state.current_update);
            }
            else
            {
                GiM_ERROR_DBG(("UPDATEMANAGER_LoadUpdate : Failed to Schedule update [0x%x]",update_handle));
            }
        }
        else
        {
            GiM_ERROR_DBG(("UPDATEMANAGER_LoadUpdate : Loader Type not supported update_handle [0x%x]",update_handle));
            status = GiM_NOT_SUPPORTED;
        }
    }
    else
    {
        GiM_ERROR_DBG(("UPDATEMANAGER_LoadUpdate : Unable to Get Loader update_handle [0x%x]",update_handle));
    }

    GiM_DBG(("UPDATEMANAGER_LoadUpdate :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_LoadUpdate"));

    return status;
}


/*******************************************************************************************************
    Function    : GiMAPIUpdateManagerUnoadUpdates

    Description : Unloads an update

    Parameters  : _in_ ULONG update_handle

    Returns     : GiM_OK on successfull completion
                GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS UPDATEMANAGER_UnLoadUpdate(ULONG update_handle)
{
    GiM_STATUS      status  = GiM_ERROR;
    GiM_LOADER      *loader = NULL;
    UPDATE_LIST update_list = {0};

    GiM_ENTRY_DBG(("UPDATEMANAGER_UnLoadUpdate()"));

    GiM_DBG(("UPDATEMANAGER_UnLoadUpdate :: update_handle = 0x%x",update_handle));

    status = LOADERFACTORY_GetLoader(update_handle, &loader);
    if((status == GiM_OK) && (loader != NULL))
    {
        GiM_DBG(("UPDATEMANAGER_UnLoadUpdate :: Valid update_handle... loader_type = %s",GiMLOG_LoaderType(loader->loader_type)));

        resetUpdateState();

        f_current_update_state.current_update.action = ACTION_UNLOAD;

        f_current_update_state.current_update.data.update_handle = update_handle;

        if(loader->loader_type == LOADER_SKIN)
        {
            update_list.update_list = &(f_current_update_state.current_update);
            update_list.size++;

            GiM_DBG(("UPDATEMANAGER_UnLoadUpdate :: Scheduling Update for ACTION_UNLOAD"));

            status = SKINSCHEDULER_ScheduleUpdates(&update_list, f_current_update_state.scheduled_loaders_list);
            if(status == GiM_OK)
            {
                if(((SKIN_LOADER*)loader->loader)->skin_category == SKIN_BASE_EPG_UPDATE)
                {
                    f_current_update_state.reboot_flag = TRUE;
                }               
                GiM_DBG(("UPDATEMANAGER_UnLoadUpdate :: Scheduling Done... Requesting to execute update"));
                status = requestExecuteUpdate(&f_current_update_state.current_update);
            }
            else
            {
                GiM_ERROR_DBG(("UPDATEMANAGER_UnLoadUpdate : Failed to Schedule update [0x%x]",update_handle));
            }
        }
        else
        {
            GiM_ERROR_DBG(("UPDATEMANAGER_UnLoadUpdate : Loader Type not supported update_handle [%d]",update_handle));
            status = GiM_NOT_SUPPORTED;
        }
    }
    else
    {
        GiM_ERROR_DBG(("UPDATEMANAGER_UnLoadUpdate : Unable to Get Loader update_handle [%d]",update_handle));
    }

    GiM_DBG(("UPDATEMANAGER_UnLoadUpdate :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_UnLoadUpdate"));

    return status;
}

/*******************************************************************************************************
    Function    : GiMAPIUpdateManagerRefreshGirgitResourcePool

    Description : Refreshes the resource pool

    Parameters  : _in_ REFRESH_REASON* refresh_reason

    Returns     : GiM_OK on successfull completion
                GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS UPDATEMANAGER_HandleHouseKeepingActivity(HOUSEKEEPING_ACTIVITY* housekeeping_activity)
{
    GiM_STATUS status = GiM_ERROR;

    GiM_ENTRY_DBG(("UPDATEMANAGER_HandleHouseKeepingActivity()"));

    GiM_DBG(("UPDATEMANAGER_HandleHouseKeepingActivity :: housekeeping_activity = %s",GiMLOG_HouseKeepingActivity(housekeeping_activity->activity)));

    if(housekeeping_activity != NULL)
    {
        resetUpdateState();

        f_current_update_state.current_update.action = ACTION_HANDLE_ACTIVITY;

        GiM_MemCpy(&(f_current_update_state.current_update.data.houseKeepingActivity),housekeeping_activity,sizeof(HOUSEKEEPING_ACTIVITY));

        GiM_DBG(("UPDATEMANAGER_HandleHouseKeepingActivity :: activity = %s",GiMLOG_HouseKeepingActivity(housekeeping_activity->activity)));

        switch(housekeeping_activity->activity)
        {
            case GIRGIT_HOUSEKEEPING_ACTIVITY_RESOLUTION_CHANGE:
                status = UPDATEMANAGER_ScheduleResolutionChange(housekeeping_activity->value.resolution);
                break;

            case GIRGIT_HOUSEKEEPING_ACTIVITY_LANGUAGE_CHANGE:
                status = UPDATEMANAGER_ScheduleLanguageChange(housekeeping_activity->value.language_info.language,housekeeping_activity->value.language_info.image_mirror_type);
                break;

            case GIRGIT_HOUSEKEEPING_ACTIVITY_HANDLE_PENDING_UPDATES:
                if(GiM_GetLanguagePackUpdateFlag() == TRUE)
                {
                    status = UPDATEMANAGER_HandleSkinUpdates();
                }

                if(status == GiM_ASYNCHRONOUS)
                {
                    f_handling_pending_lp = TRUE;
                    f_lp_loader = NULL;
                    GiM_MemCpy(&f_temp_activity,housekeeping_activity,sizeof(HOUSEKEEPING_ACTIVITY));
                }
                else
                {
                    f_handling_pending_lp = FALSE;
                    status = UPDATEMANAGER_HandlePendingUpdates();
                }
                break;

            default:
                GiM_ERROR_DBG(("UPDATEMANAGER_HandleHouseKeepingActivity :: activity not supported"));
                break;
        }

        if((status == GiM_OK) &&
            (f_current_update_state.scheduled_loaders_list[f_current_update_state.current_schedule_index] != GiM_INVALID_HANDLE))
        {
           status = requestExecuteUpdate(&f_current_update_state.current_update);
        }
        else if(status != GiM_ASYNCHRONOUS)
        {
            GIRGITMANAGER_SetResourceFilter(RESOURCE_SCHEMA_FILTER_GIRGIT_ALL);
            resetUpdateState();
            GiM_ERROR_DBG(("UPDATEMANAGER_HandlePendingUpdates : Unable to Schedule update / No updates to execute"));
        }
    }

    GiM_DBG(("UPDATEMANAGER_HandleHouseKeepingActivity :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_HandleHouseKeepingActivity"));

    return status;
}

/*******************************************************************************************************
    Function    : UPDATEMANAGER_LoadSkinCatalog

    Description : Load the skin catalog

    Parameters  : _in_ ULONG loader_handle

    Returns     : GiM_OK on successfull completion
                GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS UPDATEMANAGER_LoadSkinCatalog(_in_ ULONG loader_handle,_in_ ULONG skin_type)
{
    GiM_STATUS      status  = GiM_ERROR;
    ULONG       loader_list[MAX_NUM_SKIN_CATALOG_LOADERS] = {GiM_INVALID_HANDLE};

    GiM_ENTRY_DBG(("UPDATEMANAGER_LoadSkinCatalog()"));

    GiM_DBG(("UPDATEMANAGER_LoadSkinCatalog :: loader_handle = 0x%x",loader_handle));

    resetUpdateState();

    f_current_update_state.current_update.action = ACTION_LOAD;

    f_current_update_state.current_update.data.update_handle = loader_handle;

    f_current_skin_catalog_skin_type = skin_type;

    status = createSkinCatalogLoaders(skin_type);
    if(status == GiM_OK)
    {
        status = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_SKIN_CATALOG,LOADER_STATE_NONE,loader_list);

        if(status == GiM_OK)
        {
            if(loader_list[0] != GiM_INVALID_HANDLE)
            {
                status = GiM_MemCpy((void *)(f_current_update_state.scheduled_loaders_list),
                                    (void *)(loader_list),
                                    (sizeof(ULONG))*MAX_NUM_SKIN_CATALOG_LOADERS);

                if(status == GiM_OK)
                {
                    GiM_DBG(("UPDATEMANAGER_LoadSkinCatalog :: Scheduling Done... Requesting to execute update"));
                    status = requestExecuteUpdate(&f_current_update_state.current_update);
                }
                else
                {
                    GiM_ERROR_DBG(("UPDATEMANAGER_LoadSkinCatalog : Failed to Schedule update"));
                }
            }
            else
            {
                status  = GiM_ERROR;
                GiM_ERROR_DBG(("UPDATEMANAGER_LoadSkinCatalog : No Skin catalog loaders found"));
            }
        }
        else
        {
            GiM_ERROR_DBG(("UPDATEMANAGER_LoadSkinCatalog : Unable to Populate Loaders List "));
        }
    }
    else
    {
        GiM_ERROR_DBG(("UPDATEMANAGER_LoadSkinCatalog : Unable to Create Loaders "));
    }

    GiM_DBG(("UPDATEMANAGER_LoadSkinCatalog :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_LoadSkinCatalog"));

    return status;
}

/*******************************************************************************************************
    Function    : UPDATEMANAGER_UnloadSkinCatalog

    Description : UnLoad the skin catalog

    Parameters  : _in_ ULONG loader_handle

    Returns     : GiM_OK on successfull completion
                GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS UPDATEMANAGER_UnloadSkinCatalog(_in_ ULONG loader_handle,_in_ ULONG skin_type)
{
    GiM_STATUS      status  = GiM_ERROR;
    ULONG       skin_cat_loader_list[MAX_NUM_SKIN_CATALOG_LOADERS] = {GiM_INVALID_HANDLE};

    GiM_ENTRY_DBG(("UPDATEMANAGER_UnloadSkinCatalog()"));

    GiM_DBG(("UPDATEMANAGER_UnloadSkinCatalog :: loader_handle = 0x%x",loader_handle));

    resetUpdateState();

    f_current_update_state.current_update.action = ACTION_UNLOAD;

    f_current_update_state.current_update.data.update_handle = loader_handle;

    status = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_SKIN_CATALOG,LOADER_STATE_ALL,skin_cat_loader_list);

    if(status == GiM_OK)
    {
        status = GiM_MemCpy((void *)(f_current_update_state.scheduled_loaders_list),
                            (void *)(skin_cat_loader_list),
                            (sizeof(ULONG))*MAX_NUM_SKIN_CATALOG_LOADERS);

        if(status == GiM_OK)
        {
            GiM_DBG(("UPDATEMANAGER_UnloadSkinCatalog :: Scheduling Done... Requesting to execute update"));
            status = requestExecuteUpdate(&f_current_update_state.current_update);
        }
        else
        {
            GiM_ERROR_DBG(("UPDATEMANAGER_UnloadSkinCatalog : Failed to Schedule update"));
        }
    }
    else
    {
        GiM_ERROR_DBG(("UPDATEMANAGER_UnloadSkinCatalog : Unable to Populate Loaders List "));
    }

    GiM_DBG(("UPDATEMANAGER_UnloadSkinCatalog :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_UnloadSkinCatalog"));

    return status;
}


/*******************************************************************************************************
    Function    : GiMAPIUpdateManagerGetThemeCatalog

    Description : Get the theme catalog

    Parameters  : _out_ GIRGIT_THEME_CATALOG *theme_catalog

    Returns     : GiM_OK on successfull completion
                GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS UPDATEMANAGER_GetThemeCatalog(_out_ GIRGIT_THEME_CATALOG *theme_catalog)
{
    GiM_STATUS   status        = GiM_ERROR;
    GiM_STATUS   theme_status       = GiM_ERROR;
    ULONG        theme_cat_loader_list[MAX_NUM_SKIN_CATALOG_LOADERS] = {GiM_INVALID_HANDLE} ;
    GiM_LOADER  *gim_loader    = NULL;
    UBYTE iterator = 0;
    UBYTE stitched_catalog_iterator = 0;
    UBYTE source_catalog_iterator = 0;
    SKIN_CATALOG_CONTROL* source_catalog_control = NULL;
    THEME_INFO applied_theme_info;
    GiM_LOADER  *applied_theme_loader   = NULL;

    GiM_ENTRY_DBG(("UPDATEMANAGER_GetThemeCatalog()"));

    GiM_DBG(("UPDATEMANAGER_GetThemeCatalog :: theme_catalog = 0x%x",theme_catalog));

    if((theme_catalog != NULL) && (theme_catalog->girgit_themes != NULL))
    {
        GiM_DBG(("UPDATEMANAGER_GetThemeCatalog :: Populating Loaded THEME_CATALOG Loader"));

        status  = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_SKIN_CATALOG,LOADER_STATE_SUCCESS,theme_cat_loader_list);

        GiMUtil_GetLoaderForSkinCategory(SKIN_DERIVED_THEME,(void**)&applied_theme_loader);

        for(iterator=0; (theme_cat_loader_list[iterator] != GiM_INVALID_HANDLE) && (iterator < MAX_NUM_SKIN_CATALOG_LOADERS); iterator++)
        {
            status |= LOADERFACTORY_GetLoader(theme_cat_loader_list[iterator],&gim_loader);

            if((GiM_OK == status) && (NULL != gim_loader))
            {
                GiM_DBG(("UPDATEMANAGER_GetThemeCatalog :: THEME_CATALOG Loader Found"));

                /*Copy Themes from source catalog to Stitched catalog and create loaders for each of the themes */
                source_catalog_control = &(((SKIN_CATALOG_LOADER *)(gim_loader->loader))->skin_catalog_control);

                for(source_catalog_iterator = 0;
                    (source_catalog_iterator < source_catalog_control->num_skins) && (stitched_catalog_iterator < theme_catalog->num_themes);
                    source_catalog_iterator++)
                {
                    theme_status = createGirgitThemefromThemeInfo(&((THEME_INFO*)source_catalog_control->skin_info)[source_catalog_iterator],
                                                                    &(theme_catalog->girgit_themes[stitched_catalog_iterator]),applied_theme_loader);
                    if(GiM_OK == theme_status)
                    {
                        stitched_catalog_iterator++;
                    }
                    else
                    {
                        GiM_ERROR_DBG(("UPDATEMANAGER_GetThemeCatalog :: Unable to create skin Loader for Theme : %s", ((THEME_INFO*)source_catalog_control->skin_info)[source_catalog_iterator].theme_name));
                    }
                }
                GiM_DBG(("UPDATEMANAGER_GetThemeCatalog :: num_themes = 0x%x \t girgit_themes = 0x%x",theme_catalog->num_themes,theme_catalog->girgit_themes));
            }
            else
            {
                GiM_ERROR_DBG(("UPDATEMANAGER_GetThemeCatalog :: NO THEME_CATALOG Loader Loaded"));
            }
        }

        if(stitched_catalog_iterator < theme_catalog->num_themes)
        {
            GiM_DBG(("UPDATEMANAGER_GetThemeCatalog :: Adding applied theme to the list... stitched_catalog_iterator = 0x%x \t theme_catalog->num_themes = 0x%x",stitched_catalog_iterator,theme_catalog->num_themes));

            if(NULL != applied_theme_loader)
            {
                GiM_StrCpy((UBYTE*)&applied_theme_info.theme_name,((SKIN_LOADER*)(applied_theme_loader->loader))->skin_config->skin_name);
                GiM_StrCpy((UBYTE*)&applied_theme_info.preview_filename,(const UBYTE*)"");
                applied_theme_info.skin_control = ((SKIN_LOADER*)(applied_theme_loader->loader))->skin_control;

                theme_status = createGirgitThemefromThemeInfo(&applied_theme_info,
                                                                &(theme_catalog->girgit_themes[stitched_catalog_iterator]),applied_theme_loader);
            }
        }
    }
    else
    {
        GiM_ERROR_DBG(("UPDATEMANAGER_GetThemeCatalog :: Invalid Input"));
    }

    GiM_DBG(("UPDATEMANAGER_GetThemeCatalog :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_GetThemeCatalog"));

    return status;
}

/*******************************************************************************************************
    Function    : UPDATEMANAGER_GetLanguagePackCatalog

    Description : Get the LP catalog

    Parameters  : _out_ GIRGIT_LANGUAGEPACK_CATALOG *languagepack_catalog

    Returns     : GiM_OK on successfull completion
                GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS UPDATEMANAGER_GetLanguagePackCatalog(_out_ GIRGIT_LANGUAGEPACK_CATALOG *languagepack_catalog)
{
    GiM_STATUS   status        = GiM_ERROR;
    GiM_STATUS   skin_status       = GiM_ERROR;
    ULONG        lp_cat_loader_list[MAX_NUM_SKIN_CATALOG_LOADERS] = {GiM_INVALID_HANDLE} ;
    GiM_LOADER  *gim_loader    = NULL;
    UBYTE iterator = 0;
    UBYTE stitched_catalog_iterator = 0;
    UBYTE source_catalog_iterator = 0;
    SKIN_CATALOG_CONTROL* source_catalog_control = NULL;
    LANGUAGEPACK_INFO applied_lp_info;
    GiM_LOADER  *applied_lp_loader   = NULL;

    GiM_ENTRY_DBG(("UPDATEMANAGER_GetLanguagePackCatalog()"));

    GiM_DBG(("UPDATEMANAGER_GetLanguagePackCatalog :: languagepack_catalog = 0x%x",languagepack_catalog));

    if((languagepack_catalog != NULL) && (languagepack_catalog->girgit_languagepacks != NULL))
    {
        GiM_DBG(("UPDATEMANAGER_GetLanguagePackCatalog :: Populating Loaded SKIN_CATALOG Loader"));

        status  = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_SKIN_CATALOG,LOADER_STATE_SUCCESS,lp_cat_loader_list);

        GiMUtil_GetLoaderForSkinCategory(SKIN_LANGUAGE_PACK,(void**)&applied_lp_loader);

        for(iterator=0; (lp_cat_loader_list[iterator] != GiM_INVALID_HANDLE) && (iterator < MAX_NUM_SKIN_CATALOG_LOADERS); iterator++)
        {
            status |= LOADERFACTORY_GetLoader(lp_cat_loader_list[iterator],&gim_loader);

            if((GiM_OK == status) && (NULL != gim_loader))
            {
                GiM_DBG(("UPDATEMANAGER_GetLanguagePackCatalog :: LANGUAGEPACK_CATALOG Loader Found"));

                /*Copy Themes from source catalog to Stitched catalog and create loaders for each of the themes */
                source_catalog_control = &(((SKIN_CATALOG_LOADER *)(gim_loader->loader))->skin_catalog_control);

                for(source_catalog_iterator = 0;
                    (source_catalog_iterator < source_catalog_control->num_skins) && (stitched_catalog_iterator < languagepack_catalog->num_languagepacks);
                    source_catalog_iterator++)
                {
                    skin_status = createGirgitLanguagePackfromLanguagePackInfo(&((LANGUAGEPACK_INFO*)source_catalog_control->skin_info)[source_catalog_iterator],
                                                                    &(languagepack_catalog->girgit_languagepacks[stitched_catalog_iterator]),applied_lp_loader);
                    if(GiM_OK == skin_status)
                    {
                        stitched_catalog_iterator++;
                    }
                    else
                    {
                        GiM_ERROR_DBG(("UPDATEMANAGER_GetLanguagePackCatalog :: Unable to create skin Loader for Theme : %s", ((LANGUAGEPACK_INFO*)source_catalog_control->skin_info)[source_catalog_iterator].languagepack_name));
                    }
                }
                GiM_DBG(("UPDATEMANAGER_GetLanguagePackCatalog :: num_languagepacks = 0x%x \t girgit_languagepacks = 0x%x",languagepack_catalog->num_languagepacks,languagepack_catalog->girgit_languagepacks));
            }
            else
            {
                GiM_ERROR_DBG(("UPDATEMANAGER_GetLanguagePackCatalog :: NO THEME_CATALOG Loader Loaded"));
            }
        }

        if(stitched_catalog_iterator < languagepack_catalog->num_languagepacks)
        {
            GiM_DBG(("UPDATEMANAGER_GetLanguagePackCatalog :: Adding applied theme to the list... stitched_catalog_iterator = 0x%x \t languagepack_catalog->num_languagepacks = 0x%x",stitched_catalog_iterator,languagepack_catalog->num_languagepacks));

            if(NULL != applied_lp_loader)
            {
                GiM_StrCpy((UBYTE*)&applied_lp_info.languagepack_name,((SKIN_LOADER*)(applied_lp_loader->loader))->skin_config->skin_name);
                applied_lp_info.skin_control = ((SKIN_LOADER*)(applied_lp_loader->loader))->skin_control;

                skin_status = createGirgitLanguagePackfromLanguagePackInfo(&applied_lp_info,
                                                                &(languagepack_catalog->girgit_languagepacks[stitched_catalog_iterator]),applied_lp_loader);
            }
        }
    }
    else
    {
        GiM_ERROR_DBG(("UPDATEMANAGER_GetLanguagePackCatalog :: Invalid Input"));
    }

    GiM_DBG(("UPDATEMANAGER_GetLanguagePackCatalog :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_GetLanguagePackCatalog"));

    return status;
}

BOOLEAN UPDATEMANAGER_IsTunerRequiredForActivity(HOUSEKEEPING_ACTIVITY* housekeeping_activity)
{
    /* Resident Theme */
    BOOLEAN is_tuner_required = FALSE;

    GiM_ENTRY_DBG(("UPDATEMANAGER_IsTunerRequiredForActivity()"));

    GiM_DBG(("UPDATEMANAGER_IsTunerRequiredForActivity :: housekeeping_activity = %s",GiMLOG_HouseKeepingActivity(housekeeping_activity->activity)));

    if(housekeeping_activity != NULL)
    {
        GiM_DBG(("UPDATEMANAGER_IsTunerRequiredForActivity :: activity = %s",GiMLOG_HouseKeepingActivity(housekeeping_activity->activity)));

        switch(housekeeping_activity->activity)
        {
            case GIRGIT_HOUSEKEEPING_ACTIVITY_RESOLUTION_CHANGE:
                is_tuner_required = FALSE;
                break;

            case GIRGIT_HOUSEKEEPING_ACTIVITY_LANGUAGE_CHANGE:
                is_tuner_required = FALSE;
                break;

            case GIRGIT_HOUSEKEEPING_ACTIVITY_HANDLE_PENDING_UPDATES:
                is_tuner_required = isTunerRequiredForHandlingPendingUpdates();
                break;

            default:
                GiM_ERROR_DBG(("UPDATEMANAGER_IsTunerRequiredForActivity ::  activity not supported"));
                break;
        }
    }

    GiM_DBG(("UPDATEMANAGER_IsTunerRequiredForActivity :: is_tuner_required = %s",GiMLOG_BooleanStatus(is_tuner_required)));

    GiM_EXIT_DBG(("UPDATEMANAGER_IsTunerRequiredForActivity"));

    return is_tuner_required;
}

GiM_STATUS UPDATEMANAGER_GetEpgUpdateInfo(GiM_EPG_UDPATE_INFO* gim_epg_update_info)
{
    GiM_STATUS status = GiM_ERROR;
    GiM_LOADER  *applied_eu_loader   = NULL;
    
    GiM_ENTRY_DBG(("UPDATEMANAGER_GetEpgUpdateInfo()"));
    GiM_DBG(("UPDATEMANAGER_GetEpgUpdateInfo()"));

    /* If Girgit Manager is already initialized, then get the information from the Epg Update skin loader.
     * Else manually open skin_config.bin and read the information.
     */
    if(GiMUtil_GetLoaderForSkinCategory(SKIN_BASE_EPG_UPDATE,(void**)&applied_eu_loader) == GiM_OK)
    {
        /* Girgit Manager is initialized. Get the readily available information from loader */
        SKIN_LOADER *eu_skin_loader = (SKIN_LOADER*)applied_eu_loader->loader;
        status = UPDATEMANAGER_PopulateEpgUpdateInfo(eu_skin_loader->skin_config,eu_skin_loader->skin_control.girgit_locator.loc.uri.URI,gim_epg_update_info);
    }
    else
    {
#ifdef FEATURE_GIRGIT_PERSISTENCE
        /* Girgit Manager is not initialized. Open skin_config.bin and read the information */
        status = PERSISTENCECONTROLLER_GetEpgUpdateInfo(gim_epg_update_info);
#endif
    }
    
    GiM_DBG(("UPDATEMANAGER_GetEpgUpdateInfo() --- app_url: %s", gim_epg_update_info->app_url));
    GiM_EXIT_DBG(("UPDATEMANAGER_GetEpgUpdateInfo()"));
    return status;
}

void UPDATEMANAGER_HandleEPGUpdateAppLoadError(void) 
{
#ifdef FEATURE_GIRGIT_PERSISTENCE
    PERSISTENCECONTROLLER_DeleteSkinBySkinCategory(SKIN_BASE_EPG_UPDATE);
#endif

    GiM_ResetSTB();
}

/*******************************************************************************************************
    Function    : GiMAPIUpdateManagerChangeUpdateMode

    Description : Changes the Update Mode

    Parameters  : _in_ ULONG update_handle

    Returns     : GiM_OK on successfull completion
                GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS UPDATEMANAGER_ChangeUpdateMode(ULONG update_handle, UBYTE update_mode)
{
    GiM_STATUS status = GiM_ERROR;
    GiM_LOADER* gim_loader = NULL;
    SKIN_LOADER* skin_loader = NULL;

    GiM_ENTRY_DBG(("UPDATEMANAGER_ChangeUpdateMode()"));

    GiM_DBG(("UPDATEMANAGER_ChangeUpdateMode :: update_handle = 0x%x \t update_mode = %s",update_handle,GiMLOG_UpdateMode(update_mode)));

    status = LOADERFACTORY_GetLoader(update_handle, &gim_loader);

    if((status == GiM_OK) && (gim_loader != NULL))
    {
        GiM_DBG(("UPDATEMANAGER_ChangeUpdateMode :: Valid update_handle..."));

        GiM_DBG(("UPDATEMANAGER_ChangeUpdateMode :: loader_type = %s \t loader_state = %s",GiMLOG_LoaderType(gim_loader->loader_type),GiMLOG_LoaderState(gim_loader->loader_state)));

        if((gim_loader->loader_type == LOADER_SKIN) && (gim_loader->loader_state != LOADER_STATE_SUCCESS))
        {
            skin_loader = (SKIN_LOADER*)gim_loader->loader;

            GiM_DBG(("UPDATEMANAGER_ChangeUpdateMode :: skin_loader = 0x%x \t project_type = %s",skin_loader,GiMLOG_ProjectType(skin_loader->skin_control.project_info.project_type)));

            if((skin_loader != NULL) &&
               ((skin_loader->skin_control.project_info.project_type == GIRGIT_PROJECT_BASE_DU) ||
                (skin_loader->skin_control.project_info.project_type == GIRGIT_PROJECT_THEME_DU) ||
                (skin_loader->skin_control.project_info.project_type == GIRGIT_PROJECT_BASE_EPG_UPDATE) ||
                (skin_loader->skin_control.project_info.project_type == GIRGIT_PROJECT_EPG_UPDATE_DU)))

            {
                status = TRIGGERHANDLER_ChangeUpdateMode(skin_loader->skin_control.cfg_version,update_mode);
                LOADERFACTORY_RemoveLoaderFromLoaderList(update_handle);
            }
            else
            {
                GiM_ERROR_DBG(("UPDATEMANAGER_ChangeUpdateMode : Skin loader is NULL / Not a DU"));
                status = GiM_ERROR;
            }
        }
        else
        {
            GiM_ERROR_DBG(("UPDATEMANAGER_ChangeUpdateMode : Mode can not be changed on this update NOW"));
            status = GiM_ERROR;
        }
    }
    else
    {
        GiM_ERROR_DBG(("UPDATEMANAGER_ChangeUpdateMode : Unable to Get Loader for update_handle [%d]",update_handle));
    }

    GiM_DBG(("UPDATEMANAGER_ChangeUpdateMode :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_ChangeUpdateMode"));

    return status;
}

/*******************************************************************************************************
    Function    : UPDATEMANAGER_IsTunerRequiredForLoadingSkinCatalog

    Description : Get the skin catalog Loader

    Parameters  : none

    Returns     : TRUE if Tuner is required
                    else FALSE
********************************************************************************************************/
BOOLEAN UPDATEMANAGER_IsTunerRequiredForSkinCatalogFetch(_in_ ULONG skin_type)
{
    BOOLEAN is_tuner_required = FALSE;
    GiM_STATUS   status        = GiM_ERROR;
    GIRGIT_LOCATOR girgit_locator[MAX_NUM_SKIN_CATALOG_LOADERS] = {{GIRGIT_LOCATE_MODE_INVALID}};
    UBYTE num_locators = 0;
    UBYTE iterator = 0;

    GiM_ENTRY_DBG(("UPDATEMANAGER_IsTunerRequiredForSkinCatalogFetch()"));

    if(skin_type == SKIN_DERIVED_THEME)
    {
        status = GiM_GetThemeCatalogGirgitLocators(girgit_locator, &num_locators);
    }
    else if(skin_type == SKIN_LANGUAGE_PACK)
    {
        status = GiM_GetLanguagePackCatalogGirgitLocators(girgit_locator, &num_locators);
    }

    if(status == GiM_OK)
    {
        /*Iterate through all the locators and create loaders for each of them */
        for(iterator = 0; iterator < num_locators; iterator++)
        {
            if(GiMUtil_isTunerRequiredForLocator(&girgit_locator[iterator]) == TRUE)
            {
                is_tuner_required =  TRUE;
                break;
            }
        }
    }
    else
    {
        GiM_ERROR_DBG(("UPDATEMANAGER_IsTunerRequiredForSkinCatalogFetch :: Unable to Get Girgit Locators from client configuration"));
    }

    GiM_DBG(("UPDATEMANAGER_IsTunerRequiredForSkinCatalogFetch :: is_tuner_required = %s",GiMLOG_BooleanStatus(is_tuner_required)));

    GiM_EXIT_DBG(("UPDATEMANAGER_IsTunerRequiredForSkinCatalogFetch()"));

    return is_tuner_required;

}

BOOLEAN UPDATEMANAGER_IsAbortLoadAllowed(ULONG update_handle)
{
    GiM_STATUS          status          = GiM_ERROR;
    BOOLEAN             ret             = FALSE;
    E_GiM_LOADER_STATE  loader_state    = LOADER_STATE_NONE;

    GiM_ENTRY_DBG(("UPDATEMANAGER_IsAbortLoadAllowed()"));

    GiM_DBG(("UPDATEMANAGER_IsAbortLoadAllowed :: update_handle = 0x%x",update_handle));

    GiM_DBG(("UPDATEMANAGER_IsAbortLoadAllowed :: current_update_handle = 0x%x \t current_update_action = %s",
            f_current_update_state.current_update.data.update_handle,GiMLOG_UpdateAction(f_current_update_state.current_update.action)));

    if(f_current_update_state.current_update.data.update_handle == update_handle)
    {
        status = LOADERFACTORY_GetLoaderState(f_current_update_state.scheduled_loaders_list[f_current_update_state.current_schedule_index], &loader_state);
        if((status == GiM_OK) && ((loader_state == LOADER_STATE_READY) || (loader_state == LOADER_STATE_LOAD)))
        {
            ret = TRUE;
        }
    }

    GiM_DBG(("UPDATEMANAGER_IsAbortLoadAllowed :: IsAbortLoadAllowed = %s",GiMLOG_BooleanStatus(ret)));

    GiM_EXIT_DBG(("UPDATEMANAGER_IsAbortLoadAllowed"));

    return ret;
}

GiM_STATUS UPDATEMANAGER_ScheduleResolutionChange(ULONG new_resolution)
{
    GiM_STATUS status = GiM_ERROR;
    E_GiM_RESOLUTION new_gim_resolution = RESOLUTION_NONE;
    UPDATE_LIST update_list = {0};

    GiM_ENTRY_DBG(("UPDATEMANAGER_ScheduleResolutionChange()"));

    GiM_DBG(("UPDATEMANAGER_ScheduleResolutionChange :: resolution = 0x%x", new_resolution));

    /* Check if there is a change in resolution */
    status = GiMUtil_GetCompatiableGiMResolution(new_resolution,&new_gim_resolution);
    GiM_DBG(("UPDATEMANAGER_ScheduleResolutionChange :: new_gim_resolution = 0x%x", new_gim_resolution));

    if(status == GiM_OK)
    {
        if((new_gim_resolution & GIRGITMANAGER_GetCurrentResolution()) != new_gim_resolution)
        {
            f_current_update_state.current_update.data.houseKeepingActivity.value.resolution = new_gim_resolution;
            /* Set the new system resolution with Skin Loader */
            GIRGITMANAGER_SetCurrentResolution(new_gim_resolution);

            update_list.update_list = &(f_current_update_state.current_update);
            update_list.size++;

            status = SKINSCHEDULER_ScheduleUpdates(&update_list, f_current_update_state.scheduled_loaders_list);
        }
        else
        {
            status = GiM_ERROR;
            GiM_ERROR_DBG(("handleResolutionChangeRequest : Already applied Resolution, no change required"));
        }
    }
    else
    {
        GiM_FATAL_DBG(("handleResolutionChangeRequest : Resolution Not Supported"));
    }

    GiM_DBG(("UPDATEMANAGER_ScheduleResolutionChange :: status = %s", GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_ScheduleResolutionChange()"));

    return status;
}

GiM_STATUS UPDATEMANAGER_ScheduleLanguageChange(GiM_ISO639 new_language, UBYTE new_image_mirror_type)
{
    GiM_STATUS  status = GiM_ERROR;
    GiM_ISO639  current_system_language = {{0}};
    BOOLEAN     is_lang_same = TRUE;
    BOOLEAN     is_mirror_type_same = TRUE;
    UPDATE_LIST update_list = {0};
    RESOURCE_SCHEMA_FILTER filter = RESOURCE_SCHEMA_FILTER_NONE;

    GiM_ENTRY_DBG(("UPDATEMANAGER_ScheduleLanguageChange"));

    GiM_DBG(("UPDATEMANAGER_ScheduleLanguageChange :: language = %s", new_language.lang));

    status = GIRGITMANAGER_GetLanguage(&current_system_language);

    GiM_DBG(("UPDATEMANAGER_ScheduleLanguageChange :: current_system_language = [%c%c%c]", current_system_language.lang[0],current_system_language.lang[1],current_system_language.lang[2]));

    status |= GiMUtil_CompareLanguage(current_system_language, new_language, &is_lang_same);

    if(new_image_mirror_type != GIRGITMANAGER_GetImageMirrorType())
    {
        is_mirror_type_same = FALSE;
    }

    /* Check if there is a change in language */
    if((status == GiM_OK) && ((!is_lang_same) ||(!is_mirror_type_same)))
    {
        if(is_lang_same == FALSE)
        {
            filter |= (RESOURCE_SCHEMA_FILTER_GIRGIT_FONT | RESOURCE_SCHEMA_FILTER_GIRGIT_STRING | RESOURCE_SCHEMA_FILTER_GIRGIT_FONT_DATA);
        }

        if(is_mirror_type_same == FALSE)
        {
            filter |= RESOURCE_SCHEMA_FILTER_GIRGIT_IMAGE;
        }

        GIRGITMANAGER_SetResourceFilter(filter);

        status = GIRGITMANAGER_SetLanguage(new_language);
        GIRGITMANAGER_SetImageMirrorType(new_image_mirror_type);

        update_list.update_list = &(f_current_update_state.current_update);
        update_list.size++;

        status = SKINSCHEDULER_ScheduleUpdates(&update_list, f_current_update_state.scheduled_loaders_list);
    }
    else
    {
        status = GiM_ERROR;
        GiM_ERROR_DBG(("UPDATEMANAGER_ScheduleLanguageChange : Already applied Language & Mirror Type, no change required"));
    }

    GiM_DBG(("UPDATEMANAGER_ScheduleLanguageChange :: status = %s", GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_ScheduleLanguageChange"));

    return status;
}

/*****************************************************************************
* Function: UPDATEMANAGER_UPDATEMANAGER_LoadPersistedUpdates                                           *
*                                                                            *
* Description:  Loads Persisted Updates                                                             *
*                                                                            *
* Returns:  GiM_OK -- Successfull                       *
*           GiM_ERROR -- Failure                   *
*                                                                            *
* Parameters: none                                                         *
*                                                                            *
******************************************************************************/
GiM_STATUS UPDATEMANAGER_LoadPersistedUpdates(_in_ void *pSkinList)
{
    GiM_STATUS      status               = GiM_ERROR;
    PERSISTENCE_SKIN_LIST   *persisted_skin_list = (PERSISTENCE_SKIN_LIST*)pSkinList;
    GiM_LOADER*     loader               = NULL;
    UBYTE           iterator             = 0;
    UPDATE*     update = NULL;
    UPDATE_LIST update_list = {0};

    GiM_ENTRY_DBG(("UPDATEMANAGER_LoadPersistedUpdates()"));

    GiM_DBG(("UPDATEMANAGER_LoadPersistedUpdates :: pSkinList = 0x%x", pSkinList));

    if((persisted_skin_list != NULL) &&(persisted_skin_list->no_of_control > 0))
    {
        resetUpdateState();

        f_current_update_state.current_update.action = ACTION_HANDLE_ACTIVITY;

        f_current_update_state.current_update.data.houseKeepingActivity.activity = GIRGIT_HOUSEKEEPING_ACTIVITY_LOAD_PERSISTED_UPDATES;

        if ( GiM_OK == (status = GiM_Malloc(persisted_skin_list->no_of_control *
                                            sizeof(UPDATE),(void*)&update)))
            {
                for(iterator = 0;iterator < persisted_skin_list->no_of_control; iterator++)
                {
                    status = LOADERFACTORY_CreateLoader(persisted_skin_list->control_list[iterator].type,
                                                    &(persisted_skin_list->control_list[iterator]), &loader);

                    if((status == GiM_OK) && (loader->loader_type == LOADER_SKIN))
                    {
                        update[update_list.size].action = ACTION_LOAD;
                        update[update_list.size++].data.update_handle = loader->loader_handle;
                    }
                    else
                    {
                        GiM_ERROR_DBG(("UPDATEMANAGER_LoadPersistedUpdates : Unable to Create Loader"));
                        break;
                    }
                }

                if((status == GiM_OK)
                    &&(update_list.size > 0))
                {
                    update_list.update_list = update;

                    status = SKINSCHEDULER_ScheduleUpdates(&update_list, f_current_update_state.scheduled_loaders_list);
                    if(status == GiM_OK)
                    {
                        status = executeScheduledLoaders();
                    }
                    else
                    {
                        GiM_ERROR_DBG(("UPDATEMANAGER_LoadPersistedUpdates : Unable to Schedule"));
                    }
                }
                else
                {
                    GiM_ERROR_DBG(("UPDATEMANAGER_LoadPersistedUpdates : No skin Loaders Persisted"));
                    status = GiM_ERROR;
                }
            GiM_Free((void**)&update);
        }
        else
        {
            GiM_FATAL_DBG(("UPDATEMANAGER_LoadPersistedUpdates : GiM_Malloc Failed"));
        }
    }
    else
    {
        GiM_ERROR_DBG(("UPDATEMANAGER_LoadPersistedUpdates : No Persisted Updates"));
    }

    GiM_DBG(("UPDATEMANAGER_LoadPersistedUpdates :: status = %s", GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_LoadPersistedUpdates()"));

    return status;
}

GiM_STATUS UPDATEMANAGER_HandlePendingUpdates(void)
{
    GiM_STATUS status = GiM_ERROR;
    TRIGGER_CONTROL *pending_triggers_list = NULL;
    UBYTE list_size = 0;
    UBYTE iterator = 0;
    GiM_LOADER* loader  = NULL;
    UPDATE* update = NULL;
    UPDATE_LIST update_list = {0};

    GiM_ENTRY_DBG(("UPDATEMANAGER_HandlePendingUpdates()"));

    /*** Creating update for handling expired items ***/
    if(GIRGITMANAGER_GetTDTStatus() == TDT_PROCESSED_OK)
    {
        status = GiM_Malloc(sizeof(UPDATE),(void*)&update);
        if(status == GiM_OK)
        {
            GiM_DBG(("UPDATEMANAGER_HandlePendingUpdates : Adding GIRGIT_HOUSEKEEPING_ACTIVITY_HANDLE_EXPIRED_UPDATES to Update list"));
            update->action = ACTION_HANDLE_ACTIVITY;
            update->data.houseKeepingActivity.activity = GIRGIT_HOUSEKEEPING_ACTIVITY_HANDLE_EXPIRED_UPDATES;
            update_list.size++;
        }
        else
        {
            GiM_FATAL_DBG(("UPDATEMANAGER_HandlePendingUpdates : GiM_Malloc Failed [%d]",GiMLOG_Status(status)));
        }
    }

    /*** Creating update(s) for handling pending item(s) ***/
    status = TRIGGERHANDLER_GetNumberOfPendingUpdates(f_trigger_handler_client_id, E_GiM_TRIGGER_ACTION_DU | E_GiM_TRIGGER_ACTION_EPG_UPDATE, &list_size);

    if((status == GiM_OK) && (list_size > 0))
    {
        status = GiM_Malloc(list_size * sizeof(TRIGGER_CONTROL),(void*)&pending_triggers_list);
        if(status == GiM_OK)
        {
            status = TRIGGERHANDLER_GetPendingTrigger(f_trigger_handler_client_id,
                                                        E_GiM_TRIGGER_ACTION_DU |E_GiM_TRIGGER_ACTION_EPG_UPDATE ,
                                                        pending_triggers_list,
                                                        &list_size);            
            if((status == GiM_OK)&&
                (list_size > 0))
            {
                status = GiM_Realloc((void*)update,((list_size+1) * sizeof(UPDATE)),(void*)&update);
                GiM_DBG(("UPDATEMANAGER_HandlePendingUpdates :: GiM_Realloc - status = %s", GiMLOG_Status(status)));

                if(status == GiM_OK)
                {
                    for(iterator = 0;iterator < list_size;iterator++)
                    {
                        status = LOADERFACTORY_CreateLoader(pending_triggers_list[iterator].control.emm_trigger.type,
                                                &(pending_triggers_list[iterator].control.emm_trigger),&loader);

                        if((status == GiM_OK) && (loader->loader_type == LOADER_SKIN))
                        {
                            update[update_list.size].action = getUpdateActionFromLoaderAction(loader->loader_handle);
                            update[update_list.size++].data.update_handle = loader->loader_handle;
                            if(((SKIN_LOADER*)loader->loader)->skin_category == SKIN_BASE_EPG_UPDATE)
                            {
                                f_current_update_state.reboot_flag = TRUE;
                            }
                        }
                        else
                        {
                            GiM_ERROR_DBG(("UPDATEMANAGER_HandlePendingUpdates : Unable to Create Loader"));
                        }
                    }
                }
                else
                {
                    GiM_FATAL_DBG(("UPDATEMANAGER_HandlePendingUpdates : GiM_Malloc Failed"));
                }
            }
            else
            {
                GiM_ERROR_DBG(("UPDATEMANAGER_HandlePendingUpdates : No updates Pending"));
                status = GiM_ERROR;
            }
            GiM_Free((void**)&pending_triggers_list);
        }
        else
        {
            GiM_FATAL_DBG(("UPDATEMANAGER_HandlePendingUpdates : GiM_Malloc Failed [%d]",GiMLOG_Status(status)));
        }
    }
    else
    {
        GiM_ERROR_DBG(("UPDATEMANAGER_HandlePendingUpdates : Unable to get Pending Triggers / No pending Triggers"));
    }

    /*** Creating update for handling LP update ***/
    if(f_lp_loader != NULL)
    {
        status = GiM_Realloc((void*)update,((update_list.size+1) * sizeof(UPDATE)),(void*)&update);
        GiM_DBG(("UPDATEMANAGER_HandlePendingUpdates :: GiM_Realloc - status = %s", GiMLOG_Status(status)));

        update[update_list.size].action = getUpdateActionFromLoaderAction(f_lp_loader->loader_handle);
        update[update_list.size++].data.update_handle = f_lp_loader->loader_handle;
        f_lp_loader = NULL;
    }

    if(update_list.size > 0)
    {
        GiM_DBG(("UPDATEMANAGER_HandlePendingUpdates : Scheduling Updates"));

        update_list.update_list = update;

        status = SKINSCHEDULER_ScheduleUpdates(&update_list, f_current_update_state.scheduled_loaders_list);
        if (status == GiM_ERROR)
        {
            status = GiM_OK;
        }
    }
    GiM_Free((void**)&update);

    GiM_DBG(("UPDATEMANAGER_HandlePendingUpdates :: status = %s", GiMLOG_Status(status)));

    GiM_EXIT_DBG(("UPDATEMANAGER_HandlePendingUpdates()"));

    return status;
}

/*****************************************************************************
* Function: UPDATEMANAGER_GetAppliedSkinDiagnostics                                           *
*                                                                            *
* Description:  Gets the DU Diagnostics Data                                                             *
*                                                                            *
* Returns:  GiM_OK -- Successfull                       *
*           GiM_ERROR -- Failure                   *
*                                                                            *
* Parameters: none                                                         *
*                                                                            *
******************************************************************************/
GiM_STATUS UPDATEMANAGER_GetSkinDiagnostics(_out_ GiM_SKIN_DIAGNOSTICS *skin_diags)
{
    GiM_STATUS status = GiM_ERROR;
    UBYTE num_of_skins = 0;

    GiM_ENTRY_DBG(("UPDATEMANAGER_GetSkinDiagnostics()"));
    GiM_DBG(("UPDATEMANAGER_GetSkinDiagnostics :: skin_diags = 0x%x", skin_diags));

    if(skin_diags != NULL)
    {
        status = getAppliedSkinDiagnostics(skin_diags+num_of_skins,&num_of_skins);
        status |= getPendingSkinDiagnostics(skin_diags+num_of_skins,&num_of_skins);
    }

    GiM_DBG(("UPDATEMANAGER_GetSkinDiagnostics :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("UPDATEMANAGER_GetSkinDiagnostics()"));

    return status;
}

GiM_STATUS UPDATEMANAGER_HandleSkinUpdates(void)
{
    GiM_STATUS status = GiM_OK;
    GiM_LOADER  *applied_lp_loader   = NULL;

    status = GiMUtil_GetLoaderForSkinCategory(SKIN_LANGUAGE_PACK,(void**)&applied_lp_loader);

    if(status == GiM_OK)
    {
        /*LP catalog should be made available on all TS... */
        if(UPDATEMANAGER_IsTunerRequiredForSkinCatalogFetch(SKIN_LANGUAGE_PACK) == FALSE)
        {
            GiM_DBG(("HandleLanguagePackUpdates :: LP loaded...Checking for updates"));
            status = UPDATEMANAGER_LoadSkinCatalog(GiMUtil_GenerateHandle(),SKIN_LANGUAGE_PACK);
            if(status == GiM_ASYNCHRONOUS)
            {
                registerLanguagePackCatalogLoaderStatusHandler(HandleLPCatalogLoaderStatus_HandleSkinUpdates);
            }
            else
            {
                GiM_SetLanguagePackUpdateFlag(FALSE);
            }
        }
        else
        {
            GiM_DBG(("UPDATEMANAGER_HandleSkinUpdates :: Tuner is not available to check/load new update... delaying for next bootup"));
        }
    }
    else
    {
        GiM_SetLanguagePackUpdateFlag(FALSE);
        status =GiM_OK;
        GiM_DBG(("HandleLanguagePackUpdates :: LP not loaded"));
    }
    return status;
}

GiM_STATUS UPDATEMANAGER_PopulateEpgUpdateInfo(SKIN_CONFIG *skin_config, UBYTE* file_path, GiM_EPG_UDPATE_INFO* gim_epg_update_info)
{
    GiM_STATUS status = GiM_ERROR;
    BOOLEAN fdr_found = FALSE;
    UBYTE platform_index = 0;
    UBYTE resolution_index = 0;
    UBYTE file_index = 0;

    GiM_DBG(("UPDATEMANAGER_PopulateEpgUpdateInfo() :: "));
    
    if(skin_config != NULL)
    {
        for(platform_index = 0; (fdr_found == FALSE) && (platform_index < skin_config->num_of_platforms); platform_index++)
        {
            if((skin_config->girgit_platform_info != NULL) &&
               ((skin_config->girgit_platform_info[platform_index].platform_id == EPG_ASSET_PLATFORM_COMMON) || (skin_config->girgit_platform_info[platform_index].platform_id) == GiM_GetEPGAssetPlatformId()))
            {
                for(resolution_index = 0; (fdr_found == FALSE) && (resolution_index < skin_config->girgit_platform_info[platform_index].num_of_resolutions); resolution_index++)
                {
                    if(skin_config->girgit_platform_info[platform_index].girgit_file_list_info != NULL)
                    {
                        for(file_index = 0; file_index< skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution_desc.num_of_files;file_index++)
                        {
                            if(skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution_desc.girgit_file_list != NULL)
                            {
                                if(GiMUtil_IsFdrFile(skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution_desc.girgit_file_list[file_index].file_name))
                                {
                                    gim_epg_update_info->is_compressed = FALSE;
                                    gim_epg_update_info->uncompressed_size = skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution_desc.girgit_file_list[file_index].uncompressed_size;
                                    if(gim_epg_update_info->uncompressed_size > 0) {
                                        gim_epg_update_info->is_compressed = TRUE;
                                    }
                                    status = GiMUtil_GetFilePath(file_path, (UBYTE*)gim_epg_update_info->app_url);
                                    status|= GiM_StrCat((UBYTE*)gim_epg_update_info->app_url, skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution_desc.girgit_file_list[file_index].file_name);                                    
                                    fdr_found = TRUE;
                                    status = GiM_OK;
                                    GiM_DBG(("UPDATEMANAGER_PopulateEpgUpdateInfo() :: Fdr_found: TRUE. Returning Epg Update App URL:%s", gim_epg_update_info->app_url));
                                    break;
                                }
                            }
                        }
                    }
                }
           }
        }
    }
    return status;
}


/*******************************************************************************************************
    Function    : GIRGITMANAGER_Init

    Description : UnInitialises the Girgit Manager

    Parameters  :

    Returns     :

********************************************************************************************************/
void UPDATEMANAGER_UnInit(void)
{

    GiM_ENTRY_DBG(("UPDATEMANAGER_UnInit()"));

    TRIGGERHANDLER_UnInit();

    LOADERFACTORY_UnInit();

    PERSISTENCECONTROLLER_UnInit();

    resetUpdateState();

    GiM_EXIT_DBG(("UPDATEMANAGER_UnInit()"));
}

/***************************************************************************************************
                                Static Functions
****************************************************************************************************/

static GiM_STATUS loaderStatusCallback(_in_ ULONG loader_handle, _in_ E_GiM_LOADER_STATE loader_state)
{
    GiM_STATUS   status     = GiM_ERROR;
    GiM_LOADER  *gim_loader = NULL;

    GiM_DBG(("loaderStatusCallback :: loader_handle = 0x%x \t loader_state 0x%x", loader_handle, loader_state));

    /* Get the Loader */
    status = LOADERFACTORY_GetLoader(loader_handle, &gim_loader);
    if(GiM_OK == status)
    {
        switch(gim_loader->loader_type)
        {
             case LOADER_SKIN:
             {
                status = handleSkinLoaderStatus(loader_handle, loader_state);
             }
             break;
             case LOADER_SKIN_CATALOG:
             {
                status = handleSkinCatalogLoaderStatus(loader_handle, loader_state);
             }
             break;
             default:
                GiM_ERROR_DBG(("loaderStatusCallback :: Invalid loadertype"));
                status = GiM_ERROR;
        }
    }

    GiM_DBG(("loaderStatusCallback :: status = %s", GiMLOG_Status(status)));

    return status;
}

static GiM_STATUS triggerHandlerCallback(_in_ E_GiM_TRIGGER_ACTION trigger_action, _in_ TRIGGER_CONTROL* trigger_control)
{
        GiM_STATUS  status  = GiM_ERROR;
        GiM_LOADER* loader  = NULL;

        GiM_DBG(("triggerHandlerCallback :: trigger_action = 0x%x \t trigger_control = 0x%x", trigger_action, trigger_control));

        if(trigger_control != NULL)
        {
            switch(trigger_control->type)
            {
                case E_GiM_TRIGGER_TYPE_URL:
                    status = LOADERFACTORY_GetActiveLoader(&loader);
                    if((status == GiM_OK) && (loader != NULL))
                    {
                        status = loader->gimHandler(NOTIFICATION_URL,loader->loader_handle,
                        (ULONG) &(trigger_control->control.url_trigger.loc.uri));
                    }
                    break;

                case E_GiM_TRIGGER_TYPE_EMM:
                    if(isNotifyEMMTrigger(trigger_control))
                    {
                       status = NotifyEMMTrigger(trigger_control);
                    }
                    else
                    {
                        status = GiM_OK;
                        GiM_DBG(("triggerHandlerCallback : isNotifyEMMTrigger is FALSE"));
                    }
                    break;

                default:
                    GiM_ERROR_DBG(("triggerHandlerCallback : Invalid trigger Control Type"));
                    break;
             }
        }

        GiM_DBG(("triggerHandlerCallback :: status = %s", GiMLOG_Status(status)));

        return status;
}

static GiM_STATUS persistencecontroller_statusCbk(_in_ PERSISTENCE_NOTIFICATION event,
                                                         _in_ ULONG payload)
{
    GiM_STATUS             status      = GiM_ERROR;
    PERSISTENCE_SKIN_LIST *skin_list   = NULL;
    PERSISTENCE_INIT_PAYLOAD *init_payload = NULL;

    GiM_DBG(("persistencecontroller_statusCbk :: event = 0x%x \t payload = 0x%x", event, payload));

    switch (event)
    {
    case PERSISTENCE_NOTIFY_INIT_DONE:
        init_payload = (PERSISTENCE_INIT_PAYLOAD*) payload;
        if ((NULL != init_payload) && (init_payload->init_status == GiM_OK))
        {
            status = GIRGITMANAGER_SetConfigInfo(&init_payload->cfg_info);
            if(status == GiM_OK)
            {
                status = PERSISTENCECONTROLLER_GetListOfUpdates();
            }
        }

        if(status == GiM_ERROR)
        {
            GiM_ERROR_DBG(("persistencecontroller_statusCbk :: PERSISTENCE_NOTIFY_INIT_DONE Failed"));
            GIRGITMANAGER_UnInit();
        }
        break;

    case PERSISTENCE_NOTIFY_LIST_DONE:
            if (0 != payload)
            {
                skin_list = (PERSISTENCE_SKIN_LIST *)payload;
                /* Load Persisted Updates */
                status = UPDATEMANAGER_LoadPersistedUpdates(skin_list);
            }

            if(status == GiM_ERROR)
            {
                GiM_ERROR_DBG(("persistencecontroller_statusCbk :: PERSISTENCE_NOTIFY_LIST_DONE Failed"));
                GIRGITMANAGER_UnInit();
            }
            break;

    case PERSISTENCE_NOTIFY_TDT_DONE:
        status = (GiM_STATUS) payload;

        if(GiM_OK == status)
        {
            GIRGITMANAGER_SetTDTStatus(TDT_PROCESSED_OK);
        }
        else
        {
            GIRGITMANAGER_SetTDTStatus(TDT_PROCESSED_ERROR);
        }

        break;

    default:
        GiM_ERROR_DBG(("persistencecontroller_statusCbk :: Invalid event type"));
        break;
    }

    GiM_DBG(("persistencecontroller_statusCbk :: status = %s", GiMLOG_Status(status)));

    return GiM_OK;
}

static GiM_STATUS NotifyEMMTrigger(TRIGGER_CONTROL* trigger_control)
{
    GiM_STATUS status = GiM_ERROR;
    GiM_LOADER* loader  = NULL;

    if(trigger_control != NULL)
    {
        status = LOADERFACTORY_CreateLoader(trigger_control->control.emm_trigger.type,
                                            &(trigger_control->control.emm_trigger),&loader);
        if(status == GiM_OK)
        {
            status = GIRGITMANAGER_NotifyUpdate(loader->loader_handle);
            if(status == GiM_ERROR)
            {
                GiM_DBG(("NotifyEMMTrigger :: LOADERFACTORY_RemoveLoaderFromLoaderList ::"));
                LOADERFACTORY_RemoveLoaderFromLoaderList(loader->loader_handle);
            }
        }
    }
    return status;
}

static void RandomizeEMMNotification(void)
{
    GiM_STATUS status = GiM_ERROR;
    ULONG delay = 0;

    if (GiM_INVALID_TIMER_ID != f_emmWaitTimerId)
    {
        /* Clear the current timer if it is not expired */
        GiM_StopTimer(f_emmWaitTimerId);
        f_emmWaitTimerId = GiM_INVALID_TIMER_ID;
    }

    delay = GiMUtil_GetRandomNumber();
    GiM_DBG(("RandomizeEMMNotification :: random wait time [%d] ms",delay));

    status = GiM_StartTimer(delay, ProcessEmmWaitTimerProc,&f_emmWaitTimerId,NULL);
    GiM_DBG(("RandomizeEMMNotification :: GiM_StartTimer : status = %s", GiMLOG_Status(status)));

}

static GiM_STATUS ProcessEmmWaitTimerProc(void* user_data)
{
    GiM_STATUS  status = GiM_OK;
    TRIGGER_CONTROL *pending_triggers_list = NULL;
    UBYTE list_size = 0;
    UBYTE trigger_index= 0;

    GiM_DBG(("ProcessEmmWaitTimerProc :: "));

    if(GiM_INVALID_TIMER_ID != f_emmWaitTimerId)
    {
        f_emmWaitTimerId = GiM_INVALID_TIMER_ID;

        status = TRIGGERHANDLER_GetNumberOfPendingUpdates(f_trigger_handler_client_id, E_GiM_TRIGGER_ACTION_DU | E_GiM_TRIGGER_ACTION_EPG_UPDATE, &list_size);

        if((status == GiM_OK) && (list_size > 0))
        {
            status = GiM_Malloc(list_size * sizeof(TRIGGER_CONTROL),(void*)&pending_triggers_list);
            if(status == GiM_OK)
            {
                status = TRIGGERHANDLER_GetPendingTrigger(f_trigger_handler_client_id,
                                                            E_GiM_TRIGGER_ACTION_DU | E_GiM_TRIGGER_ACTION_EPG_UPDATE,
                                                            pending_triggers_list,
                                                            &list_size);
                if((status == GiM_OK) && (list_size > 0))
                {
                    for(trigger_index = 0; trigger_index < list_size ;trigger_index++)
                    {
                        if(pending_triggers_list[trigger_index].control.emm_trigger.control.skin_control.cfg_version == f_pending_emm_version)
                        {
                            f_pending_emm_version = 0;
                            NotifyEMMTrigger(&pending_triggers_list[trigger_index]);
                        }
                    }
                }
                GiM_Free((void **)&pending_triggers_list);
            }
        }
    }
    GiM_DBG(("ProcessEmmWaitTimerProc :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS
    handleSkinLoaderStatus(_in_ ULONG loader_handle, _in_ E_GiM_LOADER_STATE loader_state)
{
    GiM_STATUS  status  = GiM_ERROR;
    E_GiM_STATUS gim_loader_status = GiM_STATUS_FAILURE;
    BOOLEAN notify = TRUE;

    GiM_DBG(("handleSkinLoaderStatus :: loader_handle = 0x%x \t loader_state = 0x%x", loader_handle, loader_state));

    switch(loader_state)
    {
        case LOADER_STATE_SUCCESS:
#ifdef FEATURE_MHC_SUPPORT
            GIM_FILESYSTEM_DestroyMHCClient();
#endif
            processSkinLoaderStatus(loader_handle,TRUE);
            if(f_current_update_state.scheduled_loaders_list[++f_current_update_state.current_schedule_index] != GiM_INVALID_HANDLE)
            {
                status = executeScheduledLoaders();
            }
            else
            {
                if(f_current_update_state.failure_recovery_flag == FALSE)
                {
                    gim_loader_status = GiM_STATUS_SUCCESS;                 
                }
                else
                {
                    f_current_update_state.current_update = f_failed_update;
                    f_failed_update.action = ACTION_INVALID;
                    gim_loader_status = GiM_STATUS_FAILURE;
                }

                if(languagePackCatalogLoaderStatusCallback != NULL)
                {
                    registerLanguagePackCatalogLoaderStatusHandler(NULL);
                }

                if(f_current_update_state.reboot_flag == TRUE) {
                
                    GiM_ResetSTB();
                }

                f_current_update_state.failure_recovery_flag = FALSE;

                if(f_current_update_state.current_update.action == ACTION_HANDLE_ACTIVITY)
                {
                    if((gim_loader_status == GiM_STATUS_SUCCESS) &&
                        (f_current_update_state.current_update.data.houseKeepingActivity.activity == GIRGIT_HOUSEKEEPING_ACTIVITY_LOAD_PERSISTED_UPDATES))
                    {
                        PerformPostLoadOperations(&notify);
                    }
                    GiM_DBG(("handleSkinLoaderStatus :: PerformPostLoadOperations :: notify = %s", GiMLOG_BooleanStatus(notify)));

                    if(notify)
                    {
                        GIRGITMANAGER_NotifyHouseKeepingLoaderStatus(f_current_update_state.current_update.data.houseKeepingActivity.activity_handle,gim_loader_status);
                    }
                }
                else
                {
                    GIRGITMANAGER_NotifySkinLoaderStatus(f_current_update_state.current_update.data.update_handle,
                                                         f_current_update_state.current_update.action,gim_loader_status);
                }
                status = GiM_OK;
            }
            break;

        case LOADER_STATE_FAIL:
            GiM_ERROR_DBG(("handleSkinLoaderStatus : Loader Failed [0x%x]", loader_handle));
#ifdef FEATURE_MHC_SUPPORT
            GIM_FILESYSTEM_DestroyMHCClient();
#endif
            status = handleLoaderStatusFailure(loader_handle);
            break;

        case LOADER_STATE_READY:
            GiM_DBG(("handleSkinLoaderStatus : LOADER_STATE_READY... Starting Timer"));
            status = GiM_StartTimer(20000,HandleUpdateExecuteTimeOut,&f_GimUpdateTimeOutId,NULL);
            break;

        case LOADER_STATE_LOAD:
            if (GiM_INVALID_TIMER_ID != f_GimUpdateTimeOutId)
            {
                GiM_DBG(("handleSkinLoaderStatus : LOADER_STATE_LOAD... Clearing Timer"));
                /* Clear the current timer if it is not expired */
                status = GiM_StopTimer(f_GimUpdateTimeOutId);
                f_GimUpdateTimeOutId = GiM_INVALID_TIMER_ID;
            }
            break;

        default:
            status = GiM_OK;
            break;
    }

    GiM_DBG(("handleSkinLoaderStatus :: status = %s", GiMLOG_Status(status)));

    return status;
}

static GiM_STATUS
    handleSkinCatalogLoaderStatus(_in_ ULONG loader_handle, _in_ E_GiM_LOADER_STATE loader_state)
{
    GiM_STATUS      status              = GiM_ERROR;
    ULONG           total_num_skins    = 0;
    E_GiM_STATUS    catalog_fetch_status = GiM_STATUS_FAILURE;

    GiM_DBG(("handleSkinCatalogLoaderStatus :: loader_handle = 0x%x \t loader_state = %s", loader_handle, GiMLOG_LoaderState(loader_state)));
    /* Get the loader */
    switch( loader_state )
    {
        case LOADER_STATE_SUCCESS:
        case LOADER_STATE_FAIL:
#ifdef FEATURE_MHC_SUPPORT
            GIM_FILESYSTEM_DestroyMHCClient();
#endif
            if(f_current_update_state.scheduled_loaders_list[++f_current_update_state.current_schedule_index] != GiM_INVALID_HANDLE)
            {
                status = executeScheduledLoaders();
            }
            else
            {
                getSkinCatalogFetchStatus(&catalog_fetch_status, &total_num_skins);
                if(f_current_skin_catalog_skin_type == SKIN_DERIVED_THEME)
                {
                    f_current_skin_catalog_skin_type = SKIN_MAX_CATEGORIES;
                    GIRGITMANAGER_NotifyThemeCatalogLoaderStatus(f_current_update_state.current_update.data.update_handle,
                                                            f_current_update_state.current_update.action,
                                                            catalog_fetch_status,
                                                            total_num_skins);
                }
                else if(f_current_skin_catalog_skin_type == SKIN_LANGUAGE_PACK)
                {
                    f_current_skin_catalog_skin_type = SKIN_MAX_CATEGORIES;
                    if(languagePackCatalogLoaderStatusCallback == NULL)
                    {
                        GIRGITMANAGER_NotifyLanguagePackCatalogLoaderStatus(f_current_update_state.current_update.data.update_handle,
                                                                f_current_update_state.current_update.action,
                                                                catalog_fetch_status,
                                                                total_num_skins);
                    }
                    else
                    {
                        languagePackCatalogLoaderStatusCallback(f_current_update_state.current_update.data.update_handle,
                                                                f_current_update_state.current_update.action,
                                                                catalog_fetch_status,
                                                                total_num_skins);
                    }
                }
                status = GiM_OK;
            }
            break;

        case LOADER_STATE_READY:
            GiM_DBG(("handleSkinCatalogLoaderStatus : LOADER_STATE_READY... Starting Timer"));
            status = GiM_StartTimer(20000,HandleUpdateExecuteTimeOut,&f_GimUpdateTimeOutId,NULL);
            break;

        case LOADER_STATE_LOAD:
            if (GiM_INVALID_TIMER_ID != f_GimUpdateTimeOutId)
            {
                GiM_DBG(("handleSkinCatalogLoaderStatus : LOADER_STATE_LOAD... Clearing Timer"));
                /* Clear the current timer if it is not expired */
                status = GiM_StopTimer(f_GimUpdateTimeOutId);
                f_GimUpdateTimeOutId = GiM_INVALID_TIMER_ID;
            }
            break;

        default:
            status = GiM_OK;
            break;
    }

    GiM_DBG(("handleSkinCatalogLoaderStatus :: status = %s", GiMLOG_Status(status)));

    return status;
}

static GiM_STATUS getSkinCatalogFetchStatus(_out_ E_GiM_STATUS* catalog_fetch_status, _out_ ULONG* total_num_skins)
{
    GiM_STATUS      status              = GiM_ERROR;
    UBYTE           iterator            = 0;
    UBYTE           fail_count          = 0;
    ULONG           num_skins          = 0;
    ULONG           skin_cat_loader_list[MAX_NUM_SKIN_CATALOG_LOADERS] = {GiM_INVALID_HANDLE};
    E_GiM_LOADER_STATE loader_state     = LOADER_STATE_NONE;
    UBYTE catalog_iterator = 0;
    GiM_LOADER *applied_skin_loader = NULL;
    GiM_LOADER *gim_loader = NULL;
    BOOLEAN skin_applied = FALSE;
    BOOLEAN applied_skin_present_in_catalog = FALSE;
    SKIN_CATALOG_CONTROL* skin_catalog = NULL;

    GiM_DBG(("getSkinCatalogFetchStatus :: catalog_fetch_status = 0x%x \t total_num_skins = 0x%x", catalog_fetch_status, total_num_skins));

    if((catalog_fetch_status != NULL) && (total_num_skins != NULL))
    {
        *total_num_skins = 0;

        status = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_SKIN_CATALOG,LOADER_STATE_ALL, skin_cat_loader_list);

        if(status == GiM_OK)
        {
            status = GiMUtil_GetLoaderForSkinCategory(f_current_skin_catalog_skin_type,(void**)&applied_skin_loader);
            if((status == GiM_OK) && (NULL != applied_skin_loader))
            {
               skin_applied = TRUE;
            }

            for(iterator=0; (skin_cat_loader_list[iterator] != GiM_INVALID_HANDLE) && (iterator < MAX_NUM_SKIN_CATALOG_LOADERS) ;iterator++)
            {
                status = LOADERFACTORY_GetLoaderState(skin_cat_loader_list[iterator], &loader_state);
                if((status == GiM_OK) && (loader_state ==  LOADER_STATE_SUCCESS))
                {
                    status = LOADERFACTORY_GetLoaderProperty(skin_cat_loader_list[iterator],LOADER_PROPERTY_NUMBER_OF_SKINS, &num_skins);
                    if(status == GiM_OK)
                    {
                        *total_num_skins += num_skins;

                        if((skin_applied == TRUE) && (applied_skin_present_in_catalog == FALSE) && (applied_skin_loader != NULL))
                        {
                            status = LOADERFACTORY_GetLoader(skin_cat_loader_list[iterator],&gim_loader);
                            if((GiM_OK == status) && (NULL != gim_loader))
                            {
                                GiM_DBG(("getSkinCatalogFetchStatus :: SKIN_CATALOG Loader Found"));
                                skin_catalog = &(((SKIN_CATALOG_LOADER *)(gim_loader->loader))->skin_catalog_control);

                                for(catalog_iterator = 0; catalog_iterator < skin_catalog->num_skins; catalog_iterator++)
                                {
                                    if(f_current_skin_catalog_skin_type == SKIN_DERIVED_THEME)
                                    {
                                        status = GiM_StrCmp(((SKIN_LOADER*)(applied_skin_loader->loader))->skin_config->skin_name,
                                                ((THEME_INFO*)skin_catalog->skin_info)[catalog_iterator].theme_name,&applied_skin_present_in_catalog);
                                    }
                                    else if(f_current_skin_catalog_skin_type == SKIN_LANGUAGE_PACK)
                                    {
                                        status = GiMUtil_CompareLanguage(((SKIN_LOADER*)(applied_skin_loader->loader))->skin_control.lang_code,
                                                ((LANGUAGEPACK_INFO*)skin_catalog->skin_info)[catalog_iterator].skin_control.lang_code,&applied_skin_present_in_catalog);
                                    }
                                    if(applied_skin_present_in_catalog == TRUE)
                                        break;
                                }
                            }
                        }
                    }
                    else
                    {
                        GiM_ERROR_DBG(("getSkinCatalogFetchStatus : Get Loader Property Failed [0x%x]", skin_cat_loader_list[iterator]));
                    }
                }
                else
                {
                    GiM_ERROR_DBG(("getSkinCatalogFetchStatus : Loader Failed [0x%x]", skin_cat_loader_list[iterator]));
                    fail_count++;
                }
            }

            /* Theme applied in the STB but removed from the n/w. We need to add the applide theme to the list */
            if((skin_applied == TRUE) && (applied_skin_present_in_catalog == FALSE))
            {
                *total_num_skins +=1;
                GiM_DBG(("getSkinCatalogFetchStatus :: Adding applide skin to total skins.. total_num_skins = %d",*total_num_skins ));
            }

            if(fail_count == 0)
            {
                *catalog_fetch_status = GiM_STATUS_SUCCESS;
            }
            else if(fail_count > 0 && *total_num_skins > 0)
            {
                /* Patial Fetch has happened */
                *catalog_fetch_status = GiM_STATUS_PARTIAL;
            }
            else
            {
                /* All loaders failed*/
                *catalog_fetch_status = GiM_STATUS_FAILURE;
            }
        }
    }

    GiM_DBG(("getSkinCatalogFetchStatus :: status = %s", GiMLOG_Status(status)));

    return status;
}

static GiM_STATUS handleLoaderStatusFailure(_in_ ULONG loader_handle)
{
    GiM_STATUS  status  = GiM_ERROR;
    GiM_LOADER* gim_loader = NULL;
    E_DATA_SOURCE data_source = DATA_SOURCE_LAST;

#ifdef _DEBUG
    E_GiM_SKIN_CATEGORY skin_category = INVALID_SKIN_CATEGORY;
    status = LOADERFACTORY_GetLoaderProperty(loader_handle,LOADER_PROPERTY_SKIN_CATEGORY,(ULONG*)&skin_category);
    if(status == GiM_OK)
    {
        skin_category = skin_category & 0x000000FF;
        if(skin_category == SKIN_BASE_THEME)
        {
            GiM_FATAL_DBG(("BASE THEME Load Failed"));
        }
    }
#endif
    GiM_DBG(("handleLoaderStatusFailure :: loader_handle = 0x%x", loader_handle));

    f_failed_update = f_current_update_state.current_update;
    f_current_update_state.failure_recovery_flag = TRUE;

    if(f_current_update_state.current_update.action != ACTION_UNLOAD)
    {
        status = LOADERFACTORY_GetLoader(loader_handle,&gim_loader);
        if(status == GiM_OK)
        {
            if(gim_loader->loader_type == LOADER_SKIN)
            {
                processSkinLoaderStatus(loader_handle,FALSE);

                GIM_FILESYSTEM_GetDataSource(((SKIN_LOADER*)gim_loader->loader)->skin_control.girgit_locator.loc.uri.URI,&data_source);

                if(data_source == DATA_SOURCE_IP)
                {
                        f_pending_emm_version = ((SKIN_LOADER*)gim_loader->loader)->skin_control.cfg_version;
                        RandomizeEMMNotification();
                }
                GIRGITMANAGER_SetResourceFilter(RESOURCE_SCHEMA_FILTER_GIRGIT_ALL);

#ifdef FEATURE_GIRGIT_PERSISTENCE
				if(GiMUtil_isSkinPersisted(&((SKIN_LOADER*)gim_loader->loader)->skin_control.girgit_locator) == TRUE)
				{					
	                PERSISTENCECONTROLLER_DeleteSkinBySkinCategory(((SKIN_LOADER*)gim_loader->loader)->skin_category);
				}
#endif
                RPAPIFlushResourcePool((((SKIN_LOADER*)gim_loader->loader)->resource_pool_handle), GIRGITMANAGER_GetResourceFilter());

                LOADERFACTORY_ClearLoaderList();
                
                PERSISTENCECONTROLLER_GetListOfUpdates();

                status = GiM_ASYNCHRONOUS;
                //status = UPDATEMANAGER_UnLoadUpdate(loader_handle);
            }
            else if(gim_loader->loader_type == LOADER_SKIN_CATALOG)
            {
                gim_loader->loader_state = LOADER_STATE_FAIL;
                handleSkinCatalogLoaderStatus(loader_handle,gim_loader->loader_state);
            }
        }
    }
    else
    {
        GiM_FATAL_DBG(("handleLoaderStatusFailure :: UNLOAD FAILED.... "));
    }
    GiM_DBG(("handleLoaderStatusFailure :: status = %s", GiMLOG_Status(status)));

    return status;
}

static void processSkinLoaderStatus(ULONG loader_handle, BOOLEAN is_success)
{
    GiM_STATUS status = GiM_OK;
    GiM_LOADER* gim_loader = NULL;
    SKIN_LOADER* skin_loader    = NULL;

    GiM_DBG(("processSkinLoaderStatus loader_handle = 0x%x is_success = %s",loader_handle,GiMLOG_BooleanStatus(is_success)));

    status = LOADERFACTORY_GetLoader(loader_handle, &gim_loader);

    if((status == GiM_OK) && (gim_loader->loader_type == LOADER_SKIN))
    {
        skin_loader = (SKIN_LOADER*)gim_loader->loader;

        GiM_DBG(("processSkinLoaderStatus :: project_type = 0x%x", skin_loader->skin_control.project_info.project_type));

        if(skin_loader != NULL)
        {
            if(((skin_loader->skin_control.girgit_action == GIRGIT_ACTION_LOAD_DU) ||
                (skin_loader->skin_control.girgit_action == GIRGIT_ACTION_LOAD_EPG_UPDATE)) ||
               ((skin_loader->deleteSkin == TRUE) &&
                 ((skin_loader->skin_control.girgit_action == GIRGIT_ACTION_REMOVE_DU) ||
                  (skin_loader->skin_control.girgit_action == GIRGIT_ACTION_REMOVE_EPG_UPDATE))))
            {
                TRIGGERHANDLER_UpdateConfigData(skin_loader->skin_control.cfg_version,
                                        skin_loader->skin_control.girgit_action,
                                        is_success);
            }       
        }
    }
    GiM_DBG(("processSkinLoaderStatus :: "));

}

static BOOLEAN isNotifyEMMTrigger(TRIGGER_CONTROL* trigger_control)
{
    BOOLEAN is_notify = FALSE;
    E_DATA_SOURCE data_source = DATA_SOURCE_LAST;

    GiM_DBG(("isNotifyEMMTrigger :: trigger_control = 0x%x", trigger_control));

    if((trigger_control != NULL) &&(trigger_control->control.emm_trigger.type == GIRGIT_CONTROL_SKIN))
    {
        is_notify = TRUE;
        if(trigger_control->control.emm_trigger.control.skin_control.update_mode == GIRGIT_UPDATE_MODE_FORCE)
        {
            if((trigger_control->control.emm_trigger.control.skin_control.girgit_action == GIRGIT_ACTION_LOAD_DU
        ||trigger_control->control.emm_trigger.control.skin_control.girgit_action == GIRGIT_ACTION_LOAD_EPG_UPDATE)
            && (trigger_control->control.emm_trigger.control.skin_control.girgit_locator.mode == GIRGIT_LOCATE_MODE_URI_REF))
            {
                GIM_FILESYSTEM_GetDataSource(trigger_control->control.emm_trigger.control.skin_control.girgit_locator.loc.uri.URI,&data_source);
                if(data_source == DATA_SOURCE_IP)
                {
                    f_pending_emm_version = trigger_control->control.emm_trigger.control.skin_control.cfg_version;
                    is_notify = FALSE;
                    RandomizeEMMNotification();
                }
            }
        }
    }
    GiM_DBG(("isNotifyEMMTrigger :: is_notify = %s", GiMLOG_BooleanStatus(is_notify)));

    return is_notify;
}

static GiM_STATUS executeScheduledLoaders(void)
{
    GiM_STATUS      status      = GiM_OK;
    GiM_LOADER*     gim_loader      = NULL;
    SKIN_LOADER*    skin_loader     = NULL;
    SKIN_CATALOG_LOADER* skin_cat_loader = NULL;

    GiM_DBG(("executeScheduledLoaders"));

    if(f_current_update_state.scheduled_loaders_list[f_current_update_state.current_schedule_index] != GiM_INVALID_HANDLE)
    {
        status = LOADERFACTORY_GetLoader(f_current_update_state.scheduled_loaders_list[f_current_update_state.current_schedule_index],&gim_loader);
        if(status == GiM_OK)
        {
            switch(gim_loader->loader_type)
            {
                case LOADER_SKIN:
                    skin_loader = (SKIN_LOADER*)(gim_loader->loader);
                    if(skin_loader != NULL)
                    {
                        GiM_DBG(("executeScheduledLoaders :: girgit_action = %s", GiMLOG_GirgitAction(skin_loader->skin_control.girgit_action)));
                        if((skin_loader->skin_control.girgit_action == GIRGIT_ACTION_LOAD_DU) ||
                (skin_loader->skin_control.girgit_action == GIRGIT_ACTION_LOAD_EPG_UPDATE) ||
                            (skin_loader->skin_control.girgit_action == GIRGIT_ACTION_LOAD_THEME) ||
                            (skin_loader->skin_control.girgit_action == GIRGIT_ACTION_LOAD_LANGUAGE_PACK))
                        {
                            status = gim_loader->gimLoad(gim_loader->loader_handle);
                        }
                        else if((skin_loader->skin_control.girgit_action == GIRGIT_ACTION_REMOVE_DU) ||
                    (skin_loader->skin_control.girgit_action == GIRGIT_ACTION_REMOVE_EPG_UPDATE) ||
                                    (skin_loader->skin_control.girgit_action == GIRGIT_ACTION_REMOVE_THEME) ||
                                    (skin_loader->skin_control.girgit_action == GIRGIT_ACTION_REMOVE_LANGUAGE_PACK))
                        {
                            status = gim_loader->gimUnLoad(gim_loader->loader_handle);
                        }
                    }
                    break;

                case LOADER_SKIN_CATALOG:
                    skin_cat_loader = (SKIN_CATALOG_LOADER*)(gim_loader->loader);
                    if(skin_cat_loader != NULL)
                    {
                        GiM_DBG(("executeScheduledLoaders :: girgit_action = %d", f_current_update_state.current_update.action));
                        if(f_current_update_state.current_update.action == ACTION_LOAD)
                        {
                            status = gim_loader->gimLoad(gim_loader->loader_handle);
                        }
                        else if(f_current_update_state.current_update.action == ACTION_UNLOAD)
                        {
                            status = gim_loader->gimUnLoad(gim_loader->loader_handle);
                        }
                    }
                    break;

                default:
                    GiM_ERROR_DBG(("executeScheduledLoaders : Invalid Loader Type"));
                    status = GiM_ERROR;
                    break;
            }
        }
        else
        {
            GiM_ERROR_DBG(("executeScheduledLoaders : Unable to Get Loader [%d]",f_current_update_state.scheduled_loaders_list[f_current_update_state.current_schedule_index]));
        }
    }
    else
    {
        GiM_ERROR_DBG(("executeScheduledLoaders : No More Scheduled Loaders"));
    }

    GiM_DBG(("executeScheduledLoaders :: status = %s", GiMLOG_Status(status)));

    return status;
}


static void resetScheduledLoadersList(void)
{
    UBYTE   loaderIndex  = 0;

    GiM_DBG(("resetScheduledLoadersList"));

    for(loaderIndex = 0; loaderIndex < MAX_NUM_LOADERS; loaderIndex++)
    {
        f_current_update_state.scheduled_loaders_list[loaderIndex] = GiM_INVALID_HANDLE;
    }

    f_current_update_state.current_schedule_index = 0;
}

static E_UPDATE_ACTION getUpdateActionFromLoaderAction(_in_ ULONG loader_handle)
{
    ULONG action = ACTION_INVALID;

    GiM_DBG(("getUpdateActionFromLoaderAction :: loader_handle = 0x%x", loader_handle));

    if(loader_handle != GiM_INVALID_HANDLE)
    {
        LOADERFACTORY_GetLoaderProperty(loader_handle,LOADER_PROPERTY_GIRGIT_ACTION,&action);

        switch(action)
        {
            case GIRGIT_ACTION_LOAD_DU:
            case GIRGIT_ACTION_LOAD_EPG_UPDATE:
            case GIRGIT_ACTION_LOAD_THEME:
            case GIRGIT_ACTION_LOAD_LANGUAGE_PACK:
                action =  ACTION_LOAD;
                break;

            case GIRGIT_ACTION_REMOVE_DU:
        case GIRGIT_ACTION_REMOVE_EPG_UPDATE:               
            case GIRGIT_ACTION_REMOVE_THEME:
            case GIRGIT_ACTION_REMOVE_LANGUAGE_PACK:
                action =  ACTION_UNLOAD;
                break;

            default:
                GiM_ERROR_DBG(("getUpdateActionFromLoaderAction : Invalid loader action"));
                break;
        }
    }
    else
    {
        GiM_ERROR_DBG(("getUpdateActionFromLoaderAction : Invalid loader Handle"));
    }

    GiM_DBG(("getUpdateActionFromLoaderAction :: update action = %s", GiMLOG_UpdateAction(action)));

    return action;
}

static GiM_STATUS requestExecuteUpdate(UPDATE* update)
{
    GiM_STATUS  status = GiM_ERROR;

    if(update != NULL)
    {
        status = GiM_SendSelfEvent(GiM_EV_EXECUTE_UPDATE,update,sizeof(UPDATE));
        if(status == GiM_OK)
        {
            status = GiM_ASYNCHRONOUS;
        }
    }
    return status;
}

static GiM_STATUS executeUpdate(UPDATE* update)
{
    GiM_STATUS  status = GiM_ERROR;

    if (update != NULL)
    {
        if(isValidUpdate(update))
        {
               status = executeScheduledLoaders();
        }
        else
        {
            GiM_ERROR_DBG(("executeUpdate :: Invalid Update to execute"));
        }
    }
    else
    {
        GiM_ERROR_DBG(("executeUpdate :: Payload NULL"));
    }
    return status;
}
static BOOLEAN isValidUpdate(UPDATE* update)
{
    BOOLEAN is_valid = FALSE;

    if((update != NULL) && (update->action == f_current_update_state.current_update.action))
    {
        switch(update->action)
        {
            case ACTION_LOAD:
            case ACTION_UNLOAD:
                if(f_current_update_state.current_update.data.update_handle == update->data.update_handle)
                {
                    is_valid = TRUE;
                }
            break;

            case ACTION_HANDLE_ACTIVITY:
                if(f_current_update_state.current_update.data.houseKeepingActivity.activity_handle == update->data.houseKeepingActivity.activity_handle)
                {
                    is_valid = TRUE;
                }
            break;

            default:
            break;
        }
    }
    return is_valid;
}
static void resetUpdateState(void)
{
    GiM_DBG(("resetUpdateState ::"));

    f_current_update_state.current_update.action                = ACTION_INVALID;
    f_current_update_state.current_update.data.update_handle    = GiM_INVALID_HANDLE;
    f_current_update_state.current_schedule_index               = 0;
    f_current_update_state.reboot_flag                          = FALSE;
    resetScheduledLoadersList();

    DumpCurrentUpdateState();
}
#if 0
static GiM_STATUS executeLanguageChangeUpdate(GiM_ISO639 new_language, UBYTE new_image_mirror_type)
{
    GiM_STATUS  status = GiM_ERROR;
    GiM_ISO639  current_system_language = {{0}};
    UBYTE  current_image_mirror_type = 0;
    BOOLEAN update_image_assets = FALSE;
    BOOLEAN update_string_font = FALSE;
    BOOLEAN is_lang_same = TRUE;

    GiM_ENTRY_DBG(("executeLanguageChangeUpdate"));

    GiM_DBG(("executeLanguageChangeUpdate :: new_language = %s new_image_asset_type = %d", new_language.lang,new_image_mirror_type));

    status = GIRGITMANAGER_GetLanguage(&current_system_language);
    current_image_mirror_type = GIRGITMANAGER_GetImageMirrorType();
    GiM_DBG(("executeLanguageChangeUpdate :: current_system_language = %s current_image_asset_type = %d", current_system_language.lang,current_image_mirror_type));

    if(current_image_mirror_type != new_image_mirror_type)
    {
        update_image_assets = TRUE;
    }

    GiMUtil_CompareLanguage(current_system_language, new_language, &is_lang_same);
    if(is_lang_same == FALSE)
    {
        update_string_font = TRUE;
    }

    GiM_DBG(("executeLanguageChangeUpdate :: update_string_font = %s update_image_assets = %s", GiMLOG_BooleanStatus(update_string_font),
                                                                                                                                GiMLOG_BooleanStatus(new_image_mirror_type)));
    status |= GIRGITMANAGER_SetLanguage(new_language);
    GIRGITMANAGER_SetImageMirrorType(new_image_mirror_type);

    status |= changeLanguage(update_string_font,update_image_assets);
    if(status != GiM_OK)
    {
       GiM_ERROR_DBG(("executeLanguageChangeUpdate : Unable to set new system language.. restoring old language"));
       GIRGITMANAGER_SetLanguage(current_system_language);
       GIRGITMANAGER_SetImageMirrorType(current_image_mirror_type);
       changeLanguage(update_string_font,update_image_assets);
    }

    GiM_DBG(("executeLanguageChangeUpdate :: status = %s", GiMLOG_Status(status)));

    GiM_EXIT_DBG(("executeLanguageChangeUpdate"));

    return status;
}

static GiM_STATUS changeLanguage(BOOLEAN update_string_font, BOOLEAN update_image_assets)
{
    GiM_STATUS  status      = GiM_ERROR;
    GiM_LOADER* gim_loader  = NULL;
    UBYTE       loader_index= 0;
    RESOURCE_POOL_HANDLE resource_pool_handle = INVALID_RESOURCE_POOL_HANDLE;
    ULONG applied_updates_list[SKIN_MAX_CATEGORIES] = {GiM_INVALID_HANDLE};

    GiM_DBG(("changeLanguage()  update_image_assets = %s",GiMLOG_BooleanStatus(update_image_assets)));

    resource_pool_handle = GIRGITMANAGER_GetResourcePool();

    if(resource_pool_handle != INVALID_RESOURCE_POOL_HANDLE)
    {
        /* Flush String and Font Resource from Resource Pool */
        if(update_string_font == TRUE)
        {
            RPAPIFlushResourcePool(resource_pool_handle, RESOURCE_SCHEMA_FILTER_GIRGIT_STRING);
            RPAPIFlushResourcePool(resource_pool_handle, RESOURCE_SCHEMA_FILTER_GIRGIT_FONT);
        }

        if(update_image_assets == TRUE)
        {
            RPAPIFlushResourcePool(resource_pool_handle, RESOURCE_SCHEMA_FILTER_GIRGIT_IMAGE);
        }

        status = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_SKIN,LOADER_STATE_SUCCESS,applied_updates_list);

        for(loader_index=0;loader_index<LOADERFACTORY_GetMaxNumberOfSkins();loader_index++)
        {
            if(applied_updates_list[loader_index] != GiM_INVALID_HANDLE)
            {
                status = LOADERFACTORY_GetLoader(applied_updates_list[loader_index], &gim_loader);
                /* Iterate through all loaders in the loader list and for all the loaders in sucess state reparse the String and Font resources */
                if((status == GiM_OK)&&(gim_loader->loader_state == LOADER_STATE_SUCCESS)&&(gim_loader->loader != NULL))
                {
                       status |= loadNewLanguage((SKIN_LOADER*)gim_loader->loader,update_string_font,update_image_assets);
                }
            }
        }
    }

    GiM_DBG(("changeLanguage :: status = %s", GiMLOG_Status(status)));

    return status;
}

static GiM_STATUS loadNewLanguage(SKIN_LOADER *skin_loader, BOOLEAN update_string_font, BOOLEAN update_image_assets)
{
    GiM_STATUS  status = GiM_ERROR;
    ULONG resource_pack_list[255] = {INVALID_RESOURCE_PACK_HANDLE};
    USHORT  num_of_resource_packs = 0;

    GiM_DBG(("loadNewLanguage :: skin_loader = 0x%x update_string_font = %s \t update_image_assets = %s", skin_loader,
                                            GiMLOG_BooleanStatus(update_string_font),
                                            GiMLOG_BooleanStatus(update_image_assets)));

    if((skin_loader != NULL) && (skin_loader->skin_config != NULL))
    {
        status = GiM_OK;

        if(update_string_font == TRUE)
        {
            num_of_resource_packs = SKINLOADER_GetResourcePackListForFileType(GIRGIT_RESOURCE_CONTENT_STRING,skin_loader->skin_config,
                                                                    GIRGITMANAGER_GetCurrentResolution(),resource_pack_list);
            if(num_of_resource_packs > 0)
            {
                status = RPAPIAddResourcePackList(skin_loader->resource_pool_handle,RESOURCE_SCHEMA_GIRGIT_STRING,resource_pack_list,num_of_resource_packs);
            }

            if(status == GiM_OK)
            {
                num_of_resource_packs = SKINLOADER_GetResourcePackListForFileType(GIRGIT_RESOURCE_CONTENT_FONT,skin_loader->skin_config,
                                                                                GIRGITMANAGER_GetCurrentResolution(),resource_pack_list);
                if(num_of_resource_packs > 0)
                {
                    status = RPAPIAddResourcePackList(skin_loader->resource_pool_handle,RESOURCE_SCHEMA_GIRGIT_FONT,resource_pack_list,num_of_resource_packs);
                }
            }
        }

        if((status == GiM_OK)  && (update_image_assets == TRUE))
        {
            num_of_resource_packs = SKINLOADER_GetResourcePackListForFileType(GIRGIT_RESOURCE_CONTENT_IMAGE,skin_loader->skin_config,
                                                                            GIRGITMANAGER_GetCurrentResolution(),resource_pack_list);
            if(num_of_resource_packs > 0)
            {
                status = RPAPIAddResourcePackList(skin_loader->resource_pool_handle,RESOURCE_SCHEMA_GIRGIT_IMAGE,resource_pack_list,num_of_resource_packs);
            }
        }
    }

    GiM_DBG(("loadNewLanguage :: status = %s", GiMLOG_Status(status)));

    return status;
}
#endif
static BOOLEAN isTunerRequiredForHandlingPendingUpdates(void)
{
    GiM_STATUS status = GiM_ERROR;
    BOOLEAN is_tuner_required = FALSE;
    TRIGGER_CONTROL *pending_triggers_list = NULL;
    UBYTE list_size = 0;
    UBYTE iterator = 0;

    GiM_DBG(("isTunerRequiredForHandlingPendingUpdates()"));

    status = TRIGGERHANDLER_GetNumberOfPendingUpdates(f_trigger_handler_client_id, E_GiM_TRIGGER_ACTION_DU | E_GiM_TRIGGER_ACTION_EPG_UPDATE, &list_size);

    if((status == GiM_OK) && (list_size > 0))
    {
        status = GiM_Malloc(list_size * sizeof(TRIGGER_CONTROL),(void*)&pending_triggers_list);
        if(status == GiM_OK)
        {
            status = TRIGGERHANDLER_GetPendingTrigger(f_trigger_handler_client_id,
                                                        E_GiM_TRIGGER_ACTION_DU | E_GiM_TRIGGER_ACTION_EPG_UPDATE,
                                                        pending_triggers_list,
                                                        &list_size);
            if((status == GiM_OK)&&
                (list_size > 0))
            {
                for(iterator = 0;iterator < list_size;iterator++)
                {
                    if(pending_triggers_list[iterator].control.emm_trigger.control.skin_control.girgit_action == GIRGIT_ACTION_LOAD_DU ||
                pending_triggers_list[iterator].control.emm_trigger.control.skin_control.girgit_action == GIRGIT_ACTION_LOAD_EPG_UPDATE)
                    {
                        if(GiMUtil_isTunerRequiredForLocator(&pending_triggers_list[iterator].control.emm_trigger.control.skin_control.girgit_locator) == TRUE)
                        {
                            is_tuner_required |= TRUE;
                            break;
                        }
                    }
                }
            }
            GiM_Free((void**)&pending_triggers_list);
        }
    }

    if(GiM_GetLanguagePackUpdateFlag() == TRUE)
    {
        is_tuner_required |= TRUE;
    }
    GiM_DBG(("isTunerRequiredForHandlingPendingUpdates :: is_tuner_required = %s", GiMLOG_BooleanStatus(is_tuner_required)));

    return is_tuner_required;
}

static void DumpCurrentUpdateState(void)
{
    GiM_DBG(("UPDATE_STATE :: update_action = %d \t current_schedule_index=%d \t failure_recovery_flag =%s \t reboot_flag =%s",
                    f_current_update_state.current_update.action,
                    f_current_update_state.current_schedule_index,
                    GiMLOG_BooleanStatus(f_current_update_state.failure_recovery_flag),
                    GiMLOG_BooleanStatus(f_current_update_state.reboot_flag)));
}

static GiM_STATUS createSkinCatalogLoaders(ULONG skin_type)
{
    GiM_STATUS   status        = GiM_ERROR;
    GIRGIT_LOCATOR girgit_locator[MAX_NUM_SKIN_CATALOG_LOADERS] = {{GIRGIT_LOCATE_MODE_INVALID}};
    GIRGIT_CONTROL girgit_control = {0};
    GiM_LOADER *skin_cat_loader = NULL;
    UBYTE num_locators = 0;
    UBYTE iterator = 0;

    GiM_DBG(("createSkinCatalogLoaders skin_type = %d",skin_type));

    /* Get locators from the client configuration*/
    if(skin_type == SKIN_DERIVED_THEME)
    {
        status = GiM_GetThemeCatalogGirgitLocators(girgit_locator, &num_locators);
    }
    else if(skin_type == SKIN_LANGUAGE_PACK)
    {
        status = GiM_GetLanguagePackCatalogGirgitLocators(girgit_locator, &num_locators);
    }

    if(status == GiM_OK)
    {
        if(num_locators > 0)
        {
            /*Iterate through all the locators and create loaders for each of them */
            for(iterator = 0; iterator < num_locators; iterator++)
            {
                girgit_control.type = GIRGIT_CONTROL_SKIN_CATALOG;
                girgit_control.control.skin_catalog_control.skin_type = f_current_skin_catalog_skin_type;
                GiM_MemCpy((void *)&(girgit_control.control.skin_catalog_control.girgit_locator),
                            (void *)&(girgit_locator[iterator]),
                            sizeof(GIRGIT_LOCATOR));

                LOADERFACTORY_CreateLoader(LOADER_SKIN_CATALOG, &girgit_control, &skin_cat_loader);
            }
        }
        else
        {
            status = GiM_ERROR;
            GiM_ERROR_DBG(("createSkinCatalogLoaders :: No locators to create loader... status = %s",GiMLOG_Status(status)));
        }
    }

    GiM_DBG(("createSkinCatalogLoaders :: status = %s",GiMLOG_Status(status)));

    return status;

}

static GiM_STATUS createGirgitThemefromThemeInfo(_in_ THEME_INFO *theme_info,_out_ GIRGIT_THEME* girgit_theme,_in_ GiM_LOADER *applied_theme_loader)
{
    GiM_STATUS      status          = GiM_ERROR;
    GIRGIT_CONTROL  girgit_control  = {0};
    GiM_LOADER*    theme_loader    = NULL;
    BOOLEAN is_same_theme = FALSE;

    GiM_DBG(("createGirgitThemefromThemeInfo"));

    if(theme_info != NULL && girgit_theme != NULL)
    {
        if(applied_theme_loader != NULL)
        {
            GiM_StrCmp(((SKIN_LOADER*)(applied_theme_loader->loader))->skin_config->skin_name,theme_info->theme_name,&is_same_theme);
        }

        if(is_same_theme == FALSE)
        {
            if(theme_info->skin_control.project_info.project_type != GIRGIT_PROJECT_BASE_THEME)
            {
                girgit_control.type = GIRGIT_CONTROL_SKIN;
                status = GiM_MemCpy((void*)&(girgit_control.control.skin_control),(void*)&(theme_info->skin_control),sizeof(SKIN_CONTROL));

                if(GiM_OK == status)
                {
                    status = LOADERFACTORY_CreateLoader(LOADER_SKIN, &girgit_control, &theme_loader);
                }
            }
            else
            {
                status = GiMUtil_GetLoaderForSkinCategory(SKIN_BASE_THEME,(void**)&theme_loader);
            }
        }
        else
        {
            GiM_DBG(("createGirgitThemefromThemeInfo :: Applied Theme... loader_handle = 0x%x",applied_theme_loader->loader_handle));
            theme_loader = applied_theme_loader;
            status = GiM_OK;
        }

        if(GiM_OK == status)
        {
            girgit_theme->loader_handle = theme_loader->loader_handle;
            girgit_theme->is_tuner_required = theme_loader->is_tuner_required;
            girgit_theme->is_base = FALSE;
            girgit_theme->is_active = FALSE;

            status = GiM_MemCpy((void*)(girgit_theme->theme_name),(void*)(theme_info->theme_name),GiM_MAX_SKIN_NAME_LENGTH);
            status |= GiM_MemCpy((void*)(girgit_theme->preview_filename),(void*)(theme_info->preview_filename),GiM_MAX_FILE_NAME_LENGTH);

            if(((SKIN_LOADER*)(theme_loader->loader))->skin_category == SKIN_BASE_THEME)
            {
                girgit_theme->is_base = TRUE;
            }

            if(theme_loader->loader_state == LOADER_STATE_SUCCESS)
            {
                girgit_theme->is_active = TRUE;
            }
            GiM_DBG(("createGirgitThemefromThemeInfo ::Theme Name : %s \t preview_filename = %s \t loader_handle = 0x%x is_base = %s is_active = %s",
                            theme_info->theme_name,girgit_theme->preview_filename,girgit_theme->loader_handle,GiMLOG_BooleanStatus(girgit_theme->is_base),GiMLOG_BooleanStatus(girgit_theme->is_active)));

        }
        else
        {
            GiM_ERROR_DBG(("createGirgitThemefromThemeInfo :: Unable to create skin Loader for Theme : %s", theme_info->theme_name));
        }
    }
    GiM_DBG(("createGirgitThemefromThemeInfo :: status = %s",GiMLOG_Status(status)));

    return status;
}

static GiM_STATUS createGirgitLanguagePackfromLanguagePackInfo(_in_ LANGUAGEPACK_INFO *languagepack_info,_out_ GIRGIT_LANGUAGEPACK* girgit_languagepack,_in_ GiM_LOADER *applied_lp_loader)
{
    GiM_STATUS      status          = GiM_ERROR;
    GIRGIT_CONTROL  girgit_control  = {0};
    GiM_LOADER*    lp_loader    = NULL;
    BOOLEAN is_same_skin = FALSE;

    GiM_DBG(("createGirgitLanguagePackfromLanguagePackInfo"));

    if(languagepack_info != NULL && girgit_languagepack != NULL)
    {
        if(applied_lp_loader != NULL)
        {
            GiMUtil_CompareLanguage(((SKIN_LOADER*)(applied_lp_loader->loader))->skin_control.lang_code,languagepack_info->skin_control.lang_code,&is_same_skin);
        }

        if(is_same_skin == FALSE)
        {
            if(languagepack_info->skin_control.project_info.project_type == GIRGIT_PROJECT_LANGUAGE_PACK)
            {
                girgit_control.type = GIRGIT_CONTROL_SKIN;
                status = GiM_MemCpy((void*)&(girgit_control.control.skin_control),(void*)&(languagepack_info->skin_control),sizeof(SKIN_CONTROL));

                if(GiM_OK == status)
                {
                    status = LOADERFACTORY_CreateLoader(LOADER_SKIN, &girgit_control, &lp_loader);
                }
            }
        }
        else
        {
            GiM_DBG(("createGirgitLanguagePackfromLanguagePackInfo :: Applied LanguagePack... loader_handle = 0x%x",applied_lp_loader->loader_handle));
            lp_loader = applied_lp_loader;
            status = GiM_OK;
        }

        if(GiM_OK == status)
        {
            girgit_languagepack->loader_handle = lp_loader->loader_handle;
            girgit_languagepack->is_tuner_required = lp_loader->is_tuner_required;
            girgit_languagepack->is_active = FALSE;
            girgit_languagepack->image_mirror_type = languagepack_info->skin_control.image_mirror_type;

            status = GiM_MemCpy((void*)(girgit_languagepack->languagepack_name),(void*)(languagepack_info->languagepack_name),GiM_MAX_SKIN_NAME_LENGTH);
            status |= GiM_MemCpy((void*)(girgit_languagepack->lang_code.lang),(void*)(languagepack_info->skin_control.lang_code.lang),sizeof(GiM_ISO639));

            if(lp_loader->loader_state == LOADER_STATE_SUCCESS)
            {
                girgit_languagepack->is_active = TRUE;
            }
            GiM_DBG(("createGirgitLanguagePackfromLanguagePackInfo ::LP Name : %s \t  loader_handle = 0x%x is_active = %s",
                            girgit_languagepack->languagepack_name,girgit_languagepack->loader_handle,GiMLOG_BooleanStatus(girgit_languagepack->is_active)));

        }
        else
        {
            GiM_ERROR_DBG(("createGirgitLanguagePackfromLanguagePackInfo :: Unable to create skin Loader for LP : %s", languagepack_info->languagepack_name));
        }
    }
    GiM_DBG(("createGirgitLanguagePackfromLanguagePackInfo :: status = %s",GiMLOG_Status(status)));

    return status;
}

GiM_STATUS getAppliedSkinDiagnostics(GiM_SKIN_DIAGNOSTICS *applied_skin_diags,UBYTE *num_of_skins)
{
    GiM_STATUS status = GiM_ERROR;
    UBYTE skin_index = 0 ;
    UBYTE applied_skin_index = 0 ;
    ULONG applied_updates_list[SKIN_MAX_CATEGORIES] = {GiM_INVALID_HANDLE};
    GiM_LOADER *loader = NULL;
    SKIN_LOADER *skin_loader = NULL;

    status = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_SKIN,LOADER_STATE_SUCCESS,applied_updates_list);
    if(status == GiM_OK)
    {
        for(skin_index = 0 ; skin_index < SKIN_MAX_CATEGORIES; skin_index++)
        {
            if(applied_updates_list[skin_index] != GiM_INVALID_HANDLE)
            {
                status |= LOADERFACTORY_GetLoader(applied_updates_list[skin_index],&loader);
                if((status == GiM_OK) &&(loader->loader != NULL))
                {
                    skin_loader = (SKIN_LOADER*)loader->loader;
                    applied_skin_diags[applied_skin_index].skin_status = SKIN_STATUS_APPLIED;
                    applied_skin_diags[applied_skin_index].skin_type = skin_loader->skin_category;
                    applied_skin_diags[applied_skin_index].cfg_ver = skin_loader->skin_control.cfg_version;
                    applied_skin_diags[applied_skin_index].girgit_action = skin_loader->skin_control.girgit_action;
                    applied_skin_diags[applied_skin_index].update_mode = skin_loader->skin_control.update_mode;
                    applied_skin_diags[applied_skin_index].start_time = skin_loader->skin_control.project_info.start_time;
                    applied_skin_diags[applied_skin_index].end_time = skin_loader->skin_control.project_info.end_time;
                    applied_skin_diags[applied_skin_index].applied_time = skin_loader->applied_time;
                    applied_skin_diags[applied_skin_index].resolutions_modified = skin_loader->skin_control.project_info.resolution_modified;
                    applied_skin_diags[applied_skin_index].resolutions_acquired = skin_loader->acquiredResolutions;
                    applied_skin_diags[applied_skin_index].resolutions_persisted = skin_loader->persistedResolutions;
                    applied_skin_index++;
                }
            }
        }
    }

    *num_of_skins = applied_skin_index;

    return status;
}

GiM_STATUS getPendingSkinDiagnostics(GiM_SKIN_DIAGNOSTICS *pending_skin_diags,UBYTE *num_of_skins)
{
    GiM_STATUS status = GiM_ERROR;
    TRIGGER_CONTROL *pending_triggers_list = NULL;
    UBYTE list_size = 0;
    UBYTE trigger_index= 0;

    status = TRIGGERHANDLER_GetNumberOfPendingUpdates(f_trigger_handler_client_id, E_GiM_TRIGGER_ACTION_DU | E_GiM_TRIGGER_ACTION_EPG_UPDATE, &list_size);

    if((status == GiM_OK) && (list_size > 0))
    {
        status = GiM_Malloc(list_size * sizeof(TRIGGER_CONTROL),(void*)&pending_triggers_list);
        if(status == GiM_OK)
        {
            status = TRIGGERHANDLER_GetPendingTrigger(f_trigger_handler_client_id,
                                                        E_GiM_TRIGGER_ACTION_DU | E_GiM_TRIGGER_ACTION_EPG_UPDATE,
                                                        pending_triggers_list,
                                                        &list_size);
            if((status == GiM_OK) && (list_size > 0))
            {
                for(trigger_index = 0; trigger_index < list_size ;trigger_index++)
                {
                    pending_skin_diags[trigger_index].skin_status = SKIN_STATUS_PENDING;
                    pending_skin_diags[trigger_index].skin_type = pending_triggers_list[trigger_index].control.emm_trigger.control.skin_control.project_info.project_type;
                    pending_skin_diags[trigger_index].cfg_ver = pending_triggers_list[trigger_index].control.emm_trigger.control.skin_control.cfg_version;
                    pending_skin_diags[trigger_index].girgit_action = pending_triggers_list[trigger_index].control.emm_trigger.control.skin_control.girgit_action;
                    pending_skin_diags[trigger_index].update_mode = pending_triggers_list[trigger_index].control.emm_trigger.control.skin_control.update_mode;
                    pending_skin_diags[trigger_index].start_time = pending_triggers_list[trigger_index].control.emm_trigger.control.skin_control.project_info.start_time;
                    pending_skin_diags[trigger_index].end_time = pending_triggers_list[trigger_index].control.emm_trigger.control.skin_control.project_info.end_time;
                    pending_skin_diags[trigger_index].resolutions_modified = pending_triggers_list[trigger_index].control.emm_trigger.control.skin_control.project_info.resolution_modified;
                }
            }
            GiM_Free((void **)&pending_triggers_list);
        }
    }

    *num_of_skins = trigger_index;

    return status;
}

static GiM_STATUS HandleUpdateExecuteTimeOut(TAG user_data)
{
    GiM_STATUS status = GiM_ERROR;
    GiM_LOADER* loader  = NULL;

    if(GiM_INVALID_TIMER_ID != f_GimUpdateTimeOutId)
    {
        f_GimUpdateTimeOutId = GiM_INVALID_TIMER_ID;
        status = LOADERFACTORY_GetActiveLoader(&loader);
        if((status == GiM_OK) && (loader != NULL))
        {
            status = LOADERFACTORY_SetLoaderState(loader->loader_handle, LOADER_STATE_FAIL);
        }
    }
    return status;
}

static void PerformPostLoadOperations(BOOLEAN *notify)
{
    ULONG string_count = 0;

    RPAPIGetResourceCount(GIRGITMANAGER_GetResourcePool(),RESOURCE_SCHEMA_FILTER_GIRGIT_STRING,&string_count);
    if(string_count == 0)
    {
        GiM_SetLanguagePackUpdateFlag(FALSE); /* LP load failed.... new LP will be loaded ... reset any pending update notifications */
        if((GiM_IsSITableLoaded(0x40) == TRUE) && (GiM_IsSITableLoaded(0x70) == TRUE)) /* check for NIT &TDT loaded.... loading new LP may require tune */
        {
            if(HandleLanguageLoadError() == GiM_ASYNCHRONOUS)
            {
                *notify = FALSE;
            }
        }
        else
        {
            if(GiM_StartTimer(10000,HandleNITWaitTimeOut,&f_nitWaitTimerId,NULL) == GiM_OK)
            {
                *notify = FALSE;
            }
        }
    }
}

static GiM_STATUS HandleNITWaitTimeOut(TAG user_data)
{
    GiM_STATUS status = GiM_ERROR;

    if(GiM_INVALID_TIMER_ID != f_nitWaitTimerId)
    {
        f_nitWaitTimerId = GiM_INVALID_TIMER_ID;
        if((GiM_IsSITableLoaded(0x40) == TRUE) && (GiM_IsSITableLoaded(0x70) == TRUE))
        {
            status = HandleLanguageLoadError();
        }
    }

    if(status != GiM_ASYNCHRONOUS)
    {
        GIRGITMANAGER_NotifyHouseKeepingLoaderStatus(f_current_update_state.current_update.data.houseKeepingActivity.activity_handle,GiM_STATUS_SUCCESS);
    }
    return status;
}

void registerLanguagePackCatalogLoaderStatusHandler(_in_ void (*handler)(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfLanguagepacks))
{
    GiM_LOADER_LIST_ENTRY           *loader_list_entry          = NULL;

    languagePackCatalogLoaderStatusCallback = handler;

    if(languagePackCatalogLoaderStatusCallback == NULL)
    {
        if(f_enable_pvr == FALSE)
        {
            f_enable_pvr = TRUE;
            GiM_EnablePVR(f_enable_pvr);
        }
        loader_list_entry = LOADERFACTORY_GetLoaderList();
        while(loader_list_entry != NULL)
        {
            if(loader_list_entry->gim_loader->loader_type == LOADER_SKIN_CATALOG)
            {
                LOADERFACTORY_RemoveLoaderFromLoaderList(loader_list_entry->gim_loader->loader_handle);
                break;
            }
            loader_list_entry = (GiM_LOADER_LIST_ENTRY *)loader_list_entry->next;
        }
    }
    GiM_DBG(("registerLanguagePackCatalogLoaderStatusHandler :: languagePackCatalogLoaderStatusCallback = 0x%X",languagePackCatalogLoaderStatusCallback));
}

static GiM_STATUS HandleLanguageLoadError(void)
{
    GiM_STATUS status = GiM_ERROR;
    UBYTE index = 0;

    GiM_DBG(("HandleLanguageLoadError"));
    index = LOADERFACTORY_GetIndexInSkinSequence(SKIN_LANGUAGE_PACK);
    if(index < LOADERFACTORY_GetMaxNumberOfSkins())
    {
        status = UPDATEMANAGER_LoadSkinCatalog(GiMUtil_GenerateHandle(),SKIN_LANGUAGE_PACK);
        if(status == GiM_ASYNCHRONOUS)
        {
            registerLanguagePackCatalogLoaderStatusHandler(HandleLPCatalogLoaderStatus_HandleLanguageLoadError);
            f_enable_pvr = FALSE;
            GiM_EnablePVR(f_enable_pvr);
        }
    }
    GiM_DBG(("HandleLanguageLoadError status = %s",GiMLOG_Status(status)));
    return status;
}

static void
    HandleLPCatalogLoaderStatus_HandleSkinUpdates(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int lp_cat_status,_in_ int numOfLanguagepacks)
{
    GiM_STATUS   status        = GiM_ERROR;
    GiM_LOADER *gim_loader = NULL;
    SKIN_LOADER *skin_loader = NULL;
    ULONG        lp_cat_loader_list[MAX_NUM_SKIN_CATALOG_LOADERS] = {GiM_INVALID_HANDLE} ;
    UBYTE iterator = 0;
    UBYTE catalog_iterator = 0;
    SKIN_CATALOG_CONTROL* skin_catalog_control = NULL;
    GiM_LOADER  *applied_lp_loader   = NULL;
    GIRGIT_CONTROL  girgit_control  = {0};
    LANGUAGEPACK_INFO* lp_info = NULL;
    BOOLEAN is_update_found = FALSE;

    GiM_DBG(("HandleLPCatalogLoaderStatus_HandleSkinUpdates :: loader_handle = 0x%x \t loaderAction = 0x%x \t status = 0x%x \t numOfLanguagepacks = 0x%x \t",loader_handle,loaderAction,lp_cat_status,numOfLanguagepacks));

    if((lp_cat_status != GiM_STATUS_FAILURE) && (numOfLanguagepacks>0))
    {
        status  = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_SKIN_CATALOG,LOADER_STATE_SUCCESS,lp_cat_loader_list);

        GiMUtil_GetLoaderForSkinCategory(SKIN_LANGUAGE_PACK,(void**)&applied_lp_loader);
        skin_loader = (SKIN_LOADER*)applied_lp_loader->loader;

        for(iterator=0; (lp_cat_loader_list[iterator] != GiM_INVALID_HANDLE) && (iterator < MAX_NUM_SKIN_CATALOG_LOADERS); iterator++)
        {
            status |= LOADERFACTORY_GetLoader(lp_cat_loader_list[iterator],&gim_loader);

            if((GiM_OK == status) && (NULL != gim_loader))
            {
                GiM_DBG(("HandleLPCatalogLoaderStatus_HandleSkinUpdates :: SKIN_CATALOG Loader Found"));

                skin_catalog_control = &(((SKIN_CATALOG_LOADER *)(gim_loader->loader))->skin_catalog_control);

                for(catalog_iterator = 0; catalog_iterator < skin_catalog_control->num_skins;catalog_iterator++)
                {
                    lp_info = &((LANGUAGEPACK_INFO*)skin_catalog_control->skin_info)[catalog_iterator];
                    if((lp_info->languagepack_id == skin_loader->skin_control.project_info.skin_id) &&
                        (lp_info->langaugepack_version > skin_loader->skin_control.cfg_version))
                    {
                        GiM_DBG(("HandleLPCatalogLoaderStatus_HandleSkinUpdates :: Found New Update... Skin_id = 0x%x \t current_veriosn = 0x%x \t new_version = 0x%x",
                                            lp_info->languagepack_id,skin_loader->skin_control.cfg_version,lp_info->langaugepack_version));

                        if(f_handling_pending_lp == TRUE)
                        {
                            girgit_control.type = GIRGIT_CONTROL_SKIN;
                            status = GiM_MemCpy((void*)&(girgit_control.control.skin_control),(void*)&(lp_info->skin_control),sizeof(SKIN_CONTROL));
                            status |= LOADERFACTORY_CreateLoader(LOADER_SKIN, &girgit_control, &f_lp_loader);
                        }
                        else
                        {
                            is_update_found = TRUE;
                        }
                        break;
                    }
                }
            }
            else
            {
                GiM_ERROR_DBG(("HandleLPCatalogLoaderStatus_HandleSkinUpdates :: NO SKIN_CATALOG Loader Loaded"));
            }
        }
    }

    if(f_handling_pending_lp == TRUE)
    {
        GiM_SetLanguagePackUpdateFlag(FALSE);
        status = UPDATEMANAGER_HandleHouseKeepingActivity(&f_temp_activity);
        if(status != GiM_ASYNCHRONOUS)
        {
            f_handling_pending_lp = FALSE;
            f_lp_loader = NULL;
            registerLanguagePackCatalogLoaderStatusHandler(NULL);
            GIRGITMANAGER_NotifyHouseKeepingLoaderStatus(f_temp_activity.activity_handle,GiM_STATUS_FAILURE);
        }
    }
    else
    {
        if(is_update_found)
        {
            GiM_SetLanguagePackUpdateFlag(TRUE);
        }
        else
        {
            GiM_SetLanguagePackUpdateFlag(FALSE);
        }
        /*No update found for applied LP..... removing unused loaders*/
        registerLanguagePackCatalogLoaderStatusHandler(NULL);
        /* Set GiM state to IDLE */
        GIRGITMANAGER_NotifyLanguagePackCatalogLoaderStatus(loader_handle,loaderAction,lp_cat_status,numOfLanguagepacks);
    }
}

static void
    HandleLPCatalogLoaderStatus_HandleLanguageLoadError(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int lp_cat_status,_in_ int numOfLanguagepacks)
{
    GiM_STATUS   status        = GiM_ERROR;
    GIRGIT_LANGUAGEPACK_CATALOG    languagepack_catalog   = {0};
    UBYTE lp_index = 0;
    GiM_ISO639  current_system_language = {{0}};
    BOOLEAN     is_lang_same = TRUE;

    GiM_DBG(("HandleLPCatalogLoaderStatus_HandleLanguageLoadError :: loader_handle = 0x%x \t loaderAction = 0x%x \t status = 0x%x \t numOfLanguagepacks = 0x%x \t",loader_handle,loaderAction,lp_cat_status,numOfLanguagepacks));

    if((lp_cat_status != GiM_STATUS_FAILURE) && (numOfLanguagepacks>0))
    {
        languagepack_catalog.num_languagepacks = numOfLanguagepacks;
        status = GiM_Malloc((languagepack_catalog.num_languagepacks * sizeof(GIRGIT_LANGUAGEPACK)), (void**)&(languagepack_catalog.girgit_languagepacks));
        if(status == GiM_OK)
        {
            status = UPDATEMANAGER_GetLanguagePackCatalog(&languagepack_catalog);
            status |= GIRGITMANAGER_GetLanguage(&current_system_language);
            if(status == GiM_OK)
            {
                GiM_DBG(("HandleLPCatalogLoaderStatus_HandleLanguageLoadError :: current_system_language = [%c%c%c]", current_system_language.lang[0],current_system_language.lang[1],current_system_language.lang[2]));

                for(lp_index = 0;lp_index  < languagepack_catalog.num_languagepacks; lp_index++)
                {
                    status = GiMUtil_CompareLanguage(current_system_language, languagepack_catalog.girgit_languagepacks[lp_index].lang_code, &is_lang_same);
                    if((status == GiM_OK) &&(is_lang_same == TRUE))
                    {
                        GiM_DBG(("HandleLPCatalogLoaderStatus_HandleLanguageLoadError :: Found Matching LP... loader handler[0x%x]",languagepack_catalog.girgit_languagepacks[lp_index].loader_handle));
                        status = UPDATEMANAGER_LoadUpdate(languagepack_catalog.girgit_languagepacks[lp_index].loader_handle);
                        break;
                    }
                }
            }
        }
    }

    if(status != GiM_ASYNCHRONOUS)
    {
         /*Not able to find/apply matching LP..... removing unused loaders*/
         registerLanguagePackCatalogLoaderStatusHandler(NULL);
        /* Set GiM state to IDLE */
        GIRGITMANAGER_NotifyLanguagePackCatalogLoaderStatus(loader_handle,loaderAction,lp_cat_status,numOfLanguagepacks);
    }
}

