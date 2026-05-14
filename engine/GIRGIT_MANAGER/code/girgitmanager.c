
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

#include <time.h>
#include <stdlib.h>

#ifdef FEATURE_SECURE_NVRAM_CLEAR
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "appbase.h"
#include "dvbsim.h"
#endif

/* Girgit */
#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"
#include "resourcepool.h"
#include "girgitmanager.h"
#include "girgitconfig.h"
#include "girgitcontrol.h"
#include "updatemanager.h"
#include "loaderfactory.h"
#include "skinloader.h"

#if (defined _DEBUG  || defined WIN32)
#define GiM_DBG(params)  GiM_GIRGITMANAGER_DBG(params)
#else
#define GiM_DBG(params)
#endif


UBYTE g_gim_comp_id = INVALID_COMP_ID;

static GIRGIT_MANAGER_STATE f_girgit_manager_state = {GIRGIT_MANAGER_STATE_INVALID};

static E_GIRGIT_HOUSEKEEPING_ACTIVITY f_housekeeping_activity_type = GIRGIT_HOUSEKEEPING_ACTIVITY_INVALID;

static void (*girgitResourcePoolStatusCallback)(_in_ int resourcePoolStatus);

static void (*girgitUpdateCallback)(_in_ ULONG loader_handle);

static void (*girgitSkinLoaderStatusCallback)(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status);

static void (*girgitThemeCatalogLoaderStatusCallback)(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfThemes);

static void (*girgitHouseKeepingLoaderStatusCallback)(_in_ ULONG loader_handle, _in_ int status);

static void (*girgitLanguagePackCatalogLoaderStatusCallback)(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfLanguagepacks);

/******************************************************************************
*                               Static Function Prototypes                    *
*******************************************************************************/

static GiM_STATUS initGirgitManagerState(void);

static void resetGirgitManagerState(void);

static void setState(E_GIRGIT_MANAGER_STATE girgit_state);

static void notifyGirgitResourcePoolStatus(_in_ int resourcePoolStatus);

static GiM_STATUS gimCallbackHandler(_in_ ULONG event, _in_ void * payload);

static GiM_STATUS HandleTimeNotification(void);

static void DumpCurrentGirgitManagerState(void);

