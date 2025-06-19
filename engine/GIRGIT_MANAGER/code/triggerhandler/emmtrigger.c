/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Girgit Manager                                      *
*  Task/Module Name    :  EMM Trigger Handler                                 *
*  File Name           :  EMMTrigger.c                                        *
*  Author              :  Praveen P S                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"

#include "girgitmanager.h"
#include "girgitcontrol.h"
#include "triggerhandler.h"
#include "emmtrigger.h"
#include "girgitconfig.h"
#include "resourcepool.h"
#include "girgitparser.h"
#include "loaderfactory.h"
#include "persistencecontroller.h"
#include "updatemanager.h"
#include "skinloader.h"

#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_EMMTRIGGER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

#define GiM_INVALID_UPDATE_VERSION 0

#define CHANGE_LE2BE_LONG(src,dest)     ((UBYTE *)dest)[3] = ((UBYTE *)src)[0];\
                                        ((UBYTE *)dest)[2] = ((UBYTE *)src)[1];\
                                        ((UBYTE *)dest)[1] = ((UBYTE *)src)[2];\
                                        ((UBYTE *)dest)[0] = ((UBYTE *)src)[3]

#define CHANGE_LE2BE_SHORT(src,dest)    ((UBYTE *)dest)[1] = ((UBYTE *)src)[0];\
                                        ((UBYTE *)dest)[0] = ((UBYTE *)src)[1]

static UBYTE f_emmActionStatus[GiM_EMM_MAX_CATEGORIES]   = {E_GiM_ACTION_INVALID};
static UBYTE f_emmGirgitAction[GiM_EMM_MAX_CATEGORIES]   = {GIRGIT_ACTION_INVALID};
static ULONG f_emm_version[GiM_EMM_MAX_CATEGORIES]   = {GiM_INVALID_UPDATE_VERSION};
#ifdef DP_BACKWARD_COMPATIBILITY
static ULONG f_curr_nv_cfg_ver = 0;
#endif

/* **************************************************************************** *
 *                                                   STATIC FUNCTIONS                                                        *
 ****************************************************************************** */
static GiM_STATUS   validateGirgitEMM( _in_ GIRGIT_CONTROL* girgit_control, _in_ E_GiM_EMM_CATEGORY emm_category, _out_ BOOLEAN *update_nvram, _out_ BOOLEAN *notifyEMM);
static GiM_STATUS   validateLoadDUEMM(_in_ SKIN_CONTROL *girgitEMM, _out_ BOOLEAN *update_nvram, _out_ BOOLEAN *notifyEMM);
static BOOLEAN      isPendingUpdateApplicable(_in_ SKIN_CONTROL *girgitEMM,_in_ E_GiM_EMM_CATEGORY emm_category);
static BOOLEAN      isValidGirgitID(SKIN_CONTROL *girgitEMM);
static BOOLEAN      isTargettedThemeLoaded(SKIN_CONTROL *girgitEMM);
static GiM_STATUS   PersistGirgitEMM(_in_ SKIN_CONTROL *girgitEMM, _in_ E_GiM_EMM_CATEGORY emm_category);
static GiM_STATUS   getNvramGirgitEMMInfo(NVRAM_GIRGIT_INFO *girgit_nvram_data, _in_ E_GiM_EMM_CATEGORY emm_category);
static GiM_STATUS   putNvramGirgitEMMInfo(NVRAM_GIRGIT_INFO *girgit_nvram_data, _in_ E_GiM_EMM_CATEGORY emm_category);
static BOOLEAN      isResolutionSupported(SKIN_CONTROL *girgitEMM);
static GiM_STATUS handleDUEMM(GIRGIT_CONTROL* girgit_control, E_GiM_EMM_CATEGORY emm_category);
static GiM_STATUS handleClearNvramEMM(void);
static GiM_STATUS resetEMMData(E_GiM_EMM_CATEGORY emm_category);
static GiM_STATUS resetPendingEMMData(E_GiM_EMM_CATEGORY emm_category);
#ifdef DP_BACKWARD_COMPATIBILITY
GiM_STATUS convertEMMtoGiMForamt(UBYTE* old_emm,UBYTE* new_emm);
#endif
/* **************************************************************************** *
 * Function name: EMMTRIGGER_Initialize
 *
 * Description     : Initialization of EMM TRIGGER Handler.
 *
 * Caller            : UpdateManager (During GiM Initialization Process)
 *
 * Input             : void
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
GiM_STATUS
    EMMTRIGGER_Initialize(void)
    {
        GiM_STATUS          status             = GiM_OK;
        NVRAM_GIRGIT_INFO   girgit_nvram_data  = {0};
        E_GiM_EMM_CATEGORY emm_category   = GiM_EMM_INVALID;

        GiM_ENTRY_DBG(("EMMTRIGGER_Initialize()"));
        GiM_DBG(("EMMTRIGGER_Initialize :: "));

        for(emm_category = GiM_EMM_BASE_DU; emm_category < GiM_EMM_MAX_CATEGORIES; emm_category++)
        {
            /* Get the Girgit infromation from NVRAM */
            status = getNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);

            if ((GiM_OK == status) && (girgit_nvram_data.pending_update_version != GiM_INVALID_UPDATE_VERSION))
            {
                /* We cache these values because we don't want to read them from the NVRAM  *
                           * every time we get the EMM till the trigger handler get uninitialized.                 */

                if(girgit_nvram_data.update_control.girgit_action == GIRGIT_ACTION_CHANGE_THEME_CATALOG_SERVICE)
                {
                    f_emmActionStatus[emm_category] = E_GiM_ACTION_EXECUTED;
                    f_emmGirgitAction[emm_category] = GIRGIT_ACTION_CHANGE_THEME_CATALOG_SERVICE;
                }
                
                if((GiM_EMM_BASE_DU == emm_category || GiM_EMM_THEME_DU == emm_category || GiM_EMM_EPG_UPDATE_DU == emm_category) && 
                    (GiM_IsDUSavable() == FALSE))
                {
                    if(girgit_nvram_data.update_control.girgit_action == GIRGIT_ACTION_LOAD_DU)
                    {
                        f_emmActionStatus[emm_category] = E_GiM_ACTION_PENDING;
                        f_emmGirgitAction[emm_category] = GIRGIT_ACTION_LOAD_DU;

                    }
                    else if(girgit_nvram_data.update_control.girgit_action == GIRGIT_ACTION_REMOVE_DU)
                    {
                        status = resetEMMData(emm_category);
                    }
                }
                else
                {
                    f_emmActionStatus[emm_category] = (girgit_nvram_data.applied_update_version == girgit_nvram_data.pending_update_version) ? E_GiM_ACTION_EXECUTED : E_GiM_ACTION_PENDING;
                    f_emmGirgitAction[emm_category] = girgit_nvram_data.update_control.girgit_action;
                }
                f_emm_version[emm_category] = girgit_nvram_data.emm_version;

                GiM_DBG(("EMMTRIGGER_Initialize :: emm_category = %d \t f_actionStatus = %s \t f_girgitAction = %s \t emm_version 0x%x",
                    emm_category,GiMLOG_EMMActionStatus(f_emmActionStatus[emm_category]), GiMLOG_GirgitAction(f_emmGirgitAction[emm_category]),f_emm_version[emm_category]));
            }
            else
            {
                f_emmActionStatus[emm_category] = E_GiM_ACTION_INVALID;
                f_emmGirgitAction[emm_category] = GIRGIT_ACTION_INVALID;
                f_emm_version[emm_category] = GiM_INVALID_UPDATE_VERSION;
                status = GiM_OK;
                GiM_DBG(("EMMTRIGGER_Initialize :: No Valid data in NVRAM for emm_category = %d",emm_category));
            }
        }

        GiM_DBG(("EMMTRIGGER_Initialize :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("EMMTRIGGER_Initialize()"));
        return status;
    }


/* **************************************************************************** *
 * Function name: EMMTRIGGER_HandleTimeNotification
 *
 * Description     : Handles Time notification.
 *
 * Caller            : UpdateManager (During GiM Initialization Process)
 *
 * Input             : void
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
GiM_STATUS
    EMMTRIGGER_HandleTimeNotification(void)
    {
        GiM_STATUS  status  = GiM_OK;
        ULONG       ansi_time = 0;
        NVRAM_GIRGIT_INFO   girgit_nvram_data = {0};
        E_GiM_EMM_CATEGORY emm_category   = GiM_EMM_INVALID;

        GiM_ENTRY_DBG(("EMMTRIGGER_HandleTimeNotification()"));
        GiM_DBG(("EMMTRIGGER_HandleTimeNotification :: "));

        /* Get the Ansi Time to validate the DU */
        status = GiM_GetCurrentUTCTimeAsLong(&ansi_time);
        GiM_DBG(("EMMTRIGGER_HandleTimeNotification :: GetCurrentUTCTimeAsLong() status = %s \t ansi_time = 0x%x",
            GiMLOG_Status(status), ansi_time));

        for(emm_category = GiM_EMM_BASE_DU; (emm_category < GiM_EMM_MAX_CATEGORIES) && (status == GiM_OK); emm_category++)
        {
            GiM_DBG(("EMMTRIGGER_HandleTimeNotification :: emm_category = %d f_emmActionStatus = %s f_emmGirgitAction = %s",
                            emm_category,GiMLOG_EMMActionStatus(f_emmActionStatus[emm_category]),GiMLOG_GirgitAction(f_emmGirgitAction[emm_category])));

            if(GIRGIT_ACTION_LOAD_DU == f_emmGirgitAction[emm_category] || GIRGIT_ACTION_LOAD_EPG_UPDATE== f_emmGirgitAction[emm_category] )
            {
                status = getNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);

                GiM_DBG(("EMMTRIGGER_HandleTimeNotification :: DU end_time = 0x%x", girgit_nvram_data.update_control.project_info.end_time));

                if((status == GiM_OK)
                &&(girgit_nvram_data.pending_update_version != GiM_INVALID_UPDATE_VERSION)
                &&(ansi_time > girgit_nvram_data.update_control.project_info.end_time))
                {
                    GiM_DBG(("EMMTRIGGER_HandleTimeNotification :: EMM Expired"));
                    status = resetEMMData(emm_category);
                    GiM_DBG(("EMMTRIGGER_HandleTimeNotification :: emm_category = %d \t emmActionStatus = %s \t emmGirgitAction = %s",
                        emm_category,GiMLOG_EMMActionStatus(f_emmActionStatus[emm_category]), GiMLOG_GirgitAction(f_emmGirgitAction[emm_category])));
                }
            }
        }

        GiM_DBG(("EMMTRIGGER_HandleTimeNotification :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("EMMTRIGGER_HandleTimeNotification()"));

        return status;
    }

GiM_STATUS
    EMMTRIGGER_HandleResolutionChange(ULONG skin_id,E_GiM_RESOLUTION resolution)
{
    GiM_STATUS  status  = GiM_OK;
    NVRAM_GIRGIT_INFO   girgit_nvram_data = {0};
    E_GiM_EMM_CATEGORY emm_category   = GiM_EMM_INVALID;

    GiM_ENTRY_DBG(("EMMTRIGGER_HandleResolutionChange()"));
    GiM_DBG(("EMMTRIGGER_HandleResolutionChange :: skin_id = %d resolution = %d",skin_id,resolution));

   for(emm_category = GiM_EMM_BASE_DU; (emm_category < GiM_EMM_MAX_CATEGORIES) && (status == GiM_OK); emm_category++)
   {
       GiM_DBG(("EMMTRIGGER_HandleResolutionChange :: emm_category = %d f_emmActionStatus = %s", emm_category,GiMLOG_EMMActionStatus(f_emmActionStatus[emm_category])));
       if((E_GiM_ACTION_EXECUTED == f_emmActionStatus[emm_category]) &&(GIRGIT_ACTION_LOAD_DU == f_emmGirgitAction[emm_category]))
       {
           status = getNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);

           GiM_DBG(("EMMTRIGGER_HandleResolutionChange :: resolution_modified = 0x%x", girgit_nvram_data.update_control.project_info.resolution_modified));

           if((status == GiM_OK)
            &&(skin_id == girgit_nvram_data.update_control.project_info.skin_id))
           {
               f_emmActionStatus[emm_category] = E_GiM_ACTION_PENDING;
               GiM_DBG(("EMMTRIGGER_HandleResolutionChange :: emmActionStatus = %s \t emmGirgitAction = %s",
                   GiMLOG_EMMActionStatus(f_emmActionStatus[emm_category]), GiMLOG_GirgitAction(f_emmGirgitAction[emm_category])));

               girgit_nvram_data.applied_update_version = GiM_INVALID_UPDATE_VERSION;
               status = putNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);

               GiM_DBG(("EMMTRIGGER_HandleResolutionChange :: updated the NVRAM"));
           }
       }
   }

   GiM_DBG(("EMMTRIGGER_HandleResolutionChange :: status = %s", GiMLOG_Status(status)));
   GiM_EXIT_DBG(("EMMTRIGGER_HandleResolutionChange()"));

   return status;
}

