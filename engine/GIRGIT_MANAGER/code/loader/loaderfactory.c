/******************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems             *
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

#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"

#include "resourcepool.h"

/* GiM */
#include "girgitmanager.h"
#include "girgitcontrol.h"
#include "girgitconfig.h"
#include "girgitparser.h"
#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "updatemanager.h"
#include "skinloader.h"
#include "skincatalogloader.h"


#if (defined _DEBUG  || defined WIN32)
#define GiM_DBG(params)  GiM_LOADERFACTORY_DBG(params)
#else
#define GiM_DBG(params)
#endif


static UBYTE f_skin_category_sequence[SKIN_MAX_CATEGORIES] = {0};

static UBYTE f_num_skin_categories = 0;

/**************************** Static Funtions **********************************/

/* GiM loader list */
static GiM_LOADER_LIST_ENTRY* f_loader_list = NULL;

/* Callback function for loader state changes */
static fpLoaderStateCbk fp_loader_state_Cbk = NULL;

static GiM_STATUS notifyLoaderStatus(_in_ ULONG loader_handle,_in_ E_GiM_LOADER_STATE loader_state);

static GiM_STATUS removeUnusedSkinLoaders(ULONG skin_type);

/*****************************************************************************
External Functions
******************************************************************************/
/* None */

/*****************************************************************************
Internal Functions
******************************************************************************/

/******************************************************************************
* Function: LOADERFACTORY_Init                                                *
*                                                                             *
* Description: Initializes Loader Factory module.                             *
*   Registers a callback function to ntify loader state changes               *
*                                                                             *
* Returns: GiM_OK -- Initialization Successfull                               *
*          GiM_ERROR -- Initialization unSuccessfull                          *
*                                                                             *
* Parameters:  _in_ fpLoaderStateCbk loaderCallback                           *
*                                                                             *
******************************************************************************/
GiM_STATUS
LOADERFACTORY_Init(_in_ fpLoaderStateCbk loaderCallback)
{
    GiM_STATUS  status  = GiM_ERROR;

    GiM_ENTRY_DBG(("LOADERFACTORY_Init"));
    GiM_DBG(("LOADERFACTORY_Init : loaderCallback =0x%x", loaderCallback));

    if(loaderCallback != NULL)
    {
        fp_loader_state_Cbk = loaderCallback;

        /*Get Client config and initialise skin category sequence*/
        status = GiM_GetSkinSequence(f_skin_category_sequence, &f_num_skin_categories);
        if(GiM_OK == status)
        {
            GiM_DBG(("LOADERFACTORY_Init : GiM_CLIENT_GetSkinSequence : status = %d, f_num_skin_categories = %d",status,f_num_skin_categories));
#ifdef _DEBUG
            {
                UBYTE i=0;
                for(i=0;i<f_num_skin_categories;i++)
                {
                    GiM_DBG(("LOADERFACTORY_Init : f_skin_category_sequence[%d] = %s",i,GiMLOG_ProjectType(f_skin_category_sequence[i])));
                }
            }
#endif
        }
        else
        {
            GiM_ERROR_DBG(("LOADERFACTORY_Init :: Error occured while getting the skin sequence from client definition"));
        }
    }

    GiM_DBG(("LOADERFACTORY_Init : status = %s",GiMLOG_Status(status)));
    GiM_EXIT_DBG(("LOADERFACTORY_Init"));

    return status;
}



/******************************************************************************
* Function: LOADERFACTORY_UnInit                                                *
*                                                                             *
* Description: UnInitializes Loader Factory module.                             *
*                                                                             *
* Returns:                           *
*                                                                             *
* Parameters: none                           *
*                                                                             *
******************************************************************************/
void LOADERFACTORY_UnInit(void)
{
    GiM_ENTRY_DBG(("LOADERFACTORY_UnInit()"));
    GiM_DBG(("LOADERFACTORY_UnInit :: "));

    fp_loader_state_Cbk = NULL;

    LOADERFACTORY_ClearLoaderList();

    GiM_DBG(("LOADERFACTORY_UnInit :: "));
    GiM_EXIT_DBG(("LOADERFACTORY_UnInit()"));
}


