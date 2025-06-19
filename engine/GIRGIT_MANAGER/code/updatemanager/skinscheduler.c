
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
*  Task/Module Name    :  SkinScheduler                                       *
*  File Name           :  skinscheduler.c                                     *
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
*  $Revision:           $$Author: Pranay J                  $$Date:                 $ *
*                                                                             *
*******************************************************************************/
#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"

#include "girgitmanager.h"
#include "girgitcontrol.h"
#include "girgitconfig.h"
#include "urlretriever.h"
#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "skinloader.h"
#include "girgitresource.h"
#include "girgitparser.h"
#include "triggerhandler.h"
#include "updatemanager.h"
#include "skinscheduler.h"

#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_SKINSCHEDULER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

static ULONG f_temp_loads_list[SKIN_MAX_CATEGORIES] = {GiM_INVALID_HANDLE};

static ULONG f_temp_unloads_list[SKIN_MAX_CATEGORIES] = {GiM_INVALID_HANDLE};

static ULONG f_applied_updates_list[SKIN_MAX_CATEGORIES] = {GiM_INVALID_HANDLE};

/******************************************************************************
*                               Static Function Prototypes                    *
*******************************************************************************/

static GiM_STATUS startScheduling(void);

static GiM_STATUS scheduleUpdate(_in_ UPDATE* update);

static GiM_STATUS getFinalSchedule(_out_ ULONG* scheduled_loaders_list);

static GiM_STATUS scheduleLoadUpdate(_in_ ULONG loader_handle);

static GiM_STATUS scheduleUnloadUpdate(_in_ ULONG loader_handle);

static GiM_STATUS scheduleResolutionChange(ULONG new_resolution);

static GiM_STATUS scheduleLanguageChange(void);

static GiM_STATUS scheduleExpiredUpdates(void);

static void scheduleUnloadForChildLoaders(_in_ E_GiM_SKIN_CATEGORY parent_category);

static BOOLEAN isRefreshRequiredForLoading(_in_ E_GiM_SKIN_CATEGORY category);

static void refreshLoadsList(void);

static void resetTemporaryUpdateLists(void);

static GiM_STATUS setLoaderActionToRemove(ULONG loader_handle);


/*******************************************************************************************************
                                Internal Functions
********************************************************************************************************/