/* **************************************************************************** *
 * Function name: EMMTRIGGER_GetNumberOfPendingUpdates
 *
 * Description     : provides the number of pending updates..
 *
 * Caller            : updateManager
 *
 * Input             : void
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
UBYTE
    EMMTRIGGER_GetNumberOfPendingUpdates(_in_ E_GiM_TRIGGER_ACTION trigger_action)
    {
        GiM_STATUS          status                  = GiM_ERROR;
        UBYTE               numOfPendingUpdates     = 0;
        NVRAM_GIRGIT_INFO   girgit_nvram_data       = {0};
        E_GiM_EMM_CATEGORY emm_category   = GiM_EMM_INVALID;

        GiM_ENTRY_DBG(("EMMTRIGGER_GetNumberOfPendingUpdates()"));
        GiM_DBG(("EMMTRIGGER_GetNumberOfPendingUpdates :: trigger_action = 0x%x", trigger_action));

        for(emm_category = GiM_EMM_BASE_DU; emm_category < GiM_EMM_MAX_CATEGORIES; emm_category++)
        {
            GiM_DBG(("EMMTRIGGER_GetNumberOfPendingUpdates :: emm_category = %d f_emmActionStatus = %s", emm_category,GiMLOG_EMMActionStatus(f_emmActionStatus[emm_category])));
            if(E_GiM_ACTION_PENDING == f_emmActionStatus[emm_category])
            {
                /* Currently only DU Trigger action is processed. It can be extended to other trigger actions later. */
                if(((trigger_action & E_GiM_TRIGGER_ACTION_DU) == E_GiM_TRIGGER_ACTION_DU) ||
                    ((trigger_action & E_GiM_TRIGGER_ACTION_EPG_UPDATE) == E_GiM_TRIGGER_ACTION_EPG_UPDATE))
                {
                    GiM_DBG(("EMMTRIGGER_GetNumberOfPendingUpdates :: trigger_action is TRIGGER_ACTION_DU"));
                    status = getNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
                    if(status == GiM_OK)
                    {
                        if(TRUE ==(isPendingUpdateApplicable(&girgit_nvram_data.update_control,emm_category)))
                        {
                            GiM_DBG(("EMMTRIGGER_GetNumberOfPendingUpdates :: found applicable update ID = %d",girgit_nvram_data.pending_update_version));
                            numOfPendingUpdates++;
                        }
                    }
                }
            }
        }

        GiM_DBG(("EMMTRIGGER_GetNumberOfPendingUpdates :: numOfPendingUpdates =%d", numOfPendingUpdates ));
        GiM_EXIT_DBG(("EMMTRIGGER_GetNumberOfPendingUpdates()"));

        return numOfPendingUpdates;
    }

/* **************************************************************************** *
 * Function name: EMMTRIGGER_GetPendingTrigger
 *
 * Description     : provides the pending triggers
 *
 * Caller            : updatemanager
 *
 * Input             : trigger_action    : Trigger action - DU/Theme/ODU/ALL
 *                        trigger_control  : Trigger control data
 *
 * returns          : GiM_STATUS - GiM_OK / GiM_ERROR
 *
  * ***************************************************************************  */
