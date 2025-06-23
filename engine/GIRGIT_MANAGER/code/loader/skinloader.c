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
*  Task/Module Name    :  LoaderFactory                                       *
*  File Name           :  loaderfactory.c                                     *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:           $$Author:                   $$Date:                 $ *
*                                                                             *
*******************************************************************************/
#include <stdio.h>
#include <string.h>

#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"

#include "resourcepool.h"

#include "girgitmanager.h"
#include "girgitcontrol.h"
#include "girgitconfig.h"
#include "girgitparser.h"
#include "girgitresource.h"
#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "updatemanager.h"
#include "urlretriever.h"
#include "skinloader.h"

#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_SKINLOADER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

static E_DATA_SOURCE f_current_file_source = DATA_SOURCE_LAST;

static UBYTE  f_file_path[GiM_MAX_FILE_NAME_LENGTH];

static ULONG f_current_file_index = 0;

static ULONG  f_current_resolution_index = 0;

static ULONG  f_current_platform_index = 0 ;

static ULONG  f_resolutions_to_acquire = RESOLUTION_NONE;

/******************************************************************************
*                               Static Function Prototypes                    *
*******************************************************************************/

static BOOLEAN
    isValidSkinConfig(SKIN_CONFIG* skin_config);


static GiM_STATUS
    handleUrlNotification(GiM_LOADER* gim_loader,ULONG payload,GiM_TAG* file_handle);

static GiM_STATUS
    handleFileNotification(_in_ _out_ GiM_LOADER* gim_loader,_in_ GiM_FILE_LIST_ENTRY* file_entry,_out_ GiM_TAG* file_handle);

static GiM_STATUS
    processGirgitConfigFile(GiM_LOADER* gim_loader,UBYTE* file_data,ULONG file_size,GiM_TAG* file_handle);

static GiM_STATUS
processGirgitResourceFile(GiM_LOADER* gim_loader,UBYTE* file_data,ULONG file_size,GiM_TAG* file_handle,UBYTE file_type);

static RESOURCE_SCHEMA_ID getResourcePoolSchemaForFileType(_in_ E_GiM_GIRGIT_CONTENT file_type);

static RESOURCE_PACK_SOURCE getResourcePackSource(_in_ E_DATA_SOURCE data_source);

static GiM_STATUS extractResources(_in_ ULONG resourcepool_handle,_in_ SKIN_CONFIG* skin_config,ULONG gim_resolution);

static GiM_STATUS processArchiveFile(GiM_LOADER *gim_loader, GiM_TAG* file_handle);

static BOOLEAN isURLBin(UBYTE* file_name);

static void freeSkinLoaderCompressedFileInfo(SKIN_CONFIG* skin_config);

/******************************************************************************
*                                External Functions                           *
*******************************************************************************/
/* NONE */

/******************************************************************************
*                                Internal Functions                           *
*******************************************************************************/

/******************************************************************************
* Function: SKINLOADER_Init                                                   *
*                                                                             *
* Description: Initializes the skin loader control inforamtion                *
*                                                                             *
* Returns:  GiM_OK -- Successfull Initialization                              *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*             _in_ GIRGIT_CONTROL* girgit_control                             *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINLOADER_Init(_in_ ULONG loader_handle, _in_ GIRGIT_CONTROL* girgit_control)
{
    GiM_STATUS      status      = GiM_ERROR;

    GiM_LOADER*     gim_loader  = NULL;

    SKIN_LOADER*    skin_loader = NULL;

    GiM_ENTRY_DBG(("SKINLOADER_Init()"));

    GiM_DBG(("SKINLOADER_Init :: loader_handle =0x%x \t girgit_control =0x%x",loader_handle,girgit_control));

    status = LOADERFACTORY_GetLoader(loader_handle,&gim_loader);

    GiM_DBG(("SKINLOADER_Init :: LOADERFACTORY_GetLoader : status =%d \t gim_loader =0x%x",status,gim_loader));

    if(status == GiM_OK)
    {
        status = GiM_Malloc(sizeof(SKIN_LOADER),&(gim_loader->loader));

        if(status == GiM_OK)
        {
            skin_loader = (SKIN_LOADER*)(gim_loader->loader);

            skin_loader->resource_pool_handle = GIRGITMANAGER_GetResourcePool();

            GiM_DBG(("SKINLOADER_Init :: resource_pool_handle = 0x%x",skin_loader->resource_pool_handle));

            if((skin_loader->resource_pool_handle != INVALID_RESOURCE_POOL_HANDLE) && (girgit_control != NULL))
            {
                skin_loader->skin_control = girgit_control->control.skin_control;
                skin_loader->skin_category = skin_loader->skin_control.project_info.project_type;
                gim_loader->isPersisted = FALSE;
                gim_loader->archive_file_handle = GiM_INVALID_HANDLE;
                skin_loader->acquiredResolutions = RESOLUTION_NONE;

                gim_loader->is_tuner_required = GiMUtil_isTunerRequiredForLocator(&skin_loader->skin_control.girgit_locator);

                if((skin_loader->skin_control.girgit_action == GIRGIT_ACTION_REMOVE_DU) ||
                    (skin_loader->skin_control.girgit_action == GIRGIT_ACTION_REMOVE_THEME) ||
                    (skin_loader->skin_control.girgit_action == GIRGIT_ACTION_REMOVE_LANGUAGE_PACK) ||
                    (skin_loader->skin_control.girgit_action == GIRGIT_ACTION_REMOVE_EPG_UPDATE))
                {
                    gim_loader->is_tuner_required = FALSE;
                }
            }
            else
            {
                status = GiM_ERROR;
                GiM_ERROR_DBG(("SKINLOADER_Init :: girgit_control is NULL"));
            }
        }
        else
        {
            status = GiM_ERROR;
            GiM_ERROR_DBG(("SKINLOADER_Init :: memory allocation failed - skin_loader is NULL"));
        }
    }

    GiM_DBG(("SKINLOADER_Init :: status = %s", GiMLOG_Status(status)));

    GiM_EXIT_DBG(("SKINLOADER_Init()"));

    return status;
}

/******************************************************************************
* Function: SKINLOADER_Load                                                   *
*                                                                             *
* Description: Initiate the load operation on the given loader.               *
*   If the resources for the update are already available, reload is triggered*
*   Else the resource are acuired again and applied.                          *
*                                                                             *
* Returns: GiM_OK   -- Load is Synchronous and Success                        *
*          GiM_ASYNCHRONOUS -- Load is Asynchronous and initiated successfully*
*          GiM_ERROR -- Not able to initiate load                             *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINLOADER_Load(_in_ ULONG loader_handle)
{
    GiM_STATUS      status      = GiM_ERROR;
    GiM_LOADER*     gim_loader = NULL;
    SKIN_LOADER*    skin_loader = NULL;
    ULONG gim_resolution = RESOLUTION_NONE;

    GiM_ENTRY_DBG(("SKINLOADER_Load()"));

    GiM_DBG(("SKINLOADER_Load :: loader_handle = 0x%x", loader_handle));

    status = LOADERFACTORY_GetLoader(loader_handle,&gim_loader);
    if(status == GiM_OK)
    {
        GiM_DBG(("SKINLOADER_Load :: loader_type = %s", GiMLOG_LoaderType(gim_loader->loader_type)));
        if(gim_loader->loader_type != LOADER_SKIN)
        {
            status = GiM_ERROR;
        }
        else
        {
            skin_loader = (SKIN_LOADER*)(gim_loader->loader);

            if(skin_loader != NULL)
            {
                /*Always flush resourcepool before loading Base Theme */
                if(skin_loader->skin_category == SKIN_BASE_THEME)
                {
                    RPAPIFlushResourcePool(skin_loader->resource_pool_handle, GIRGITMANAGER_GetResourceFilter());
                }

                GiM_DBG(("SKINLOADER_Load :: Updating loader_state to E_GiM_LOADER_STATE_READY"));
                status |= LOADERFACTORY_SetLoaderState(gim_loader->loader_handle,LOADER_STATE_READY);
                if(status == GiM_OK)
                {
                    /* Resolutions which are present in resolution_modified, and which are already in acquiredResolutions, just need to be reloaded. */
                    gim_resolution = GIRGITMANAGER_GetCurrentResolution() & skin_loader->skin_control.project_info.resolution_modified;

                    if(((skin_loader->acquiredResolutions & gim_resolution) == gim_resolution) ||(GIRGITMANAGER_GetResourceFilter() != RESOURCE_SCHEMA_FILTER_GIRGIT_ALL))
                    {
                        GiM_DBG(("SKINLOADER_Load :: Resources for current resolution are alrady acquired... Reloading"));
                        status = SKINLOADER_Reload(gim_loader->loader_handle);
                    }
                    else
                    {
                        status = SKINLOADER_FreeLoaderInfo(skin_loader,skin_loader->acquiredResolutions);
                        gim_loader->isPersisted = FALSE;

                        if(status == GiM_OK)
                        {
                            GiM_DBG(("SKINLOADER_Load :: LOADERFACTORY_LoadUpdateFromGirgitLocator : girgit_locator_mode = %s", GiMLOG_LocateMode(skin_loader->skin_control.girgit_locator.mode)));
                            status = URLRETRIEVER_GetURLFromGirgitLocator(&(skin_loader->skin_control.girgit_locator));
                        }
                    }
                }
            }
            else
            {
                status = GiM_ERROR;
                GiM_ERROR_DBG(("SKINLOADER_Init :: skin_loader is NULL"));
            }
        }
    }

    GiM_DBG(("SKINLOADER_Load :: status =%s", GiMLOG_Status(status)));

    GiM_EXIT_DBG(("SKINLOADER_Load()"));

    return status;
}