/******************************************************************************
* Function:  LOADERFACTORY_CreateLoader                                       *
*                                                                             *
* Description:  Creates a Loader for the loader_type and initilizes loader    *
*                                                                             *
* Returns:  GiM_OK  -- Loader created successfully                            *
*           GiM_ERROR --  Loader creation failed                              *
*                                                                             *
* Parameters:  _in_  E_GiM_LOADER loader_type                                 *
*             _in_   GIRGIT_CONTROL* girgit_control                           *
*             _out_  GiM_LOADER** new_loader                                  *
*                                                                             *
******************************************************************************/
GiM_STATUS
LOADERFACTORY_CreateLoader(_in_  E_GiM_LOADER loader_type,
                           _in_  GIRGIT_CONTROL* girgit_control,
                           _out_ GiM_LOADER** new_loader)
{
    GiM_STATUS  status      = GiM_ERROR;

    GiM_LOADER* temp_loader = NULL;

    GiM_ENTRY_DBG(("LOADERFACTORY_CreateLoader"));

    GiM_DBG(("LOADERFACTORY_CreateLoader :: loader_type = %d \t girgit_control = 0x%x",loader_type,girgit_control));

    status = GiM_Malloc(sizeof(GiM_LOADER),(void**)new_loader);

    if(status == GiM_OK)
    {
        temp_loader                  = *new_loader;

        temp_loader->loader_type     = loader_type;

        temp_loader->loader_handle   = GiMUtil_GenerateHandle();

        temp_loader->loader_state    = LOADER_STATE_NONE;

        status = LOADERFACTORY_AddToLoaderList(temp_loader);

        GiM_DBG(("LOADERFACTORY_CreateLoader :: LOADERFACTORY_AddToLoaderList : status =%d \t loader_handle =0x%x",status,temp_loader->loader_handle));

        if(status == GiM_OK)
        {
            switch(loader_type)
            {
            case LOADER_SKIN:

                GiM_DBG(("LOADERFACTORY_CreateLoader :: Initializing E_GiM_LOADER_TYPE_SKIN"));

                temp_loader->gimLoad         = SKINLOADER_Load;

                temp_loader->gimUnLoad       = SKINLOADER_UnLoad;

                temp_loader->gimPersist      = SKINLOADER_Persist;

                temp_loader->gimDelete       = SKINLOADER_Delete;

                temp_loader->gimHandler      = SKINLOADER_CallBackHandler;

                GiM_DBG(("LOADERFACTORY_CreateLoader :: SKINLOADER_Init : loader_handle =0x%x \t girgit_control =0x%x",
                    temp_loader->loader_handle,girgit_control));

                status = SKINLOADER_Init(temp_loader->loader_handle,girgit_control);

                GiM_DBG(("LOADERFACTORY_CreateLoader :: SKINLOADER_Init : status = %d",status));

                break;

            case LOADER_SKIN_CATALOG:

                GiM_DBG(("LOADERFACTORY_CreateLoader :: Initializing E_GiM_LOADER_TYPE_SKIN_CATALOG"));

                temp_loader->gimLoad         = SKINCATALOGLOADER_Load;

                temp_loader->gimUnLoad       = SKINCATALOGLOADER_Unload;

                temp_loader->gimPersist      = SKINCATALOGLOADER_Persist;

                temp_loader->gimDelete       = SKINCATALOGLOADER_Delete;

                temp_loader->gimHandler      = SKINCATALOGLOADER_CallBackHandler;

                GiM_DBG(("LOADERFACTORY_CreateLoader :: SKINCATALOGLOADER_Init : loader_handle =0x%x \t girgit_control =0x%x",
                    temp_loader->loader_handle,girgit_control));

                status = SKINCATALOGLOADER_Init(temp_loader->loader_handle,girgit_control);

                GiM_DBG(("LOADERFACTORY_CreateLoader :: SKINCATALOGLOADER_Init : status = %d",status));

                break;

            default:

                GiM_DBG(("LOADERFACTORY_CreateLoader :: Invalid Loader Type"));

                status = GiM_ERROR;

                break;
            }

            if(status != GiM_OK)
            {
                LOADERFACTORY_RemoveLoaderFromLoaderList(temp_loader->loader_handle);

                GiM_Free((void**)new_loader);

                GiM_ERROR_DBG(("LOADERFACTORY_CreateLoader :: Loader Creation Failed"));

                GiM_DBG(("LOADERFACTORY_CreateLoader :: LOADERFACTORY_RemoveLoaderFromLoaderList :loader_handle =0x%x",temp_loader->loader_handle));

            }
        }
    }
    else
    {
        GiM_FATAL_DBG(("LOADERFACTORY_CreateLoader :: GiM_Malloc Failed [%d]",status));
    }
    GiM_DBG(("LOADERFACTORY_CreateLoader :: status =%d \t loader = 0x%x",status,*new_loader));

    GiM_EXIT_DBG(("LOADERFACTORY_CreateLoader"));

    return status;
}