GiM_STATUS
    EMMTRIGGER_GetPendingTrigger(_in_ E_GiM_TRIGGER_ACTION trigger_action,
        _out_ TRIGGER_CONTROL* trigger_control, _in_out_ UBYTE* list_size)
    {
        GiM_STATUS          status             = GiM_ERROR;
        NVRAM_GIRGIT_INFO   girgit_nvram_data  = {0};
        UBYTE               pendingListSize    = 0;
        E_GiM_EMM_CATEGORY emm_category   = GiM_EMM_INVALID;

        GiM_ENTRY_DBG(("EMMTRIGGER_GetPendingTrigger()"));
        GiM_DBG(("EMMTRIGGER_GetPendingTrigger :: trigger_action =0x%x \t trigger_control = 0x%x \t list_size = %d",
            trigger_action, trigger_control, *list_size));

        for(emm_category = GiM_EMM_BASE_DU; emm_category < GiM_EMM_MAX_CATEGORIES; emm_category++)
        {
            GiM_DBG(("EMMTRIGGER_GetPendingTrigger :: emm_category = %d f_emmActionStatus = %s", emm_category,GiMLOG_EMMActionStatus(f_emmActionStatus[emm_category])));
            if(E_GiM_ACTION_PENDING == f_emmActionStatus[emm_category])
            {
                if( (E_GiM_TRIGGER_ACTION_DU == (trigger_action  & E_GiM_TRIGGER_ACTION_DU))  ||
                    (E_GiM_TRIGGER_ACTION_EPG_UPDATE == (trigger_action  & E_GiM_TRIGGER_ACTION_EPG_UPDATE)) )
                {
                    status = getNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
                    if((GiM_OK == status)&&(pendingListSize < *list_size))
                    {
                        trigger_control[pendingListSize].control.emm_trigger.type                = GIRGIT_CONTROL_SKIN;
                        trigger_control[pendingListSize].control.emm_trigger.control.skin_control = girgit_nvram_data.update_control;
                        pendingListSize++;
                    }
                    else
                    {
                        GiM_ERROR_DBG(("EMMTRIGGER_GetPendingTrigger :: NVRAM read error"));
                    }
                }
                else
                {
                    GiM_ERROR_DBG(("EMMTRIGGER_GetPendingTrigger :: Invalid Trigger Action"));
                }
            }
            else
            {
                GiM_DBG(("EMMTRIGGER_GetPendingTrigger :: No trigger is pending "));
            }
        }
        *list_size = pendingListSize;

        GiM_DBG(("EMMTRIGGER_GetPendingTrigger :: list_size = %d \t status = %s", *list_size, GiMLOG_Status(status)));
        GiM_EXIT_DBG(("EMMTRIGGER_GetPendingTrigger()"));

        return status;
    }

GiM_STATUS
    EMMTRIGGER_SetEMMActionToRemove(E_GiM_EMM_CATEGORY emm_category)    
{
    GiM_STATUS          status      = GiM_ERROR;
    NVRAM_GIRGIT_INFO   girgit_nvram_data  = {0};


    f_emmActionStatus[emm_category] = E_GiM_ACTION_PENDING;
    f_emmGirgitAction[emm_category] = GIRGIT_ACTION_REMOVE_DU;
    status = getNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);    
    if (GiM_OK == status)
    {
        girgit_nvram_data.applied_update_version = 0;
        girgit_nvram_data.update_control.girgit_action = GIRGIT_ACTION_REMOVE_DU;
        status = putNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
    }
    return status;
}

/* **************************************************************************** *
 * Function name: EMMTRIGGER_UpdateConfigData
 *
 * Description     : Updates the NVRAM control data if  the load is SUCCESS.
 *
 * Caller            : clients who wants the trigger notifications (update Manager)
 *
 * Input             : duEmmHandle - Trigger Handle : The unique ID for a valid DU EMM.
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
GiM_STATUS
    EMMTRIGGER_UpdateConfigData(ULONG duEmmHandle,ULONG girgit_action, BOOLEAN is_success)
    {
        GiM_STATUS          status      = GiM_ERROR;
        NVRAM_GIRGIT_INFO   girgit_nvram_data  = {0};
        E_GiM_EMM_CATEGORY emm_category   = GiM_EMM_INVALID;
        UBYTE retrycount=0;

        GiM_ENTRY_DBG(("EMMTRIGGER_UpdateConfigData()"));
        GiM_DBG(("EMMTRIGGER_UpdateConfigData :: duEmmHandle = 0x%x girgit_action = %d is_success = %d", duEmmHandle,girgit_action,is_success));

        for(emm_category = GiM_EMM_BASE_DU; emm_category < GiM_EMM_MAX_CATEGORIES; emm_category++)
        {
            if(E_GiM_ACTION_PENDING == f_emmActionStatus[emm_category])
            {
                /* Get the girgit info form NVRAM */
                status = getNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);

                if (GiM_OK == status)
                {
                    if((girgit_nvram_data.pending_update_version == duEmmHandle) && (girgit_action == f_emmGirgitAction[emm_category]))
                    {
                        if(is_success == TRUE)
                        {
                            if(girgit_nvram_data.update_control.girgit_action == GIRGIT_ACTION_LOAD_DU || girgit_nvram_data.update_control.girgit_action == GIRGIT_ACTION_LOAD_EPG_UPDATE)
                            {
                                f_emmActionStatus[emm_category] = E_GiM_ACTION_EXECUTED;
                                f_emmGirgitAction[emm_category] = girgit_nvram_data.update_control.girgit_action;
                                girgit_nvram_data.applied_update_version = girgit_nvram_data.pending_update_version;
                                girgit_nvram_data.fail_count = 0;
                                status = putNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
                            }
                            else if(girgit_nvram_data.update_control.girgit_action == GIRGIT_ACTION_REMOVE_DU || girgit_nvram_data.update_control.girgit_action == GIRGIT_ACTION_REMOVE_EPG_UPDATE)
                            {
                                status = resetEMMData(emm_category);
                            }
                            else
                            {
                                status = GiM_ERROR;
                            }
                            GiM_DBG(("EMMTRIGGER_UpdateConfigData :: ActionStatus = %s \t GirgitAction = %s",
                                    GiMLOG_EMMActionStatus(f_emmActionStatus[emm_category]), GiMLOG_GirgitAction(f_emmGirgitAction[emm_category])));
                        }
                        else
                        {
                            girgit_nvram_data.fail_count++;

                            GiM_ERROR_DBG(("EMMTRIGGER_UpdateConfigData :: Update Failed for %d times..",girgit_nvram_data.fail_count));
                            
                            status=GiM_GetNumberOfDURetryCount(&retrycount);

                            if(girgit_nvram_data.fail_count >= retrycount && status==GiM_OK)
                            {
                                status = resetEMMData(emm_category);
                            }
                            else
                            {
                                status = putNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
                            }
                        }
                        break;
                    }
                    else if(girgit_nvram_data.applied_update_version == duEmmHandle && (girgit_action == GIRGIT_ACTION_REMOVE_DU || girgit_action == GIRGIT_ACTION_REMOVE_EPG_UPDATE)) 
                    {
                        girgit_nvram_data.applied_update_version = GiM_INVALID_UPDATE_VERSION;
                        status = putNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
                        break;
                    }
                    else
                    {
                        GiM_DBG(("EMMTRIGGER_UpdateConfigData :: duEmmHandle [0x%x] is not for emm_category [%d]",duEmmHandle,emm_category));
                    }
                }
                else
                {
                    GiM_ERROR_DBG(("EMMTRIGGER_UpdateConfigData :: Reading NVRAM failed"));
                    break;                
                }
            }
            else
            {
                GiM_ERROR_DBG(("EMMTRIGGER_UpdateConfigData :: No DU is pending for category %d",emm_category));
            }
        }

        GiM_DBG(("EMMTRIGGER_UpdateConfigData :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("EMMTRIGGER_UpdateConfigData()"));

        return status;
    }

/* **************************************************************************** *
 * Function name: EMMTRIGGER_ChangeUpdateMode
 *
 * Description     :
 *
 * Caller            :
 *
 * Input             :
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
GiM_STATUS
    EMMTRIGGER_ChangeUpdateMode(ULONG duEmmHandle,UBYTE update_mode)
    {
        GiM_STATUS          status      = GiM_ERROR;
        NVRAM_GIRGIT_INFO   girgit_nvram_data  = {0};
        E_GiM_EMM_CATEGORY emm_category   = GiM_EMM_INVALID;

        GiM_ENTRY_DBG(("EMMTRIGGER_ChangeUpdateMode()"));
        GiM_DBG(("EMMTRIGGER_ChangeUpdateMode :: duEmmHandle = 0x%x \t update_mode = %s", duEmmHandle, GiMLOG_UpdateMode(update_mode)));

        for(emm_category = GiM_EMM_BASE_DU; emm_category < GiM_EMM_MAX_CATEGORIES; emm_category++)
        {
            if(E_GiM_ACTION_PENDING == f_emmActionStatus[emm_category])
            {
                /* Get the girgit info form NVRAM */
                status = getNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);

                if(GiM_OK == status)
                {
                    status = GiM_ERROR;
                    if(girgit_nvram_data.pending_update_version == duEmmHandle)
                    {
                        girgit_nvram_data.update_control.update_mode = update_mode;
                        status = putNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
                        if(GiM_ERROR == status)
                        {
                            GiM_ERROR_DBG(("EMMTRIGGER_ChangeUpdateMode :: NVRAM write error"));
                        }
                        break;
                    }
                    else
                    {
                        GiM_DBG(("EMMTRIGGER_ChangeUpdateMode :: duEmmHandle [0x%x] is not for emm_category [%d]",duEmmHandle,emm_category));
                    }
                }
                else
                {
                    GiM_ERROR_DBG(("EMMTRIGGER_ChangeUpdateMode :: Reading NVRAM failed"));
                }
            }
            else
            {
                GiM_DBG(("EMMTRIGGER_ChangeUpdateMode :: No DU is pending"));
            }
        }

        GiM_DBG(("EMMTRIGGER_ChangeUpdateMode :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("EMMTRIGGER_ChangeUpdateMode()"));

        return status;
    }

/* **************************************************************************** *
 * Function name: EMMTRIGGER_UnInitialize
 *
 * Description     : Un Initialize the EMM trigger Handler.
 *
 * Caller            : clients who wants the trigger notifications (update Manager)
 *
 * Input             : void
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
GiM_STATUS
    EMMTRIGGER_UnInitialize(void)
    {
        E_GiM_EMM_CATEGORY  emm_category = GiM_EMM_BASE_DU;

        GiM_ENTRY_DBG(("EMMTRIGGER_UnInitialize()"));
        GiM_DBG(("EMMTRIGGER_UnInitialize :: "));

        for(; emm_category < GiM_EMM_MAX_CATEGORIES; emm_category++)
        {
            /* reset all cache values */
            f_emmActionStatus[emm_category]      = E_GiM_ACTION_INVALID;
            f_emmGirgitAction[emm_category]      = GIRGIT_ACTION_INVALID;
            f_emm_version[emm_category]      = GiM_INVALID_UPDATE_VERSION;
        }

        GiM_DBG(("EMMTRIGGER_UnInitialize :: status = %s", GiMLOG_Status(GiM_OK)));
        GiM_EXIT_DBG(("EMMTRIGGER_UnInitialize()"));

        return GiM_OK;
    }