/******************************************************************************
* Function: SKINLOADER_UnLoad                                                 *
*                                                                             *
* Description:                                                                *
*                                                                             *
* Returns:                                                                    *
*                                                                             *
*                                                                             *
* Parameters:                                                                 *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINLOADER_UnLoad(_in_ ULONG loader_handle)
{
    GiM_STATUS  status  = GiM_ERROR;
    GiM_LOADER* loader = NULL;

    GiM_ENTRY_DBG(("SKINLOADER_UnLoad()"));
    GiM_DBG(("SKINLOADER_UnLoad :: loader_handle = 0x%x", loader_handle));

    status = LOADERFACTORY_GetLoader(loader_handle, &loader);
    if((status == GiM_OK)&&(loader != NULL)&&(loader->loader_type == LOADER_SKIN))
    {
        GIM_FILESYSTEM_CancelFileRequests(loader_handle);

        status = LOADERFACTORY_SetLoaderState(loader_handle, LOADER_STATE_UNLOAD);
        RPAPIFlushResourcePool((((SKIN_LOADER*)loader->loader)->resource_pool_handle), GIRGITMANAGER_GetResourceFilter());
        status |= SKINLOADER_Delete(loader_handle);
    }

    if((status == GiM_OK) || (status == GiM_NOT_SUPPORTED))
    {
        status = LOADERFACTORY_SetLoaderState(loader_handle, LOADER_STATE_SUCCESS);
        status |= LOADERFACTORY_RemoveLoaderFromLoaderList(loader_handle);
    }
    else if(status != GiM_ASYNCHRONOUS)
    {
        GiM_ERROR_DBG(("SKINLOADER_UnLoad : Failed : loader_handle = %ld",loader_handle));
        status = LOADERFACTORY_SetLoaderState(loader_handle, LOADER_STATE_FAIL);
        status |= LOADERFACTORY_RemoveLoaderFromLoaderList(loader_handle);
    }

    GiM_DBG(("SKINLOADER_UnLoad :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("SKINLOADER_UnLoad()"));

    return status;
}


/******************************************************************************
* Function: SKINLOADER_Persist                                                *
*                                                                             *
* Description:                                                                *
*                                                                             *
* Returns:                                                                    *
*                                                                             *
*                                                                             *
* Parameters:                                                                 *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINLOADER_Persist(_in_ ULONG loader_handle, _in_ UBYTE location)
{
    GiM_STATUS  status  = GiM_ERROR;
    GiM_LOADER* loader = NULL;

    GiM_ENTRY_DBG(("SKINLOADER_Persist()"));
    GiM_DBG(("SKINLOADER_Persist :: loader_handle = 0x%x \t location = %d", loader_handle, location));

    status = LOADERFACTORY_GetLoader(loader_handle, &loader);
    if((status == GiM_OK)&&(loader != NULL)&&(loader->loader_type == LOADER_SKIN))
    {
#ifdef FEATURE_GIRGIT_PERSISTENCE
        if(loader->isPersisted == FALSE)
        {
            status = LOADERFACTORY_SetLoaderState(loader_handle, LOADER_STATE_PERSIST);
            GiM_DBG(("SKINLOADER_Persist : LOADERFACTORY_SetLoaderState : status =%d",status));

            status = PERSISTENCECONTROLLER_Persist(loader_handle);
            GiM_DBG(("SKINLOADER_Persist : Skin Persisted status 0x%x,  loader_handle =%ld", status,
                                                                                            loader_handle));
        }
        else
        {
            status = GiM_CATALOG_ALREADY_SAVED;
        }
#else
        status = GiM_NOT_SUPPORTED;
#endif
    }

    GiM_DBG(("SKINLOADER_Persist :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("SKINLOADER_Persist()"));

    return status;
}

/******************************************************************************
* Function: SKINLOADER_Delete                                                 *
*                                                                             *
* Description:                                                                *
*                                                                             *
* Returns:                                                                    *
*                                                                             *
*                                                                             *
* Parameters:                                                                 *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINLOADER_Delete(_in_ ULONG loader_handle)
{
    GiM_STATUS  status  = GiM_ERROR;
    GiM_LOADER* loader = NULL;

    GiM_ENTRY_DBG(("SKINLOADER_Delete()"));
    GiM_DBG(("SKINLOADER_Delete :: loader_handle = 0x%x", loader_handle));

    status = LOADERFACTORY_GetLoader(loader_handle, &loader);
    if((status == GiM_OK)&&(loader != NULL)&&(loader->loader_type == LOADER_SKIN))
    {
#ifdef FEATURE_GIRGIT_PERSISTENCE
        if((loader->isPersisted == TRUE) &&((SKIN_LOADER *)loader->loader)->deleteSkin == TRUE)
        {
            status = LOADERFACTORY_SetLoaderState(loader_handle, LOADER_STATE_DELETE);

            status |= PERSISTENCECONTROLLER_Delete(loader_handle);
        }
#else
        status = GiM_NOT_SUPPORTED;
#endif
    }

    GiM_DBG(("SKINLOADER_Delete :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("SKINLOADER_Delete()"));
    return status;
}

/******************************************************************************
* Function: SKINLOADER_Reload                                                 *
*                                                                             *
* Description: Reloads the update. As resource are already acquired,          *
*   further acquision is nor needed                                           *
*                                                                             *
* Returns: GiM_OK -- Load Success                                             *
*          GiM_ERROR -- Load Failed                                           *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINLOADER_Reload(_in_ ULONG loader_handle)
{
    GiM_STATUS      status      = GiM_ERROR;

    GiM_LOADER*     gim_loader  = NULL;

    SKIN_LOADER*    skin_loader = NULL;

    GiM_ENTRY_DBG(("SKINLOADER_Reload()"));

    GiM_DBG(("SKINLOADER_Reload :: loader_handle = 0x%x",loader_handle));

    status = LOADERFACTORY_GetLoader(loader_handle,&gim_loader);

    if(status == GiM_OK)
    {
        skin_loader = (SKIN_LOADER*)(gim_loader->loader);

        if(skin_loader != NULL)
        {
            GiM_DBG(("SKINLOADER_Reload :: Updating loader_state to E_GiM_LOADER_STATE_LOAD"));

            status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle,LOADER_STATE_LOAD);
            if(status == GiM_OK)
            {
                status = extractResources(skin_loader->resource_pool_handle,skin_loader->skin_config,GIRGITMANAGER_GetCurrentResolution());
            }
        }
        else
        {
            status = GiM_ERROR;
            GiM_ERROR_DBG(("SKINLOADER_Init :: skin_loader is NULL"));
        }
    }

    if(status == GiM_ERROR)
    {
        GiM_DBG(("SKINLOADER_Reload :: Updating loader_state to LOADER_STATE_FAIL"));

        status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle,LOADER_STATE_FAIL);
    }
    else
    {
        GiM_DBG(("SKINLOADER_Reload :: Updating loader_state to LOADER_STATE_SUCCESS"));

        status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle,LOADER_STATE_SUCCESS);
    }

    GiM_DBG(("SKINLOADER_Reload :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("SKINLOADER_Reload()"));

    return status;
}

/******************************************************************************
* Function: SKINLOADER_CallBackHandler                                                *
*                                                                             *
* Description: Handles URL and File notifications for loader.                 *
*                                                                             *
*                                                                             *
* Returns:  GiM_OK -- Notification handled successfully                       *
*           GiM_ERROR -- Not able to handle the notfication                   *
*                                                                             *
* Parameters: _in_ SKIN_LOADER* skin_loader                                   *
*           _out_ GiM_LOADER_PROPERTY* loader_property                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS SKINLOADER_CallBackHandler(_in_ E_GiM_NOTIFICATION reason,_in_ ULONG loader_handle,_in_ ULONG payload)
{
    GiM_STATUS              status          = GiM_ERROR;

    GiM_LOADER              *gim_loader    = NULL;

    SKIN_LOADER              *skin_loader    = NULL;

    GiM_FILE_LIST_ENTRY     *file_entry     = NULL;

    ULONG gim_resolution = RESOLUTION_NONE;

    static GiM_TAG          file_handle     = 0;

    GiM_ENTRY_DBG(("SKINLOADER_Handler()"));

    GiM_DBG(("SKINLOADER_Handler :: reason = %s \t payload = 0x%x",GiMLOG_Notification(reason),payload));

    status = LOADERFACTORY_GetLoader(loader_handle,&gim_loader);

    if(status == GiM_OK)
    {
        switch(reason)
        {
            case NOTIFICATION_URL:
            {
                if(gim_loader->loader_state == LOADER_STATE_READY)
                {
                    status = handleUrlNotification(gim_loader,payload,&file_handle);
                }
                else
                {
                    GiM_DBG(("SKINLOADER_Handler :: loader_state =%d",gim_loader->loader_state));

                    GiM_FATAL_DBG(("SKINLOADER_Handler :: Unexpected_1"));
                }
            }
            break;

            case NOTIFICATION_FILE:
            {
                file_entry = (GiM_FILE_LIST_ENTRY*)payload;

                if (NULL != file_entry)
                {
                    GiM_DBG(("SKINLOADER_Handler :: file_entry->file_handle =0x%x \t file_entry->loader_handle =0x%x \t loader_state =%d",
                                                           file_entry->file_handle,gim_loader->loader_handle,gim_loader->loader_state));

                    if(file_handle == file_entry->file_handle)
                    {
                        status = handleFileNotification(gim_loader,file_entry,&file_handle);
                    }
                    else
                    {
                        GiM_FATAL_DBG(("SKINLOADER_Handler :: File Not requeted by GiM"));
                    }
                }
                else
                {
                    GiM_DBG(("SKINLOADER_Handler :: Payload is NULL"));
                    status = GiM_ERROR;
                }
            }
            break;

            case NOTIFICATION_PERSISTED:
            {
                freeSkinLoaderCompressedFileInfo(((SKIN_LOADER*)gim_loader->loader)->skin_config);
                if (0 != payload)
                {
               
                    gim_loader->isPersisted = TRUE;
                    gim_loader->is_tuner_required = FALSE;
                    skin_loader = (SKIN_LOADER*)gim_loader->loader;
                    skin_loader->persistedResolutions = skin_loader->acquiredResolutions;
                    skin_loader->skin_control.girgit_locator.mode = GIRGIT_LOCATE_MODE_URI_REF;
                    GiM_StrLen((UBYTE*)payload,(USHORT*)&skin_loader->skin_control.girgit_locator.loc.uri.uriLen);
                    GiM_MemCpy(skin_loader->skin_control.girgit_locator.loc.uri.URI,
                                (void*)payload,
                                skin_loader->skin_control.girgit_locator.loc.uri.uriLen);

                    GiM_GetCurrentUTCTimeAsLong(&skin_loader->applied_time);

                    gim_resolution = GIRGITMANAGER_GetCurrentResolution();
                    status = SKINLOADER_FreeLoaderInfo(skin_loader,(skin_loader->acquiredResolutions & ~gim_resolution));

                    GiM_DBG(("SKINLOADER_Handler :: Updating loader_state to LOADER_STATE_SUCCESS"));
                    status |= LOADERFACTORY_SetLoaderState(gim_loader->loader_handle, LOADER_STATE_SUCCESS);
                }
                else
                {
                    gim_loader->isPersisted = FALSE;
                    status = GiM_ERROR;
                }
            }
            break;

            case NOTIFICATION_PERSISTED_DELETED:
            {
                if (GiM_OK == payload)
                {
                    GiM_DBG(("SKINLOADER_Handler :: persisted skin deleted updating loader_state to LOADER_STATE_SUCCESS"));
                    status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle, LOADER_STATE_SUCCESS);
                    LOADERFACTORY_RemoveLoaderFromLoaderList(gim_loader->loader_handle);
                }
                else
                {
                    GiM_ERROR_DBG(("SKINLOADER_Handler :: persisted skin deleted updating loader_state to LOADER_STATE_FAIL"));
                    status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle, LOADER_STATE_FAIL);
                    status |= LOADERFACTORY_RemoveLoaderFromLoaderList(gim_loader->loader_handle);
                }
            }
            break;

            default:
                GiM_ERROR_DBG(("SKINLOADER_Handler :: Invalid reason"));
                break;
        }

        if(status == GiM_ASYNCHRONOUS)
        {
            status = GiM_OK;
        }
        else if(status != GiM_OK)
        {
            GiM_DBG(("SKINLOADER_Handler :: Updating loader_state to E_GiM_LOADER_STATE_FAIL"));
            if(gim_loader->archive_file_handle != GiM_INVALID_HANDLE)
            {
                GIM_FILESYSTEM_CloseFile(gim_loader->archive_file_handle);
                gim_loader->archive_file_handle = GiM_INVALID_HANDLE;
            }
            status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle,LOADER_STATE_FAIL);
        }
    }
    else
    {
        status = GiM_ERROR;

        GiM_DBG(("SKINLOADER_Handler :: Invalid Loader Handle[0x%x]",loader_handle));
    }

    GiM_DBG(("SKINLOADER_Handler :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("SKINLOADER_Handler()"));

    return status;
}


/*****************************************************************************
* Function: SKINLOADER_SetLoaderProperty                                *
*                                                                            *
* Description: Gets the loader property                                                             *
*                                                                            *
* Returns: GiM_OK   -- if successful                    *
*          GiM_ERROR -- if failed                       *
*                                                                            *
* Parameters:    _in_ SKIN_LOADER* skin_loader,             *
*           _in_ E_GiM_LOADER_PROPERTY loader_property             *
*                    _in_ ULONG value                                                        *
*                                                                            *
******************************************************************************/
GiM_STATUS SKINLOADER_SetLoaderProperty(_in_ SKIN_LOADER* skin_loader, _in_ E_GiM_LOADER_PROPERTY loader_property, _in_ ULONG value)
{
    GiM_STATUS  status  = GiM_ERROR;

    GiM_ENTRY_DBG(("SKINLOADER_SetLoaderProperty()"));
    GiM_DBG(("SKINLOADER_SetLoaderProperty :: loader_property = %s \t skin_loader =0x%x", GiMLOG_LoaderProperty(loader_property), skin_loader));

    if(skin_loader != NULL)
    {
        status = GiM_OK;
        switch(loader_property)
        {
            case LOADER_PROPERTY_GIRGIT_ACTION:
                skin_loader->skin_control.girgit_action = (value & 0x000000FF);
                GiM_DBG(("SKINLOADER_SetLoaderProperty :: girgit_action = %s",GiMLOG_GirgitAction(skin_loader->skin_control.girgit_action)));
            break;

            case LOADER_PROPERTY_UPDATE_MODE:
                skin_loader->skin_control.update_mode = (value & 0x000000FF);
                GiM_DBG(("SKINLOADER_SetLoaderProperty :: update_mode = %s",GiMLOG_UpdateMode(skin_loader->skin_control.update_mode)));
            break;

            default:
                GiM_ERROR_DBG(("SKINLOADER_SetLoaderProperty :: Invalid property"));
                status = GiM_ERROR;
            break;
        }
    }

    GiM_DBG(("SKINLOADER_SetLoaderProperty :: status = %s",GiMLOG_Status(status)));
    GiM_EXIT_DBG(("SKINLOADER_SetLoaderProperty()"));

    return status;
}