/******************************************************************************
* Function: LOADERFACTORY_GetLoader                                           *
*                                                                             *
* Description:  Gets the loader corresponding to the specified loader handle  *
*   from the loader list                                                      *
*                                                                             *
* Returns: GiM_OK   -- Able to find a loader corresponds to the loader_handle *
*          GiM_ERROR -- not able to find loader                               *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*            _out_ GiM_LOADER** loader                                        *
*******************************************************************************/
GiM_STATUS
LOADERFACTORY_GetLoader(_in_ ULONG loader_handle,_out_ GiM_LOADER** loader)
{
    GiM_STATUS  status          = GiM_INVLID_HANDLE;

    GiM_LOADER_LIST_ENTRY* loader_list_entry = f_loader_list;

    GiM_ENTRY_DBG(("LOADERFACTORY_GetLoader()"));

    GiM_DBG(("LOADERFACTORY_GetLoader :: loader_handle =0x%x \t loader_list_entry =0x%x",loader_handle,loader_list_entry));

    while(loader_list_entry != NULL)
    {
        if((loader_list_entry->gim_loader != NULL) && (loader_list_entry->gim_loader->loader_handle == loader_handle))
        {
            *loader = loader_list_entry->gim_loader;

            status = GiM_OK;

            break;
        }

        loader_list_entry = (GiM_LOADER_LIST_ENTRY*) loader_list_entry->next;
    }

    if(status != GiM_OK)
    {
        GiM_ERROR_DBG(("LOADERFACTORY_GetLoader :: Loader Not Found in the list"));
    }

    GiM_DBG(("LOADERFACTORY_GetLoader :: status =%s \t loader =0x%x",GiMLOG_Status(status),*loader));

    GiM_EXIT_DBG(("LOADERFACTORY_GetLoader()"));

    return status;
}

/******************************************************************************
* Function: LOADERFACTORY_GetActiveLoader                                     *
*                                                                             *
* Description: Gets the currently active loader(for the ongoing update)       *
*                                                                             *
* Returns: GiM_OK   -- Able to find an active loader                          *
*          GiM_ERROR -- not able to find an active loader                     *
*                                                                             *
* Parameters:  _out_ GiM_LOADER** loader                                      *
*                                                                             *
*******************************************************************************/
GiM_STATUS
LOADERFACTORY_GetActiveLoader(_out_ GiM_LOADER** loader)
{
    GiM_STATUS  status          = GiM_ERROR;

    GiM_LOADER_LIST_ENTRY* loader_list_entry = f_loader_list;

    GiM_ENTRY_DBG(("LOADERFACTORY_GetActiveLoader"));

    while(loader_list_entry != NULL)
    {
        if((loader_list_entry->gim_loader != NULL) \
            &&(loader_list_entry->gim_loader->loader_state == LOADER_STATE_READY))
        {
            *loader = loader_list_entry->gim_loader;

            status = GiM_OK;

            GiM_DBG(("LOADERFACTORY_GetActiveLoader : Active Loader Found.. loader_handle =0x%x",(*loader)->loader_handle));

            break;
        }

        loader_list_entry = (GiM_LOADER_LIST_ENTRY*) loader_list_entry->next;
    }

    if(status == GiM_ERROR)
    {
        GiM_ERROR_DBG(("LOADERFACTORY_GetActiveLoader : There is NO active loader in the list"));
    }

    GiM_DBG(("LOADERFACTORY_GetActiveLoader : status =%s \t loader =0x%x",GiMLOG_Status(status),*loader));

    GiM_EXIT_DBG(("LOADERFACTORY_GetActiveLoader"));

    return status;
}