/* **************************************************************************** *
 * Function name: EMMTRIGGER_HandleGirgitEMM
 *
 * Description     : Handles the DU EMM notification - validates it.
 *
 * Caller            : Trigger Handler
 *
 * Input             : data - EMM payload
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
GiM_STATUS EMMTRIGGER_HandleGirgitEMM(_in_ void *data)
{
   GiM_STATUS status = GiM_ERROR;
   GIRGIT_CONTROL girgit_control = {0};
   NVRAM_GIRGIT_INFO girgit_nvram_data = {0};
   UBYTE emm_data[255]= {0};
   UBYTE emm_size = 0;
   UBYTE emm_offset = 0;
   E_GiM_EMM_CATEGORY emm_category = GiM_EMM_INVALID;
   BOOLEAN is_gim_emm = TRUE;
   
   GiM_ENTRY_DBG(("EMMTRIGGER_HandleGirgitEMM()"));
   GiM_DBG(("EMMTRIGGER_HandleGirgitEMM :: data = 0x%x", data));

    if(NULL != data)
    {
        if(*(UBYTE*)data == 0x92)
        {
#ifdef DP_BACKWARD_COMPATIBILITY
            is_gim_emm = FALSE;
            status = convertEMMtoGiMForamt((UBYTE*)data,&emm_data[0]);
#endif
        }
        else if(*(UBYTE*)data == 0x93)
        {
            status = GiM_MemCpy(&emm_data,data,255);
        }

        GiM_DBG(("EMMTRIGGER_HandleGirgitEMM :: is_gim_emm = %d \t status = %d\n",is_gim_emm,status));

        if(status == GiM_OK)
        {
            /* Action type */
            emm_offset += sizeof(UBYTE);

            /* payload size */
            emm_size = emm_data[emm_offset];
            emm_offset += sizeof(UBYTE);

            status = GIRGITPARSER_ParseControlContent(&emm_data[emm_offset], emm_size, &girgit_control);

            if((GiM_OK == status) && (GIRGIT_CONTROL_SKIN == girgit_control.type))
            {

                emm_category = GiMUtil_GetEmmCategory(girgit_control.control.skin_control.girgit_action,girgit_control.control.skin_control.project_info.project_type);

                if(emm_category != GiM_EMM_INVALID)
                {
                    GiM_DBG(("EMMTRIGGER_HandleGirgitEMM :: emm_category = %d f_emm_version = 0x%x current_emm_version = 0x%x",
                                                        emm_category,f_emm_version[emm_category],girgit_control.version));                
                    if((girgit_control.version > f_emm_version[emm_category]) 
#ifdef DP_BACKWARD_COMPATIBILITY                        
                    ||((is_gim_emm == FALSE) && 
                         (((girgit_control.version == f_emm_version[emm_category]) && (girgit_control.control.skin_control.girgit_action != f_emmGirgitAction[GiM_EMM_BASE_DU])) ||
                           ((girgit_control.version == f_curr_nv_cfg_ver) && (girgit_control.control.skin_control.girgit_action == GIRGIT_ACTION_REMOVE_DU))))
#endif           
                    )
                    {
                        switch(girgit_control.control.skin_control.girgit_action)
                        {
                            case GIRGIT_ACTION_LOAD_DU:
                            case GIRGIT_ACTION_REMOVE_DU:
                            case GIRGIT_ACTION_LOAD_EPG_UPDATE:
                            case GIRGIT_ACTION_REMOVE_EPG_UPDATE:
                                status = handleDUEMM(&girgit_control,emm_category);
                                break;

                            case GIRGIT_ACTION_CHANGE_THEME_CATALOG_SERVICE:
                                girgit_nvram_data.update_control = girgit_control.control.skin_control;
                                girgit_nvram_data.pending_update_version = girgit_nvram_data.applied_update_version = girgit_control.control.skin_control.cfg_version;
                                status = putNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
                                if(status== GiM_OK)
                                {
                                    f_emm_version[emm_category] = girgit_control.version;
                                    f_emmGirgitAction[emm_category]  = girgit_control.control.skin_control.girgit_action;
                                    f_emmActionStatus[emm_category]  = E_GiM_ACTION_EXECUTED;                                
                                    status = TRIGGERHANDLER_NotifyTrigger(girgit_control.control.skin_control.girgit_action,
                                                E_GiM_TRIGGER_TYPE_EMM, &(girgit_control.control.skin_control));
                                }
                                break;

                            case GIRGIT_ACTION_CLEAR_NVRAM:
                                f_emm_version[emm_category] = girgit_control.version;
                                f_emmGirgitAction[emm_category] = girgit_control.control.skin_control.girgit_action;
                                f_emmActionStatus[emm_category]  = E_GiM_ACTION_EXECUTED;
                                status = handleClearNvramEMM();
                                break;

#ifdef FEATURE_GIRGIT_PERSISTENCE
                            case GIRGIT_ACTION_CLEAR_FLASH:
                                f_emm_version[emm_category] = girgit_control.version;
                                f_emmGirgitAction[emm_category] = girgit_control.control.skin_control.girgit_action;
                                f_emmActionStatus[emm_category]  = E_GiM_ACTION_EXECUTED;
                                status = PERSISTENCECONTROLLER_ClearPersistedData();
                                GiM_ResetSTB();
                                break;
#endif
                            default:
                                status = GiM_ERROR;
                                break;
                        }
                    }
                    else
                    {
                        GiM_DBG(("handleDUEMM :: Duplicate/OLD EMM.... Ignoring"));
                    }
                }
                else
                {
                    GiM_ERROR_DBG(("handleDUEMM :: Invalid EMM category"));
                }
            }
            else
            {
                GiM_ERROR_DBG(("EMMTRIGGER_HandleGirgitEMM :: EMM parsing Failed"));
            }
        }
        else
        {
            GiM_ERROR_DBG(("EMMTRIGGER_HandleGirgitEMM :: convertEMMtoGiMForamt Failed"));
        }
    }
    else
    {
        GiM_ERROR_DBG(("EMMTRIGGER_HandleGirgitEMM :: EMM data is NULL"));
    }

    GiM_DBG(("EMMTRIGGER_HandleGirgitEMM :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("EMMTRIGGER_HandleGirgitEMM()"));

   return status;
}

static GiM_STATUS handleDUEMM(GIRGIT_CONTROL* girgit_control,_in_ E_GiM_EMM_CATEGORY emm_category)
{
    GiM_STATUS status = GiM_ERROR;
    BOOLEAN update_nvram = FALSE;
    BOOLEAN notifyEMM  = FALSE;

    if(girgit_control != NULL)
    {
        status = validateGirgitEMM(girgit_control, emm_category, &update_nvram, &notifyEMM);
        if(GiM_OK == status)
        {
            if(TRUE == update_nvram)
            {
                f_emm_version[emm_category] = girgit_control->version;
                GiM_DBG(("handleDUEMM :: Persisting the DU EMM data in NVRAM"));
                status = PersistGirgitEMM(&girgit_control->control.skin_control,emm_category);
                if(GiM_OK != status)
                {
                    notifyEMM = FALSE;
                    GiM_ERROR_DBG(("handleDUEMM :: NVRAM DU Persistence failed"));
                }
                else
                {
                    f_emmGirgitAction[emm_category]  = girgit_control->control.skin_control.girgit_action;
                    f_emmActionStatus[emm_category]  = E_GiM_ACTION_PENDING;
                    GiM_DBG(("handleDUEMM :: emmActionStatus = %s \t emmGirgitAction = %s",
                    GiMLOG_EMMActionStatus(f_emmActionStatus[emm_category]), GiMLOG_GirgitAction(f_emmGirgitAction[emm_category])));
                }
            }

            if(TRUE == notifyEMM)
            {
                GiM_DBG(("handleDUEMM :: Notifying the clients"));
                status = TRIGGERHANDLER_NotifyTrigger(girgit_control->control.skin_control.girgit_action,
                E_GiM_TRIGGER_TYPE_EMM, &(girgit_control->control.skin_control));
            }
        }
        else
        {
            GiM_ERROR_DBG(("handleDUEMM :: validateGirgitEMM status = %s", GiMLOG_Status(status)));
        }
    }

    return status;
}

static GiM_STATUS handleClearNvramEMM(void)
{
    GiM_STATUS status = GiM_OK;
    E_GiM_EMM_CATEGORY emm_category = GiM_EMM_INVALID;

    for(emm_category = GiM_EMM_BASE_DU; emm_category < GiM_EMM_MAX_CATEGORIES; emm_category++)
    {
        resetEMMData(emm_category);
    }
    return status;
}

static GiM_STATUS resetPendingEMMData(E_GiM_EMM_CATEGORY emm_category)
{
    GiM_STATUS status = GiM_ERROR;
    NVRAM_GIRGIT_INFO       girgit_nvram_data      = {0};

    getNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);

    if(emm_category == GiM_EMM_BASE_DU || emm_category == GiM_EMM_THEME_DU || emm_category == GiM_EMM_BASE_EPG_UPDATE) 
    {
        f_emmGirgitAction[emm_category] = GIRGIT_ACTION_LOAD_DU;
    }
    else if(emm_category == GiM_EMM_BASE_EPG_UPDATE)
    {
        f_emmGirgitAction[emm_category] = GIRGIT_ACTION_LOAD_EPG_UPDATE;
    }
    
    f_emmActionStatus[emm_category] = E_GiM_ACTION_EXECUTED;
    if(girgit_nvram_data.update_control.girgit_action == GIRGIT_ACTION_LOAD_DU || 
        girgit_nvram_data.update_control.girgit_action == GIRGIT_ACTION_LOAD_EPG_UPDATE)
    {
        girgit_nvram_data.applied_update_version = girgit_nvram_data.pending_update_version;
    }
    else
    {
        girgit_nvram_data.pending_update_version = girgit_nvram_data.applied_update_version;
    }
    girgit_nvram_data.update_control.girgit_action = f_emmGirgitAction[emm_category];
    status = putNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
    return status;
}