/*****************************************************************************
* Function: SKINLOADER_GetLoaderProperty                                *
*                                                                            *
* Description: Gets the loader property                                                             *
*                                                                            *
* Returns: GiM_OK   -- if successful                    *
*          GiM_ERROR -- if failed                       *
*                                                                            *
* Parameters:    _in_ SKIN_LOADER* skin_loader,             *
*           _in_ E_GiM_LOADER_PROPERTY loader_property             *
*                    _out_ ULONG* value                                                        *
*                                                                            *
******************************************************************************/
GiM_STATUS SKINLOADER_GetLoaderProperty(_in_ SKIN_LOADER* skin_loader, _in_ E_GiM_LOADER_PROPERTY loader_property, _out_ ULONG* value)
{
    GiM_STATUS  status  = GiM_ERROR;

    GiM_ENTRY_DBG(("SKINLOADER_GetLoaderProperty()"));
    GiM_DBG(("SKINLOADER_GetLoaderProperty :: loader_property =%d \t skin_loader =0x%x",loader_property,skin_loader));

    if(skin_loader != NULL)
    {
        status = GiM_OK;
        switch(loader_property)
        {
            case LOADER_PROPERTY_SKIN_CATEGORY:
                *value = (ULONG)skin_loader->skin_category;
                GiM_DBG(("SKINLOADER_GetLoaderProperty : skin_category = %s", GiMLOG_ProjectType(*value)));
                break;

            case LOADER_PROPERTY_GIRGIT_ACTION:
                *value = (ULONG)skin_loader->skin_control.girgit_action;
                GiM_DBG(("SKINLOADER_GetLoaderProperty : girgit_action = %d", GiMLOG_GirgitAction(*value)));
                break;

            case LOADER_PROPERTY_UPDATE_MODE:
                *value = (ULONG)skin_loader->skin_control.update_mode;
                GiM_DBG(("SKINLOADER_GetLoaderProperty : update_mode = %d", GiMLOG_UpdateMode(*value)));
                break;

            case LOADER_PROPERTY_SKIN_ID:
                *value = (ULONG)skin_loader->skin_control.project_info.skin_id;
                GiM_DBG(("SKINLOADER_GetLoaderProperty : skin_id = %d", *value));
                break;

            case LOADER_PROPERTY_RESOLUTIONS_MODIFIED:
                *value = (ULONG)skin_loader->skin_control.project_info.resolution_modified;
                GiM_DBG(("SKINLOADER_GetLoaderProperty : resolution_modified = 0x%x", *value));
                break;

            case LOADER_PROPERTY_RESOLUTIONS_ACQUIRED:
                *value = (ULONG)skin_loader->acquiredResolutions;
                GiM_DBG(("SKINLOADER_GetLoaderProperty : acquiredResolutions = 0x%x", *value));
                break;

            case LOADER_PROPERTY_RESOLUTIONS_PERSISTED:
                *value = (ULONG)skin_loader->persistedResolutions;
                GiM_DBG(("SKINLOADER_GetLoaderProperty : persistedResolutions = 0x%x", *value));
                break;

            case LOADER_PROPERTY_TUNER_REQUIRED:
                *value = (ULONG)skin_loader->isTunerRequired;
                GiM_DBG(("SKINLOADER_GetLoaderProperty : persistedResolutions = 0x%x", *value));
                break;

            default:
                GiM_ERROR_DBG(("SKINLOADER_GetLoaderProperty : Invalid property"));
                status = GiM_ERROR;
                break;
        }
    }

    GiM_DBG(("SKINLOADER_GetLoaderProperty : status = %s",GiMLOG_Status(status)));
    GiM_EXIT_DBG(("SKINLOADER_GetLoaderProperty()"));

    return status;
}