/******************************************************************************
* Function: LOADERFACTORY_AddToLoaderList                                     *
*                                                                             *
* Description: Adds the specified loader to the loaders list                  *
*                                                                             *
* Returns: GiM_OK   -- Adding loader to list is successful                    *
*          GiM_ERROR -- Adding loader to list is failed                       *
*                                                                             *
* Parameters:  _in_ GiM_LOADER* loader                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
LOADERFACTORY_AddToLoaderList(_in_ GiM_LOADER* loader)
{
    GiM_STATUS  status      = GiM_ERROR;

    GiM_LOADER_LIST_ENTRY* loader_list_entry_curr = NULL;

    GiM_LOADER_LIST_ENTRY* loader_list_entry = NULL;


    GiM_ENTRY_DBG(("LOADERFACTORY_AddToLoaderList()"));

    if(loader != NULL)
    {
        GiM_DBG(("LOADERFACTORY_AddToLoaderList :: loader =0x%x \t loader_handle =0x%x",loader,loader->loader_handle));

        status = GiM_Malloc(sizeof(GiM_LOADER_LIST_ENTRY),(void**)&loader_list_entry);

        if(status == GiM_OK)
        {
            loader_list_entry->gim_loader   = loader;

            loader_list_entry->next         = NULL;

            if(f_loader_list == NULL)
            {
                f_loader_list = loader_list_entry;
            }
            else
            {
                loader_list_entry_curr = f_loader_list;

                GiM_DBG(("LOADERFACTORY_AddToLoaderList : Existing Loader handle = 0x%x Type = %s\n",
                        loader_list_entry_curr->gim_loader->loader_handle,GiMLOG_LoaderType(loader_list_entry_curr->gim_loader->loader_type)));

                while(loader_list_entry_curr->next != NULL)
                {
                    loader_list_entry_curr = (GiM_LOADER_LIST_ENTRY*)loader_list_entry_curr->next;
                    GiM_DBG(("LOADERFACTORY_AddToLoaderList : Existing Loader handle = 0x%x Type = %s\n",
                                loader_list_entry_curr->gim_loader->loader_handle,GiMLOG_LoaderType(loader_list_entry_curr->gim_loader->loader_type)));
                }
                loader_list_entry_curr->next = (struct GiM_LOADER_LIST_ENTRY*)loader_list_entry;
            }
            status = GiM_OK;

            GiM_DBG(("LOADERFACTORY_AddToLoaderList :: Loader Added Successfully to the list..."));
        }
        else
        {
            GiM_FATAL_DBG(("LOADERFACTORY_AddToLoaderList :: GiM_Malloc Failed [%d]",status));
        }
    }

    GiM_DBG(("LOADERFACTORY_AddToLoaderList :: status =%d",status));

    GiM_EXIT_DBG(("LOADERFACTORY_AddToLoaderList()"));

    return status;
}

/******************************************************************************
* Function: LOADERFACTORY_RemoveLoaderFromLoaderList                          *
*                                                                             *
* Description: Removes the specified loader to the loaders list               *
*                                                                             *
* Returns: GiM_OK   -- if successful                    *
*          GiM_ERROR -- if failed                       *
*                                                                             *
* Parameters:  _in_ ULONG loader_handle                                       *
*                                                                             *
*******************************************************************************/
GiM_STATUS LOADERFACTORY_RemoveLoaderFromLoaderList(_in_ ULONG loader_handle)
{

    GiM_STATUS  status      = GiM_ERROR;

    GiM_LOADER_LIST_ENTRY* prevNode = NULL;

    GiM_LOADER_LIST_ENTRY* currNode = f_loader_list;

    SKIN_CATALOG_LOADER  *skin_catalog_loader = NULL;

    GiM_ENTRY_DBG(("LoaderFactory_RemoveLoaderFromLoaderList()"));

    GiM_DBG(("LoaderFactory_RemoveLoaderFromLoaderList :: loader_handle =0x%x",loader_handle));

    while(currNode != NULL)
    {
        if((currNode->gim_loader != NULL) && (currNode->gim_loader->loader_handle == loader_handle))
        {
            if(currNode == f_loader_list)
            {
                f_loader_list = (GiM_LOADER_LIST_ENTRY*) currNode->next;
            }
            else
            {
                prevNode->next = currNode->next;
            }

            if(currNode->gim_loader->loader_type == LOADER_SKIN)
            {
                if(currNode->gim_loader->loader != NULL)
                {
                    if((((SKIN_LOADER*)(currNode->gim_loader->loader))->skin_control.project_info.project_type == GIRGIT_PROJECT_BASE_THEME) &&
                        (currNode->gim_loader->loader_state == LOADER_STATE_SUCCESS))
                    {
                        GiM_ERROR_DBG(("\n\n\n\nLoaderFactory_RemoveLoaderFromLoaderList : Trying Remove BASE LOADER.... ERROR\n\n\n\n"));
                    }
                    GiM_DBG(("LOADERFACTORY_RemoveLoaderFromLoaderList :: Removing the skin loader"));
                    status = SKINLOADER_FreeLoaderInfo((SKIN_LOADER*)currNode->gim_loader->loader,
                                        ((SKIN_LOADER*)(currNode->gim_loader->loader))->skin_control.project_info.resolution_modified);
                }
            }
            else if(currNode->gim_loader->loader_type == LOADER_SKIN_CATALOG)
            {
                skin_catalog_loader = (SKIN_CATALOG_LOADER *)currNode->gim_loader->loader;
                if((skin_catalog_loader != NULL) && (skin_catalog_loader->skin_catalog_control.num_skins != 0))
                {
                    GiM_DBG(("LOADERFACTORY_RemoveLoaderFromLoaderList :: Removing the skin catalog loader"));
                    if(currNode->gim_loader->archive_file_handle != GiM_INVALID_HANDLE)
                    {
                        GIM_FILESYSTEM_CloseFile(currNode->gim_loader->archive_file_handle);
                        currNode->gim_loader->archive_file_handle = GiM_INVALID_HANDLE;
                    }
                    removeUnusedSkinLoaders(skin_catalog_loader->skin_catalog_control.skin_type);

                    status = GiM_Free((void**)&(skin_catalog_loader->skin_catalog_control.skin_info));
                    skin_catalog_loader->skin_catalog_control.num_skins = 0;
                }
            }

            GiM_Free(&currNode->gim_loader->loader);

            GiM_Free((void**)&(currNode->gim_loader));

            GiM_Free((void**)&currNode);

            GiM_DBG(("LoaderFactory_RemoveLoaderFromLoaderList : Loader Removed from the list..."));

            break;
        }

        prevNode = currNode;

        currNode = (GiM_LOADER_LIST_ENTRY*) currNode->next;
    }

    return status;
}