static GiM_STATUS resetEMMData(E_GiM_EMM_CATEGORY emm_category)
{
    GiM_STATUS status = GiM_ERROR;

    f_emmActionStatus[emm_category] = E_GiM_ACTION_INVALID;
    f_emmGirgitAction[emm_category] = GIRGIT_ACTION_INVALID;
    f_emm_version[emm_category] = GiM_INVALID_UPDATE_VERSION;
    status = GiM_ResetEMMData(emm_category);
    return status;
}

/* **************************************************************************** *
 * Function name: validateGirgitEMM
 *
 * Description     : Validates the DU EMMs.
 *
 * Caller            : EMM Trigger Handler
 *
 * Input             : girgitEMM - EMM data
 *                        emmGirgitAction - LOAD_DU/REMOVE_DU
 *                        update_nvram - flag that indicates whether the EMM needs to be persisted
 *                        notifyEMM - flag that indicates whether to notify to clients or not.
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
static GiM_STATUS
    validateGirgitEMM( _in_ GIRGIT_CONTROL* girgit_control, _in_ E_GiM_EMM_CATEGORY emm_category, _out_ BOOLEAN *update_nvram, _out_ BOOLEAN *notifyEMM)
{
    GiM_STATUS              status          = GiM_ERROR;
    NVRAM_GIRGIT_INFO       girgit_nvram_data      = {0};
    SKIN_CONTROL            girgitEMM = {0};
    BOOLEAN                 isValid         = FALSE;

    GiM_DBG(("validateGirgitEMM :: girgit_control = 0x%x", girgit_control));

    girgitEMM = girgit_control->control.skin_control;

    /* validate the GID */
    isValid = isValidGirgitID(&girgitEMM);
    if(TRUE == isValid)
    {
        /*DU is applicable only if the targetted skin loaded */
        if(TRUE == isTargettedThemeLoaded(&girgitEMM))
        {
           /* get corresponding NVRAM EMM data      */
            status = getNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
            if((GiM_OK == status) ||(GiM_NV_ITEM_NOT_AVAILABLE == status))
            {
                GiM_DBG(("validateGirgitEMM :: emmGirgitAction = %s", GiMLOG_GirgitAction(girgitEMM.girgit_action)));
                GiM_DBG(("validateGirgitEMM :: New update version = 0x%x \t pending update version = 0x%x \t aplied update version = 0x%x",
                    girgitEMM.cfg_version, girgit_nvram_data.pending_update_version, girgit_nvram_data.applied_update_version));

                if(girgitEMM.cfg_version == girgit_nvram_data.pending_update_version)
                {
                    /* One of the following cases are possible here
                    1--> Changes in the EMM parameters ex: validity,mode,action etc.
                    2--> DU applied and Remove EMM for same DU
                    3--> EMM(Load/Remove) Pending and new EMM for same DU with diff girgit action.
                    */
                    if(girgitEMM.girgit_action != girgit_nvram_data.update_control.girgit_action)
                    {
                        if(f_emmActionStatus[emm_category] == E_GiM_ACTION_EXECUTED)
                        {
                        /* DU applied and Remove EMM for same DU */
                            if((GIRGIT_ACTION_REMOVE_DU == girgitEMM.girgit_action) || (GIRGIT_ACTION_REMOVE_EPG_UPDATE == girgitEMM.girgit_action))
                            {
                                /* persist the EMM data in NVRAM */
                                *update_nvram = TRUE;
                                GiM_DBG(("validateGirgitEMM :: DU needs to be updated in the NVRAM"));

                                /* if the DU to be removed is applied then only the registered clients are notified. else not.*/
                                GiM_DBG(("validateGirgitEMM :: DU Needs to be notified to the the clients"));
                                *notifyEMM = TRUE;
                            }
                            else
                            {
                                status = GiM_ERROR;
                            }
                        }
                        else if(f_emmActionStatus[emm_category] == E_GiM_ACTION_PENDING)
                        {
                            /* Previous EMM is pending... so just update NVRAM contents.*/
                            /* 1--> DU1 applied-->DU1 remove pending-->DU1 Load emm
                            2--> DU1 load pending-->DU1 Remove EMM
                            3--> DU1 applied --> DU2 load pending --> DU2 remove EMM
                            */
                            LOADERFACTORY_RemoveLoaderFromLoaderListEx1(girgit_nvram_data.update_control.cfg_version,girgit_nvram_data.update_control.girgit_action);
                            f_emm_version[emm_category] = girgit_control->version;
                            girgit_nvram_data.update_control = girgitEMM;
                            status = putNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
                            status |= resetPendingEMMData(emm_category);
                        }
                        else
                        {
                            status = GiM_ERROR;
                        }
                    }
                    else
                    {
                        GiM_DBG(("validateGirgitEMM :: EMM contents changed .. Persisting"));
                        f_emm_version[emm_category] = girgit_control->version;
                        girgit_nvram_data.update_control = girgitEMM;
                        status = putNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
                    }
                }
                else if(girgitEMM.cfg_version == girgit_nvram_data.applied_update_version)
                {
                    /* 1--> DU1 applied-->DU2 LOAD pending-->DU1 Remove emm */
                    if( (GIRGIT_ACTION_REMOVE_DU == girgitEMM.girgit_action) || (GIRGIT_ACTION_REMOVE_EPG_UPDATE == girgitEMM.girgit_action))
                    {
                        *notifyEMM = TRUE;
                        GiM_DBG(("validateGirgitEMM :: DU Needs to be notified to the the clients"));
                    }
                    else
                    {
                        status = GiM_ERROR;
                    }
                }
                else
                {
                    /* New DU has arrived - check the Girgit action */
                    if(GIRGIT_ACTION_LOAD_DU == girgitEMM.girgit_action || GIRGIT_ACTION_LOAD_EPG_UPDATE== girgitEMM.girgit_action)
                    {
                        GiM_DBG(("validateGirgitEMM :: validating the LOAD DU EMM"));
                        status = validateLoadDUEMM(&girgitEMM, update_nvram, notifyEMM);
                    }
                    else
                    {
                        /* update version for the remove EMM can either be "< or =" applied/pending DU fileversion
                        * and cannot be greater  - So discard the EMM */
                        GiM_DBG(("validateGirgitEMM :: REMOVE EMM - discarding"));
                        status = GiM_ERROR;
                    }
                }
            }
            else
            {
                GiM_ERROR_DBG(("validateGirgitEMM :: NVRAM Read error"));
            }
        }
        else
        {
            GiM_ERROR_DBG(("validateGirgitEMM :: DU IS TARGETTED FOR DEFFERENT THEME"));
        }
    }
    else
    {
         GiM_ERROR_DBG(("EMMTRIGGER_HandleGirgitEMM :: INVALID GID"));
    }

    GiM_DBG(("EMMTRIGGER_HandleGirgitEMM :: status = %s \t update_nvram = %s \t notifyEMM = %s",
        GiMLOG_Status(status), GiMLOG_BooleanStatus(*update_nvram), GiMLOG_BooleanStatus(*notifyEMM)));

    return status;
}