GiM_STATUS SKINLOADER_FreeLoaderInfo(SKIN_LOADER* skin_loader,E_GiM_RESOLUTION resolution)
{
    GiM_STATUS  status  = GiM_OK;

    UBYTE platform_iterator = 0;

    UBYTE resolution_iterator = 0;

    UBYTE file_iterator = 0;

    GiM_ENTRY_DBG(("SKINLOADER_FreeLoaderInfo()"));

    GiM_DBG(("SKINLOADER_FreeLoaderInfo :: skin_loader = 0x%x", skin_loader));

    if((skin_loader != NULL) && (skin_loader->skin_config != NULL))
    {
        freeSkinLoaderCompressedFileInfo(skin_loader->skin_config);
        GiM_Free((void**)&(skin_loader->skin_config->config_bin.skin_cfg_binary_data));
        if(skin_loader->skin_config->girgit_platform_info != NULL)
        {
            for(platform_iterator = 0; platform_iterator < (skin_loader->skin_config->num_of_platforms); platform_iterator++)
            {
                if(skin_loader->skin_config->girgit_platform_info[platform_iterator].girgit_file_list_info != NULL)
                {
                    for(resolution_iterator = 0; resolution_iterator < (skin_loader->skin_config->girgit_platform_info[platform_iterator].num_of_resolutions); resolution_iterator++)
                    {
                        if((skin_loader->skin_config->girgit_platform_info[platform_iterator].girgit_file_list_info[resolution_iterator].resolution & resolution) &&
                            (skin_loader->skin_config->girgit_platform_info[platform_iterator].girgit_file_list_info[resolution_iterator].resolution_desc.girgit_file_list != NULL))
                        {
                            for(file_iterator = 0; file_iterator < (skin_loader->skin_config->girgit_platform_info[platform_iterator].girgit_file_list_info[resolution_iterator].resolution_desc.num_of_files); file_iterator++)
                            {
                                if(skin_loader->skin_config->girgit_platform_info[platform_iterator].girgit_file_list_info[resolution_iterator].resolution_desc.girgit_file_list[file_iterator].resource_pack_handle != INVALID_RESOURCE_PACK_HANDLE)
                                {
                                    status |= RPAPIDestroyResourcePack(skin_loader->resource_pool_handle, skin_loader->skin_config->girgit_platform_info[platform_iterator].girgit_file_list_info[resolution_iterator].resolution_desc.girgit_file_list[file_iterator].resource_pack_handle);
                                }
                            }
                            GiM_Free((void**)&(skin_loader->skin_config->girgit_platform_info[platform_iterator].girgit_file_list_info[resolution_iterator].resolution_desc.girgit_file_list));
                            skin_loader->acquiredResolutions &= ~skin_loader->skin_config->girgit_platform_info[platform_iterator].girgit_file_list_info[resolution_iterator].resolution;
                        }
                    }
                    if(skin_loader->acquiredResolutions == RESOLUTION_NONE)
                    {
                        GiM_Free((void**)&(skin_loader->skin_config->girgit_platform_info[platform_iterator].girgit_file_list_info));
                    }
                }
            }

            if(skin_loader->acquiredResolutions == RESOLUTION_NONE)
            {
                GiM_Free((void**)&(skin_loader->skin_config->girgit_platform_info));
            }
        }

        if(skin_loader->skin_config->girgit_platform_info == NULL)
        {
            GiM_Free((void**)&(skin_loader->skin_config));
        }
    }

    GiM_DBG(("SKINLOADER_FreeLoaderInfo :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("SKINLOADER_FreeLoaderInfo()"));

    return status;
}

USHORT SKINLOADER_GetResourcePackListForFileType(UBYTE file_type,_in_ SKIN_CONFIG* skin_config,ULONG gim_resolution,ULONG *resource_pack_list)
{
    USHORT num_of_files = 0;
    UBYTE platform_index = 0;
    UBYTE resolution_index = 0;
    UBYTE resource_pack_index = 0;

    if(resource_pack_list != NULL)
    {
        for(platform_index = 0; platform_index < skin_config->num_of_platforms; platform_index++)
        {
            if((skin_config->girgit_platform_info != NULL) &&
               ((skin_config->girgit_platform_info[platform_index].platform_id == EPG_ASSET_PLATFORM_COMMON) || (skin_config->girgit_platform_info[platform_index].platform_id) == GiM_GetEPGAssetPlatformId()))
            {
                for(resolution_index = 0; resolution_index < skin_config->girgit_platform_info[platform_index].num_of_resolutions; resolution_index++)
                {
                    if((skin_config->girgit_platform_info[platform_index].girgit_file_list_info != NULL) &&
                        ((skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution) & gim_resolution) ==(skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution))
                    {
                        for(resource_pack_index = 0; resource_pack_index < skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution_desc.num_of_files;resource_pack_index++)
                        {
                            if((skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution_desc.girgit_file_list != NULL) &&
                                (skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution_desc.girgit_file_list[resource_pack_index].file_type == file_type))
                            {
                                resource_pack_list[num_of_files++] = skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution_desc.girgit_file_list[resource_pack_index].resource_pack_handle;
                            }
                        }
                    }
                }
           }
        }
    }
    return num_of_files;
}

/*****************************************************************************
                                Static Functions
******************************************************************************/
static GiM_STATUS
    handleUrlNotification(_in_ _out_ GiM_LOADER* gim_loader,_in_ ULONG payload,_out_ GiM_TAG* file_handle)
{
    GiM_STATUS  status      = GiM_ERROR;

    GIRGIT_URI* girgitURI   = (GIRGIT_URI*)payload;

    UBYTE       file_url[GiM_MAX_FILE_NAME_LENGTH]  = {0};

    GiM_DBG(("handleUrlNotification :: gim_loader = 0x%x \t payload = 0x%x \t file_handle = 0x%x", gim_loader, payload, file_handle));

    if((girgitURI != NULL) && (girgitURI->uriLen > 0))
    {
        GiM_MemCpy(&file_url,girgitURI->URI,girgitURI->uriLen);

        GiM_DBG(("SKINLOADER_Handler :: file_url = %s",file_url));

        status = GiMUtil_GetFilePath(file_url,f_file_path);

        status |= GIM_FILESYSTEM_GetDataSource(file_url,&f_current_file_source);

#ifdef DP_BACKWARD_COMPATIBILITY
        if((strcmp((const char*)"cfg.bin",(const char*)(file_url + strlen((const char*)f_file_path))) == 0)||
            (strcmp((const char*)"thcfg.bin",(const char*)(file_url + strlen((const char*)f_file_path))) == 0))
        {
            GiM_StrCpy((UBYTE*)(file_url + strlen((const char*)f_file_path)),(const UBYTE*)"skin_cfg.bin");
        }
#endif

        if(status == GiM_OK)
        {
            /* Place request for opening update configuration file */
            GiM_DBG(("SKINLOADER_Handler :: Updating loader_state to E_GiM_LOADER_STATE_LOAD"));

            status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle,LOADER_STATE_LOAD);

            GiM_DBG(("SKINLOADER_Handler :: GIM_FILESYSTEM_OpenFile : file_url =%s \t loader_handle =0x%x \t gimHandler =0x%x",
                                                                                file_url,gim_loader->loader_handle,gim_loader->gimHandler));

            status = GIM_FILESYSTEM_OpenFile(file_url,(UBYTE*) "r", 0, gim_loader->loader_handle, gim_loader->gimHandler, file_handle);

            GiM_DBG(("SKINLOADER_Handler :: GIM_FILESYSTEM_OpenFile : status = %s \t file_handle = 0x%x", GiMLOG_Status(status), *file_handle));
        }
    }

    GiM_DBG(("handleUrlNotification :: status = %s", GiMLOG_Status(status)));

    return status;
}

static GiM_STATUS
    handleFileNotification(_in_ _out_ GiM_LOADER* gim_loader,_in_ GiM_FILE_LIST_ENTRY* file_entry,_out_ GiM_TAG* file_handle)
{
    GiM_STATUS  status          = GiM_ERROR;

    ULONG       file_size       = 0;

    UBYTE       *file_data      = NULL;

    ULONG       size_of_header  = 0;

    GIRGIT_HEADER   girgit_control_header   = {0};

    BOOLEAN   is_fdr_file = FALSE;
    BOOLEAN   is_compressed_file = FALSE;
    
    GiM_DBG(("handleFileNotification :: gim_loader = 0x%x \t file_entry = 0x%x \t file_handle = %d", gim_loader, file_entry, *file_handle));

    if((file_entry->file_size != 0) && (file_entry->file_data != NULL))
    {
        if((f_current_file_source == DATA_SOURCE_IP) && (TRUE == GIM_FILESYSTEM_isArchive(*file_handle)))
        {
            GiM_DBG(("handleFileNotification:: GIM_FILESYSTEM_isArchive [TRUE]"));
            file_entry->is_archive = TRUE;
            gim_loader->archive_file_handle = *file_handle;
            status = processArchiveFile(gim_loader, file_handle);
        }
        else
        {
            SKIN_LOADER* skin_loader = (SKIN_LOADER*)(gim_loader->loader);
            if(GiMUtil_IsFdrFile(file_entry->file_url + strlen((const char*)f_file_path))) 
            {
                is_fdr_file = TRUE;
            }
            
            if((skin_loader->skin_config != NULL) &&
                (skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution_desc.girgit_file_list[f_current_file_index-1].uncompressed_size > 0))
            {
                is_compressed_file = TRUE;
            }
            
            if(is_compressed_file || is_fdr_file)
            {
                skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution_desc.girgit_file_list[f_current_file_index-1].compressed_size = file_entry->file_size;
                if(f_current_file_source == DATA_SOURCE_FLASH) {
                    status = GiM_ERROR;                 
                }
                else if(f_current_file_source == DATA_SOURCE_FFS || f_current_file_source == DATA_SOURCE_HDD || f_current_file_source == DATA_SOURCE_MHC)
                {
                    skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution_desc.girgit_file_list[f_current_file_index-1].compressed_data = file_entry->file_data;                
                    status = GiM_OK;                    
                }
                else
                {
                    status = GiM_Malloc(file_entry->file_size,(void**)&skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution_desc.girgit_file_list[f_current_file_index-1].compressed_data);
                    if(status == GiM_OK)
                    {
                        status = GiM_MemCpy(skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution_desc.girgit_file_list[f_current_file_index-1].compressed_data,file_entry->file_data,file_entry->file_size);
                    }
                }
            }
            GiM_DBG(("handleFileNotification :: file_name = %s", file_entry->file_url));

            if(is_compressed_file) 
            {
                file_size = skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution_desc.girgit_file_list[f_current_file_index-1].uncompressed_size;

                GiM_DBG(("handleFileNotification :: It's a compressed file. Compressed File Size:%d, Uncompressed File Size specified:%d", file_entry->file_size, file_size));
                
                status = GiM_Malloc(file_size,(void**)&file_data);
                if(status == GiM_OK) 
                {
                    status = GiM_UnCompressData(file_data,&file_size,file_entry->file_data, file_size);
                    GiM_DBG(("handleFileNotification :: GiM_UnCompressData() status:%d", status));
                    if(is_fdr_file) 
                    {
                        GiM_Free((void**)&file_data);
                    }
                }
            }
            else
            {
                 if(!is_fdr_file) 
                 {
                    file_size = file_entry->file_size;
                    if(f_current_file_source == DATA_SOURCE_FLASH || f_current_file_source == DATA_SOURCE_FFS  
                       || f_current_file_source == DATA_SOURCE_HDD || f_current_file_source == DATA_SOURCE_MHC) {
                        file_data = file_entry->file_data;
                        status = GiM_OK;
                    }else{
                        status = GiM_Malloc(file_size,(void**)&file_data);
                        if(status == GiM_OK)
                        {
                            status = GiM_MemCpy((void *)file_data, (const void *)file_entry->file_data, file_size);
                        }
                    }
                 }
            }

            if(status == GiM_OK) 
            {               
#ifdef DP_BACKWARD_COMPATIBILITY
            if(isURLBin(file_entry->file_url + strlen((const char*)f_file_path)))
            {
                GiM_DBG(("handleFileNotification:: OLD URL [TRUE]"));
                    file_data[0] = GIRGIT_RESOURCE_CONTENT_URL;
            }
#endif

            /* Header is not applicable for CUSTOM files. Parse Header only for Resource (non-CUSTOM) files. */     
            if(is_fdr_file){
                girgit_control_header.type = GIRGIT_RESOURCE_CONTENT_CUSTOM;
                girgit_control_header.syntax_version = 0;           
                girgit_control_header.file_version = 0;
                status = GiM_OK;
            }
            else
            {
                status = GIRGITPARSER_ParseHeaderContent(file_data,file_size,&girgit_control_header,&size_of_header);
            }

            GiM_DBG(("handleFileNotification :: Type = %s", GiMLOG_GirgitContent(girgit_control_header.type)));

            if(status == GiM_OK)
            {
                switch(girgit_control_header.type)
                {
                    case GIRGIT_CONTENT_UPDATE_CTRL:
                    case GIRGIT_CONTENT_THEME_CATALOG:
                    case GIRGIT_CONTENT_LANGUAGEPACK_CATALOG:
                        status = GiM_ERROR;
                        break;

                    case GIRGIT_CONTENT_DU_CFG:
                    case GIRGIT_CONTENT_THEME_CFG:

                        f_current_platform_index = 0;
                        f_current_resolution_index = 0;
                        f_current_file_index = 0;

                        if((f_current_file_source == DATA_SOURCE_FLASH) || (f_current_file_source == DATA_SOURCE_FFS))
                        {
                            f_resolutions_to_acquire = GIRGITMANAGER_GetCurrentResolution();
                        }
                        else
                        {
                            //Load All Resolutions for EPG UPDATE and Language Pack
                            if(((SKIN_LOADER*)(gim_loader->loader))->skin_category == SKIN_LANGUAGE_PACK ||((SKIN_LOADER*)(gim_loader->loader))->skin_category == SKIN_BASE_EPG_UPDATE)
                            {
                                f_resolutions_to_acquire = GIRGITMANAGER_GetSupportedResolutions();
                            }
                            else
                            {
                                f_resolutions_to_acquire = GiM_GetResolutionsToAcquire();
                                if (f_resolutions_to_acquire == RESOLUTION_NONE)
                                {
                                    f_resolutions_to_acquire = GIRGITMANAGER_GetCurrentResolution();
                                }
                                else
                                {
                                    f_resolutions_to_acquire |= RESOLUTION_COMMON;
                                    f_resolutions_to_acquire &= GIRGITMANAGER_GetSupportedResolutions();
                                }
                            }
                        }
                        f_resolutions_to_acquire &= ((SKIN_LOADER*)(gim_loader->loader))->skin_control.project_info.resolution_modified;

                        if(status == GiM_OK)
                        {
                            status = processGirgitConfigFile(gim_loader,file_data,file_size,file_handle);
                        }

                        break;

                    case GIRGIT_RESOURCE_CONTENT_URL:
                    case GIRGIT_RESOURCE_CONTENT_FONT:
                    case GIRGIT_RESOURCE_CONTENT_COLOR:
                    case GIRGIT_RESOURCE_CONTENT_STRING:
                    case GIRGIT_RESOURCE_CONTENT_IMAGE:
                    case GIRGIT_RESOURCE_CONTENT_SCREEN:
                    case GIRGIT_RESOURCE_CONTENT_ANIMATIONMAP:
                    case GIRGIT_RESOURCE_CONTENT_ANIMATIONSCHEME:
                    case GIRGIT_RESOURCE_CONTENT_STYLE:
                    case GIRGIT_RESOURCE_CONTENT_GROUP:
                    case GIRGIT_RESOURCE_CONTENT_CONTEXT:
                    case GIRGIT_RESOURCE_CONTENT_FONT_DATA:
                    case GIRGIT_RESOURCE_CONTENT_CUSTOM:
                            status = processGirgitResourceFile(gim_loader,file_data,file_size,file_handle,girgit_control_header.type);

                        break;

                    default:
                        {
                                status = GiM_ERROR;
                                GiM_Free((void**)&file_data);
                            GiM_ERROR_DBG(("handleFileNotification : Invalid file Type"));
                        }
                        break;
                    }
                }
                else
                {
                    GiM_Free((void**)&file_data);
                    GiM_ERROR_DBG(("handleFileNotification : Parsing the Resource Header Failed"));
                }
            }
            else
            {
               GiM_Free((void**)&file_data);
               GiM_ERROR_DBG(("handleFileNotification : Uncompressing File failed..."));
            }
        }
    }
    else
    {
        GiM_ERROR_DBG(("handleFileNotification : File Not acquired"));
    }

    GiM_DBG(("handleFileNotification :: status = %s", GiMLOG_Status(status)));

    return status;
}

static GiM_STATUS processGirgitConfigFile(GiM_LOADER* gim_loader,
                                          UBYTE* file_data,
                                          ULONG file_size,
                                          GiM_TAG* file_handle)
{
    GiM_STATUS      status          = GiM_ERROR;

    GIRGIT_CONFIG   girgit_config   = {0};

    SKIN_LOADER*    skin_loader     = NULL;

    UBYTE           file_name[GiM_MAX_FILE_NAME_LENGTH]  = {0};

    UBYTE           platform_iterator = 0;

    UBYTE           resolution_iterator = 0;

    GiM_DBG(("processGirgitConfigFile :: gim_loader = 0x%x \t file_data = 0x%x \t file_size = %d \t file_handle = 0x%x",
        gim_loader, file_data, file_size, file_handle));

    if ( NULL == (skin_loader = (SKIN_LOADER*)(gim_loader->loader)))
    {
        status = GiM_ERROR;
        GiM_ERROR_DBG(("processGirgitConfigFile :: skin_loader is NULL"));
    }
    else if (GiM_OK != GiM_Malloc(sizeof(SKIN_CONFIG),(void**)&(skin_loader->skin_config)))
    {
        status = GiM_ERROR;
        GiM_FATAL_DBG(("processGirgitConfigFile :: GiM_Malloc Failed [%s]", GiMLOG_Status(status)));
    }
    else if ((GiM_OK == GIRGITPARSER_ParseConfigContent(file_data,file_size, &girgit_config))&&
            (girgit_config.type == GIRGIT_CONFIG_SKIN) &&
            (isValidSkinConfig(&(girgit_config.config.skin_config))))
    {
        status = GiM_MemCpy((void*)skin_loader->skin_config,
                    (const void*)(&girgit_config.config.skin_config),
                    sizeof(SKIN_CONFIG));
    }

    if((status == GiM_OK) && (skin_loader != NULL))
    {
        /* Place request for opening first resource file */
        SKINLOADER_getResourceFileToLoad(skin_loader->skin_config,file_name,f_resolutions_to_acquire,&f_current_platform_index,&f_current_resolution_index,&f_current_file_index,f_file_path);

        GiM_DBG(("processGirgitConfigFile :: Resource file_name to Load = %s",file_name));

        if(file_name[0] == '\0')
        {
            status = GiM_ERROR;

            GiM_ERROR_DBG(("processGirgitConfigFile :: First fileName is NULL"));
        }
        else if (GiM_OK >= (status = GIM_FILESYSTEM_OpenFile(file_name, (UBYTE*) "r",0,
                                     gim_loader->loader_handle, gim_loader->gimHandler,
                                     file_handle)))
        {
            status = GiM_ERROR;
            GiM_ERROR_DBG(("processGirgitConfigFile :: GIM_FILESYSTEM_OpenFile failed"));
        }
        else
        {
            GiM_DBG(("processGirgitConfigFile :: GIM_FILESYSTEM_OpenFile - file_name =%s \t loader_handle =0x%x \t gimHandler =0x%x \t file_handle = 0x%x",
                                          file_name,gim_loader->loader_handle,gim_loader->gimHandler, *file_handle));

        }
    }
    else
    {
        if(girgit_config.config.skin_config.girgit_platform_info != NULL)
        {
            for(platform_iterator = 0; platform_iterator < girgit_config.config.skin_config.num_of_platforms; platform_iterator++)
            {
                if(girgit_config.config.skin_config.girgit_platform_info[platform_iterator].girgit_file_list_info != NULL)
                {
                    for(resolution_iterator = 0; resolution_iterator < (girgit_config.config.skin_config.girgit_platform_info[platform_iterator].num_of_resolutions); resolution_iterator++)
                    {
                        GiM_Free((void**)&(girgit_config.config.skin_config.girgit_platform_info[platform_iterator].girgit_file_list_info[resolution_iterator].resolution_desc.girgit_file_list));
                    }
                }
                GiM_Free((void **)&girgit_config.config.skin_config.girgit_platform_info[platform_iterator].girgit_file_list_info);
            }
            GiM_Free((void **)&girgit_config.config.skin_config.girgit_platform_info);
        }
     GiM_Free((void**)&file_data);
    }
    GiM_DBG(("processGirgitConfigFile :: status = %s", GiMLOG_Status(status)));

    return status;
}

static GiM_STATUS
processGirgitResourceFile(GiM_LOADER* gim_loader,UBYTE* file_data,ULONG file_size,GiM_TAG* file_handle,UBYTE file_type)
    {
        GiM_STATUS      status      = GiM_ERROR;
        SKIN_LOADER*    skin_loader = NULL;
        UBYTE           file_name[GiM_MAX_FILE_NAME_LENGTH]  = {0};
        ULONG gim_resolution = RESOLUTION_NONE;
        RESOURCE_SCHEMA_ID resourcepool_schema_id = RESOURCE_SCHEMA_INVALID;
        GiM_NVRAM_THEME_INFO nv_theme_info   = {0};

        GiM_DBG(("processGirgitResourceFile :: gim_loader = 0x%x \t file_data = 0x%x \t file_size = %d \t file_handle = 0x%x \t file_type = %d",
            gim_loader, file_data, file_size, file_handle, file_type));

        skin_loader = (SKIN_LOADER*)(gim_loader->loader);

        if(skin_loader != NULL)
        {
            /* Update Loader Config Info */
            skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution_desc.girgit_file_list[f_current_file_index-1].file_type = file_type;
            resourcepool_schema_id = getResourcePoolSchemaForFileType(file_type);
            if(resourcepool_schema_id != RESOURCE_SCHEMA_INVALID)
            {
                status = GiM_OK;
                /* Resource Pack is created only for binary files. It is not required for Fdr, as it would unnecessarily consume memory */
                if(resourcepool_schema_id != RESOURCE_SCHEMA_CUSTOM)
                {
                   status = RPAPICreateResourcePack(skin_loader->resource_pool_handle,resourcepool_schema_id, file_data, file_size,getResourcePackSource(f_current_file_source),
                                        &(skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution_desc.girgit_file_list[f_current_file_index-1].resource_pack_handle));
                }
                if(status == GiM_OK)
                {
                    skin_loader->acquiredResolutions = (skin_loader->acquiredResolutions | skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution);

                    /* Place request for opening next resource file */
                    SKINLOADER_getResourceFileToLoad(skin_loader->skin_config,file_name,f_resolutions_to_acquire,&f_current_platform_index,&f_current_resolution_index,&f_current_file_index,f_file_path);

                    GiM_DBG(("processGirgitResourceFile :: Resource file_name to Load = %s",file_name));

                    if(file_name[0] != '\0')
                    {
                        GiM_DBG(("processGirgitResourceFile :: GIM_FILESYSTEM_OpenFile : file_name =%s \t loader_handle =0x%x \t gimHandler =0x%x",
                                                                                            file_name,gim_loader->loader_handle,gim_loader->gimHandler));

                        status = GIM_FILESYSTEM_OpenFile(file_name, (UBYTE*) "r", 0,gim_loader->loader_handle, gim_loader->gimHandler, file_handle);

                        GiM_DBG(("processGirgitResourceFile :: GIM_FILESYSTEM_OpenFile : status = %s \t file_handle =0x%x", GiMLOG_Status(status), file_handle));
                    }
                    else
                    {
                        GiM_DBG(("processGirgitResourceFile :: All the files are Loaded for this Update"));
                        if(gim_loader->archive_file_handle != GiM_INVALID_HANDLE)
                        {
                            GIM_FILESYSTEM_CloseFile(gim_loader->archive_file_handle);
                            gim_loader->archive_file_handle = GiM_INVALID_HANDLE;
                        }
                        gim_resolution = GIRGITMANAGER_GetCurrentResolution();

                        status = extractResources(skin_loader->resource_pool_handle,skin_loader->skin_config,gim_resolution);
                        if(status == GiM_OK)
                        {
                            status = SKINLOADER_Persist(gim_loader->loader_handle,0);
                            if (GiM_CATALOG_ALREADY_SAVED == status)
                            {
                                gim_loader->isPersisted = TRUE;
                                gim_loader->is_tuner_required = FALSE;

                                GiM_Free((void**)&(skin_loader->skin_config->config_bin.skin_cfg_binary_data));
                                freeSkinLoaderCompressedFileInfo(skin_loader->skin_config);
                                f_current_file_source = DATA_SOURCE_LAST;                               
                                GiM_DBG(("processGirgitResourceFile :: persist already done,Updating loader_state to LOADER_STATE_SUCCESS"));
                                status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle, LOADER_STATE_SUCCESS);
                            }
                            else if(GiM_NOT_SUPPORTED == status)
                            {
                                if(f_current_file_source == DATA_SOURCE_FLASH)
                                {
                                    gim_loader->isPersisted = TRUE;
                                    skin_loader->persistedResolutions = skin_loader->skin_control.project_info.resolution_modified;

                                    if(skin_loader->skin_category == SKIN_DERIVED_THEME)
                                    {
                                        nv_theme_info.theme_id = skin_loader->skin_control.project_info.skin_id;
                                        status = GiM_NvramPutThemeInfo((void *)&nv_theme_info);
                                    }
                                }

                                GiM_Free((void**)&(skin_loader->skin_config->config_bin.skin_cfg_binary_data));
                                freeSkinLoaderCompressedFileInfo(skin_loader->skin_config);

                                GiM_GetCurrentUTCTimeAsLong(&skin_loader->applied_time);
                                status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle, LOADER_STATE_SUCCESS);
                            }
                            else if (GiM_ASYNCHRONOUS == status)
                            {
                                /* wait for the call back */
                                status = GiM_OK;
                            }
                            else
                            {
                                freeSkinLoaderCompressedFileInfo(skin_loader->skin_config);
                                f_current_file_source = DATA_SOURCE_LAST;
                                status = GiM_ERROR;
                            }
                            GiM_DBG(("processGirgitResourceFile :: LOADERFACTORY_SetLoaderState : loader_state = %s", GiMLOG_LoaderState(gim_loader->loader_state)));
                        }
                        else
                        {
                            GiM_ERROR_DBG(("processGirgitResourceFile :: Resource Parsing Failed for file type:%d", file_type));
                        }
                    }
                }
            }
            else
            {
                GiM_ERROR_DBG(("processGirgitResourceFile :: No resource pool schema found for file type : %d",file_type));
            }
        }
        else
        {
            status = GiM_ERROR;
            GiM_ERROR_DBG(("processGirgitResourceFile :: skin_loader is NULL"));
        }

      GiM_DBG(("processGirgitResourceFile :: status = %s", GiMLOG_Status(status)));
      return status;
}