/*****************************************************************************
* Function: LOADERFACTORY_SetLoaderProperty                                *
*                                                                            *
* Description: Sets the loader property                                                             *
*                                                                            *
* Returns: GiM_OK   -- if successful                    *
*          GiM_ERROR -- if failed                       *
*                                                                            *
* Parameters:    _in_ ULONG loader_handle,              *
*           _in_ E_GiM_LOADER_PROPERTY loader_property             *
*                    _in_ ULONG value                                                        *
*                                                                            *
******************************************************************************/
GiM_STATUS LOADERFACTORY_SetLoaderProperty(_in_ ULONG loader_handle,_in_ E_GiM_LOADER_PROPERTY loader_property,_in_ ULONG value)
{
    GiM_STATUS  status  = GiM_ERROR;
    GiM_LOADER* loader  = NULL;

    GiM_ENTRY_DBG(("LOADERFACTORY_SetLoaderProperty()"));
    GiM_DBG(("LOADERFACTORY_SetLoaderProperty :: loader_handle =0x%x \t loader_property =%d \t value = %d",loader_handle,loader_property, value));

    status = LOADERFACTORY_GetLoader(loader_handle, &loader);
    if(status == GiM_OK)
    {
        GiM_DBG(("LOADERFACTORY_SetLoaderProperty :: loader_type = %s", GiMLOG_LoaderType(loader->loader_type)));
        switch(loader->loader_type)
        {
        case LOADER_SKIN:
            GiM_DBG(("LOADERFACTORY_SetLoaderProperty :: loader_type = LOADER_SKIN \t property =%d",loader_property));
            status = SKINLOADER_SetLoaderProperty((SKIN_LOADER*)(loader->loader),loader_property,value);
            break;

        case LOADER_SKIN_CATALOG:
            GiM_DBG(("LOADERFACTORY_SetLoaderProperty :: loader_type = LOADER_SKIN \t property =%d",loader_property));
            status = SKINCATALOGLOADER_SetProperty((SKIN_CATALOG_LOADER *)(loader->loader), loader_property, value);
            break;

        default:
            GiM_DBG(("LOADERFACTORY_SetLoaderProperty :: Invalid Loader Type"));
            status = GiM_ERROR;
            break;
        }
    }

    GiM_DBG(("LOADERFACTORY_SetLoaderProperty :: status =%s",GiMLOG_Status(status)));
    GiM_EXIT_DBG(("LOADERFACTORY_SetLoaderProperty()"));
    return status;
}


/*****************************************************************************
* Function: LOADERFACTORY_GetLoaderProperty                                *
*                                                                            *
* Description: Gets the loader property                                                             *
*                                                                            *
* Returns: GiM_OK   -- if successful                    *
*          GiM_ERROR -- if failed                       *
*                                                                            *
* Parameters:    _in_ ULONG loader_handle,              *
*           _in_ E_GiM_LOADER_PROPERTY loader_property             *
*                    _out_ ULONG* value                                                        *
*                                                                            *
******************************************************************************/
GiM_STATUS LOADERFACTORY_GetLoaderProperty(_in_ ULONG loader_handle,_in_ E_GiM_LOADER_PROPERTY loader_property,_out_ ULONG* value)
{
    GiM_STATUS  status  = GiM_ERROR;
    GiM_LOADER* loader  = NULL;

    GiM_ENTRY_DBG(("LoaderFactory_GetLoaderProperty()"));
    GiM_DBG(("LoaderFactory_GetLoaderProperty :: loader_handle =0x%x \t loader_property =%d \t &value = 0x%x",loader_handle,loader_property,value));

    if(value != NULL)
    {
        status = LOADERFACTORY_GetLoader(loader_handle,&loader);
        if(status == GiM_OK)
        {
            switch(loader->loader_type)
            {
                case LOADER_SKIN:
                    GiM_DBG(("LOADERFACTORY_GetLoaderProperty :: laoder_type = LOADER_SKIN \t property =%d",loader_property));
                    status = SKINLOADER_GetLoaderProperty((SKIN_LOADER*)(loader->loader),loader_property,value);
                    break;

                case LOADER_SKIN_CATALOG:
                    GiM_DBG(("LOADERFACTORY_GetLoaderProperty :: laoder_type = LOADER_SKIN_CATALOG \t property =%d",loader_property));
                    status = SKINCATALOGLOADER_GetLoaderProperty((SKIN_CATALOG_LOADER *)loader->loader, loader_property, value);
                    break;

                default:
                    GiM_DBG(("LOADERFACTORY_GetLoaderProperty :: Invalid Loader Type"));
                    status = GiM_ERROR;
                    break;
            }
        }
        GiM_DBG(("LOADERFACTORY_GetLoaderProperty :: status = %s \t value = 0x%x",GiMLOG_Status(status), *value));
    }

    GiM_EXIT_DBG(("LOADERFACTORY_GetLoaderProperty()"));

    return status;
}