/* **************************************************************************** *
 * Function name: PersistGirgitEMM
 *
 * Description     : Persists the DU EMM data on NVRAM.
 *
 * Caller            : clients who wants the trigger notifications (update Manager)
 *
 * Input             : girgitEMM       :  DU EMM data to be persisted.
 *                        emm_category   :  emm category
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
static GiM_STATUS
    PersistGirgitEMM(_in_ SKIN_CONTROL *girgitEMM, _in_ E_GiM_EMM_CATEGORY emm_category)
    {
        GiM_STATUS              status          = GiM_ERROR;
        NVRAM_GIRGIT_INFO       girgit_nvram_data      = {0};

        GiM_DBG(("PersistGirgitEMM :: girgitEMM = 0x%x", girgitEMM));

        status = getNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
        if((GiM_OK == status) ||(GiM_NV_ITEM_NOT_AVAILABLE == status))
        {
            if( (girgitEMM->girgit_action == GIRGIT_ACTION_REMOVE_DU) || (girgitEMM->girgit_action == GIRGIT_ACTION_REMOVE_EPG_UPDATE))
            {
                girgit_nvram_data.applied_update_version = GiM_INVALID_UPDATE_VERSION;
            }
            girgit_nvram_data.update_control = *girgitEMM;
            girgit_nvram_data.pending_update_version = girgitEMM->cfg_version;

            status = putNvramGirgitEMMInfo(&girgit_nvram_data,emm_category);
            if(GiM_OK != status)
            {
                GiM_ERROR_DBG(("PersistGirgitEMM :: NVRAM write error"));
            }
        }
        else
        {
            GiM_ERROR_DBG(("PersistGirgitEMM :: NVRAM read error"));
        }

        GiM_DBG(("PersistGirgitEMM :: status = %d",status));

        return status;
    }

/* **************************************************************************** *
 * Function name: isPendingUpdateApplicable
 *
 * Description     : Validates the DU validity- of the pending DUs.
 *
 * Caller            :
 *
 * Input             : void
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
static BOOLEAN  isPendingUpdateApplicable(_in_ SKIN_CONTROL *girgitEMM,_in_ E_GiM_EMM_CATEGORY emm_category)
{
    GiM_STATUS  status    = GiM_ERROR;
    BOOLEAN     isValid          = FALSE;
    ULONG       girgitResolution = RESOLUTION_NONE;
    ULONG       ansi_time = 0;

    GiM_DBG(("isPendingUpdateApplicable :: girgitEMM = 0x%x", girgitEMM));

    if(girgitEMM != NULL)
    {
        if(isValidGirgitID(girgitEMM))
        {
            GiM_DBG(("isPendingUpdateApplicable :: %s", GiMLOG_GirgitAction(girgitEMM->girgit_action)));
            if(girgitEMM->girgit_action == GIRGIT_ACTION_LOAD_DU || girgitEMM->girgit_action == GIRGIT_ACTION_LOAD_EPG_UPDATE)
            {
                
                if(TRUE == isTargettedThemeLoaded(girgitEMM))
                {
                    girgitResolution = GIRGITMANAGER_GetCurrentResolution();

                    GiM_DBG(("isPendingUpdateApplicable :: applied resolution = %x \t DU Resolution = %x",
                        girgitResolution, girgitEMM->project_info.resolution_modified));

                    if(girgitResolution & girgitEMM->project_info.resolution_modified)
                    {
                        /* Get the Ansi Time to validate the DU */
                        status = GiM_GetCurrentUTCTimeAsLong(&ansi_time);

                        GiM_DBG(("isPendingUpdateApplicable() ansi_time = 0x%x start_time =0x%x end_time =0x%x",
                            ansi_time, girgitEMM->project_info.start_time, girgitEMM->project_info.end_time ));

                        /* Check the validity */
                        if((GiM_OK == status) && (ansi_time >=  girgitEMM->project_info.start_time) && (ansi_time <  girgitEMM->project_info.end_time))
                        {
                           isValid = TRUE;
                        }
                    }
                }
            }
            else if((girgitEMM->girgit_action == GIRGIT_ACTION_REMOVE_DU) ||(girgitEMM->girgit_action == GIRGIT_ACTION_REMOVE_EPG_UPDATE))
            {
                if(TRUE == GiMUtil_isSkinLoaded(girgitEMM->cfg_version, GiMUtil_GetSkinCategory(emm_category)))
                {
                    isValid = TRUE;
                }
            }         
        }
        else
        {
            GiM_ERROR_DBG(("EMMTRIGGER_HandleGirgitEMM :: INVALID GID"));
            resetEMMData(emm_category);
        }
    }

    GiM_DBG(("isPendingUpdateApplicable :: isValid = %s", GiMLOG_BooleanStatus(isValid)));

    return isValid;
}

/* **************************************************************************** *
 * Function name: validateLoadDUEMM
 *
 * Description     : Validates load DU  notification.
 *
 * Caller            : Girgit EMM handler
 *
 * Input             : girgitEMM - EMM data
 *
 * returns          : TRUE - if valid / FALSE - otherwise
 *
  * ***************************************************************************  */