static GiM_STATUS extractResources(_in_ ULONG resourcepool_handle,_in_ SKIN_CONFIG* skin_config,ULONG gim_resolution)
{
    GiM_STATUS status = GiM_ERROR;
    UBYTE file_type = GIRGIT_RESOURCE_CONTENT_URL;
    ULONG *resource_pack_handle_list;
    USHORT num_of_resource_packs = 0;
    UBYTE resolutionIndex = 0;
    UBYTE platformIndex = 0;

    RESOURCE_SCHEMA_ID resourcepool_schema_id = RESOURCE_SCHEMA_INVALID;

    if((skin_config != NULL) && (gim_resolution != RESOLUTION_NONE))
    {
        for(platformIndex = 0; platformIndex < skin_config->num_of_platforms; platformIndex++)
        {
            if((skin_config->girgit_platform_info->platform_id == EPG_ASSET_PLATFORM_COMMON) || (skin_config->girgit_platform_info->platform_id == GiM_GetEPGAssetPlatformId()))
            {
                for(resolutionIndex = 0; resolutionIndex < skin_config->girgit_platform_info[platformIndex].num_of_resolutions; resolutionIndex++)
                {
                    if(((skin_config->girgit_platform_info[platformIndex].girgit_file_list_info[resolutionIndex].resolution) & gim_resolution) ==
                                     (skin_config->girgit_platform_info[platformIndex].girgit_file_list_info[resolutionIndex].resolution))
                    {
                        num_of_resource_packs +=skin_config->girgit_platform_info[platformIndex].girgit_file_list_info[resolutionIndex].resolution_desc.num_of_files;
                    }
                }
            }
        }

        if(num_of_resource_packs > 0)
        {
            GiM_DBG(("extractResources Total Num of Files to Parse [%d]",num_of_resource_packs));
            status = GiM_Malloc(sizeof(ULONG)* num_of_resource_packs,(void **)&resource_pack_handle_list);

            if(status == GiM_OK)
            {
            	/* Only binary assets need to be parsed. Custom files (Fdr file) should not be parsed. */
                for(; (status == GiM_OK) && (file_type < GIRGIT_RESOURCE_CONTENT_CUSTOM); file_type++)
                {
                    resourcepool_schema_id = getResourcePoolSchemaForFileType(file_type);

                    if(resourcepool_schema_id != RESOURCE_SCHEMA_INVALID)
                    {
                        if(GIRGITMANAGER_GetResourceFilter() & RPAPIGetFilterTypeForSchema(resourcepool_schema_id))
                        {
                            num_of_resource_packs = SKINLOADER_GetResourcePackListForFileType(file_type,skin_config,gim_resolution,resource_pack_handle_list);
                            if(num_of_resource_packs > 0)
                            {
                                status = RPAPIAddResourcePackList(resourcepool_handle,resourcepool_schema_id,resource_pack_handle_list,num_of_resource_packs);
                            }
                            GiM_DBG(("extractResources file_type[%d] num_of_resource_packs [%d] parse status [%d]",file_type,num_of_resource_packs,status));
                        }
                    }
                    else
                    {
                        GiM_ERROR_DBG(("extractResources :: No resource pool schema found for file type : %d",file_type));
                    }
                }
                GiM_Free((void **)&resource_pack_handle_list);
            }
            else
            {
                GiM_FATAL_DBG(("extractResources :: GiM_Malloc Failed [%s]", GiMLOG_Status(status)));
            }
        }
        else
        {
            GiM_DBG(("extractResources Total Num of Files to Parse [%d]",num_of_resource_packs));
            status = GiM_OK;
        }
    }

    return status;
}

