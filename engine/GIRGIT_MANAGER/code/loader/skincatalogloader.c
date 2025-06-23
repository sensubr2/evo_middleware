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
*  Task/Module Name    :  skincatalogloader                                  *
*  File Name           :  skincatalogloader.c                                *
*  Author              :  Praveen P Sabade                                    *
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

/* ************************************************************************** *
 *                              INCLUDE FILES                                 *
 * ************************************************************************** */
#include <string.h>

#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"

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
#include "skincatalogloader.h"



#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_THEMECATALOGLOADER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

static UBYTE  f_file_path[GiM_MAX_FILE_NAME_LENGTH];

static E_DATA_SOURCE f_current_file_source = DATA_SOURCE_LAST;

/* ************************************************************************** *
 *                        STATIC FUNCTION PROTOTYPES                          *
 * ************************************************************************** */

static GiM_STATUS handleUrlNotification(_in_ _out_ GiM_LOADER* gim_loader,_in_ ULONG payload,_out_ GiM_TAG* file_handle);

static GiM_STATUS handleFileNotification(_in_ _out_ GiM_LOADER* gim_loader,_in_ GiM_FILE_LIST_ENTRY* file_entry,_out_ GiM_TAG* file_handle);

static GiM_STATUS processSkinCatalogFile(GiM_LOADER* gim_loader, UBYTE *file_name, UBYTE* file_data,ULONG file_size,GiM_TAG* file_handle);

static GiM_STATUS prefix_URL(SKIN_CATALOG_CONTROL* skin_catalog_control);

static GiM_STATUS processArchiveFile(GiM_LOADER *gim_loader, GiM_TAG* file_handle);

#ifdef DP_BACKWARD_COMPATIBILITY
GiM_STATUS convertThemeIdxtoGiMFormat(GiM_FILE_LIST_ENTRY* file_entry,UBYTE** tc_new_data,ULONG* tc_new_size);
#endif
/* ************************************************************************** *
 *                            EXTERNAL FUNCTIONS                              *
 * ************************************************************************** */
/* NONE */


/* ************************************************************************** *
 *                            INTERNAL FUNCTIONS                              *
 * ************************************************************************** */