static GiM_STATUS validateLoadDUEMM(_in_ SKIN_CONTROL *girgitEMM, _out_ BOOLEAN *update_nvram, _out_ BOOLEAN *notifyEMM)
{
   GiM_STATUS            status = GiM_ERROR;
   ULONG                 ansi_time = 0;

   GiM_DBG(("validateLoadDUEMM :: girgitEMM = 0x%x", girgitEMM));

    if(TRUE == isResolutionSupported(girgitEMM))
    {
        if(GIRGITMANAGER_GetTDTStatus() == TDT_PROCESSED_OK)
        {
            status = GiM_GetCurrentUTCTimeAsLong(&ansi_time);

            /* Check the Resolutions supported  &  Check the validity of the DU */
            if((GiM_OK == status) && (ansi_time < girgitEMM->project_info.end_time))
            {
                *update_nvram = TRUE;
                GiM_DBG(("validateLoadDUEMM :: Applied resolution = 0x%x \t DU Resolution = 0x%x",
                    GIRGITMANAGER_GetCurrentResolution(), girgitEMM->project_info.resolution_modified));

                if(GIRGITMANAGER_GetCurrentResolution() & girgitEMM->project_info.resolution_modified)
                {
                    if(ansi_time >= girgitEMM->project_info.start_time)
                    {
                        GiM_DBG(("validateLoadDUEMM :: ansi_time = 0x%x \t DU start time = 0x%x end_time = 0x%x",
                            ansi_time, girgitEMM->project_info.start_time,girgitEMM->project_info.end_time));

                        *notifyEMM = TRUE;
                    }
                    else
                    {
                        GiM_ERROR_DBG(("validateLoadDUEMM :: Future DU"));
                    }
                }
                else
                {
                    GiM_ERROR_DBG(("validateLoadDUEMM :: DU resolution[0x%x] - Not current resolution",
                            girgitEMM->project_info.resolution_modified));
                }
            }
            else
            {
                GiM_ERROR_DBG(("validateLoadDUEMM :: Expired DU ... EMM Discarded"));
            }
        }
        else
        {
            GiM_ERROR_DBG(("validateLoadDUEMM :: TDT not acquired - EMM Discarded"));
        }
    }
    else
    {
        GiM_ERROR_DBG(("validateLoadDUEMM :: DU Resolution is not supported in the box"));
    }

   GiM_DBG(("validateLoadDUEMM :: status = %s \t update_nvram = %s \t notifyEMM = %s",
    GiMLOG_Status(status), GiMLOG_BooleanStatus(*update_nvram), GiMLOG_BooleanStatus(*notifyEMM)));

   return status;
}


/* **************************************************************************** *
 * Function name: isValidGirgitID
 *
 * Description     : Validate the GID of the DU.
 *
 * Caller            : EMM handler
 *
 * Input             : girgitEMM - EMM payload
 *
 * returns          : TRUE - if valid / false - otherwise.
 *
  * ***************************************************************************  */
static BOOLEAN isValidGirgitID(SKIN_CONTROL *girgitEMM)
{

    ULONG projectID;
    ULONG projectVer;
    GiM_STATUS status = GiM_ERROR;
    BOOLEAN validity = FALSE;

    GiM_DBG(("isValidGirgitID :: girgitEMM = 0x%x", girgitEMM));

    status = GIRGITMANAGER_GetGID(&projectID, &projectVer);
    if(GiM_OK == status)
    {
        GiM_DBG(("isValidGirgitID :: Box projectID = 0x%x \t DU projectID = 0x%x \t Box projectVer = 0x%x \t DU projectVer = 0x%x",
            projectID, girgitEMM->project_info.project_id, projectVer, girgitEMM->project_info.project_version));

        if( (projectID == girgitEMM->project_info.project_id) &&
            (projectVer == girgitEMM->project_info.project_version))
        {
            GiM_DBG(("isValidGirgitID :: It's a valid DU"));
            validity = TRUE;
        }
    }
    else
    {
        GiM_DBG(("isValidGirgitID :: Error occured while getting the box GID"));
    }

    GiM_DBG(("isValidGirgitID :: validity = %s", GiMLOG_BooleanStatus(validity)));

    return validity;
}

/* **************************************************************************** *
 * Function name: isTargettedSkinLoaded
 *
 * Description     :
 *
 * Caller            :
 *
 * Input             :
 *
 * returns          :
 *
  * ***************************************************************************  */
static BOOLEAN isTargettedThemeLoaded(SKIN_CONTROL *girgitEMM)
{
    GiM_STATUS status = GiM_ERROR;
    BOOLEAN  is_targetted  = FALSE;
    ULONG    applied_themeID = 0;
    ULONG themeID = 0;

    GiM_DBG(("isTargettedThemeLoaded :: girgitEMM = 0x%x", girgitEMM));

    /* get the targetted skin */
    themeID = girgitEMM->project_info.skin_id;
    GiM_DBG(("isTargettedThemeLoaded :: EMM themeID = 0x%x ", themeID));

    status = GiMUtil_GetSkinIDForSkinCategory(SKIN_BASE_THEME, &applied_themeID);
    if((status == GiM_OK) && (girgitEMM->girgit_action == GIRGIT_ACTION_LOAD_EPG_UPDATE ||  themeID == applied_themeID))
    {
        GiM_DBG(("isTargettedThemeLoaded :: BASE THEME ID = 0x%x", applied_themeID));
        is_targetted = TRUE;
    }

    if(is_targetted == FALSE) {
        status = GiMUtil_GetSkinIDForSkinCategory(SKIN_DERIVED_THEME, &applied_themeID);
        if((status == GiM_OK) && (themeID == applied_themeID))
        {
            GiM_DBG(("isTargettedThemeLoaded :: DERIVED THEME ID = 0x%x", applied_themeID));
            is_targetted = TRUE;
        }
    }

    if(is_targetted == FALSE) {
        status = GiMUtil_GetSkinIDForSkinCategory(SKIN_BASE_EPG_UPDATE, &applied_themeID);
        /* If a Remove EMM is pending for the loaded EPG Update, then we should not process actions for it's children EMMs (load or remove)
         * Same holds good for Load EMM for EPG Update, because whle loading it would remove the eixsting EPG Update and hence the children
         * of the existing EPG update need not be processed.
         */
        if((status == GiM_OK) && (themeID == applied_themeID) && f_emmActionStatus[GiM_EMM_BASE_EPG_UPDATE] == E_GiM_ACTION_EXECUTED)
        {
            GiM_DBG(("isTargettedThemeLoaded :: EPG UPDATE ID = 0x%x", applied_themeID));
            is_targetted = TRUE;
        }
    }

    GiM_DBG(("isTargettedThemeLoaded :: is_targetted = %s", GiMLOG_BooleanStatus(is_targetted)));

    return is_targetted;
}