static GiM_STATUS processArchiveFile(GiM_LOADER *gim_loader, GiM_TAG* file_handle)
{
    GiM_STATUS status = GiM_ERROR;
    ULONG   num_of_files = 0;
    ULONG   file_index = 0;
    UBYTE  *file_in_archive[255] = {NULL};
    UBYTE   *file_name = NULL;

    GiM_DBG(("processGirgitResourceFile :: processArchiveFile() - START"));

    if(GiM_OK == GIM_FILESYSTEM_getArchiveFileRoot(*file_handle, f_file_path))
    {
        if(GiM_OK == (status = GIM_FILESYSTEM_getNumberOfFilesInArchive(*file_handle, &num_of_files)))
        {
            for(file_index = 0; file_index < num_of_files; file_index++)
            {
                status |= GiM_Malloc(GiM_MAX_FILE_NAME_LENGTH,(void **)&file_in_archive[file_index]);
            }
            if(status == GiM_OK)
            {
                if(GiM_OK == (status = GIM_FILESYSTEM_getArchiveFileMembers(*file_handle,num_of_files,file_in_archive)))
                {
                    for(file_index = 0 ;file_index < num_of_files;file_index++)
                    {
                        if(GiM_OK == (status = GiM_StrStr(file_in_archive[file_index],(UBYTE*)"cfg.bin",&file_name)))
                        {
                            GiM_DBG(("processGirgitResourceFile :: processArchiveFile() - file to open = [%s]", file_in_archive[file_index]));
                            status = GIM_FILESYSTEM_OpenFile(file_in_archive[file_index],(UBYTE*) "r", 0,
                                            gim_loader->loader_handle,gim_loader->gimHandler, file_handle);
                            break;
                        }
                    }
                }

                for(file_index = 0; file_index < num_of_files; file_index++)
                {
                    GiM_Free((void **)&file_in_archive[file_index]);
                }
            }
        }
    }

    GiM_DBG(("processGirgitResourceFile :: processArchiveFile() - status = [%s]", GiMLOG_Status(status)));
    return status;
}