/******************************************************************************
* Function: SKINCATALOGLOADER_Init                                           *
*                                                                             *
* Description: Initializes the skin catalog loader control inforamtion       *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*             _in_ GIRGIT_CONTROL* girgit_control                             *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_Init(_in_ ULONG loader_handle, _in_ GIRGIT_CONTROL* girgit_control)
{
     GiM_STATUS              status                 = GiM_ERROR;
     GiM_LOADER             *gim_loader             = NULL;
     SKIN_CATALOG_LOADER   *skin_catalog_loader   = NULL;

     GiM_ENTRY_DBG(("SKINCATALOGLOADER_Init()"));
     GiM_DBG(("SKINCATALOGLOADER_Init :: loader_handle[0x%x]", loader_handle));

     status = LOADERFACTORY_GetLoader(loader_handle,&gim_loader);
     if(GiM_OK == status)
     {
         status = GiM_Malloc(sizeof(SKIN_CATALOG_LOADER),&gim_loader->loader);
         if(GiM_OK == status)
         {
             skin_catalog_loader = (SKIN_CATALOG_LOADER *)gim_loader->loader;
             GiM_DBG(("SKINCATALOGLOADER_Init :: skin_catalog_loader[0x%x]", skin_catalog_loader));

             if((NULL != skin_catalog_loader) && (NULL != girgit_control))
             {
                skin_catalog_loader->skin_catalog_control.skin_type = girgit_control->control.skin_catalog_control.skin_type;
                status = GiM_MemCpy((void *)&(skin_catalog_loader->skin_catalog_control.girgit_locator),
                                    (void *)&(girgit_control->control.skin_catalog_control.girgit_locator),
                                    (ULONG)sizeof(GIRGIT_LOCATOR));

                gim_loader->archive_file_handle = GiM_INVALID_HANDLE;

                gim_loader->is_tuner_required = GiMUtil_isTunerRequiredForLocator(&skin_catalog_loader->skin_catalog_control.girgit_locator);
             }
             else
             {
                 status = GiM_ERROR;
                 GiM_ERROR_DBG(("SKINCATALOGLOADER_Init :: girgit_control is NULL"));
             }
         }
         else
         {
             status = GiM_ERROR;
             GiM_ERROR_DBG(("SKINCATALOGLOADER_Init :: GiM_Malloc for skin_catalog_loader failed"));
         }
     }

     GiM_DBG(("SKINCATALOGLOADER_Init :: status[%s]",GiMLOG_Status(status)));
     GiM_EXIT_DBG(("SKINCATALOGLOADER_Init()"));

     return status;
}

/******************************************************************************
* Function: SKINCATALOGLOADER_Load                                           *
*                                                                             *
* Description: Initiates the Load operation on Skin catalog loader           *
*                                                                             *
* Returns: GiM_OK           - Load is Synchronous and Success                 *
*          GiM_ASYNCHRONOUS - Load is Asynchronous and initiated successfully *
*          GiM_ERROR        - Not able to initiate load                       *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_Load(_in_ ULONG loader_handle)
{
     GiM_STATUS              status                 = GiM_ERROR;
     GiM_LOADER             *gim_loader             = NULL;
     SKIN_CATALOG_LOADER   *skin_catalog_loader   = NULL;

     GiM_ENTRY_DBG(("SKINCATALOGLOADER_Load()"));
     GiM_DBG(("SKINCATALOGLOADER_Load :: loader_handle[0x%x]", loader_handle));

     status = LOADERFACTORY_GetLoader(loader_handle,&gim_loader);
     if(GiM_OK == status)
     {
         GiM_DBG(("SKINCATALOGLOADER_Load :: loader_type = %s", GiMLOG_LoaderType(gim_loader->loader_type)));
         if(LOADER_SKIN_CATALOG != gim_loader->loader_type)
         {
             status = GiM_ERROR;
         }
         else
         {
             skin_catalog_loader = (SKIN_CATALOG_LOADER *)gim_loader->loader;
             if(NULL != skin_catalog_loader)
             {
                 GiM_DBG(("SKINCATALOGLOADER_Load :: Updating loader_state to E_GiM_LOADER_STATE_READY"));
                 status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle, LOADER_STATE_READY);

                 if(GiM_OK == status)
                 {
                     GiM_DBG(("SKINCATALOGLOADER_Load :: girgit_locator_mode = %s", GiMLOG_LocateMode(skin_catalog_loader->skin_catalog_control.girgit_locator.mode)));
                     status = URLRETRIEVER_GetURLFromGirgitLocator(&(skin_catalog_loader->skin_catalog_control.girgit_locator));
                 }
             }
             else
             {
                 status = GiM_ERROR;
                 GiM_ERROR_DBG(("SKINCATALOGLOADER_Load :: skin_loader is NULL"));
             }
         }
     }

     GiM_DBG(("SKINCATALOGLOADER_Load :: status[%s]", GiMLOG_Status(status)));
     GiM_EXIT_DBG(("SKINCATALOGLOADER_Load()"));

     return status;

}

/******************************************************************************
* Function: SKINCATALOGLOADER_Unload                                         *
*                                                                             *
* Description: Initiates the unload operation on the given loader             *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_Unload(_in_ ULONG loader_handle)
{
    GiM_STATUS    status        = GiM_ERROR;
    GiM_LOADER   *gim_loader    = NULL;

    GiM_ENTRY_DBG(("SKINCATALOGLOADER_Unload()"));
    GiM_DBG(("SKINCATALOGLOADER_Unload :: loader_handle = 0x%x", loader_handle));

    status = LOADERFACTORY_GetLoader(loader_handle, &gim_loader);
    GiM_DBG(("SKINCATALOGLOADER_Unload :: loader_type = %s", GiMLOG_LoaderType(gim_loader->loader_type)));

    if((GiM_OK == status) && (gim_loader != NULL) && (gim_loader->loader_type == LOADER_SKIN_CATALOG))
    {
        GIM_FILESYSTEM_CancelFileRequests(loader_handle);
        status = LOADERFACTORY_SetLoaderState(loader_handle, LOADER_STATE_UNLOAD);
        /* Nothing to Unload */
    }

    if(status == GiM_ERROR)
    {
        GiM_ERROR_DBG(("SKINCATALOGLOADER_Unload :: Invalid Loader"));
        status = LOADERFACTORY_SetLoaderState(loader_handle, LOADER_STATE_FAIL);
    }
    else
    {
        status = LOADERFACTORY_SetLoaderState(loader_handle, LOADER_STATE_SUCCESS);
        LOADERFACTORY_RemoveLoaderFromLoaderList(loader_handle);
    }

    GiM_DBG(("SKINCATALOGLOADER_Unload :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("SKINCATALOGLOADER_Unload()"));

    return status;
}


/******************************************************************************
* Function: SKINCATALOGLOADER_Persist                                        *
*                                                                             *
* Description: persists the Skin catalog in FFS                              *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_Persist(_in_ ULONG loader_handle, _in_ UBYTE location)
{
    GiM_STATUS  status = GiM_ERROR;
    GiM_LOADER *loader = NULL;

    GiM_ENTRY_DBG(("SKINCATALOGLOADER_Persist()"));

    status = LOADERFACTORY_GetLoader(loader_handle, &loader);
    if((GiM_OK == status) && (loader->loader_type == LOADER_SKIN_CATALOG))
    {
#ifdef FEATURE_GIRGIT_PERSISTENCE
        if(loader->isPersisted == FALSE)
        {
            LOADERFACTORY_SetLoaderState(loader_handle,LOADER_STATE_PERSIST);
            GiM_DBG(("SKINLOADER_Persist : LOADERFACTORY_SetLoaderState : status =%d",status));

            status = PERSISTENCECONTROLLER_Persist(loader_handle);
            GiM_DBG(("SKINLOADER_Persist : Skin Persisted status 0x%x,  loader_handle =%ld", status, loader_handle));
        }
        else
        {
            status = GiM_CATALOG_ALREADY_SAVED;
        }
#else
        status = GiM_NOT_SUPPORTED;
#endif
     }

     GiM_EXIT_DBG(("SKINCATALOGLOADER_Persist()"));
     return status;
}

/******************************************************************************
* Function: SKINCATALOGLOADER_Delete                                         *
*                                                                             *
* Description:                                                                *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_Delete(_in_ ULONG loader_handle)
{
     GiM_STATUS             status               = GiM_ERROR;

     GiM_ENTRY_DBG(("SKINCATALOGLOADER_Delete()"));

     //TBD

     GiM_EXIT_DBG(("SKINCATALOGLOADER_Delete()"));
     return status;
}

/******************************************************************************
* Function: SKINCATALOGLOADER_CallBackHandler                                *
*                                                                             *
* Description: call back handler for File/URL notifications.                  *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ E_GiM_NOTIFICATION reason - [URL/FILE]                     *
*           _in_ ULONG loader_handle                                          *
*           _in_ void* payload                                                *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_CallBackHandler(_in_ E_GiM_NOTIFICATION reason,
                              _in_ ULONG loader_handle,_in_ ULONG payload)
{
     GiM_STATUS             status       = GiM_ERROR;
     GiM_LOADER            *gim_loader   = NULL;
     GiM_FILE_LIST_ENTRY   *file_entry   = NULL;
     SKIN_CATALOG_LOADER  *skin_catalog_loader = NULL;

     static GiM_TAG         file_handle  = 0;

     GiM_ENTRY_DBG(("SKINCATALOGLOADER_CallBackHandler()"));
     GiM_DBG(("SKINCATALOGLOADER_CallBackHandler :: reason = %s \t loader_handle = 0x%x \t payload = 0x%x",
        GiMLOG_Notification(reason), loader_handle, payload));

     status = LOADERFACTORY_GetLoader(loader_handle, &gim_loader);
     if(GiM_OK == status)
     {
         switch(reason)
         {
            case NOTIFICATION_URL:
            {
                if(gim_loader->loader_state == LOADER_STATE_READY)
                {
                    status = handleUrlNotification(gim_loader, payload, &file_handle);
                }
                else
                {
                    GiM_DBG(("SKINCATALOGLOADER_CallBackHandler :: loader_state = %s", GiMLOG_LoaderState(gim_loader->loader_state)));
                    GiM_FATAL_DBG(("SKINCATALOGLOADER_CallBackHandler :: Unexpected 1oader state"));
                }
            }
            break;

            case NOTIFICATION_FILE:
            {
                file_entry = (GiM_FILE_LIST_ENTRY *)payload;
                GiM_DBG(("SKINCATALOGLOADER_CallBackHandler :: file_entry->file_handle = 0x%x \t loader_handle = 0x%x \t loader_state = %s",
                                                       file_entry->file_handle, gim_loader->loader_handle, GiMLOG_LoaderState(gim_loader->loader_state)));
                if(NULL != file_entry)
                {
                    if(file_handle == file_entry->file_handle)
                    {
                        status = handleFileNotification(gim_loader, file_entry, &file_handle);
                    }
                    else
                    {
                        GiM_FATAL_DBG(("SKINCATALOGLOADER_CallBackHandler :: File Not requeted by GiM"));
                    }
                }
                else
                {
                    GiM_DBG(("SKINCATALOGLOADER_CallBackHandler :: Payload is NULL"));
                    status = GiM_ERROR;
                }
            }
            break;

            case NOTIFICATION_PERSISTED:
            {
                if(0 != payload)
                {
                    gim_loader->isPersisted = TRUE;
                    skin_catalog_loader    = (SKIN_CATALOG_LOADER *)gim_loader->loader;
                    skin_catalog_loader->skin_catalog_control.girgit_locator.mode = GIRGIT_LOCATE_MODE_URI_REF;
                    GiM_MemCpy(skin_catalog_loader->skin_catalog_control.girgit_locator.loc.uri.URI,
                        (void *)payload, skin_catalog_loader->skin_catalog_control.girgit_locator.loc.uri.uriLen);

                    GiM_DBG(("SKINCATALOGLOADER_CallBackHandler :: Updating loader_state to LOADER_STATE_SUCCESS"));
                    status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle, LOADER_STATE_SUCCESS);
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
            }
            break;

            default:
                GiM_ERROR_DBG(("SKINCATALOGLOADER_CallBackHandler :: Invalid reason"));
                break;
         }

         if(GiM_ERROR == status)
         {
            if(gim_loader->archive_file_handle != GiM_INVALID_HANDLE)
            {
                GIM_FILESYSTEM_CloseFile(gim_loader->archive_file_handle);
                gim_loader->archive_file_handle = GiM_INVALID_HANDLE;
                f_current_file_source = DATA_SOURCE_LAST;
            }
             GiM_DBG(("SKINCATALOGLOADER_CallBackHandler :: Updating loader_state to E_GiM_LOADER_STATE_FAIL"));
             status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle,LOADER_STATE_FAIL);
         }
         else if(status == GiM_ASYNCHRONOUS)
         {
             status = GiM_OK;
         }
    }
    else
    {
        status = GiM_ERROR;
        GiM_DBG(("SKINCATALOGLOADER_CallBackHandler :: Invalid Loader Handle[0x%x]",loader_handle));
    }

    GiM_DBG(("SKINCATALOGLOADER_CallBackHandler :: statut = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("SKINCATALOGLOADER_CallBackHandler()"));

    return status;
}

/******************************************************************************
* Function: SKINCATALOGLOADER_getLoaderProperty                              *
*                                                                             *
* Description: Return the corresponding property value.                       *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ SKIN_CATALOG_LOADER* skin_catalog_loader                 *
*           _in_ E_GiM_LOADER_PROPERTY loader_property                        *
*                   _out_ ULONG* value                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_GetLoaderProperty(_in_ SKIN_CATALOG_LOADER* skin_catalog_loader, _in_ E_GiM_LOADER_PROPERTY loader_property, _out_ ULONG* value)
{
    GiM_STATUS status   = GiM_ERROR;

    GiM_ENTRY_DBG(("SKINCATALOGLOADER_GetLoaderProperty()"));
    GiM_DBG(("SKINCATALOGLOADER_getLoaderProperty : loader_property =%d \t skin_catalog_loader =0x%x \t value = %d",loader_property, skin_catalog_loader, *value));

    if(skin_catalog_loader != NULL)
    {
        status = GiM_OK;
        switch(loader_property)
        {
            case LOADER_PROPERTY_NUMBER_OF_SKINS:
                GiM_DBG(("SKINCATALOGLOADER_getLoaderProperty : Getting LOADER_PROPERTY_NUMBER_OF_SKINS property"));
                *value = skin_catalog_loader->skin_catalog_control.num_skins;
                GiM_DBG(("SKINCATALOGLOADER_getLoaderProperty : number of skins = %d", skin_catalog_loader->skin_catalog_control.num_skins));
            break;

            case LOADER_PROPERTY_SKIN_CATEGORY:
                GiM_DBG(("SKINCATALOGLOADER_getLoaderProperty : Getting LOADER_PROPERTY_SKIN_CATEGORY property"));
                *value = skin_catalog_loader->skin_catalog_control.skin_type;
                GiM_DBG(("SKINCATALOGLOADER_getLoaderProperty :  skin category = %d", skin_catalog_loader->skin_catalog_control.skin_type));
            break;

            default:
                GiM_ERROR_DBG(("SKINCATALOGLOADER_getLoaderProperty : Invalid property"));
                status = GiM_ERROR;
            break;
        }
    }

    GiM_DBG(("SKINCATALOGLOADER_GetLoaderProperty :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("SKINCATALOGLOADER_GetLoaderProperty()"));

    return status;
}


/******************************************************************************
* Function: SKINCATALOGLOADER_SetProperty                                    *
*                                                                             *
* Description: Sets the corresponding property value.                         *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ SKIN_CATALOG_LOADER* skin_catalog_loader                 *
*           _in_ E_GiM_LOADER_PROPERTY loader_property                        *
*                   _out_ ULONG* value                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_SetProperty(_in_ SKIN_CATALOG_LOADER* skin_catalog_loader, _in_ E_GiM_LOADER_PROPERTY loader_property, _in_ ULONG value)
{
    GiM_STATUS status   = GiM_ERROR;

    GiM_ENTRY_DBG(("SKINCATALOGLOADER_SetProperty()"));\
    GiM_DBG(("SKINCATALOGLOADER_SetProperty :: skin_catalog_loader = 0x%x \t loader_property = %s \t value = %d",
                skin_catalog_loader, GiMLOG_LoaderProperty(loader_property), value));

    if(skin_catalog_loader != NULL)
    {
        switch(loader_property)
        {

            case LOADER_PROPERTY_NUMBER_OF_SKINS:
                /* Set operation is not supported. */
            break;

            default:
                break;
        }
    }

    GiM_DBG(("SKINCATALOGLOADER_SetProperty:: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("SKINCATALOGLOADER_SetProperty()"));
    return status;
}


/******************************************************************************
* Function: handleUrlNotification                                             *
*                                                                             *
* Description: call back handler for File/URL notifications.                  *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ E_GiM_NOTIFICATION reason - [URL/FILE]                     *
*           _in_ ULONG loader_handle                                          *
*           _in_ void* payload                                                *
*                                                                             *
*******************************************************************************/
static GiM_STATUS
    handleUrlNotification(_in_ _out_ GiM_LOADER* gim_loader,_in_ ULONG payload,_out_ GiM_TAG* file_handle)
{
    GiM_STATUS     status                = GiM_ERROR;
    GIRGIT_URI*    girgitURI             = (GIRGIT_URI*)payload;
    UBYTE          file_url[GiM_MAX_FILE_NAME_LENGTH]  = {0};

    GiM_DBG(("handleUrlNotification :: gim_loader = 0x%x \t payload = 0x%x \t file_handle = 0x%x", gim_loader, payload, file_handle));
    if(NULL != girgitURI)
    {
        status = GiM_MemCpy(&file_url,girgitURI->URI,girgitURI->uriLen);
        status |=   GiMUtil_GetFilePath(file_url,f_file_path);
        status |= GIM_FILESYSTEM_GetDataSource(file_url,&f_current_file_source);
        GiM_DBG(("handleUrlNotification : file_url =%s",file_url));

        if(GiM_OK == status)
        {
            GiM_DBG(("handleUrlNotification : Updating loader_state to E_GiM_LOADER_STATE_LOAD"));
            status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle, LOADER_STATE_LOAD);

            GiM_DBG(("handleUrlNotification : GIM_FILESYSTEM_OpenFile : file_url[%s] \t loader_handle[0x%x] \t gimHandler[0x%x]",
                                                                                file_url,gim_loader->loader_handle,gim_loader->gimHandler));

            status = GIM_FILESYSTEM_OpenFile(file_url, (UBYTE*) "r", 0,gim_loader->loader_handle, gim_loader->gimHandler, file_handle);

            GiM_DBG(("handleUrlNotification : GIM_FILESYSTEM_OpenFile : status = %s \t file_handle = 0x%x", GiMLOG_Status(status),*file_handle));
        }
    }

    GiM_DBG(("handleUrlNotification :: status = %s", GiMLOG_Status(status)));
    return status;
}