/* **************************************************************************** *
 * Function name: getNvramGirgitEMMInfo
 *
 * Description     : this gets the DU control data from NVRAM.
 *
 * Caller            :
 *
 * Input             : girgit_nvram_data - out parameter wherein the DU control info is coped from NVRAM.
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
static GiM_STATUS getNvramGirgitEMMInfo(NVRAM_GIRGIT_INFO *girgit_nvram_data, _in_ E_GiM_EMM_CATEGORY emm_category)
{
    GiM_STATUS status = GiM_ERROR;

    status = GiM_NvramGetGirgitEMMInfo(girgit_nvram_data, emm_category);

    GiM_DBG(("getNvramGirgitEMMInfo: emm_category = %d applied_update_version = %d pending_update_version = %d emm_version = %d fail_count = %d\n",
                    emm_category,
                    girgit_nvram_data->applied_update_version,girgit_nvram_data->pending_update_version,
                    girgit_nvram_data->emm_version,girgit_nvram_data->fail_count));
    GiM_DBG(("getNvramGirgitEMMInfo emm_category = %d girgit_action = %d update_mode = %d cfg_version = %d project_type = %d project_id = 0x%x\n",
                    girgit_nvram_data->emm_category,girgit_nvram_data->update_control.girgit_action,girgit_nvram_data->update_control.update_mode,
                    girgit_nvram_data->update_control.cfg_version,girgit_nvram_data->update_control.project_info.project_type,
                    girgit_nvram_data->update_control.project_info.project_id));
    GiM_DBG(("getNvramGirgitEMMInfo project_version = 0x%x skin_id = %d resolution_modified = %d start_time =0x%x end_time = 0x%x\n",
                    girgit_nvram_data->update_control.project_info.project_version,
                    girgit_nvram_data->update_control.project_info.skin_id,girgit_nvram_data->update_control.project_info.resolution_modified,
                    girgit_nvram_data->update_control.project_info.start_time,girgit_nvram_data->update_control.project_info.end_time));        
    GiM_DBG(("getNvramGirgitEMMInfo mode = 0x%x service_id = %d TSID = %d NWID =%d\n",
                    girgit_nvram_data->update_control.girgit_locator.mode,
                    girgit_nvram_data->update_control.girgit_locator.loc.serv_ref.service_id,
                    girgit_nvram_data->update_control.girgit_locator.loc.serv_ref.transport_stream_id,
                    girgit_nvram_data->update_control.girgit_locator.loc.serv_ref.original_network_id));

    GiM_DBG(("getNvramGirgitEMMInfo :: status = %s", GiMLOG_Status(status)));

    return status;
}


/* **************************************************************************** *
 * Function name: putNvramGirgitEMMInfo
 *
 * Description     : this puts the DU control data in NVRAM.
 *
 * Caller            :
 *
 * Input             : girgit_nvram_data - which needs to be persisted in NVRAM.
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
static GiM_STATUS putNvramGirgitEMMInfo(NVRAM_GIRGIT_INFO *girgit_nvram_data, _in_ E_GiM_EMM_CATEGORY emm_category)
{
    GiM_STATUS status = GiM_ERROR;

    if(girgit_nvram_data != NULL)
    {
        girgit_nvram_data->emm_category = emm_category;
        if(girgit_nvram_data->emm_version != f_emm_version[emm_category])
        {
            girgit_nvram_data->emm_version = f_emm_version[emm_category];
            girgit_nvram_data->fail_count = 0;
        }
#ifdef DP_BACKWARD_COMPATIBILITY
        if(emm_category == GiM_EMM_BASE_DU)
        {
            f_curr_nv_cfg_ver = girgit_nvram_data->applied_update_version;
        }
#endif

        status = GiM_NvramPutGirgitEMMInfo(girgit_nvram_data, emm_category);

    GiM_DBG(("putNvramGirgitEMMInfo applied_update_version = %d pending_update_version = %d emm_version = %d fail_count = %d\n",
                    girgit_nvram_data->applied_update_version,girgit_nvram_data->pending_update_version,
                    girgit_nvram_data->emm_version,girgit_nvram_data->fail_count));
    GiM_DBG(("putNvramGirgitEMMInfo emm_category = %d girgit_action = %d update_mode = %d cfg_version = %d project_type = %d project_id = 0x%x\n",
                    girgit_nvram_data->emm_category,girgit_nvram_data->update_control.girgit_action,girgit_nvram_data->update_control.update_mode,
                    girgit_nvram_data->update_control.cfg_version,girgit_nvram_data->update_control.project_info.project_type,
                    girgit_nvram_data->update_control.project_info.project_id));
    GiM_DBG(("putNvramGirgitEMMInfo project_version = 0x%x skin_id = %d resolution_modified = %d start_time =0x%x end_time = 0x%x\n",
                    girgit_nvram_data->update_control.project_info.project_version,
                    girgit_nvram_data->update_control.project_info.skin_id,girgit_nvram_data->update_control.project_info.resolution_modified,
                    girgit_nvram_data->update_control.project_info.start_time,girgit_nvram_data->update_control.project_info.end_time));        
    GiM_DBG(("putNvramGirgitEMMInfo mode = 0x%x service_id = %d TSID = %d NWID =%d\n",
                    girgit_nvram_data->update_control.girgit_locator.mode,
                    girgit_nvram_data->update_control.girgit_locator.loc.serv_ref.service_id,
                    girgit_nvram_data->update_control.girgit_locator.loc.serv_ref.transport_stream_id,
                    girgit_nvram_data->update_control.girgit_locator.loc.serv_ref.original_network_id));
    }
    GiM_DBG(("putNvramGirgitEMMInfo :: status = %s", GiMLOG_Status(status)));

    return status;
}


/* **************************************************************************** *
 * Function name: isResolutionSupported
 *
 * Description     : tells whether the DU resolution is supported or not..
 *
 * Caller            :
 *
 * Input             : girgitEMM - DU EMM data
 *
 * returns          : TRUE - if supported / FALSE - otherwise.
 *
  * ***************************************************************************  */
static BOOLEAN isResolutionSupported(SKIN_CONTROL *girgitEMM)
{
   BOOLEAN isSupported = FALSE;

   GiM_DBG(("isResolutionSupported :: "));

   if(GIRGITMANAGER_GetSupportedResolutions() & girgitEMM->project_info.resolution_modified)
   {
       isSupported = TRUE;
   }

   GiM_DBG(("isResolutionSupported :: isSupported = %s", GiMLOG_BooleanStatus(isSupported)));

   return isSupported;
}

#ifdef DP_BACKWARD_COMPATIBILITY
GiM_STATUS convertEMMtoGiMForamt(UBYTE* old_emm,UBYTE* new_emm)
{
    GiM_STATUS status =GiM_ERROR;
    ULONG theme_id = 1;
    USHORT res_modified = (USHORT)GIRGITMANAGER_GetSupportedResolutions();
    UBYTE old_emm_offset = 0,new_emm_offset = 0;
    
    if((old_emm != NULL) && (new_emm != NULL))
    {
        /* Action Type*/
        new_emm[new_emm_offset++] = 0x93;
        old_emm_offset++;

        /* Payload Size*/
        new_emm_offset++;
        old_emm_offset++;

        /* GiM File Type */
        new_emm[new_emm_offset++] = GIRGIT_CONTENT_UPDATE_CTRL;

        /* Systax Version */
        new_emm[new_emm_offset++] = 0;

        /* File Version */
        CHANGE_LE2BE_LONG(&old_emm[3],&new_emm[new_emm_offset]);
        new_emm_offset+=4;

        /* Girgit Action */
        new_emm[new_emm_offset++] = old_emm[old_emm_offset++];

        /* Update Mode */
        new_emm[new_emm_offset++] = old_emm[old_emm_offset + 4];

        /* CfgVer */
        CHANGE_LE2BE_LONG(&old_emm[old_emm_offset],&new_emm[new_emm_offset]);
        old_emm_offset += 5;
        new_emm_offset += 4;

        /* Project Info Syntax Version*/
        new_emm[new_emm_offset++] = 0;

        /* Project Type */
        new_emm[new_emm_offset++] = GIRGIT_PROJECT_BASE_DU;

        /* Project ID */
        CHANGE_LE2BE_LONG(&old_emm[old_emm_offset],&new_emm[new_emm_offset]);
        old_emm_offset += 4;
        new_emm_offset += 4;

        /* Project Version */
        CHANGE_LE2BE_LONG(&old_emm[old_emm_offset],&new_emm[new_emm_offset]);
        old_emm_offset += 4;
        new_emm_offset += 4;

        /* Skin ID */
        GiMUtil_GetLongFromByteArray((UBYTE*)&theme_id,&new_emm[new_emm_offset]);
        new_emm_offset +=4;

        /* Resolutions Modified */
        GiMUtil_GetShortFromByteArray((UBYTE*)&res_modified,&new_emm[new_emm_offset]);
        new_emm_offset+=2;

        /* Start Date */
        CHANGE_LE2BE_LONG(&old_emm[old_emm_offset],&new_emm[new_emm_offset]);
        old_emm_offset += 4;
        new_emm_offset += 4;

        /* End Date */
        CHANGE_LE2BE_LONG(&old_emm[old_emm_offset],&new_emm[new_emm_offset]);
        old_emm_offset += 4;
        new_emm_offset += 4;

        /* Girgit Locator Syntax Version*/
        new_emm[new_emm_offset++] = 0;

        /* Girgit Locator  Type */
        new_emm[new_emm_offset++] = old_emm[old_emm_offset++];

        /* NW ID */
        CHANGE_LE2BE_SHORT(&old_emm[old_emm_offset],&new_emm[new_emm_offset]);
        old_emm_offset += 2;
        new_emm_offset += 2;

        /* TS ID */
        CHANGE_LE2BE_SHORT(&old_emm[old_emm_offset],&new_emm[new_emm_offset]);
        old_emm_offset += 2;
        new_emm_offset += 2;

        /* Service ID */
        CHANGE_LE2BE_SHORT(&old_emm[old_emm_offset],&new_emm[new_emm_offset]);
        old_emm_offset += 2;
        new_emm_offset += 2;

        if((old_emm_offset <= old_emm[1]+2) && (new_emm_offset < 255))
        {
            /* Payload Size*/
            new_emm[1] = new_emm_offset;
            status = GiM_OK;
        }
    }
    return status;
}
#endif