static RESOURCE_SCHEMA_ID getResourcePoolSchemaForFileType(_in_ E_GiM_GIRGIT_CONTENT file_type)
{
    RESOURCE_SCHEMA_ID resourcepool_schema_id = RESOURCE_SCHEMA_INVALID;

    switch(file_type)
    {
        case GIRGIT_RESOURCE_CONTENT_URL:
            resourcepool_schema_id = RESOURCE_SCHEMA_GIRGIT_URL;
            break;

        case GIRGIT_RESOURCE_CONTENT_FONT:
            resourcepool_schema_id = RESOURCE_SCHEMA_GIRGIT_FONT;
            break;

        case GIRGIT_RESOURCE_CONTENT_COLOR:
            resourcepool_schema_id = RESOURCE_SCHEMA_GIRGIT_COLOR;
            break;

        case GIRGIT_RESOURCE_CONTENT_STRING:
            resourcepool_schema_id = RESOURCE_SCHEMA_GIRGIT_STRING;
            break;

        case GIRGIT_RESOURCE_CONTENT_IMAGE:
            resourcepool_schema_id = RESOURCE_SCHEMA_GIRGIT_IMAGE;
            break;

        case GIRGIT_RESOURCE_CONTENT_SCREEN:
            resourcepool_schema_id = RESOURCE_SCHEMA_GIRGIT_SCREEN;
            break;

        case GIRGIT_RESOURCE_CONTENT_ANIMATIONSCHEME:
            resourcepool_schema_id = RESOURCE_SCHEMA_GIRGIT_ANIMATIONSCHEME;
            break;

        case GIRGIT_RESOURCE_CONTENT_ANIMATIONMAP:
            resourcepool_schema_id = RESOURCE_SCHEMA_GIRGIT_ANIMATIONMAP;
            break;

        case GIRGIT_RESOURCE_CONTENT_STYLE:
            resourcepool_schema_id = RESOURCE_SCHEMA_GIRGIT_STYLE;
            break;

        case GIRGIT_RESOURCE_CONTENT_GROUP:
            resourcepool_schema_id = RESOURCE_SCHEMA_GIRGIT_GROUP;
            break;

        case GIRGIT_RESOURCE_CONTENT_CONTEXT:
            resourcepool_schema_id = RESOURCE_SCHEMA_GIRGIT_CONTEXT;
            break;

        case GIRGIT_RESOURCE_CONTENT_FONT_DATA:
            resourcepool_schema_id = RESOURCE_SCHEMA_GIRGIT_FONT_DATA;
            break;

       case GIRGIT_RESOURCE_CONTENT_CUSTOM:
        resourcepool_schema_id = RESOURCE_SCHEMA_CUSTOM;
        break;

        default:
            break;
    }

    return resourcepool_schema_id;
}