/******************************************************************************
* Function: handleFileNotification                                            *
*                                                                             *
* Description: call back handler for File/URL notifications.                  *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ E_GiM_NOTIFICATION reason - [URL/FILE]                     *
*           _in_ ULONG loader_handle                                          *
*           _in_ void* payload                                                *
*                                                                             *
*******************************************************************************/
static GiM_STATUS
    handleFileNotification(_in_ _out_ GiM_LOADER* gim_loader,_in_ GiM_FILE_LIST_ENTRY* file_entry,_out_ GiM_TAG* file_handle)
{
    GiM_STATUS               status                  = GiM_ERROR;
    ULONG                    file_size               = 0;
    UBYTE                   *file_data               = NULL;
    ULONG                    size_of_header          = 0;
    GIRGIT_HEADER            girgit_control_header   = {0};

    GiM_DBG(("handleFileNotification :: gim_loader = 0x%x \t file_entry = 0x%x \t file_handle = 0x%x", gim_loader, file_entry, file_handle));
    if((file_entry->file_size != 0) && (file_entry->file_data != NULL))
    {
#ifdef DP_BACKWARD_COMPATIBILITY
        if(strstr((char *)file_entry->file_url,"thidx.bin") != NULL)
        {
            status = convertThemeIdxtoGiMFormat(file_entry,&file_data,&file_size);
        }
        else
#endif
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
                file_size = file_entry->file_size;
                status = GiM_Malloc(file_size, (void**)(&file_data));
                if(status == GiM_OK)
                {
                    GiM_MemCpy((void *)file_data, (const void *)file_entry->file_data, file_size);
                }
            }
        }

        if(GiM_OK == status)
        {
            status = GIRGITPARSER_ParseHeaderContent(file_data,file_size,&girgit_control_header,&size_of_header);
            GiM_DBG(("handleFileNotification :: girgit_control_header.type = %s", GiMLOG_GirgitContent(girgit_control_header.type)));
            if(GiM_OK == status)
            {
               switch(girgit_control_header.type)
               {
                 case GIRGIT_CONTENT_THEME_CATALOG:
                case GIRGIT_CONTENT_LANGUAGEPACK_CATALOG:
                    status = processSkinCatalogFile(gim_loader, file_entry->file_url, file_data, file_size, file_handle);
                    if(status == GiM_ERROR)
                    {
                        GiM_Free((void **)&file_data);
                    }
                    break;

                default:
                    status = GiM_ERROR;
                    GiM_ERROR_DBG(("handleFileNotification : Invalid file Type"));
                    break;
               }
            }
        }
        else
        {
            GiM_FATAL_DBG(("handleFileNotification :: GiMConvert_SkinIdxtoGiMFormat failed"));
        }
    }
    else
    {
        GiM_ERROR_DBG(("handleFileNotification : File Not acquired"));
    }
    GiM_DBG(("handleFileNotification :: status = %s", GiMLOG_Status(status)));

    return status;
}