/******************************************************************************
* Function: LOADERFACTORY_SetLoaderState                                      *
*                                                                             *
* Description: Updates state of the specified loader state to loader_state and*
*   notifies registered client(s) via callback about loader state change      *
*                                                                             *
* Returns:  GiM_OK -- Loader state updated successfully                       *
*           GiM_ERROR -- Not able to update loader state                      *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*             _in_ E_GiM_LOADER_STATE loader_state                            *
*                                                                             *
*******************************************************************************/
GiM_STATUS
LOADERFACTORY_SetLoaderState(_in_ ULONG loader_handle,_in_ E_GiM_LOADER_STATE loader_state)
{
    GiM_STATUS  status  = GiM_ERROR;

    GiM_LOADER* loader = NULL;

    GiM_ENTRY_DBG(("LOADERFACTORY_SetLoaderState()"));

    GiM_DBG(("LOADERFACTORY_SetLoaderState :: loader_handle =0x%x \t loader_state =%s",loader_handle,GiMLOG_LoaderState(loader_state)));

    status = LOADERFACTORY_GetLoader(loader_handle,&loader);
    if(status == GiM_OK)
    {
        loader->loader_state = loader_state;
        GiM_DBG(("LOADERFACTORY_SetLoaderState :: Notifying Loader state change loader_state = %s", GiMLOG_LoaderState(loader_state)));
        notifyLoaderStatus(loader_handle,loader_state);
    }
    else
    {
        GiM_ERROR_DBG(("LOADERFACTORY_SetLoaderState :: Invalid handle"));
    }

    GiM_DBG(("LOADERFACTORY_SetLoaderState :: status =%s", GiMLOG_Status(status)));

    GiM_EXIT_DBG(("LOADERFACTORY_SetLoaderState()"));

    return status;
}

/******************************************************************************
* Function: LOADERFACTORY_GetLoaderState                                      *
*                                                                             *
* Description: Gets current state of the specified loader                     *
*                                                                             *
* Returns:  GiM_OK -- Able to get the loader state                            *
*           GiM_ERROR -- Not able to get loader state                         *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*             _in_ E_GiM_LOADER_STATE loader_state                            *
*                                                                             *
*******************************************************************************/
GiM_STATUS
LOADERFACTORY_GetLoaderState(_in_ ULONG loader_handle,_out_ E_GiM_LOADER_STATE* loader_state)
{
    GiM_STATUS  status  = GiM_ERROR;

    GiM_LOADER* loader = NULL;

    GiM_ENTRY_DBG(("LOADERFACTORY_GetLoaderState()"));

    GiM_DBG(("LOADERFACTORY_GetLoaderState : loader_handle =0x%x",loader_handle));

    status = LOADERFACTORY_GetLoader(loader_handle,&loader);
    if(status == GiM_OK)
    {
        *loader_state = loader->loader_state;
    }

    GiM_DBG(("LOADERFACTORY_GetLoaderState : status =%s \t loader_state =%s",GiMLOG_Status(status), GiMLOG_LoaderState(*loader_state)));

    GiM_EXIT_DBG(("LOADERFACTORY_GetLoaderState()"));

    return status;
}

/******************************************************************************
* Function: LOADERFACTORY_GetLoaderList                                       *
*                                                                             *
* Description: Gets the loader list                                           *
*                                                                             *
* Returns:  GiM_LOADER_LIST*                                                  *
*                                                                             *
* Parameters: None                                                            *
*                                                                             *
*******************************************************************************/
GiM_LOADER_LIST_ENTRY*
LOADERFACTORY_GetLoaderList()
{
    return f_loader_list;
}