/*****************************************************************************
* Function: SKINSCHEDULER_ScheduleUpdates                                                                 *
*                                                                            *
* Description: Creates dependent schedule for performing an update action                       *
*                                                                            *
* Returns: GiM_OK if success                                                                  *
*           else GiM_ERROR                      *
*                                                                            *
* Parameters:  _in_ _UPDATE_LIST updates_list                                                              *
*                     _out_ ULONG* scheduled_loaders_list                                                       *
*                                                                            *
******************************************************************************/
GiM_STATUS SKINSCHEDULER_ScheduleUpdates(_in_ UPDATE_LIST* updates_list, _out_ ULONG* scheduled_loaders_list)
{
    GiM_STATUS      status = GiM_ERROR;
    UBYTE update_index = 0;

    GiM_ENTRY_DBG(("SKINSCHEDULER_ScheduleUpdates()"));
    GiM_DBG(("SKINSCHEDULER_ScheduleUpdates :: updates_list = 0x%x \t scheduled_loaders_list = 0x%x", updates_list, scheduled_loaders_list));

    if((updates_list->update_list != NULL)
        && (scheduled_loaders_list != NULL))
    {
        status = startScheduling();

        if(status == GiM_OK)
        {
            for(update_index = 0; update_index < updates_list->size; update_index++)
            {
                status = scheduleUpdate(&(updates_list->update_list[update_index]));
                if(status != GiM_OK)
                {
                    GiM_ERROR_DBG(("SKINSCHEDULER_ScheduleUpdates : Scheduling failed for update id : %ld",updates_list->update_list[update_index].data.update_handle));
                    break;
                }
            }

            if(status == GiM_OK)
            {
                status = getFinalSchedule(scheduled_loaders_list);
            }
        }
        else
        {
            GiM_ERROR_DBG(("SKINSCHEDULER_ScheduleUpdates : startScheduling failed"));
        }
    }

    GiM_DBG(("SKINSCHEDULER_ScheduleUpdates :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("SKINSCHEDULER_ScheduleUpdates()"));

    return status;
}


/*******************************************************************************************************
                                Static Functions
*******************************************************************************************************/

static GiM_STATUS startScheduling()
{
    GiM_STATUS      status  = GiM_ERROR;
    ULONG value = GIRGIT_ACTION_INVALID;
    UBYTE iterator = 0;

    GiM_DBG(("startScheduling :: "));
    resetTemporaryUpdateLists();
    status = LOADERFACTORY_PopulateFilteredLoadersList(LOADER_SKIN,LOADER_STATE_SUCCESS,f_applied_updates_list);
    if(status == GiM_OK)
    {
        for(iterator = 0; iterator < LOADERFACTORY_GetMaxNumberOfSkins(); iterator++)
        {
            if(f_applied_updates_list[iterator] != GiM_INVALID_HANDLE)
            {
                status = LOADERFACTORY_GetLoaderProperty(f_applied_updates_list[iterator],LOADER_PROPERTY_GIRGIT_ACTION, &value);
                if(status == GiM_OK)
                {
                    if((value == GIRGIT_ACTION_REMOVE_DU) ||
                        (value == GIRGIT_ACTION_REMOVE_THEME) ||
                        (value == GIRGIT_ACTION_REMOVE_LANGUAGE_PACK) ||
                        (value == GIRGIT_ACTION_REMOVE_EPG_UPDATE))
                    {
                        f_applied_updates_list[iterator] = GiM_INVALID_HANDLE;
                    }
                }
            }
        }
    }
    GiM_DBG(("startScheduling :: status = %s", GiMLOG_Status(status)));
    return status;
}


static GiM_STATUS scheduleUpdate(_in_ UPDATE* update)
{
    GiM_STATUS      status  = GiM_ERROR;

    GiM_DBG(("scheduleUpdate :: update = 0x%x \t update->action = %s", update, GiMLOG_UpdateAction(update->action)));

    switch(update->action)
    {
        case ACTION_LOAD:
            status = scheduleLoadUpdate(update->data.update_handle);
            break;

        case ACTION_UNLOAD:
            status = scheduleUnloadUpdate(update->data.update_handle);
            break;

        case ACTION_HANDLE_ACTIVITY:
            if(update->data.houseKeepingActivity.activity == GIRGIT_HOUSEKEEPING_ACTIVITY_RESOLUTION_CHANGE)
            {
                status = scheduleResolutionChange(update->data.houseKeepingActivity.value.resolution);
            }
            else if(update->data.houseKeepingActivity.activity == GIRGIT_HOUSEKEEPING_ACTIVITY_LANGUAGE_CHANGE)
            {
                status = scheduleLanguageChange();
            }
            else if(update->data.houseKeepingActivity.activity == GIRGIT_HOUSEKEEPING_ACTIVITY_HANDLE_EXPIRED_UPDATES)
            {
                status = scheduleExpiredUpdates();
            }
            break;

        default:
            GiM_ERROR_DBG(("scheduleUpdate : Invalid action"));
            break;
    }

    GiM_DBG(("scheduleUpdate :: status = %s", GiMLOG_Status(status)));
    return status;
}


static GiM_STATUS getFinalSchedule(_out_ ULONG* scheduled_loaders_list)
{
    GiM_STATUS status = GiM_ERROR;
    UBYTE load_list_index = 0;
    UBYTE unload_list_index = 0;
    UBYTE scheduled_list_index = 0;
    UBYTE max_num_skins = 0;
    GiM_LOADER *loader;

    GiM_DBG(("getFinalSchedule :: scheduled_loaders_list = 0x%x", scheduled_loaders_list));

    max_num_skins = LOADERFACTORY_GetMaxNumberOfSkins();
    GiM_DBG(("getFinalSchedule :: max_num_skins = %d", max_num_skins));

    GiM_DBG(("getFinalSchedule :: <<<<<<<<<<<<< UNLOAD LIST >>>>>>>>>>>>"));
    
    /* Copy All Unloads */
    for(unload_list_index = 0; unload_list_index < max_num_skins; unload_list_index++)
    {
       if(f_temp_unloads_list[unload_list_index] != GiM_INVALID_HANDLE)
       {       
            status = LOADERFACTORY_GetLoader(f_temp_unloads_list[unload_list_index],&loader);

            if((status == GiM_OK) &&(loader->loader != NULL))
            {
              /* If For this Skin Category, there is a Load Skin pending then do not Delete this Skin during Unload.
                 * This Deletion of the Skin would be taken care while processing the pending Load Skin.
                 */
                if(f_temp_loads_list[unload_list_index] == GiM_INVALID_HANDLE)
                {
                   ((SKIN_LOADER *)loader->loader)->deleteSkin = TRUE;
                }
                else
                {
                   ((SKIN_LOADER *)loader->loader)->deleteSkin = FALSE;         
                }
            }
            scheduled_loaders_list[scheduled_list_index++] = f_temp_unloads_list[unload_list_index] ;
            GiM_DBG(("getFinalSchedule :: LoaderID = 0x%x",f_temp_unloads_list[unload_list_index]));
       }
    }

    GiM_DBG(("getFinalSchedule :: <<<<<<<<<<<<< LOAD LIST >>>>>>>>>>>>")); 
    
    /* Copy All Loads */
    for(load_list_index = 0; load_list_index < max_num_skins; load_list_index++)
    {
        if(f_temp_loads_list[load_list_index] != GiM_INVALID_HANDLE)
        {
            scheduled_loaders_list[scheduled_list_index++] = f_temp_loads_list[load_list_index] ;
            GiM_DBG(("getFinalSchedule :: LoaderID = 0x%x",f_temp_loads_list[load_list_index]));
        }
    }

    if(scheduled_list_index > 0)
    {
        status = GiM_OK;
    }
    else
    {
        GiM_ERROR_DBG(("getFinalSchedule : No update to schedule"));
    }

    resetTemporaryUpdateLists();

    GiM_DBG(("getFinalSchedule :: status = %s", GiMLOG_Status(status)));

    return status;
}


static GiM_STATUS scheduleLoadUpdate(_in_ ULONG loader_handle)
{
    GiM_STATUS      status  = GiM_ERROR;
    E_GiM_SKIN_CATEGORY skin_category = INVALID_SKIN_CATEGORY;
    ULONG value = 0;
    UBYTE index = 0;

    GiM_DBG(("scheduleLoadUpdate :: loader_handle = 0x%x", loader_handle));

    if(loader_handle != GiM_INVALID_HANDLE)
    {
        status = LOADERFACTORY_GetLoaderProperty(loader_handle,LOADER_PROPERTY_SKIN_CATEGORY,&value);
        if(status == GiM_OK)
        {
            skin_category = (E_GiM_SKIN_CATEGORY)(value&0x000000FF);
        }

        if(skin_category < SKIN_MAX_CATEGORIES)
        {
            index = LOADERFACTORY_GetIndexInSkinSequence(skin_category);
            if(index < LOADERFACTORY_GetMaxNumberOfSkins())
            {
                if(f_applied_updates_list[index] != GiM_INVALID_HANDLE)
                {
                    /*Something else is already loaded for this skin category, need to unload it before loading the new one*/
                    if(f_applied_updates_list[index] != loader_handle)
                    {
                        scheduleUnloadUpdate(f_applied_updates_list[index]);
                        f_temp_loads_list[index] = loader_handle;
                        status = GiM_OK;
                    }
                    else
                    {
                        /*Already Loaded*/
                        GiM_ERROR_DBG(("scheduleLoadUpdate :: Update is already Applied"));
                        status  = GiM_ERROR;
                    }
                }
                else
                {
                    /*Nothing loaded for this Skin category*/
                    f_temp_loads_list[index] = loader_handle;
                    status = GiM_OK;
                }

                /*Check if refresh will be required*/
                if((status == GiM_OK)
                    &&(isRefreshRequiredForLoading(skin_category)))
                {
                    refreshLoadsList();
                }
            }
            else
            {
                GiM_ERROR_DBG(("scheduleLoadUpdate :: Skin Category Not Supported for update id : 0x%x",loader_handle));
            }
        }
        else
        {
            GiM_ERROR_DBG(("scheduleLoadUpdate :: Invalid Skin Category found for update id : 0x%x",loader_handle));
        }
    }
    else
    {
        GiM_ERROR_DBG(("scheduleLoadUpdate :: Invalid Loader Handle"));
    }

    GiM_DBG(("scheduleLoadUpdate :: status = %s, loader_handle = 0x%x, skin_category = 0x%d", GiMLOG_Status(status), loader_handle, skin_category));
    return status;
}


static GiM_STATUS scheduleUnloadUpdate(_in_ ULONG loader_handle)
{
    GiM_STATUS      status  = GiM_ERROR;
    E_GiM_SKIN_CATEGORY skin_category = INVALID_SKIN_CATEGORY;
    UBYTE index = 0;
    ULONG value = 0;

    GiM_DBG(("scheduleUnloadUpdate :: loader_handle = 0x%x", loader_handle));

    if(loader_handle != GiM_INVALID_HANDLE)
    {
        status = LOADERFACTORY_GetLoaderProperty(loader_handle,LOADER_PROPERTY_SKIN_CATEGORY,&value);
        if(status == GiM_OK)
        {
            skin_category = (E_GiM_SKIN_CATEGORY)(value&0x000000FF);
        }

        if(skin_category < SKIN_MAX_CATEGORIES)
        {
            index = LOADERFACTORY_GetIndexInSkinSequence(skin_category);
            if(index < LOADERFACTORY_GetMaxNumberOfSkins())
            {
                /*If something is applied unload it*/
                if(f_applied_updates_list[index] != GiM_INVALID_HANDLE)
                {
                    loader_handle = f_applied_updates_list[index];
                }

                setLoaderActionToRemove(loader_handle);
                f_temp_unloads_list[index] = loader_handle;

                /*Remove from loads list if present*/
                if(f_temp_unloads_list[index] == f_temp_loads_list[index])
                {
                    f_temp_loads_list[index] = GiM_INVALID_HANDLE;
                }

                scheduleUnloadForChildLoaders(skin_category);
                refreshLoadsList();
            }
            else
            {
                GiM_ERROR_DBG(("scheduleUnloadUpdate : Skin Category Not Supported or Not Applied for update id : 0x%x",loader_handle));
            }
        }
        else
        {
            GiM_ERROR_DBG(("scheduleUnloadUpdate : Invalid Skin Category found for update id : 0x%x",loader_handle));
        }
    }
    else
    {
        GiM_ERROR_DBG(("scheduleUnloadUpdate : Invalid Loader Handle"));
    }

    GiM_DBG(("scheduleUnloadUpdate :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS scheduleResolutionChange(ULONG new_resolution)
{
    GiM_STATUS status = GiM_OK;
    UBYTE iterator = 0;
    ULONG   resolutions_modified = RESOLUTION_NONE;
    ULONG   resolutions_acquired = RESOLUTION_NONE;
    ULONG   resolutions_persisted = RESOLUTION_NONE;
    ULONG   skin_id = 0;
    E_GiM_SKIN_CATEGORY skin_category = 0;
    GiM_DBG(("scheduleResolutionChange :: "));

    for(iterator = 0; (status == GiM_OK) && (iterator < LOADERFACTORY_GetMaxNumberOfSkins()); iterator++)
    {
        if(f_applied_updates_list[iterator] != GiM_INVALID_HANDLE)
        {
            status = LOADERFACTORY_GetLoaderProperty(f_applied_updates_list[iterator],LOADER_PROPERTY_RESOLUTIONS_MODIFIED,&resolutions_modified);
            status |= LOADERFACTORY_GetLoaderProperty(f_applied_updates_list[iterator],LOADER_PROPERTY_RESOLUTIONS_ACQUIRED,&resolutions_acquired);
            status |= LOADERFACTORY_GetLoaderProperty(f_applied_updates_list[iterator],LOADER_PROPERTY_RESOLUTIONS_PERSISTED,&resolutions_persisted);
            status |= LOADERFACTORY_GetLoaderProperty(f_applied_updates_list[iterator],LOADER_PROPERTY_SKIN_CATEGORY,(ULONG*)&skin_category);
            if(status == GiM_OK)
            {
                GiM_DBG(("scheduleResolutionChange :: resolutions_modified = 0x%x \t"
                    "resolutions_acquired =0x%x \t resolutions_persisted =0x%x \t new_resolution = 0x%x",
                    resolutions_modified, resolutions_acquired,resolutions_persisted,new_resolution));

                /* For LP and EPG Update, the binaries should be parsed and available for all resolutions, no matter what the new selected resolution is */
                if((resolutions_modified == RESOLUTION_COMMON) ||(skin_category == SKIN_LANGUAGE_PACK) || (skin_category == SKIN_BASE_EPG_UPDATE) ||
                    (((resolutions_modified & new_resolution) == new_resolution) &&
                    (((resolutions_acquired & new_resolution) == new_resolution) ||
                    ((resolutions_persisted & new_resolution) == new_resolution))))
                {
                    f_temp_loads_list[iterator] = f_applied_updates_list[iterator];
                }
                else
                {
                    status = scheduleUnloadUpdate(f_applied_updates_list[iterator]);
                    if((skin_category == SKIN_BASE_DU) ||(skin_category == SKIN_DERIVED_THEME) ||
                        (skin_category == SKIN_THEME_DU) || (skin_category == SKIN_EPG_UPDATE_DU))
                    {
                        status |= LOADERFACTORY_GetLoaderProperty(f_applied_updates_list[iterator],LOADER_PROPERTY_SKIN_ID,&skin_id);

                        if(status == GiM_OK)
                        {
                            status = TRIGGERHANDLER_HandleResolutionChange(skin_id,new_resolution);
                        }
                    }
                }
            }
        }
    }
    GiM_DBG(("scheduleResolutionChange :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS scheduleLanguageChange(void)
{
    GiM_STATUS status = GiM_OK;
    UBYTE index = 0;

    GiM_DBG(("scheduleLanguageChange :: "));

    /* reload all loaded skin with new language info*/
    refreshLoadsList();

    index = LOADERFACTORY_GetIndexInSkinSequence(SKIN_LANGUAGE_PACK);
    if(index < LOADERFACTORY_GetMaxNumberOfSkins())
    {
         if(f_applied_updates_list[index] != GiM_INVALID_HANDLE)
        {
            status  = scheduleUnloadUpdate(f_applied_updates_list[index]);
        }
    }

    GiM_DBG(("scheduleLanguageChange :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS scheduleExpiredUpdates(void)
{
    GiM_STATUS status = GiM_ERROR;
    UBYTE iterator = 0;
    ULONG       ansi_time = 0;
    GiM_LOADER* loader = NULL;
    SKIN_LOADER* skin_laoder = NULL;

    status = GiM_GetCurrentUTCTimeAsLong(&ansi_time);
    GiM_DBG(("scheduleExpiredUpdates :: status of GiM_GetCurrentUTCTimeAsLong = %s", GiMLOG_Status(status)));

    for(iterator = 0; (status == GiM_OK) && (iterator < LOADERFACTORY_GetMaxNumberOfSkins()); iterator++)
    {
        if(f_applied_updates_list[iterator] != GiM_INVALID_HANDLE)
        {
            status = LOADERFACTORY_GetLoader(f_applied_updates_list[iterator],&loader);
            if((status == GiM_OK) &&(loader->loader != NULL))
            {
                skin_laoder = (SKIN_LOADER*)loader->loader;
                GiM_DBG(("scheduleExpiredUpdates :: ansi_time = 0x%x \t end_time = 0x%x",
                    ansi_time, skin_laoder->skin_control.project_info.end_time));

                if(ansi_time > skin_laoder->skin_control.project_info.end_time)
                {
                    if((skin_laoder->skin_control.project_info.project_type == GIRGIT_PROJECT_BASE_DU) ||
                        (skin_laoder->skin_control.project_info.project_type == GIRGIT_PROJECT_THEME_DU) ||
                        (skin_laoder->skin_control.project_info.project_type == GIRGIT_PROJECT_BASE_EPG_UPDATE) ||
                        (skin_laoder->skin_control.project_info.project_type == GIRGIT_PROJECT_EPG_UPDATE_DU))
                    {
                        TRIGGERHANDLER_HandleTimeNotification();
                    }
                    status = scheduleUnloadUpdate(f_applied_updates_list[iterator]);
                }
            }
        }
    }
    GiM_DBG(("scheduleExpiredUpdates :: status = %s", GiMLOG_Status(status)));
    return status;
}

/*Child Loaders only correspond to Themes
DUs applied over a Theme are being termed as Child loaders of that Theme */
static void scheduleUnloadForChildLoaders(_in_ E_GiM_SKIN_CATEGORY parent_category)
{
    UBYTE iterator = 0;
    GiM_STATUS status = GiM_ERROR;
    ULONG parent_theme_id;
    ULONG theme_id;
    ULONG skin_category;

    GiM_DBG(("scheduleUnloadForChildLoaders :: parent_category = %s", GiMLOG_ProjectType(parent_category)));

    if((parent_category == SKIN_DERIVED_THEME) ||
        (parent_category == SKIN_BASE_EPG_UPDATE))
    {
        GiM_DBG(("scheduleUnloadForChildLoaders :: getting the theme ID"));
        status = GiMUtil_GetSkinIDForSkinCategory(parent_category,&parent_theme_id);
        if(status == GiM_OK)
        {
            /*Iterate to parent category*/
            iterator = LOADERFACTORY_GetIndexInSkinSequence(parent_category);

            /*Search later skin categories for with same theme_id as parent category and add them to unloads list*/
            for(iterator = iterator+1; iterator < LOADERFACTORY_GetMaxNumberOfSkins(); iterator++)
            {
                if(f_applied_updates_list[iterator] != GiM_INVALID_HANDLE)
                {
                    status = LOADERFACTORY_GetLoaderProperty(f_applied_updates_list[iterator],LOADER_PROPERTY_SKIN_ID,&theme_id);
                    if((status == GiM_OK)&&(theme_id == parent_theme_id))
                    {
                        status = LOADERFACTORY_GetLoaderProperty(f_applied_updates_list[iterator],LOADER_PROPERTY_SKIN_CATEGORY,&skin_category);
                        if(status == GiM_OK)
                        {
                            skin_category = (E_GiM_SKIN_CATEGORY)(skin_category&0x000000FF);
                        }
                        GiM_DBG(("scheduleUnloadForChildLoaders :: Got the theme ID, setting the loader action to REMOVE"));
                        setLoaderActionToRemove(f_applied_updates_list[iterator]);
                        TRIGGERHANDLER_SetEMMActionToRemove(GiMUtil_GetEmmCategory(GIRGIT_ACTION_REMOVE_DU,skin_category));
                        f_temp_unloads_list[iterator] = f_applied_updates_list[iterator];

                        /*Remove from loads list if present*/
                        if(f_temp_unloads_list[iterator] == f_temp_loads_list[iterator])
                        {
                            f_temp_loads_list[iterator] = GiM_INVALID_HANDLE;
                        }
                    }
                }
            }
        }
        else
        {
            GiM_ERROR_DBG(("scheduleUnloadForChildLoaders :: Unable to get Theme ID"));
        }
    }
    else
    {
        GiM_DBG(("scheduleUnloadForChildLoaders :: Child Loaders exist ony for Themes"));
    }
}


/*Check if any skin_category is loaded, that lies later in the skin_category_sequence than the given one*/
static BOOLEAN isRefreshRequiredForLoading(_in_ E_GiM_SKIN_CATEGORY category)
{
    UBYTE   iterator     = 0;
    BOOLEAN is_refresh_req = FALSE;

    GiM_DBG(("isRefreshRequiredForLoading :: category  = %s", GiMLOG_ProjectType(category)));

    if(category == SKIN_LANGUAGE_PACK)
    {
        /*For loading LP, we need to reload all applied skins to reflect new lang data*/
        is_refresh_req = TRUE;
    }
    else
    {
        /*Iterate to parent category*/
        iterator = LOADERFACTORY_GetIndexInSkinSequence(category);

        /*Search if any of the later categories is loaded*/
        for(iterator = iterator+1; iterator < LOADERFACTORY_GetMaxNumberOfSkins(); iterator++)
        {
            if(f_applied_updates_list[iterator] != GiM_INVALID_HANDLE)
            {
                GiM_DBG(("isRefreshRequiredForLoading :: required"));
                is_refresh_req = TRUE;
                break;
            }
        }
    }
    GiM_DBG(("isRefreshRequiredForLoading :: is_refresh_req = %s", GiMLOG_BooleanStatus(is_refresh_req)));
    return is_refresh_req;
}


static void refreshLoadsList(void)
{
    UBYTE iterator = 0;

    GiM_DBG(("refreshLoadsList :: "));

    for(iterator = 0; iterator < LOADERFACTORY_GetMaxNumberOfSkins(); iterator++)
    {
        /*Check if the applied update is not present in the unloads list and not overridden in loads list*/
        if((f_applied_updates_list[iterator] != GiM_INVALID_HANDLE)&&
            (f_applied_updates_list[iterator] != f_temp_unloads_list[iterator])&&
            (f_temp_loads_list[iterator] == GiM_INVALID_HANDLE))
        {
            f_temp_loads_list[iterator] = f_applied_updates_list[iterator];
        }
    }

    GiM_DBG(("refreshLoadsList :: "));
}


static void resetTemporaryUpdateLists(void)
{
    UBYTE   iterator     = 0;

    for(iterator = 0; iterator < LOADERFACTORY_GetMaxNumberOfSkins(); iterator++)
    {
        f_temp_loads_list[iterator] = GiM_INVALID_HANDLE;
        f_temp_unloads_list[iterator] = GiM_INVALID_HANDLE;
        f_applied_updates_list[iterator] = GiM_INVALID_HANDLE;
    }

    GiM_DBG(("resetTemporaryUpdateLists :: "));
}


static GiM_STATUS setLoaderActionToRemove(ULONG loader_handle)
{
    GiM_STATUS status = GiM_ERROR;
    ULONG value = GIRGIT_ACTION_INVALID;

    GiM_DBG(("setLoaderActionToRemove :: loader_handle = 0x%x", loader_handle));

    status = LOADERFACTORY_GetLoaderProperty(loader_handle,LOADER_PROPERTY_GIRGIT_ACTION, &value);

    if(value == GIRGIT_ACTION_LOAD_DU)
    {
        value = GIRGIT_ACTION_REMOVE_DU;
        GiM_DBG(("setLoaderActionToRemove :: value = %s", GiMLOG_LoaderProperty(value)));
    }
    else if(value == GIRGIT_ACTION_LOAD_EPG_UPDATE)
    {
        value = GIRGIT_ACTION_REMOVE_EPG_UPDATE;
        GiM_DBG(("setLoaderActionToRemove :: value = %s", GiMLOG_LoaderProperty(value)));
    }
    else if(value == GIRGIT_ACTION_LOAD_THEME)
    {
        value = GIRGIT_ACTION_REMOVE_THEME;
        GiM_DBG(("setLoaderActionToRemove :: value = %s", GiMLOG_LoaderProperty(value)));
    }
    else if(value == GIRGIT_ACTION_LOAD_LANGUAGE_PACK)
    {
        value = GIRGIT_ACTION_REMOVE_LANGUAGE_PACK;
        GiM_DBG(("setLoaderActionToRemove :: value = %s", GiMLOG_LoaderProperty(value)));
    }

    status = LOADERFACTORY_SetLoaderProperty(loader_handle,LOADER_PROPERTY_GIRGIT_ACTION,value);

    GiM_DBG(("setLoaderActionToRemove :: status = %s", GiMLOG_Status(status)));

    return status;
}