/******************************************************************************
* Function: processSkinCatalogFile                                           *
*                                                                             *
* Description: call back handler for File/URL notifications.                  *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ E_GiM_NOTIFICATION reason - [URL/FILE]                     *
*           _in_ ULONG loader_handle                                          *
*           _in_ void* payload                                                *
*                                                                             *
*******************************************************************************/
static GiM_STATUS
    processSkinCatalogFile(_in_ _out_ GiM_LOADER* gim_loader,  _in_ UBYTE *file_url, _in_ UBYTE* file_data, _in_ ULONG file_size, _in_ GiM_TAG* file_handle)
{
    GiM_STATUS              status                              = GiM_ERROR;
    SKIN_CATALOG_LOADER   *skin_catalog_loader                = NULL;
    GIRGIT_HEADER           girgit_header                       = {0};
    ULONG                   header_size                         = 0;
    UBYTE                   file_name[GiM_MAX_FILE_NAME_LENGTH] = {0};

    GiM_DBG(("processSkinCatalogFile :: file_data = 0x%x, file_size = %d", file_data, file_size));
    skin_catalog_loader = (SKIN_CATALOG_LOADER *)gim_loader->loader;

    if(GiM_OK == (status = GIRGITPARSER_ParseHeaderContent(file_data, file_size, &girgit_header, &header_size)))
    {
        skin_catalog_loader->skin_catalog_id = girgit_header.file_version;
        status = GIRGITCONTROL_ParseSkinCatalogControlContent(file_data, file_size, &skin_catalog_loader->skin_catalog_control);
        status |= prefix_URL(&skin_catalog_loader->skin_catalog_control);

        if(GiM_OK == status)
        {
            /* Take a copy of unparsed data for persistence */
            skin_catalog_loader->skin_catalog_bin.skin_catalog_data = file_data;
            skin_catalog_loader->skin_catalog_bin.skin_catalog_data_len = file_size;

            status = GiMUtil_GetFileNameFromUrl(file_url, file_name);

            if(GiM_OK == status)
            {
                GiM_StrCpy(skin_catalog_loader->skin_catalog_bin.skin_catalog_file_name,file_name);

                GiM_DBG(("processSkinCatalogFile :: Skin catalog file is loaded"));
                GiM_DBG(("processSkinCatalogFile :: Updating loader_state to LOADER_STATE_SUCCESS"));
                status = SKINCATALOGLOADER_Persist(gim_loader->loader_handle, 0);
                if(( GiM_CATALOG_ALREADY_SAVED == status) || (GiM_OK == status))
                {
                    gim_loader->isPersisted = TRUE;
                    GiM_Free((void **)&skin_catalog_loader->skin_catalog_bin.skin_catalog_data);
                    status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle, LOADER_STATE_SUCCESS);
                }
                else if(GiM_NOT_SUPPORTED == status)
                {
                    GiM_Free((void **)&skin_catalog_loader->skin_catalog_bin.skin_catalog_data);
                    status = LOADERFACTORY_SetLoaderState(gim_loader->loader_handle, LOADER_STATE_SUCCESS);
                }
                else if (GiM_ASYNCHRONOUS == status)
                {
                    /* wait for the call back */
                    status = GiM_OK;
                }
                else
                {
                    status = GiM_ERROR;
                }
            }
        }
        else
        {
            status = GiM_ERROR;
        }
    }

    GiM_StrCpy(f_file_path, (const UBYTE*)"");

    GiM_DBG(("processSkinCatalogFile :: status = %s", GiMLOG_Status(status)));

    return status;
}