/******************************************************************************
* Function: LOADERFACTORY_PopulateFilteredLoadersList                                       *
*                                                                             *
* Description: Creates a list of applied loaders corresponding to given loader type         *
*                                                                             *
* Returns:  GiM_OK -- on success                            *
*           GiM_ERROR -- if failed                         *
*                                                                             *
* Parameters: _in_ E_GiM_LOADER loader_type                                                            *
*               _in_ E_GiM_LOADER_STATE loader_state
*               _out_ ULONG* filtered_loader_list                                                              *
*                                                                             *
*******************************************************************************/
GiM_STATUS LOADERFACTORY_PopulateFilteredLoadersList(_in_ E_GiM_LOADER loader_type, _in_ E_GiM_LOADER_STATE loader_state, _out_ ULONG* filtered_loader_list)
{
    GiM_STATUS status = GiM_OK;
    GiM_LOADER_LIST_ENTRY* loader_list_entry = NULL;
    SKIN_LOADER* skin_loader = NULL;
    SKIN_CATALOG_LOADER *skin_catalog_loader = NULL;
    UBYTE index = 0;

    GiM_ENTRY_DBG(("LOADERFACTORY_PopulateFilteredLoadersList()"));
    GiM_DBG(("LOADERFACTORY_PopulateFilteredLoadersList :: loader_type = %s", GiMLOG_LoaderType(loader_type)));

    loader_list_entry = LOADERFACTORY_GetLoaderList();

    while((loader_list_entry != NULL) && (status == GiM_OK))
    {
        if((loader_list_entry->gim_loader->loader_type == loader_type) &&
            ((loader_list_entry->gim_loader->loader_state & loader_state) == loader_list_entry->gim_loader->loader_state))
        {
            if(loader_type == LOADER_SKIN)
            {
                skin_loader = (SKIN_LOADER*)loader_list_entry->gim_loader->loader;
                if((skin_loader != NULL)&&
                    (skin_loader->skin_category < SKIN_MAX_CATEGORIES))
                {
                    GiM_DBG(("LOADERFACTORY_PopulateFilteredLoadersList :: loader_handle = %ld", loader_list_entry->gim_loader->loader_handle));
                    GiM_DBG(("LOADERFACTORY_PopulateFilteredLoadersList :: cfg_verson = %ld", skin_loader->skin_control.cfg_version));
                    index = LOADERFACTORY_GetIndexInSkinSequence(skin_loader->skin_category);
                    if(index < f_num_skin_categories)
                    {
                        filtered_loader_list[index] = loader_list_entry->gim_loader->loader_handle;
                    }
                    else
                    {
                        GiM_ERROR_DBG(("LOADERFACTORY_PopulateFilteredLoadersList :: Invalid Skin Category found in Loaders list"));
                        status = GiM_ERROR;
                    }
                }
                else
                {
                    GiM_ERROR_DBG(("LOADERFACTORY_PopulateFilteredLoadersList :: loader not of requested loader type"));
                    status = GiM_ERROR;
                }
            }
            else if(loader_type == LOADER_SKIN_CATALOG)
            {
                skin_catalog_loader = (SKIN_CATALOG_LOADER *)loader_list_entry->gim_loader->loader;
                if(skin_catalog_loader != NULL)
                {
                    filtered_loader_list[index++] = loader_list_entry->gim_loader->loader_handle;
                }
                else
                {
                    GiM_ERROR_DBG(("LOADERFACTORY_PopulateFilteredLoadersList :: Invalid Loader found in Loaders list"));
                    status = GiM_ERROR;
                }
            }
            else
            {
                GiM_ERROR_DBG(("LOADERFACTORY_PopulateFilteredLoadersList :: loader not of requested loader type"));
            }
        }
        loader_list_entry = (GiM_LOADER_LIST_ENTRY*)loader_list_entry->next;
    }

    GiM_DBG(("LOADERFACTORY_PopulateFilteredLoadersList :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("LOADERFACTORY_PopulateFilteredLoadersList()"));

    return status;
}


/******************************************************************************
* Function: LOADERFACTORY_GetIndexInSkinSequence                                       *
*                                                                             *
* Description: Gets the index in the Client configured skin sequence         *
*                                                                             *
* Returns: UBYTE     (index)                  *
*                                                                             *
* Parameters: _in_ E_GiM_SKIN_CATEGORY skin_category                        *
*                                                                             *
*******************************************************************************/
UBYTE LOADERFACTORY_GetIndexInSkinSequence(_in_ E_GiM_SKIN_CATEGORY skin_category)
{
    UBYTE iterator = 0;

    GiM_ENTRY_DBG(("LOADERFACTORY_GetIndexInSkinSequence()"));

    for(iterator = 0; iterator < f_num_skin_categories; iterator++)
    {
        if(f_skin_category_sequence[iterator] == skin_category)
        {
            break;
        }
    }

    GiM_DBG(("LOADERFACTORY_GetIndexInSkinSequence :: skin_category =%s Index = %d",GiMLOG_ProjectType(skin_category),iterator));
    GiM_EXIT_DBG(("LOADERFACTORY_GetIndexInSkinSequence()"));
    return iterator;
}


/******************************************************************************
* Function: LOADERFACTORY_GetMaxNumberOfSkins                                       *
*                                                                             *
* Description: Gets the number of applicable skins         *
*                                                                             *
* Returns:  UBYTE  (number of skins )                           *
*                                                                             *
* Parameters:                                                             *
*                                                                             *
*******************************************************************************/
UBYTE LOADERFACTORY_GetMaxNumberOfSkins(void)
{
    return f_num_skin_categories;
}

GiM_STATUS LOADERFACTORY_RemoveLoaderFromLoaderListEx1(_in_ ULONG cfg_version, ULONG girgit_action)
{

    GiM_STATUS  status      = GiM_ERROR;

    GiM_LOADER_LIST_ENTRY* currNode = f_loader_list;

    SKIN_LOADER  *skin_loader = NULL;

    GiM_ENTRY_DBG(("LoaderFactory_RemoveLoaderFromLoaderList()"));

    GiM_DBG(("LoaderFactory_RemoveLoaderFromLoaderList :: cfg_version =0x%x \t girgit_action =0x%x",cfg_version,girgit_action));

    while(currNode != NULL)
    {
        if ((currNode->gim_loader != NULL) && (currNode->gim_loader->loader_type == LOADER_SKIN) && (currNode->gim_loader->loader != NULL))
        {
            skin_loader = (SKIN_LOADER*)currNode->gim_loader->loader;

            if ((skin_loader->skin_control.cfg_version == cfg_version) && (skin_loader->skin_control.girgit_action == girgit_action))
            {
                GiM_DBG(("LOADERFACTORY_RemoveLoaderFromLoaderList :: Removing the skin loader"));
                status = LOADERFACTORY_RemoveLoaderFromLoaderList(currNode->gim_loader->loader_handle);
                break;
            }
        }
        currNode = (GiM_LOADER_LIST_ENTRY*) currNode->next;
    }

    return status;
}

void LOADERFACTORY_ClearLoaderList(void)
{
    GiM_LOADER_LIST_ENTRY* list_entry = NULL;
    GiM_LOADER_LIST_ENTRY* temp = NULL;
    RESOURCE_POOL_HANDLE resource_pool_handle = INVALID_RESOURCE_POOL_HANDLE;

    GiM_DBG(("LOADERFACTORY_ClearLoaderList :: "));

    GiMAPIGirgitManagerGetResourcePool(&resource_pool_handle);
    if(resource_pool_handle != INVALID_RESOURCE_POOL_HANDLE)
    {
        RPAPIFlushResourcePool(resource_pool_handle, RESOURCE_SCHEMA_FILTER_ALL);
    }

    list_entry = LOADERFACTORY_GetLoaderList();
    while(list_entry != NULL)
    {
        temp = (GiM_LOADER_LIST_ENTRY*)list_entry->next;
        LOADERFACTORY_RemoveLoaderFromLoaderList(list_entry->gim_loader->loader_handle);
        list_entry = temp;
    }

    GiM_DBG(("LOADERFACTORY_ClearLoaderList :: "));

}


/***************************************************************************************************
Static Functions
****************************************************************************************************/

static GiM_STATUS notifyLoaderStatus(_in_ ULONG loader_handle,_in_ E_GiM_LOADER_STATE loader_state)
{
    GiM_STATUS  status  = GiM_ERROR;

    GiM_DBG(("notifyLoaderStatus :: loader_handle = 0x%x \t loader_state = %s", loader_handle,GiMLOG_LoaderState(loader_state)));

    if(fp_loader_state_Cbk != NULL)
    {
        status = fp_loader_state_Cbk(loader_handle,loader_state);
    }
    else
    {
        GiM_ERROR_DBG(("LOADERFACTORY_SetLoaderState : Callback func not registered for loader state change"));
    }

    GiM_DBG(("notifyLoaderStatus :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS removeUnusedSkinLoaders(ULONG skin_type)
{
    GiM_STATUS  status  = GiM_ERROR;

    GiM_LOADER_LIST_ENTRY* currNode = f_loader_list;

    SKIN_LOADER  *skin_loader = NULL;

    while(currNode != NULL)
    {
        if ((currNode->gim_loader != NULL) && (currNode->gim_loader->loader_type == LOADER_SKIN) &&
            (currNode->gim_loader->loader_state == LOADER_STATE_NONE) && (currNode->gim_loader->loader != NULL))
        {
            skin_loader = (SKIN_LOADER*)currNode->gim_loader->loader;

            if ((skin_loader->skin_control.project_info.project_type == skin_type) &&
                ((skin_loader->skin_control.girgit_action == GIRGIT_ACTION_LOAD_THEME) ||(skin_loader->skin_control.girgit_action == GIRGIT_ACTION_LOAD_LANGUAGE_PACK)))
            {
                status = LOADERFACTORY_RemoveLoaderFromLoaderList(currNode->gim_loader->loader_handle);
            }
        }
        currNode = (GiM_LOADER_LIST_ENTRY*) currNode->next;
    }
    return status;
}