static void validateEPGUpdateIntegrity(void);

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
GiM_STATUS GIRGITMANAGER_Init(void)
{
    GiM_STATUS status = GiM_ERROR;

    GiM_ENTRY_DBG(("GIRGITMANAGER_Init"));

    APPDebugRegisterCompXDebug("GirgitManager",&g_gim_comp_id);

    GiM_DBG(("GIRGITMANAGER_Init ::"));

    status = initGirgitManagerState();

    if(status == GiM_OK)
    {
        /* Register callback func with porting layer for event notifications */
        status  = GiM_RegisterEventHandlerCallback(gimCallbackHandler);
        GiM_DBG(("GIRGITMANAGER_Init :: GiM_RegisterEventHandlerCallback : status = %s",GiMLOG_Status(status)));

        status |= UPDATEMANAGER_Init();
        GiM_DBG(("GIRGITMANAGER_Init :: UPDATEMANAGER_Init : status = %s",GiMLOG_Status(status)));
    }

    /*UPDATEMANAGER_Init() is always Async */
    if(status != GiM_ASYNCHRONOUS)
    {
        GiM_ERROR_DBG(("GIRGITMANAGER_Init :: Unexpected Status = %s... Doing Unint",GiMLOG_Status(status)));
        GIRGITMANAGER_UnInit();
    }

    /* first time setting the seed for random generator(rand()) in GiMUtil_GetRandomNumber*/
    srand(time(0));

    GiM_DBG(("GIRGITMANAGER_Init :: status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("GIRGITMANAGER_Init"));
    return status;
}

/*******************************************************************************************************
Function    : GiMAPIUpdateManagerRegisterGirgitActivityStatusHandler

Description : Register Girgit Activity Status Handler

Parameters  : _in_ void (*handler)(_in_ int activity, _in_ int status)

Returns     :
********************************************************************************************************/
void GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(_in_ void (*handler)(_in_ int resourcePoolStatus))
{
    girgitResourcePoolStatusCallback =  handler;
    GiM_DBG(("GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler :: girgitResourcePoolStatusCallback = 0x%X",girgitResourcePoolStatusCallback));
}


/*******************************************************************************************************
Function    : GiMAPIUpdateManagerRegisterGirgitUpdateHandler

Description : Register Girgit Update Handler

Parameters  : _in_ void (*handler)(_in_ int updateID)

Returns     :
********************************************************************************************************/
void GiMAPIGirgitManagerRegisterGirgitUpdateHandler(_in_ void (*handler)(_in_ ULONG updateID))
{
    girgitUpdateCallback =  handler;
    GiM_DBG(("GiMAPIGirgitManagerRegisterGirgitUpdateHandler :: girgitUpdateCallback = 0x%X",girgitUpdateCallback));
}

/*****************************************************************************
* Function:                                                                  *
*                                                                            *
* Description:                                                               *
*                                                                            *
*                                                                            *
* Returns:                                                                   *
*                                                                            *
*                                                                            *
* Parameters:                                                                *
*                                                                            *
******************************************************************************/
void GiMAPIGirgitManagerRegisterSkinLoaderStatusHandler(_in_ void (*handler)(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status))
{
    girgitSkinLoaderStatusCallback = handler;
    GiM_DBG(("GiMAPIGirgitManagerRegisterSkinLoaderStatusHandler :: girgitSkinLoaderStatusCallback = 0x%X",girgitSkinLoaderStatusCallback));
}

/*****************************************************************************
* Function:                                                                  *
*                                                                            *
* Description:                                                               *
*                                                                            *
*                                                                            *
* Returns:                                                                   *
*                                                                            *
*                                                                            *
* Parameters:                                                                *
*                                                                            *
******************************************************************************/
void GiMAPIGirgitManagerRegisterThemeCatalogLoaderStatusHandler(_in_ void (*handler)(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfThemes))
{
    GiM_LOADER_LIST_ENTRY           *loader_list_entry          = NULL;

    girgitThemeCatalogLoaderStatusCallback = handler;

    if(girgitThemeCatalogLoaderStatusCallback == NULL)
    {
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
    GiM_DBG(("GiMAPIGirgitManagerRegisterThemeCatalogLoaderStatusHandler :: girgitThemeCatalogLoaderStatusCallback = 0x%X",girgitThemeCatalogLoaderStatusCallback));
}

/*****************************************************************************
* Function:                                                                  *
*                                                                            *
* Description:                                                               *
*                                                                            *
*                                                                            *
* Returns:                                                                   *
*                                                                            *
*                                                                            *
* Parameters:                                                                *
*                                                                            *
******************************************************************************/
void GiMAPIGirgitManagerRegisterHouseKeepingLoaderStatusHandler(_in_ void (*handler)(_in_ ULONG loader_handle, _in_ int status))
{
    girgitHouseKeepingLoaderStatusCallback = handler;
    GiM_DBG(("GiMAPIGirgitManagerRegisterHouseKeepingLoaderStatusHandler :: girgitHouseKeepingLoaderStatusCallback = 0x%X",girgitHouseKeepingLoaderStatusCallback));
}

/*****************************************************************************
* Function:                                                                  *
*                                                                            *
* Description:                                                               *
*                                                                            *
*                                                                            *
* Returns:                                                                   *
*                                                                            *
*                                                                            *
* Parameters:                                                                *
*                                                                            *
******************************************************************************/
void GiMAPIGirgitManagerRegisterLanguagePackCatalogLoaderStatusHandler(_in_ void (*handler)(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfLanguagepacks))
{
    GiM_LOADER_LIST_ENTRY           *loader_list_entry          = NULL;

    girgitLanguagePackCatalogLoaderStatusCallback = handler;

    if(girgitLanguagePackCatalogLoaderStatusCallback == NULL)
    {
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
    GiM_DBG(("GiMAPIGirgitManagerRegisterLanguagePackCatalogLoaderStatusHandler :: girgitLanguagePackCatalogLoaderStatusCallback = 0x%X",girgitLanguagePackCatalogLoaderStatusCallback));
}

/*******************************************************************************************************
Function    : GiMAPIUpdateManagerGetResourcePool

Description : Get the active resource pool

Parameters  : _out_ ULONG* resource_pool_handle

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
*******************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerGetResourcePool(ULONG* resource_pool_handle)
{
    GiM_STATUS  status  = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerGetResourcePool()"));

    GiM_DBG(("GiMAPIGirgitManagerGetResourcePool ::"));

    GiM_DBG(("GiMAPIGirgitManagerGetResourcePool :: &resource_pool_handle =0x%X",resource_pool_handle));

    DumpCurrentGirgitManagerState();

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if(resource_pool_handle != NULL)
        {
            if(f_girgit_manager_state.resource_pool_status == GIRGIT_RP_READY)
            {
                *resource_pool_handle = GIRGITMANAGER_GetResourcePool();
                GiM_DBG(("GiMAPIGirgitManagerGetResourcePool() :: resource_pool_handle = 0x%x",*resource_pool_handle));
                status = GiM_OK;
            }
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerGetResourcePool :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_INVALID)
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerGetResourcePool :: GiM State is INVALID"));
        status = GiM_FATAL;
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerGetResourcePool :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }

    GiM_DBG(("GiMAPIGirgitManagerGetResourcePool :: Status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("GiMAPIGirgitManagerGetResourcePool()"));

    return status;
}

/*******************************************************************************************************
Function    : GiMAPIUpdateManagerLoadUpdate

Description : Loads an update

Parameters  : _in_ ULONG update_handle

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerLoadUpdate(ULONG update_handle)
{
    GiM_STATUS      status  = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerLoadUpdate()"));

    GiM_DBG(("GiMAPIGirgitManagerLoadUpdate ::"));

    GiM_DBG(("GiMAPIGirgitManagerLoadUpdate :: update_handle =0x%x",update_handle));

    DumpCurrentGirgitManagerState();

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if(update_handle != GiM_INVALID_HANDLE)
        {
            status = UPDATEMANAGER_LoadUpdate(update_handle);

            if(status == GiM_ASYNCHRONOUS)
            {
                setState(GIRGIT_MANAGER_STATE_READY);
            }
            else
            {
                GiM_ERROR_DBG(("GiMAPIGirgitManagerLoadUpdate :: UPDATEMANAGER_LoadUpdate Not Started"));
            }
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerLoadUpdate :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerLoadUpdate :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }

    GiM_DBG(("GiMAPIGirgitManagerLoadUpdate :: status = %s", GiMLOG_Status(status)));

    DumpCurrentGirgitManagerState();

    GiM_EXIT_DBG(("GiMAPIGirgitManagerLoadUpdate()"));
    return status;
}

/*******************************************************************************************************
Function    : GiMAPIUpdateManagerUnoadUpdates

Description : Unloads an update

Parameters  : _in_ ULONG update_handle

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerUnLoadUpdate(ULONG update_handle)
{
    GiM_STATUS      status  = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerUnLoadUpdate()"));

    GiM_DBG(("GiMAPIGirgitManagerUnLoadUpdate ::"));

    GiM_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: update_handle =0x%x",update_handle));

    DumpCurrentGirgitManagerState();

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if(update_handle != GiM_INVALID_HANDLE)
        {
            GiM_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: Unloading Update...."));

            status = UPDATEMANAGER_UnLoadUpdate(update_handle);

            if(status == GiM_ASYNCHRONOUS)
            {
              setState(GIRGIT_MANAGER_STATE_READY);
            }
            else
            {
              GiM_ERROR_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: UPDATEMANAGER_UnLoadUpdate Not Started"));
            }
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else if((f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_BUSY) && UPDATEMANAGER_IsAbortLoadAllowed(update_handle))
    {
        if(update_handle != GiM_INVALID_HANDLE)
        {
            GiM_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: Aboart Load...."));

            status = UPDATEMANAGER_UnLoadUpdate(update_handle);
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }

    GiM_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: status = %s", GiMLOG_Status(status)));

    DumpCurrentGirgitManagerState();

    GiM_EXIT_DBG(("GiMAPIGirgitManagerUnLoadUpdate()"));
    return status;

}

/*******************************************************************************************************
Function    : GiMAPIUpdateManagerRefreshGirgitResourcePool

Description : Refreshes the resource pool

Parameters  : _in_ REFRESH_REASON* refresh_reason

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerHandleHouseKeepingActivity(HOUSEKEEPING_ACTIVITY* housekeeping_activity)
{
    GiM_STATUS status = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerHandleHouseKeepingActivity()"));

    GiM_DBG(("GiMAPIGirgitManagerHandleHouseKeepingActivity ::"));

    GiM_DBG(("GiMAPIGirgitManagerHandleHouseKeepingActivity :: housekeeping_activity =0x%X",housekeeping_activity));

    DumpCurrentGirgitManagerState();

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if(housekeeping_activity != NULL)
        {
            status = UPDATEMANAGER_HandleHouseKeepingActivity(housekeeping_activity);

            if(status == GiM_ASYNCHRONOUS)
            {
              f_housekeeping_activity_type = housekeeping_activity->activity;
              setState(GIRGIT_MANAGER_STATE_READY);
            }
            else
            {
              GiM_ERROR_DBG(("GiMAPIGirgitManagerHandleHouseKeepingActivity :: UPDATEMANAGER_HandleHouseKeepingActivity Not Started"));
                /*Check for LP updates*/
                if(housekeeping_activity->activity == GIRGIT_HOUSEKEEPING_ACTIVITY_HANDLE_PENDING_UPDATES)
                {
                    if((GiM_GetLanguagePackUpdateFlag() == FALSE) && (UPDATEMANAGER_HandleSkinUpdates() == GiM_ASYNCHRONOUS))
                    {
                        setState(GIRGIT_MANAGER_STATE_READY);
                    }
                }
            }
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerHandleHouseKeepingActivity :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerHandleHouseKeepingActivity :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }

    GiM_DBG(("GiMAPIGirgitManagerHandleHouseKeepingActivity :: status = %s", GiMLOG_Status(status)));

    DumpCurrentGirgitManagerState();

    GiM_EXIT_DBG(("GiMAPIGirgitManagerHandleHouseKeepingActivity()"));
    return status;

}

/*******************************************************************************************************
Function    : GiMAPIGirgitManagerLoadThemeCatalog

Description : Load the theme catalog

Parameters  : _in_ ULONG loader_handle

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
*******************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerLoadThemeCatalog(_in_ ULONG loader_handle)
{
    GiM_STATUS      status  = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerLoadThemeCatalog()"));

    GiM_DBG(("GiMAPIGirgitManagerLoadThemeCatalog ::"));

    GiM_DBG(("GiMAPIGirgitManagerLoadThemeCatalog :: update_handle =0x%X",loader_handle));

    DumpCurrentGirgitManagerState();

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if(loader_handle != GiM_INVALID_HANDLE)
        {
            status = UPDATEMANAGER_LoadSkinCatalog(loader_handle,SKIN_DERIVED_THEME);

            if(status == GiM_ASYNCHRONOUS)
            {
              setState(GIRGIT_MANAGER_STATE_READY);
            }
            else
            {
              GiM_ERROR_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: UPDATEMANAGER_LoadSkinCatalog Not Started"));
            }
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerLoadThemeCatalog :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerLoadThemeCatalog :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }

    GiM_DBG(("GiMAPIGirgitManagerLoadThemeCatalog :: status = %s", GiMLOG_Status(status)));

    DumpCurrentGirgitManagerState();

    GiM_EXIT_DBG(("GiMAPIGirgitManagerLoadThemeCatalog()"));
    return status;
}

/*******************************************************************************************************
Function    : GiMAPIGirgitManagerUnloadThemeCatalog

Description : Unload the theme catalog

Parameters  : _in_ ULONG loader_handle

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
*******************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerUnloadThemeCatalog(_in_ ULONG loader_handle)
{
    GiM_STATUS      status  = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerUnloadThemeCatalog()"));

    GiM_DBG(("GiMAPIGirgitManagerUnloadThemeCatalog ::"));

    GiM_DBG(("GiMAPIGirgitManagerUnloadThemeCatalog :: loader_handle =0x%X",loader_handle));

    DumpCurrentGirgitManagerState();

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if(loader_handle != GiM_INVALID_HANDLE)
        {
            status = UPDATEMANAGER_UnloadSkinCatalog(loader_handle,SKIN_DERIVED_THEME);

            if(status == GiM_ASYNCHRONOUS)
            {
              setState(GIRGIT_MANAGER_STATE_READY);
            }
            else
            {
              GiM_ERROR_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: UPDATEMANAGER_UnloadSkinCatalog Not Started"));
            }
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerUnloadThemeCatalog :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else if((f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_BUSY) && UPDATEMANAGER_IsAbortLoadAllowed(loader_handle))
    {
        if(loader_handle != GiM_INVALID_HANDLE)
        {
            GiM_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: Aboart Load...."));

            status = UPDATEMANAGER_UnloadSkinCatalog(loader_handle,SKIN_DERIVED_THEME);
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerUnLoadUpdate :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }

    GiM_DBG(("GiMAPIGirgitManagerUnloadThemeCatalog :: status = %s", GiMLOG_Status(status)));

    DumpCurrentGirgitManagerState();

    GiM_EXIT_DBG(("GiMAPIGirgitManagerUnloadThemeCatalog()"));
    return status;
}

/*******************************************************************************************************
Function    : GiMAPIGirgitManagerLoadLanguagePackCatalog

Description : Load the LP catalog

Parameters  : _in_ ULONG loader_handle

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
*******************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerLoadLanguagePackCatalog(_in_ ULONG loader_handle)
{
    GiM_STATUS      status  = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerLoadLanguagePackCatalog()"));

    GiM_DBG(("GiMAPIGirgitManagerLoadLanguagePackCatalog ::"));

    GiM_DBG(("GiMAPIGirgitManagerLoadLanguagePackCatalog :: update_handle =0x%X",loader_handle));

    DumpCurrentGirgitManagerState();

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if(loader_handle != GiM_INVALID_HANDLE)
        {
            status = UPDATEMANAGER_LoadSkinCatalog(loader_handle,SKIN_LANGUAGE_PACK);

            if(status == GiM_ASYNCHRONOUS)
            {
              setState(GIRGIT_MANAGER_STATE_READY);
            }
            else
            {
              GiM_ERROR_DBG(("GiMAPIGirgitManagerLoadLanguagePackCatalog :: UPDATEMANAGER_LoadSkinCatalog Not Started"));
            }
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerLoadLanguagePackCatalog :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerLoadLanguagePackCatalog :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }

    GiM_DBG(("GiMAPIGirgitManagerLoadLanguagePackCatalog :: status = %s", GiMLOG_Status(status)));

    DumpCurrentGirgitManagerState();

    GiM_EXIT_DBG(("GiMAPIGirgitManagerLoadLanguagePackCatalog()"));
    return status;
}

/*******************************************************************************************************
Function    : GiMAPIGirgitManagerUnloadLanguagePackCatalog

Description : Unload the LP catalog

Parameters  : _in_ ULONG loader_handle

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
*******************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerUnloadLanguagePackCatalog(_in_ ULONG loader_handle)
{
    GiM_STATUS      status  = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerUnloadLanguagePackCatalog()"));

    GiM_DBG(("GiMAPIGirgitManagerUnloadLanguagePackCatalog ::"));

    GiM_DBG(("GiMAPIGirgitManagerUnloadLanguagePackCatalog :: loader_handle =0x%X",loader_handle));

    DumpCurrentGirgitManagerState();

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if(loader_handle != GiM_INVALID_HANDLE)
        {
            status = UPDATEMANAGER_UnloadSkinCatalog(loader_handle,SKIN_LANGUAGE_PACK);

            if(status == GiM_ASYNCHRONOUS)
            {
              setState(GIRGIT_MANAGER_STATE_READY);
            }
            else
            {
              GiM_ERROR_DBG(("GiMAPIGirgitManagerUnloadLanguagePackCatalog :: UPDATEMANAGER_UnloadSkinCatalog Not Started"));
            }
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerUnloadLanguagePackCatalog :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else if((f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_BUSY) && UPDATEMANAGER_IsAbortLoadAllowed(loader_handle))
    {
        if(loader_handle != GiM_INVALID_HANDLE)
        {
            GiM_DBG(("GiMAPIGirgitManagerUnloadLanguagePackCatalog :: Aboart Load...."));

            status = UPDATEMANAGER_UnloadSkinCatalog(loader_handle,SKIN_LANGUAGE_PACK);
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerUnloadLanguagePackCatalog :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerUnloadLanguagePackCatalog :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }

    GiM_DBG(("GiMAPIGirgitManagerUnloadLanguagePackCatalog :: status = %s", GiMLOG_Status(status)));

    DumpCurrentGirgitManagerState();

    GiM_EXIT_DBG(("GiMAPIGirgitManagerUnloadLanguagePackCatalog()"));
    return status;
}

BOOLEAN GiMAPIGirgitManagerIsTunerRequiredForActivity(HOUSEKEEPING_ACTIVITY* housekeeping_activity)
{
    BOOLEAN isTunerRequired = FALSE;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerIsTunerRequiredForActivity()"));

    GiM_DBG(("GiMAPIGirgitManagerIsTunerRequiredForActivity ::"));

    GiM_DBG(("GiMAPIGirgitManagerIsTunerRequiredForActivity :: housekeeping_activity =0x%X",housekeeping_activity));

    DumpCurrentGirgitManagerState();

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if(housekeeping_activity != NULL)
        {
            isTunerRequired = UPDATEMANAGER_IsTunerRequiredForActivity(housekeeping_activity);
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerIsTunerRequiredForActivity :: Invalid Input"));
        }
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerIsTunerRequiredForActivity :: GiM is currently busy... try later"));
    }

    GiM_DBG(("GiMAPIGirgitManagerIsTunerRequiredForActivity :: isTunerRequired = %s",GiMLOG_BooleanStatus(isTunerRequired)));

    DumpCurrentGirgitManagerState();

    GiM_EXIT_DBG(("GiMAPIGirgitManagerIsTunerRequiredForActivity()"));

    return isTunerRequired;
}

/*******************************************************************************************************
Function    : GiMAPIUpdateManagerChangeUpdateMode

Description : Changes the Update Mode

Parameters  : _in_ ULONG update_handle

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
********************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerChangeUpdateMode(ULONG update_handle, UBYTE update_mode)
{
    GiM_STATUS status = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIUpdateManagerChangeUpdateMode()"));

    GiM_DBG(("GiMAPIGirgitManagerChangeUpdateMode ::"));

    GiM_DBG(("GiMAPIGirgitManagerChangeUpdateMode :: update_handle =0x%X\t update_mode = %s",update_handle,GiMLOG_UpdateMode(update_mode)));

    DumpCurrentGirgitManagerState();

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if(update_handle != GiM_INVALID_HANDLE)
        {
            status = UPDATEMANAGER_ChangeUpdateMode(update_handle,update_mode);
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerChangeUpdateMode :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerChangeUpdateMode :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }

    GiM_DBG(("GiMAPIUpdateManagerChangeUpdateMode :: status = %s", GiMLOG_Status(status)));

    DumpCurrentGirgitManagerState();

    GiM_EXIT_DBG(("GiMAPIUpdateManagerChangeUpdateMode()"));
    return status;
}

/*******************************************************************************************************
Function    : GiMAPIGirgitManagerIsTunerRequiredForLoadingThemeCatalog

Description : Get the theme catalog Loader

Parameters  : none

Returns     : TRUE if Tuner is required
                else FALSE
*******************************************************************************************************/
BOOLEAN GiMAPIGirgitManagerIsTunerRequiredForThemeCatalogFetch(void)
{
    BOOLEAN     is_tuner_required = FALSE;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerIsTunerRequiredForThemeCatalogFetch()"));

    GiM_DBG(("GiMAPIGirgitManagerIsTunerRequiredForThemeCatalogFetch ::"));

    is_tuner_required = UPDATEMANAGER_IsTunerRequiredForSkinCatalogFetch(SKIN_DERIVED_THEME);

    GiM_DBG(("GiMAPIGirgitManagerIsTunerRequiredForThemeCatalogFetch :: is_tuner_required = %s",GiMLOG_BooleanStatus(is_tuner_required)));

    GiM_EXIT_DBG(("GiMAPIGirgitManagerIsTunerRequiredForThemeCatalogFetch()"));

    return is_tuner_required;
}

/*******************************************************************************************************
Function    : GiMAPIGirgitManagerIsTunerRequiredForLanguagePackCatalogFetch

Description : Get the LP catalog Loader

Parameters  : none

Returns     : TRUE if Tuner is required
                else FALSE
*******************************************************************************************************/
BOOLEAN GiMAPIGirgitManagerIsTunerRequiredForLanguagePackCatalogFetch(void)
{
    BOOLEAN     is_tuner_required = FALSE;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerIsTunerRequiredForLanguagePackCatalogFetch()"));

    GiM_DBG(("GiMAPIGirgitManagerIsTunerRequiredForLanguagePackCatalogFetch ::"));

    is_tuner_required = UPDATEMANAGER_IsTunerRequiredForSkinCatalogFetch(SKIN_LANGUAGE_PACK);

    GiM_DBG(("GiMAPIGirgitManagerIsTunerRequiredForLanguagePackCatalogFetch :: is_tuner_required = %s",GiMLOG_BooleanStatus(is_tuner_required)));

    GiM_EXIT_DBG(("GiMAPIGirgitManagerIsTunerRequiredForLanguagePackCatalogFetch()"));

    return is_tuner_required;
}

/*******************************************************************************************************
Function    : GiMAPIUpdateManagerGetThemeCatalog

Description : Get the theme catalog

Parameters  : _out_ GIRGIT_THEME_CATALOG *theme_control

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
*******************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerGetThemeCatalog(_out_ GIRGIT_THEME_CATALOG *theme_catalog)
{
    GiM_STATUS   status        = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerGetThemeCatalog()"));

    GiM_DBG(("GiMAPIGirgitManagerGetThemeCatalog ::"));

    GiM_DBG(("GiMAPIGirgitManagerGetThemeCatalog :: theme_control =0x%x",theme_catalog));

    DumpCurrentGirgitManagerState();

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if(theme_catalog != NULL)
        {
            status = UPDATEMANAGER_GetThemeCatalog(theme_catalog);
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerGetThemeCatalog :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerGetThemeCatalog :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }

    GiM_DBG(("GiMAPIGirgitManagerGetThemeCatalog :: GirgitManager State = %d \t status = %s",f_girgit_manager_state.gim_state,GiMLOG_Status(status)));

    GiM_EXIT_DBG(("GiMAPIGirgitManagerGetThemeCatalog()"));

    return status;
}

/*******************************************************************************************************
Function    : GiMAPIGirgitManagerGetLanguagePackCatalog

Description : Get the lp catalog

Parameters  : _out_ GIRGIT_LANGUAGEPACK_CATALOG *languagepack_catalog

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
*******************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerGetLanguagePackCatalog(_out_ GIRGIT_LANGUAGEPACK_CATALOG *languagepack_catalog)
{
    GiM_STATUS   status        = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerGetLanguagePackCatalog()"));

    GiM_DBG(("GiMAPIGirgitManagerGetLanguagePackCatalog ::"));

    GiM_DBG(("GiMAPIGirgitManagerGetLanguagePackCatalog :: languagepack_catalog =0x%x",languagepack_catalog));

    DumpCurrentGirgitManagerState();

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if(languagepack_catalog != NULL)
        {
            status = UPDATEMANAGER_GetLanguagePackCatalog(languagepack_catalog);
        }
        else
        {
            GiM_ERROR_DBG(("GiMAPIGirgitManagerGetLanguagePackCatalog :: Invalid Input"));
            status = GiM_INVALID_ARG;
        }
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerGetLanguagePackCatalog :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }

    GiM_DBG(("GiMAPIGirgitManagerGetLanguagePackCatalog :: GirgitManager State = %d \t status = %s",f_girgit_manager_state.gim_state,GiMLOG_Status(status)));

    GiM_EXIT_DBG(("GiMAPIGirgitManagerGetLanguagePackCatalog()"));

    return status;
}

/*******************************************************************************************************
Function    : GiMAPIGirgitManagerGetDiagnostics

Description : Get the du diagnostics data

Parameters  : _out_ void *du_diagnostics_data

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
*******************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerGetDiagnostics(_out_ GiM_DIAGNOSTICS *gim_diagnostics)
{
    GiM_STATUS         status            = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerGetDiagnostics()"));
    GiM_DBG(("GiMAPIGirgitManagerGetDiagnostics :: gim_diagnostics = 0x%x", gim_diagnostics));

    if(gim_diagnostics != NULL)
    {
        gim_diagnostics->gim_cfg_info = f_girgit_manager_state.cfg_info;
        status = UPDATEMANAGER_GetSkinDiagnostics(gim_diagnostics->skin_diags);
    }

    GiM_DBG(("GiMAPIGirgitManagerGetDiagnostics :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("GiMAPIGirgitManagerGetDiagnostics()"));

    return status;
}

/*******************************************************************************************************
Function    : GiMAPIGirgitManagerCreateLoader

Description :

Parameters  :

Returns     :

*******************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerCreateLoader(ULONG loader_type, ULONG project_type, UBYTE *path, GIRGIT_LOADER *gim_loader)
{
    GiM_STATUS status = GiM_ERROR;
    GiM_LOADER *loader = NULL;
    GIRGIT_CONTROL girgit_control = {0};
    GiM_ISO639 lang_code = {{'e','n','g'}};

    if((path != NULL) && (gim_loader != NULL))
    {
        if((loader_type == LOADER_SKIN) && (project_type == GIRGIT_PROJECT_ODU))
        {
            girgit_control.type = GIRGIT_CONTROL_SKIN;
            girgit_control.control.skin_control.girgit_action = GIRGIT_ACTION_LOAD_THEME;
            girgit_control.control.skin_control.update_mode  = GIRGIT_UPDATE_MODE_FORCE;
            GiM_MemCpy(girgit_control.control.skin_control.lang_code.lang,lang_code.lang,sizeof(GiM_ISO639));
            girgit_control.control.skin_control.image_mirror_type = 0;
            girgit_control.control.skin_control.project_info.resolution_modified = GIRGITMANAGER_GetCurrentResolution() &(~RESOLUTION_COMMON);
            girgit_control.control.skin_control.project_info.project_type = (UBYTE)project_type;
            girgit_control.control.skin_control.project_info.start_time= 0;
            girgit_control.control.skin_control.project_info.end_time= 0x7FFFFFFF;
            girgit_control.control.skin_control.girgit_locator.mode = GIRGIT_LOCATE_MODE_URI_REF;
            girgit_control.control.skin_control.girgit_locator.loc.uri.uriLen = (UBYTE)(GiM_MAX_URI_SIZE-1);
            status = GiM_MemCpy(girgit_control.control.skin_control.girgit_locator.loc.uri.URI,
                            path,girgit_control.control.skin_control.girgit_locator.loc.uri.uriLen);
            status |= GIRGITMANAGER_GetGID(&(girgit_control.control.skin_control.project_info.project_id),
                                    &(girgit_control.control.skin_control.project_info.project_version));

            if(status == GiM_OK)
            {
                status = LOADERFACTORY_CreateLoader(loader_type,&girgit_control,&loader);
                if(status == GiM_OK)
                {
                   status = GiMAPIGirgitManagerGetLoader(loader->loader_handle,gim_loader);
                }
            }
        }
    }
    return status;
 }

/*******************************************************************************************************
Function    : GiMAPIGirgitManagerGetLoader

Description :

Parameters  :

Returns     :
*******************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerGetLoader(ULONG loader_handle, GIRGIT_LOADER *gim_loader)
{
    GiM_STATUS status = GiM_ERROR;
    GiM_LOADER *loader = NULL;

    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        if ((gim_loader != NULL) && (loader_handle != GiM_INVALID_HANDLE))
        {
            status = LOADERFACTORY_GetLoader(loader_handle,&loader);

            if(status == GiM_OK)
            {
                gim_loader->loader_type = loader->loader_type;
                gim_loader->loader_handle = loader->loader_handle;
                gim_loader->loader_state = loader->loader_state;
                gim_loader->is_tuner_required = loader->is_tuner_required;

                if(loader->loader_type == LOADER_SKIN)
                {
                    gim_loader->loader.skin_loader.girgit_action = ((SKIN_LOADER*)(loader->loader))->skin_control.girgit_action;
                    gim_loader->loader.skin_loader.update_mode = ((SKIN_LOADER*)(loader->loader))->skin_control.update_mode;
                }
            }
        }
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerGetLoader :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }

    return status;
}

/*******************************************************************************************************
Function    : GiMAPIGirgitManagerRemoveLoader

Description :

Parameters  :

Returns     :
*******************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerRemoveLoader(ULONG loader_handle)
{
    GiM_STATUS status = GiM_ERROR;

    GiM_DBG(("GiMAPIGirgitManagerRemoveLoader ::"));
    if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
    {
        status =  LOADERFACTORY_RemoveLoaderFromLoaderList(loader_handle);
    }
    else
    {
        GiM_ERROR_DBG(("GiMAPIGirgitManagerGetLoader :: GiM is currently busy... try later"));
        status = GiM_BUSY;
    }
    return status;
}

/*******************************************************************************************************
Function    : GiMAPIGirgitManagerGetEpgUpdateAppUrl

Description : Checks if there is any EPG Update available and if available returns the App (Fdr) URL

Parameters  : None

Returns     :   - App URL (e.g. "ffs://TestApp.fdr") if Fdr is present in the EPG Update.
                - NULL, if no EPG Update is available, or if Fdr is not present in the EPG Update.
*******************************************************************************************************/
GiM_STATUS GiMAPIGirgitManagerGetEpgUpdateAppUrl(UBYTE* app_url)
{
    GiM_STATUS status = GiM_ERROR;

    GiM_ENTRY_DBG(("GiMAPIGirgitManagerGetEpgUpdateAppUrl()"));

    if(app_url !=NULL) {

        GiM_MemSet(app_url,0,GiM_MAX_URI_SIZE); 
        status = UPDATEMANAGER_GetEpgUpdateInfo(&f_girgit_manager_state.gim_epg_update_info);
        if(status == GiM_OK) {
            status = GiM_StrCpy(app_url,(const UBYTE*)f_girgit_manager_state.gim_epg_update_info.app_url);
        }
        GiM_DBG(("GiMAPIGirgitManagerGetEpgUpdateAppUrl :: status:%d, app_url: %s", status, app_url));
    }

    GiM_EXIT_DBG(("GiMAPIGirgitManagerGetEpgUpdateAppUrl()"));
    
    return status;
}


/*******************************************************************************************************
Function    : GiMAPIGirgitManagerGetEpgUpdateAppInfo

Description : Checks if there is any EPG Update available and if available returns the App (Fdr) URL

Parameters  : _in_ app_url - The Epg Update Url for which the EPG Update Info is needed
              _out_ gim_epg_update_info

Returns     :   GiM_STATUS
*******************************************************************************************************/

GiM_STATUS GiMAPIGirgitManagerGetEpgUpdateAppInfo(_in_ UBYTE* app_url, _out_ GiM_EPG_UDPATE_INFO *gim_epg_update_info)
{
    GiM_STATUS status = GiM_ERROR;
    BOOLEAN is_same = FALSE;
    GiM_ENTRY_DBG(("GiMAPIGirgitManagerGetEpgUpdateAppInfo()"));
    if(app_url != NULL && gim_epg_update_info != NULL)
    {
        status = GiM_StrCmp(app_url,(const UBYTE*)f_girgit_manager_state.gim_epg_update_info.app_url,&is_same);
        if(status == GiM_OK && is_same) {
            status = GiM_MemCpy((void*)gim_epg_update_info,(void*)&f_girgit_manager_state.gim_epg_update_info,sizeof(GiM_EPG_UDPATE_INFO));
        }else {
            status = ERROR;
            GiM_ERROR_DBG(("GiMAPIGirgitManagerGetEpgUpdateAppInfo :: status: %d, is_same:%d", status, is_same));
        }   
    }

    GiM_DBG(("GiMAPIGirgitManagerGetEpgUpdateAppInfo :: status: %d", status));

    GiM_EXIT_DBG(("GiMAPIGirgitManagerGetEpgUpdateAppInfo()"));
    
    return status;
}


void GiMAPIGirgitManagerHandleEPGUpdateAppLoadError(void) 
{
    GiM_ENTRY_DBG(("GiMAPIGirgitManagerHandleEPGUpdateAppLoadError()"));
    
    UPDATEMANAGER_HandleEPGUpdateAppLoadError();

    GiM_EXIT_DBG(("GiMAPIGirgitManagerHandleEPGUpdateAppLoadError()"));
}

/*******************************************************************************************************
Internal Functions
********************************************************************************************************/

/*******************************************************************************************************
Function    : notifyActivityStatus

Description : Notify Activity Status to Application

Parameters  : _in_ int activity
_in_ int status

********************************************************************************************************/
GiM_STATUS GIRGITMANAGER_NotifyUpdate(_in_ ULONG loader_handle)
{
    GiM_STATUS status = GiM_ERROR;

    GiM_DBG(("GIRGITMANAGER_NotifyUpdate :: loader_handle = 0x%x \t girgitUpdateCallback=0x%x",loader_handle,girgitUpdateCallback));

    if(girgitUpdateCallback != NULL)
    {
        GiM_DBG(("GIRGITMANAGER_NotifyUpdate :: Notifying Update..."));
        girgitUpdateCallback(loader_handle);
        status = GiM_OK;
    }
    else
    {
        GiM_ERROR_DBG(("GIRGITMANAGER_NotifyUpdate :: Unable to Notify as there is no callback registered"));
    }

    return status;
}

void GIRGITMANAGER_NotifySkinLoaderStatus(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status)
{
    GiM_DBG(("GIRGITMANAGER_NotifySkinLoaderStatus :: loader_handle = 0x%x \t loaderAction=%s \t status = %s",
        loader_handle,GiMLOG_UpdateAction(loaderAction),GiMLOG_GiMStatus(status)));

    GiM_DBG(("GIRGITMANAGER_NotifySkinLoaderStatus :: girgitSkinLoaderStatusCallback = 0x%x",girgitSkinLoaderStatusCallback));
	
	/* Once Girgit Manager is initialized, check for the integrity (explained below) of EPG Update, if available.
	 *	- If the current Application (fdr) loaded by Mchai is the EPG Update Application, then check whether
	 *	  the complete EPG Update (binaries + Fdr) is loaded successfully by Girgit Manager.
	 *	- If not, it means that the existing EPG Update is corrupt and has to be removed. Also STB has to be rebooted.
	 */
	validateEPGUpdateIntegrity();

    if(girgitSkinLoaderStatusCallback != NULL)
    {
        setState(GIRGIT_MANAGER_STATE_IDLE);
        GiM_DBG(("GIRGITMANAGER_NotifySkinLoaderStatus :: Notifying skin loader status..."));
        girgitSkinLoaderStatusCallback(loader_handle,loaderAction,status);
    }
    else
    {
        GiM_ERROR_DBG(("GIRGITMANAGER_NotifySkinLoaderStatus :: Unable to Notify as there is no callback registered"));
        setState(GIRGIT_MANAGER_STATE_IDLE);
    }
}

void GIRGITMANAGER_NotifyThemeCatalogLoaderStatus(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfThemes)
{
    GiM_DBG(("GIRGITMANAGER_NotifyThemeCatalogLoaderStatus :: loader_handle = 0x%x \t loaderAction=%s \t status = %s \t numOfThemes = %d",
                                        loader_handle,GiMLOG_UpdateAction(loaderAction),GiMLOG_GiMStatus(status),numOfThemes));

    GiM_DBG(("GIRGITMANAGER_NotifyThemeCatalogLoaderStatus :: girgitThemeCatalogLoaderStatusCallback = 0x%X",girgitThemeCatalogLoaderStatusCallback));

    if(girgitThemeCatalogLoaderStatusCallback != NULL)
    {
        setState(GIRGIT_MANAGER_STATE_IDLE);
        GiM_DBG(("GIRGITMANAGER_NotifyThemeCatalogLoaderStatus :: Notifying theme catalog loader status..."));
        girgitThemeCatalogLoaderStatusCallback(loader_handle,loaderAction,status,numOfThemes);
    }
    else
    {
        GiM_ERROR_DBG(("GIRGITMANAGER_NotifyThemeCatalogLoaderStatus :: Unable to Notify as there is no callback registered"));
        setState(GIRGIT_MANAGER_STATE_IDLE);
    }
}

void GIRGITMANAGER_NotifyHouseKeepingLoaderStatus(_in_ ULONG loader_handle,_in_ int status)
{
    GiM_DBG(("GIRGITMANAGER_NotifyHouseKeepingLoaderStatus :: loader_handle = 0x%x status = %s",loader_handle,GiMLOG_GiMStatus(status)));

    GiM_DBG(("GIRGITMANAGER_NotifyHouseKeepingLoaderStatus :: girgitHouseKeepingLoaderStatusCallback = 0x%x ",girgitHouseKeepingLoaderStatusCallback));

	
	/* Once Girgit Manager is initialized, check for the integrity (explained below) of EPG Update, if available.
	 *	- If the current Application (fdr) loaded by Mchai is the EPG Update Application, then check whether
	 *	  the complete EPG Update (binaries + Fdr) is loaded successfully by Girgit Manager.
	 *	- If not, it means that the existing EPG Update is corrupt and has to be removed. Also STB has to be rebooted.
	 */
	validateEPGUpdateIntegrity();

    GIRGITMANAGER_SetResourceFilter(RESOURCE_SCHEMA_FILTER_GIRGIT_ALL);
    if(girgitHouseKeepingLoaderStatusCallback != NULL)
    {
        setState(GIRGIT_MANAGER_STATE_IDLE);
        GiM_DBG(("GIRGITMANAGER_NotifyHouseKeepingLoaderStatus :: Notifying house keeping loader status..."));
        girgitHouseKeepingLoaderStatusCallback(loader_handle,status);
    }
    else
    {
        GiM_ERROR_DBG(("GIRGITMANAGER_NotifyHouseKeepingLoaderStatus :: Unable to Notify as there is no callback registered"));
        setState(GIRGIT_MANAGER_STATE_IDLE);
    }

    /*Check for LP updates*/
    if(f_housekeeping_activity_type == GIRGIT_HOUSEKEEPING_ACTIVITY_HANDLE_PENDING_UPDATES)
    {        
        if((GiM_GetLanguagePackUpdateFlag() == FALSE) && (UPDATEMANAGER_HandleSkinUpdates() == GiM_ASYNCHRONOUS))
        {
            setState(GIRGIT_MANAGER_STATE_READY);
        }
    }
    f_housekeeping_activity_type = GIRGIT_HOUSEKEEPING_ACTIVITY_INVALID;
}

void GIRGITMANAGER_NotifyLanguagePackCatalogLoaderStatus(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfLanguagePacks)
{
    GiM_DBG(("GIRGITMANAGER_NotifyLanguagePackCatalogLoaderStatus :: loader_handle = 0x%x \t loaderAction=%s \t status = %s \t numOfLanguagePacks = %d",
                                        loader_handle,GiMLOG_UpdateAction(loaderAction),GiMLOG_GiMStatus(status),numOfLanguagePacks));

    GiM_DBG(("GIRGITMANAGER_NotifyLanguagePackCatalogLoaderStatus :: girgitThemeCatalogLoaderStatusCallback = 0x%X",girgitLanguagePackCatalogLoaderStatusCallback));

    if(girgitLanguagePackCatalogLoaderStatusCallback != NULL)
    {
        setState(GIRGIT_MANAGER_STATE_IDLE);
        GiM_DBG(("GIRGITMANAGER_NotifyLanguagePackCatalogLoaderStatus :: Notifying LP catalog loader status..."));
        girgitLanguagePackCatalogLoaderStatusCallback(loader_handle,loaderAction,status,numOfLanguagePacks);
    }
    else
    {
        GiM_ERROR_DBG(("GIRGITMANAGER_NotifyThemeCatalogLoaderStatus :: Unable to Notify as there is no callback registered"));
        setState(GIRGIT_MANAGER_STATE_IDLE);
    }
}

ULONG GIRGITMANAGER_GetResourcePool()
{
    return (f_girgit_manager_state.resource_pool_handle);
}

/*******************************************************************************************************
Function    : GIRGITMANAGER_Init

Description : UnInitialises the Girgit Manager

Parameters  :

Returns     :

********************************************************************************************************/
void GIRGITMANAGER_UnInit(void)
{
    GiM_ERROR_DBG(("\n\n\nGIRGITMANAGER_UnInit ::\n\n\n"));

    GiM_RegisterEventHandlerCallback(NULL);

    UPDATEMANAGER_UnInit();

    resetGirgitManagerState();
}

/***************************************************************************************************
Internal  Functions
****************************************************************************************************/
/******************************************************************************
* Function: GIRGITMANAGER_ConfigureGirgitProp                                                *
*                                                                             *
* Description:                   *
*                                                                             *
* Parameters: _in_ project_id and project_version                                   *
*                                                                             *
*******************************************************************************/
GiM_STATUS GIRGITMANAGER_SetConfigInfo (GiM_CFG_INFO *cfg_info)
{
    GiM_STATUS status = GiM_ERROR;

    E_GiM_RESOLUTION resolution = RESOLUTION_NONE;

    if(cfg_info != NULL)
    {
        f_girgit_manager_state.cfg_info.project_id = cfg_info->project_id;
        f_girgit_manager_state.cfg_info.project_version = cfg_info->project_version;
        f_girgit_manager_state.cfg_info.supported_resolutions = cfg_info->supported_resolutions;
        /* Get System resolution from Middleware */
        status = GiM_GetSystemResolution(&resolution);
        GiM_DBG(("GIRGITMANAGER_SetConfigInfo :: GiM_GetSystemResolution : status = %s, Sytem Resolution = %d",GiMLOG_Status(status),resolution));
        /* Set System resolution to GiM */
        if(status == GiM_OK)
        {
            GIRGITMANAGER_SetCurrentResolution(resolution);
        }
    }
    return status;
}

/*******************************************************************************************************
Function    : GIRGITMANAGER_GetGID

Description :

Parameters  :

Returns     :

********************************************************************************************************/
GiM_STATUS GIRGITMANAGER_GetGID(ULONG *project_id, ULONG *project_version)
{
    GiM_STATUS      status  = GiM_ERROR;

    GiM_ENTRY_DBG(("GIRGITMANAGER_GetGID()"));

    if((project_id != NULL) && (project_version != NULL))
    {
        *project_id = f_girgit_manager_state.cfg_info.project_id;
        *project_version = f_girgit_manager_state.cfg_info.project_version;
        status = GiM_OK;
        GiM_DBG(("GIRGITMANAGER_GetGID :: *project_id =0x%X *project_version =0x%X",*project_id,*project_version));
    }
    else
    {
        GiM_ERROR_DBG(("GIRGITMANAGER_GetGID :: project_id =0x%X project_version =0x%X",project_id,project_version));
    }
    GiM_DBG(("GIRGITMANAGER_GetGID :: Status = %s",GiMLOG_Status(status)));

    GiM_EXIT_DBG(("GIRGITMANAGER_GetGID()"));

    return status;
}


/******************************************************************************
* Function: GiM_SetGirgitResolution                                                *
*                                                                             *
* Description: Set the Girgit Resolution                  *
*                                                                             *
* Returns:  GiM_OK -- Successfull                       *
*           GiM_ERROR -- If Resolution Not Supported                   *
*                                                                             *
* Parameters: _in_ E_GiM_RESOLUTON resolution                                   *
*                                                                             *
*******************************************************************************/
void GIRGITMANAGER_SetCurrentResolution(_in_ E_GiM_RESOLUTION resolution)
{
    f_girgit_manager_state.cfg_info.current_resolution = (RESOLUTION_COMMON | resolution);
}

/******************************************************************************
* Function: GiM_GetGirgitResolution                                                *
*                                                                             *
* Description: Get the Girgit Resolution                  *
*                                                                             *
* Returns:  ULONG (active resolutions mask)                        *
*                                                                             *
* Parameters:                                    *
*                                                                             *
*******************************************************************************/
ULONG GIRGITMANAGER_GetCurrentResolution(void)
{
    return f_girgit_manager_state.cfg_info.current_resolution;
}

/******************************************************************************
* Function: GiM_GetGirgitResolution                                                *
*                                                                             *
* Description: Get the Girgit Resolution                  *
*                                                                             *
* Returns:  ULONG (active resolutions mask)                        *
*                                                                             *
* Parameters:                                    *
*                                                                             *
*******************************************************************************/
ULONG GIRGITMANAGER_GetSupportedResolutions(void)
{
    return f_girgit_manager_state.cfg_info.supported_resolutions;
}

/******************************************************************************
* Function: GiM_SetGirgitLanguage                                                *
*                                                                             *
* Description: Set the Girgit Language                 *
*                                                                             *
* Returns:  GiM_OK -- Successfull                       *
*           GiM_ERROR -- If Language Not Supported                   *
*                                                                             *
* Parameters: _in_ E_GiM_RESOLUTON resolution                                   *
*                                                                             *
*******************************************************************************/
GiM_STATUS GIRGITMANAGER_SetLanguage(_in_ GiM_ISO639 language)
{
    GiM_STATUS status = GiM_ERROR;

    status = GiM_MemCpy(f_girgit_manager_state.cfg_info.current_language_info.language.lang, language.lang, sizeof(GiM_ISO639));

    return status;
}

/******************************************************************************
* Function: GiM_GetGirgitLanguage                                                *
*                                                                             *
* Description: Get the Girgit Language set                 *
*                                                                             *
* Returns:  GiM_OK -- Successfull                       *
*           GiM_ERROR -- Failure                   *
*                                                                             *
* Parameters:                                    *
*                                                                             *
*******************************************************************************/
GiM_STATUS GIRGITMANAGER_GetLanguage(_out_ GiM_ISO639 *language)
{
    GiM_STATUS status = GiM_ERROR;

    if( NULL != language )
    {
        status = GiM_MemCpy(language->lang, f_girgit_manager_state.cfg_info.current_language_info.language.lang, sizeof(GiM_ISO639));
    }

    return status;
}

/******************************************************************************
* Function: GIRGITMANAGER_SetImageMirrorType                                                *
*                                                                             *
* Description: Set the image mirror type                 *

* Parameters: _in_ ULONG image_mirror_type                                   *
*                                                                             *
*******************************************************************************/
void GIRGITMANAGER_SetImageMirrorType(UBYTE image_mirror_type)
{
    f_girgit_manager_state.cfg_info.current_language_info.image_mirror_type = image_mirror_type;
}

/******************************************************************************
* Function: GIRGITMANAGER_GetImageMirrorType                                                *
*                                                                             *
* Description: Get the image mirror type                *
*                                                                             *
* Returns:  UBYTE                             *
* Parameters:                                    *
*                                                                             *
*******************************************************************************/
UBYTE GIRGITMANAGER_GetImageMirrorType(void)
{
    return f_girgit_manager_state.cfg_info.current_language_info.image_mirror_type;
}

E_GIRGIT_TDT_STATUS GIRGITMANAGER_GetTDTStatus(void)
{
    return f_girgit_manager_state.tdt_status;
}

void GIRGITMANAGER_SetTDTStatus(E_GIRGIT_TDT_STATUS status)
{
    f_girgit_manager_state.tdt_status = status;
}

RESOURCE_SCHEMA_FILTER GIRGITMANAGER_GetResourceFilter(void)
{
    return f_girgit_manager_state.resource_filter;
}

void GIRGITMANAGER_SetResourceFilter(RESOURCE_SCHEMA_FILTER filter)
{
    GiM_DBG(("GIRGITMANAGER_SetResourceFilter :: filter = 0x%x",filter));
    f_girgit_manager_state.resource_filter = filter;
}
/***************************************************************************************************
Static Functions
****************************************************************************************************/
static GiM_STATUS initGirgitManagerState(void)
{
    GiM_STATUS  status = GiM_ERROR;

#ifdef FEATURE_SECURE_NVRAM_CLEAR
    BOOLEAN  is_loaded = FALSE;
#endif

    GiM_DBG(("Initializing Girgit Manager State Machine ::"));

    setState(GIRGIT_MANAGER_STATE_INIT);

    f_girgit_manager_state.cfg_info.supported_resolutions = RESOLUTION_NONE;


    f_girgit_manager_state.cfg_info.project_id = 0;
    f_girgit_manager_state.cfg_info.project_version = 0;

    /* Get System language from Middleware and Set it to GiM*/
    status = GiM_GetSystemLanguage(&f_girgit_manager_state.cfg_info.current_language_info.language);
    f_girgit_manager_state.cfg_info.current_language_info.image_mirror_type = 0;
    f_girgit_manager_state.resource_filter = RESOURCE_SCHEMA_FILTER_GIRGIT_ALL;

    GiM_DBG(("initGirgitManagerState :: GiM_GetSystemLanguage : status = %s f_girgit_manager_state.cfg_info.current_language_info.language[%c%c%c]",
                    GiMLOG_Status(status),f_girgit_manager_state.cfg_info.current_language_info.language.lang[0],
                    f_girgit_manager_state.cfg_info.current_language_info.language.lang[1],f_girgit_manager_state.cfg_info.current_language_info.language.lang[2]));

    if(status == GiM_OK)
    {
        status = RPAPICreateResourcePool(RESOURCE_POOL_TYPE_RESOURCE_PACKS,&f_girgit_manager_state.resource_pool_handle);
        GiM_DBG(("initGirgitManagerState :: RPAPICreateResourcePool : status = %s resource_pool_handle[0x%x] ",
                                GiMLOG_Status(status),f_girgit_manager_state.resource_pool_handle));
        if (status == GiM_OK)
        {
            f_girgit_manager_state.resource_pool_status = GIRGIT_RP_BUSY;
        }
        else
        {
            f_girgit_manager_state.resource_pool_status = GIRGIT_RP_NOT_AVAILABE;
        }
    }

    GiM_MemSet(f_girgit_manager_state.gim_epg_update_info.app_url,0,GiM_MAX_URI_SIZE);

#ifdef FEATURE_SECURE_NVRAM_CLEAR
    status |= ENGAPIDvbSimGetSITableLoadStatus(TDT_TABLE_ID, &is_loaded);
    if((status == OK) && (is_loaded == TRUE))
    {
       GIRGITMANAGER_SetTDTStatus(TDT_PROCESSED_OK);
    }
    else
#endif
    {
       GIRGITMANAGER_SetTDTStatus(TDT_NOT_RECEIVED);
    }

    GiM_DBG(("initGirgitManagerState :: status = %s",GiMLOG_Status(status)));
    DumpCurrentGirgitManagerState();

    return status;
}

static void resetGirgitManagerState(void)
{
    GiM_DBG(("Resetting Girgit Manager State Machine ::"));

    f_girgit_manager_state.cfg_info.current_resolution           = RESOLUTION_NONE;

    f_girgit_manager_state.cfg_info.supported_resolutions = RESOLUTION_NONE;

    GiM_MemSet(&(f_girgit_manager_state.cfg_info.current_language_info.language), 0, sizeof(GiM_ISO639));

    f_girgit_manager_state.cfg_info.current_language_info.image_mirror_type = 0;

    f_girgit_manager_state.resource_filter = RESOURCE_SCHEMA_FILTER_NONE;

    GiM_MemSet(f_girgit_manager_state.gim_epg_update_info.app_url,0,GiM_MAX_URI_SIZE);

    RPAPIDestroyResourcePool(f_girgit_manager_state.resource_pool_handle);

    GIRGITMANAGER_SetTDTStatus(TDT_NOT_RECEIVED);

    setState(GIRGIT_MANAGER_STATE_INVALID);

    DumpCurrentGirgitManagerState();
}

static void setState(E_GIRGIT_MANAGER_STATE girgit_state)
{
    ULONG string_count = 0;

    if(f_girgit_manager_state.gim_state != girgit_state)
    {
        GiM_DBG(("setState :: Girgit Manager State Transition from %s --> %s",GiMLOG_GirgitManagerState(f_girgit_manager_state.gim_state),
                                                                  GiMLOG_GirgitManagerState(girgit_state)));

        switch(girgit_state)
        {
            case GIRGIT_MANAGER_STATE_INVALID:
                f_girgit_manager_state.gim_state = girgit_state;
                notifyGirgitResourcePoolStatus(GIRGIT_RP_NOT_AVAILABE);
                break;

            case GIRGIT_MANAGER_STATE_INIT:
            case GIRGIT_MANAGER_STATE_READY:
                f_girgit_manager_state.gim_state = girgit_state;
                break;

            case GIRGIT_MANAGER_STATE_BUSY:
                if(f_girgit_manager_state.gim_state != GIRGIT_MANAGER_STATE_INIT)
                {
                    f_girgit_manager_state.gim_state = girgit_state;
                    notifyGirgitResourcePoolStatus(GIRGIT_RP_BUSY);
                }
                break;

            case GIRGIT_MANAGER_STATE_IDLE:
                f_girgit_manager_state.gim_state = girgit_state;
                RPAPIGetResourceCount(f_girgit_manager_state.resource_pool_handle,RESOURCE_SCHEMA_FILTER_GIRGIT_STRING,&string_count);
                if(string_count != 0)
                {
                    notifyGirgitResourcePoolStatus(GIRGIT_RP_READY);
                    if(f_girgit_manager_state.tdt_status == TDT_PENDING)
                    {
                        HandleTimeNotification();
                    }
                }
                else
                {
                    notifyGirgitResourcePoolStatus(GIRGIT_RP_NO_LANGUAGE_LOADED);
                }
                break;
        }
    }
}

static void notifyGirgitResourcePoolStatus(_in_ int resourcePoolStatus)
{
    if(f_girgit_manager_state.resource_pool_status != resourcePoolStatus)
    {
        GiM_DBG(("notifyGirgitResourcePoolStatus :: Girgit ReourcePool Status change from %s --> %s",GiMLOG_RPStatus(f_girgit_manager_state.resource_pool_status),
                                                                  GiMLOG_RPStatus(resourcePoolStatus)));
        f_girgit_manager_state.resource_pool_status = resourcePoolStatus;

        if(girgitResourcePoolStatusCallback != NULL)
        {
            GiM_DBG(("notifyGirgitResourcePoolStatus :: Notifying resource pool status..."));
            girgitResourcePoolStatusCallback(resourcePoolStatus);
        }
        else
        {
            GiM_ERROR_DBG(("notifyGirgitResourcePoolStatus :: Unable to Notify as there is no callback registered "));
        }
    }
}

/*******************************************************************************************************
Function    : GiM_Callback_Handler

Description : Handles the event notifications from Middleware

Parameters  : _in_ ULONG event
_in_ void * payload

Returns     : GiM_OK on successfull completion
GiM_ERROR in case of failure
********************************************************************************************************/
static GiM_STATUS gimCallbackHandler(_in_ ULONG event, _in_ void * payload)
{
    GiM_STATUS  status      = GiM_ERROR;

    GiM_DBG(("gimCallbackHandler :: Recieved %s event",GiMLOG_GirgitEvent(event)));

    DumpCurrentGirgitManagerState();

    switch (event)
    {
        case GiM_EV_GIRGIT_EMM:
            if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
            {
                GiM_DBG(("gimCallbackHandler :: Handling GiM_EV_GIRGIT_EMM ... "));
                status = UPDATEMANAGER_HandleGirgitEvent(event,payload);
            }
            else
            {
                GiM_ERROR_DBG(("gimCallbackHandler :: Unable to handle GiM_EV_GIRGIT_EMM"));
            }
            break;

        case GiM_EV_GIRGIT_URL:
            if ((f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_INIT) ||
                (f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_BUSY))
            {
                GiM_DBG(("gimCallbackHandler :: Handling GiM_EV_GIRGIT_URL ... "));
                status = UPDATEMANAGER_HandleGirgitEvent(event,payload);
            }
            else
            {
                GiM_ERROR_DBG(("gimCallbackHandler :: Unable to handle GiM_EV_GIRGIT_URL"));
            }
            break;

        case GiM_EV_NEW_TDT_SUB_TABLE:
            if(f_girgit_manager_state.tdt_status == TDT_NOT_RECEIVED)
            {
                if(f_girgit_manager_state.gim_state == GIRGIT_MANAGER_STATE_IDLE)
                {
                    HandleTimeNotification();
                }
                else
                {
                    GIRGITMANAGER_SetTDTStatus(TDT_PENDING);
                }
            }
            break;

        case GiM_EV_EXECUTE_UPDATE:
            if((f_girgit_manager_state.gim_state != GIRGIT_MANAGER_STATE_INVALID) &&
              (f_girgit_manager_state.gim_state != GIRGIT_MANAGER_STATE_IDLE))
            {
                setState(GIRGIT_MANAGER_STATE_BUSY);
                GiM_DBG(("gimCallbackHandler :: Handling GiM_EV_EXECUTE_UPDATE ... "));
                status = UPDATEMANAGER_HandleGirgitEvent(event,payload);
                if(status != GiM_ASYNCHRONOUS)
                {
                    status = GiM_OK;
                }
            }
            else
            {
                GiM_ERROR_DBG(("gimCallbackHandler :: Unable to handle GiM_EV_EXECUTE_UPDATE"));
            }
            break;

        default:
            GiM_ERROR_DBG(("gimCallbackHandler :: Unknown event =0x%x",event));
            status  = GiM_ERROR;
            break;
    }

    GiM_DBG(("gimCallbackHandler :: status = %s ",GiMLOG_Status(status)));

    return status;
}

static GiM_STATUS HandleTimeNotification(void)
{
    GiM_STATUS status = GiM_ERROR;

    GiM_DBG(("gimCallbackHandler :: Handling GiM_EV_NEW_TDT_SUB_TABLE ... "));
    status = UPDATEMANAGER_HandleGirgitEvent(GiM_EV_NEW_TDT_SUB_TABLE,NULL);
    if(status == GiM_OK)
    {
        GIRGITMANAGER_SetTDTStatus(TDT_PROCESSED_OK);
    }
    else if(status == GiM_ASYNCHRONOUS)
    {
        GIRGITMANAGER_SetTDTStatus(TDT_PENDING);
    }

    return status;
}

static void DumpCurrentGirgitManagerState(void)
{
    GiM_DBG(("GIRIGT_MANAGER_STATE :: gim_state=%s\t GID = 0x%X \t GIDVersion =0x%X \t Supported Resolutions =0x%X \t "
                "Resolution =0x%X\t Language=%s\t mirror_type = %d \t RP_Handle = 0x%X\t TDT_Staus= %s\tRP_Status= %s",
                    GiMLOG_GirgitManagerState(f_girgit_manager_state.gim_state),
                    f_girgit_manager_state.cfg_info.project_id,
                    f_girgit_manager_state.cfg_info.project_version,
                    f_girgit_manager_state.cfg_info.supported_resolutions,
                    f_girgit_manager_state.cfg_info.current_resolution,
                    f_girgit_manager_state.cfg_info.current_language_info.language.lang,
                    f_girgit_manager_state.cfg_info.current_language_info.image_mirror_type,
                    f_girgit_manager_state.resource_pool_handle,
                    GiMLOG_TDTStatus(f_girgit_manager_state.tdt_status),
                    GiMLOG_RPStatus(f_girgit_manager_state.resource_pool_status)));
}

/* This API checks if the EPG Update persisted in FFS is proper.
 * In case the EPG Update is corrupt,  it removes the persisted EPG Update and reboots the STB
 */
static void validateEPGUpdateIntegrity(void)
{
    GiM_LOADER  *applied_eu_loader   = NULL;
    ULONG value;
    GiM_STATUS status = GiM_ERROR;

    GiM_DBG(("validateEPGUpdateIntegrity() :: f_girgit_manager_state.gim_epg_update_info.app_url:[%s]", f_girgit_manager_state.gim_epg_update_info.app_url));

    /* f_girgit_manager_state.gim_epg_update_info.app_url would have been initialized earlier,
     * when the EPG Update Application Url was requested from Client.c.
     */
    if(f_girgit_manager_state.gim_epg_update_info.app_url[0] != '\0') 
    {
        status = GiMUtil_GetLoaderForSkinCategory(SKIN_BASE_EPG_UPDATE,(void**)&applied_eu_loader);
        if(status == GiM_OK && applied_eu_loader != NULL)
        {
        	/* In case the available EPG Update is corrupt, the corresponding skin loader will be available (and it's state will also be SUCCESS),
        	 * but the action would be GIRGIT_ACTION_REMOVE_EPG_UPDATE instead of GIRGIT_ACTION_LOAD_EPG_UPDATE.
        	 */
            status = LOADERFACTORY_GetLoaderProperty(applied_eu_loader->loader_handle,LOADER_PROPERTY_GIRGIT_ACTION,&value);
            if(status == GiM_OK && value == GIRGIT_ACTION_REMOVE_EPG_UPDATE)
            {
                GiM_DBG(("validateEPGUpdateIntegrity() :: Available EPG Update is corrupt! Removing the EPG Update and rebooting the STB..."));
                UPDATEMANAGER_HandleEPGUpdateAppLoadError();
            }
        }
        
        if(status == GiM_ERROR)
        {
            GiM_DBG(("validateEPGUpdateIntegrity() :: Available EPG Update is corrupt (loader not available/loader action cannot be determined)! Removing the EPG Update and rebooting the STB..."));
            UPDATEMANAGER_HandleEPGUpdateAppLoadError();
        }
    }
}