static GiM_STATUS prefix_URL(SKIN_CATALOG_CONTROL* skin_catalog_control)
{
    GiM_STATUS              status                              = GiM_OK;
    int skin_iterator = 0;
    int skin_count = skin_catalog_control->num_skins;
    char temp[GiM_MAX_FILE_NAME_LENGTH] = {0};
    THEME_INFO *theme_info = (THEME_INFO*)skin_catalog_control->skin_info;

    GiM_DBG(("prefix_URL"));

    for(skin_iterator = 0; skin_iterator < skin_count; skin_iterator++)
    {
        GiM_DBG(("Preview_Filename = %s ", theme_info[skin_iterator].preview_filename));

        if(theme_info[skin_iterator].preview_filename[0] != '\0')
        {
            GiM_StrCpy((UBYTE*)temp,(const UBYTE*)f_file_path);

            GiM_StrCat((UBYTE*)temp, (const UBYTE*)theme_info[skin_iterator].preview_filename);

            GiM_StrCpy((UBYTE*)theme_info[skin_iterator].preview_filename ,(const UBYTE*)temp);

            GiM_DBG(("Preview_Filename = %s ", theme_info[skin_iterator].preview_filename));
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
                        if(GiM_OK == (status = GiM_StrStr(file_in_archive[file_index],(UBYTE*)"skin_catalog.bin",&file_name)))
                        {
                            GiM_DBG(("processArchiveFile ::  file to open = [%s]", file_in_archive[file_index]));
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

#ifdef DP_BACKWARD_COMPATIBILITY
GiM_STATUS convertThemeIdxtoGiMFormat(GiM_FILE_LIST_ENTRY* file_entry,UBYTE** tc_new_data,ULONG* tc_new_size)
{
    GiM_STATUS status = GiM_ERROR;
    UBYTE *tc_old = NULL;
    ULONG tc_old_size = 0;
    ULONG tc_old_offset = 0;
    ULONG tc_new_offset = 0;
    ULONG tc_ver = 0;
    UBYTE skin_index = 0;
    UBYTE num_of_skins = 0;
    ULONG skin_id = 10; /* first 10 are reserved for base and Resident Skins*/
    ULONG res_modified = GIRGITMANAGER_GetSupportedResolutions();
    UBYTE skin_name_length = 0;
    UBYTE skin_preview_length = 0;
    UBYTE skin_name[GiM_MAX_SKIN_NAME_LENGTH] = {0};
    UBYTE skin_preview[GiM_MAX_FILE_NAME_LENGTH] = {0};
    USHORT tc_desc_length = 0;
    UBYTE* tc_new = NULL;

    if(file_entry != NULL)
    {
        tc_old = file_entry->file_data;
        tc_old_size = file_entry->file_size;
        skin_index = 0;

        if ((tc_old != NULL) && (tc_old_size > 0))
        {
            /* Systax Version */
            tc_old_offset += 4;

            /* num of Skins */
            num_of_skins = tc_old[tc_old_offset];
            tc_old_offset++;

            status = GiM_Malloc((num_of_skins*544)+6,(void**)&tc_new);

            if(status == GiM_OK)
            {
                status = GiM_ERROR;

                /* GiM File Type */
                tc_new[tc_new_offset++] = GIRGIT_CONTENT_THEME_CATALOG;

                /* Systax Version */
                 tc_new[tc_new_offset++] = 0;

                /* File Version */
                GiMUtil_GetLongFromByteArray((UBYTE*)&tc_ver,&tc_new[tc_new_offset]);
                tc_new_offset += 4;

                /* num of Skins */
                tc_new[tc_new_offset++] = num_of_skins;

                for(skin_index = 0; skin_index < num_of_skins;skin_index++)
                {
                    skin_name_length = tc_old[tc_old_offset++];
                    GiM_MemCpy(skin_name,&tc_old[tc_old_offset],skin_name_length);
                    tc_old_offset += skin_name_length;

                    skin_preview_length = tc_old[tc_old_offset++];
                    GiM_MemCpy(skin_preview,&tc_old[tc_old_offset],skin_preview_length);
                    tc_old_offset += skin_preview_length;

                    /* Project Info Syntax Version*/
                    tc_new[tc_new_offset++] = 0;

                    /* Project Type */
                    tc_new[tc_new_offset++] = GIRGIT_PROJECT_DERIVED_THEME;

                    /* Project ID */
                    GiM_MemCpy(&tc_new[tc_new_offset],&tc_old[tc_old_offset],sizeof(ULONG));
                    tc_old_offset += 4;
                    tc_new_offset += 4;

                    /* Project Version */
                    GiM_MemCpy(&tc_new[tc_new_offset],&tc_old[tc_old_offset],sizeof(ULONG));
                    tc_old_offset += 4;
                    tc_new_offset += 4;

                    /* Skin ID */
                    skin_id++;
                    GiMUtil_GetLongFromByteArray((UBYTE*)&skin_id,&tc_new[tc_new_offset]);
                    tc_new_offset +=4;

                    /* Resolutions Modified */
                    GiMUtil_GetShortFromByteArray((UBYTE*)&res_modified,&tc_new[tc_new_offset]);
                    tc_new_offset+=2;

                    /* Start Date */
                    GiM_MemCpy(&tc_new[tc_new_offset],&tc_old[tc_old_offset],sizeof(ULONG));
                    tc_old_offset += 4;
                    tc_new_offset += 4;

                    /* End Date */
                    GiM_MemCpy(&tc_new[tc_new_offset],&tc_old[tc_old_offset],sizeof(ULONG));
                    tc_old_offset += 4;
                    tc_new_offset += 4;

                    tc_desc_length = skin_name_length + skin_preview_length + 10;

                    /* Skin Desc Length */
                    GiMUtil_GetShortFromByteArray((UBYTE*)&tc_desc_length,&tc_new[tc_new_offset]);
                    tc_new_offset+=2;

                    /*Skin Name Length */
                     tc_new[tc_new_offset++] = skin_name_length;

                    /* Skin Name */
                    GiM_MemCpy(&tc_new[tc_new_offset],skin_name,skin_name_length);
                    tc_new_offset += skin_name_length;

                    /*Skin Preview Length */
                    tc_new[tc_new_offset++] = skin_preview_length;

                    /* Skin Preview */
                    GiM_MemCpy(&tc_new[tc_new_offset],skin_preview,skin_preview_length);
                    tc_new_offset += skin_preview_length;

                    /* Girgit Locator Syntax Version*/
                    tc_new[tc_new_offset++] = 0;

                     /* Girgit Locator  Type */
                     tc_new[tc_new_offset++] = tc_old[tc_old_offset++];

                     /* NW ID */
                     GiM_MemCpy(&tc_new[tc_new_offset],&tc_old[tc_old_offset],sizeof(USHORT));
                     tc_old_offset += 2;
                     tc_new_offset += 2;

                     /* TS ID */
                     GiM_MemCpy(&tc_new[tc_new_offset],&tc_old[tc_old_offset],sizeof(USHORT));
                     tc_old_offset += 2;
                     tc_new_offset += 2;

                     /* Service ID */
                     GiM_MemCpy(&tc_new[tc_new_offset],&tc_old[tc_old_offset],sizeof(USHORT));
                     tc_old_offset += 2;
                     tc_new_offset += 2;
                }

                if(tc_old_offset <= tc_old_size)
                {
                    status = GiM_OK;
                    *tc_new_data = tc_new;
                    *tc_new_size = tc_new_offset;
                }
            }
        }
    }

    return status;
}
#endif