static RESOURCE_PACK_SOURCE getResourcePackSource(_in_ E_DATA_SOURCE data_source)
{
    RESOURCE_PACK_SOURCE source = RP_SOURCE_LAST;

    switch(data_source)
    {
        case DATA_SOURCE_FLASH:
            source = RP_SOURCE_FLASH;
            break;

        case DATA_SOURCE_FFS:
            source = RP_SOURCE_FFS;
            break;

        case DATA_SOURCE_RAM:
            source = RP_SOURCE_RAM;
            break;

        case DATA_SOURCE_DSMCC:
            source = RP_SOURCE_DSMCC;
            break;

        case DATA_SOURCE_IP:
            source = RP_SOURCE_IP;
            break;

        case DATA_SOURCE_ARCHIVE:
            source = RP_SOURCE_ARCHIVE;
            break;

        case DATA_SOURCE_HDD:
            source = RP_SOURCE_HDD;
            break;

        case DATA_SOURCE_MHC:
            source = RP_SOURCE_MHC;
            break;
        default:
            break;
    }

    return source;
}



static BOOLEAN
    isValidSkinConfig(SKIN_CONFIG* skin_config)
{
    BOOLEAN is_valid = FALSE;
    ULONG project_id = 0;
    ULONG project_version = 0;

    if(skin_config != NULL)
    {
        GIRGITMANAGER_GetGID(&project_id,&project_version);

        if ((project_id == skin_config->project_id) && (project_version == skin_config->project_version))
        {
            is_valid = TRUE;
        }
    }
    return is_valid;
}

 void
    SKINLOADER_getResourceFileToLoad(_in_ SKIN_CONFIG* skin_config,_out_ UBYTE* file_url,ULONG resolutions_required,ULONG* platform_index,ULONG* resolution_index,ULONG* resource_file_index,UBYTE *file_path)
{
    if((skin_config != NULL) && (skin_config->girgit_platform_info != NULL) && (file_url != NULL))
    {
        file_url[0] = '\0';

        while(*platform_index < skin_config->num_of_platforms)
        {
            if(skin_config->girgit_platform_info[*platform_index].platform_id == EPG_ASSET_PLATFORM_COMMON || skin_config->girgit_platform_info[*platform_index].platform_id == GiM_GetEPGAssetPlatformId())
            {
                if( skin_config->girgit_platform_info[*platform_index].girgit_file_list_info != NULL )
                {
                    while(*resolution_index < skin_config->girgit_platform_info[*platform_index].num_of_resolutions)
                    {
                        if(resolutions_required & skin_config->girgit_platform_info[*platform_index].girgit_file_list_info[*resolution_index].resolution)
                        {
                            if(*resource_file_index < skin_config->girgit_platform_info[*platform_index].girgit_file_list_info[*resolution_index].resolution_desc.num_of_files)
                            {
                                GiM_StrCpy(file_url,file_path);
                                GiM_StrCat(file_url,skin_config->girgit_platform_info[*platform_index].girgit_file_list_info[*resolution_index].resolution_desc.girgit_file_list[*resource_file_index].file_name);
                                GiM_DBG(("SKINLOADER_getResourceFileToLoad file_url = %s",file_url));
                                break;
                            }
                            else
                            {
                               *resource_file_index = 0;
                               (*resolution_index)++;
                            }
                        }
                        else
                        {
                            *resource_file_index = 0;
                            (*resolution_index)++;
                        }
                    }

                    if(*resolution_index >= skin_config->girgit_platform_info[*platform_index].num_of_resolutions)
                    {
                        (*platform_index)++;
                        *resolution_index = 0;
                        *resource_file_index = 0;
                        continue;
                    }

                    if(*resource_file_index < skin_config->girgit_platform_info[*platform_index].girgit_file_list_info[*resolution_index].resolution_desc.num_of_files)
                    {
                        (*resource_file_index)++;
                        break;
                    }
                }
            }
            else
            {
                (*platform_index)++;

                *resolution_index = 0;

                *resource_file_index = 0;
            }
        }

        if(*platform_index >= skin_config->num_of_platforms)
        {
            *platform_index = 0 ;
            *resolution_index = 0;
            *resource_file_index = 0;
        }
    }
}

static BOOLEAN isURLBin(UBYTE* file_name)
{
    BOOLEAN is_url = FALSE;

    if((strcmp((const char*)"url.bin",(const char*)file_name) == 0) ||
       (strcmp((const char*)"url_1.bin",(const char*)file_name) == 0) ||
       (strcmp((const char*)"url_2.bin",(const char*)file_name) == 0))
    {
        is_url =  TRUE;
    }
    return is_url;
}

static void freeSkinLoaderCompressedFileInfo(SKIN_CONFIG* skin_config) 
{
    UBYTE platform_index = 0;
    UBYTE resolution_index = 0;
    UBYTE file_index = 0;

    if(skin_config != NULL)
    {
        for(platform_index = 0; platform_index < skin_config->num_of_platforms; platform_index++)
        {
            if((skin_config->girgit_platform_info != NULL) &&
               ((skin_config->girgit_platform_info[platform_index].platform_id == EPG_ASSET_PLATFORM_COMMON) || (skin_config->girgit_platform_info[platform_index].platform_id) == GiM_GetEPGAssetPlatformId()))
            {
                for(resolution_index = 0; resolution_index < skin_config->girgit_platform_info[platform_index].num_of_resolutions; resolution_index++)
                {
                    if(skin_config->girgit_platform_info[platform_index].girgit_file_list_info != NULL)
                    {
                        for(file_index = 0; file_index< skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution_desc.num_of_files;file_index++)
                        {
                            if(skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution_desc.girgit_file_list != NULL)
                            {
                                GiM_Free((void**)&skin_config->girgit_platform_info[platform_index].girgit_file_list_info[resolution_index].resolution_desc.girgit_file_list[file_index].compressed_data);                                
                            }
                        }
                    }
                }
           }
        }
    }
}
