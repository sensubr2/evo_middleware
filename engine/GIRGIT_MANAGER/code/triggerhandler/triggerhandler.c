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
*  Task/Module Name    :  Trigger Handler                                     *
*  File Name           :  TriggerHandler.c                                    *
*  Author              :  Praveen P S.                                    *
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

#include "girgitcontrol.h"
#include "triggerhandler.h"
#include "emmtrigger.h"
#include "urltrigger.h"


#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_TRIGGERHANDLER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

static E_GiM_TRIGGER_ACTION f_triggerAction     = E_GiM_TRIGGER_ACTION_INVALID;
static fpTriggerHandlerCB   fp_triggerHandler   = NULL;

static TRIGGER_OPERATIONS   fpTriggerOperation[] =
    {
        {   EMMTRIGGER_Initialize,
            EMMTRIGGER_HandleTimeNotification,
            EMMTRIGGER_HandleResolutionChange,
            EMMTRIGGER_GetNumberOfPendingUpdates,
            EMMTRIGGER_GetPendingTrigger,
            EMMTRIGGER_UnInitialize
        },
        {
            URLTRIGGER_Initialize,
            URLTRIGGER_HandleTimeNotification,
            URLTRIGGER_HandleResolutionChange,
            URLTRIGGER_GetNumberOfPendingUpdates,
            URLTRIGGER_GetPendingTrigger,
            URLTRIGGER_UnInitialize
        }
    };

static BOOLEAN isTriggerActionRegistered(_in_ UBYTE girgit_action);

/* **************************************************************************** *
  *                                              INTERNAL FUNCTIONS                                                        *
  * ***************************************************************************  */



/* **************************************************************************** *
 * Function name: TRIGGERHANDLER_Init
 *
 * Description     : Initializes the Trigger handler and its subsystems
 *
 * Caller            : update Manager
 *
 * Input             : void
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
 * ***************************************************************************  */
GiM_STATUS
    TRIGGERHANDLER_Init(void)
    {
        GiM_STATUS          status          = GiM_OK;
        UBYTE               subSystemIndex  = 0;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_Init()"));
        GiM_DBG(("TRIGGERHANDLER_Init ::"));

        /* Initialize all the clients */
        for(subSystemIndex = 0; subSystemIndex < E_GiM_TRIGGER_SUB_SYSTEM_LAST; subSystemIndex++)
        {
            status |= (fpTriggerOperation[subSystemIndex].InitSubSystem)();
        }

        GiM_DBG(("TRIGGERHANDLER_Init :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_Init()"));
        return status;
    }


/* **************************************************************************** *
 * Function name: TRIGGERHANDLER_UnInit
 *
 * Description     : Un initialize trigger handler.
 *
 * Caller            : clients who wants the trigger notifications (update Manager)
 *
 * Input             : void
 *
 * returns          :
 *
  * ***************************************************************************  */

void
    TRIGGERHANDLER_UnInit(void)
    {
        UBYTE               subSystemIndex  = 0;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_UnInit()"));

        /* Uninitialize call back function */
        fp_triggerHandler   = NULL;
        f_triggerAction     = E_GiM_TRIGGER_ACTION_INVALID;

        /* Uninitialize all the client */
        for(subSystemIndex = 0; subSystemIndex < E_GiM_TRIGGER_SUB_SYSTEM_LAST; subSystemIndex++)
        {
            (fpTriggerOperation[subSystemIndex].UnInitSubSystem)();
        }

        GiM_EXIT_DBG(("TRIGGERHANDLER_UnInit()"));
    }


/* **************************************************************************** *
 * Function name: TRIGGERHANDLER_RegisterTrigger
 *
 * Description     : Registers the clients who wants the trigger notifications.
 *
 * Caller            : clients who wants the trigger notifications (update Manager)
 *
 * Input             : client_id            : ID of the client who wants the trigger notifications.
 *                        triggerCallBack  : call back function
 *                        trigger_action    : Trigge action - DU/Theme/ODU/ALL
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */

GiM_STATUS
    TRIGGERHANDLER_RegisterTrigger(_in_ ULONG client_id, _in_ fpTriggerHandlerCB triggerCallBack,
        _in_ E_GiM_TRIGGER_ACTION trigger_action)
    {
        GiM_STATUS              status      = GiM_ERROR;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_RegisterTrigger()"));
        GiM_DBG(("TRIGGERHANDLER_RegisterTrigger :: triggerCallBack =0x%x trigger_action =0x%x client_id =%ld",
            triggerCallBack, trigger_action, client_id));

        /* Need to implement the client part */

        if( (NULL != triggerCallBack) && (E_GiM_TRIGGER_ACTION_INVALID != trigger_action) )
        {
            /* Update the call back function */
            fp_triggerHandler = triggerCallBack;

            /* Add the given trigger action */
            f_triggerAction |= trigger_action;

            GiM_DBG(("TRIGGERHANDLER_RegisterTrigger() f_triggerAction =0x%x", f_triggerAction));
            status = GiM_OK;
        }
        else
        {
            GiM_ERROR_DBG(("TRIGGERHANDLER_RegisterTrigger() <ERROR: triggerCallBack is NULL>"));
        }

        GiM_DBG(("TRIGGERHANDLER_RegisterTrigger :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_RegisterTrigger()"));

        return status;
    }

/* **************************************************************************** *
 * Function name: TRIGGERHANDLER_UnRegisterTrigger
 *
 * Description     : Un Registers the registered clients.
 *
 * Caller            : update Manager
 *
 * Input             : trigger_action    : Trigge action - DU/Theme/ODU/ALL
 *                        client_id            : ID of the client who wants the trigger notifications.
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */

GiM_STATUS
    TRIGGERHANDLER_UnRegisterTrigger(_in_ E_GiM_TRIGGER_ACTION trigger_action, _in_ ULONG client_id)
    {
        GiM_STATUS              status      = GiM_ERROR;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_UnRegisterTrigger()"));
        GiM_DBG(("TRIGGERHANDLER_UnRegisterTrigger :: trigger_action =0x%x client_id =%ld", trigger_action, client_id));

        /* Need to implement the client part */

        if(E_GiM_TRIGGER_ACTION_INVALID != trigger_action)
        {
            /* Remove the given trigger action */
            f_triggerAction &= ~trigger_action;
            status = OK;
        }
        GiM_DBG(("TRIGGERHANDLER_UnRegisterTrigger() f_triggerAction  =0x%x", f_triggerAction ));

        GiM_DBG(("TRIGGERHANDLER_UnRegisterTrigger:: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_UnRegisterTrigger()"));
        return status;
    }

GiM_STATUS
    TRIGGERHANDLER_HandleTimeNotification()
    {
        GiM_STATUS status           = GiM_OK;
        UBYTE      subSystemIndex   = 0;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_HandleTimeNotification()"));

        for(subSystemIndex = 0; subSystemIndex < E_GiM_TRIGGER_SUB_SYSTEM_LAST; subSystemIndex++)
        {
            status |= (fpTriggerOperation[subSystemIndex].HandleTimeNotification)();
        }

        GiM_DBG(("TRIGGERHANDLER_HandleTimeNotification :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_HandleTimeNotification()"));
        return status;
    }

GiM_STATUS
    TRIGGERHANDLER_HandleResolutionChange(ULONG skin_id,E_GiM_RESOLUTION resolution)
    {
        GiM_STATUS status           = GiM_OK;
        UBYTE      subSystemIndex   = 0;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_HandleResolutionChange()"));

        for(subSystemIndex = 0; subSystemIndex < E_GiM_TRIGGER_SUB_SYSTEM_LAST; subSystemIndex++)
        {
            status |= (fpTriggerOperation[subSystemIndex].HandleResolutionChange)(skin_id,resolution);
        }

        GiM_DBG(("TRIGGERHANDLER_HandleResolutionChange :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_HandleResolutionChange()"));
        return status;
    }

/* **************************************************************************** *
 * Function name: TRIGGERHANDLER_GetNumberOfPendingUpdates
 *
 * Description     : gets the number of pending updates.
 *
 * Caller            : clients who wants the trigger notifications (update Manager)
 *
 * Input             : client_id               : ID of the client who wants the trigger notifications.
 *                        pending_updates  : number of pending updates
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */

GiM_STATUS
    TRIGGERHANDLER_GetNumberOfPendingUpdates(_in_ ULONG client_id, _in_ E_GiM_TRIGGER_ACTION trigger_action,
           _out_ UBYTE *pending_updates)
    {
        GiM_STATUS  status              = GiM_ERROR;
        UBYTE       subSystemIndex      = 0;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_GetNumberOfPendingUpdates()"));
        GiM_DBG(("TRIGGERHANDLER_GetNumberOfPendingUpdates :: client_id = 0x%x \t trigger_action = 0x%x", trigger_action));

        if( NULL != pending_updates )
        {
            /* Initialise the number of pending updates to zero */
            *pending_updates = 0;

            for(subSystemIndex = 0; subSystemIndex < E_GiM_TRIGGER_SUB_SYSTEM_LAST; subSystemIndex++)
            {
                *pending_updates  += (fpTriggerOperation[subSystemIndex].GetNumberOfPendingUpdates)(trigger_action);
            }

            GiM_DBG(("TRIGGERHANDLER_GetNumberOfPendingUpdates :: pending_updates =0x%x", *pending_updates ));
            status = GiM_OK;
        }
        else
        {
            GiM_ERROR_DBG(("TRIGGERHANDLER_GetNumberOfPendingUpdates() <ERROR: pending_updates is NULL>"));
        }

        GiM_DBG(("TRIGGERHANDLER_GetNumberOfPendingUpdates :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_GetNumberOfPendingUpdates()"));
        return status;
    }
/* **************************************************************************** *
 * Function name: TRIGGERHANDLER_GetPendingTrigger
 *
 * Description     : gets the pending updates.
 *
 * Caller            : clients who wants the trigger notifications (update Manager)
 *
 * Input             : client_id            : ID of the client who wants the trigger notifications.
 *                        trigger_action    : Trigge action - DU/Theme/ODU/ALL
 *                        trigger_control  : persisted trigger data
 *                        list_size            : pending trigger list size
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */

GiM_STATUS
    TRIGGERHANDLER_GetPendingTrigger(_in_ ULONG client_id, _in_ E_GiM_TRIGGER_ACTION trigger_action,
        _out_ TRIGGER_CONTROL* trigger_control, _in_out_ UBYTE* list_size)
    {
        GiM_STATUS          status          = GiM_ERROR;
        UBYTE               subSystemIndex  = 0;
        UBYTE               pending_updates = 0;
        UBYTE               updates_perSubSys = 0;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_GetPendingTrigger()"));
        GiM_DBG(("TRIGGERHANDLER_GetPendingTrigger :: client_id = %d \t trigger_action =0x%x \t trigger_control = 0x%x \t list_size = %d",
            client_id, trigger_action, trigger_control, *list_size));

        if((NULL != trigger_control) && (NULL != list_size))
        {
            status = TRIGGERHANDLER_GetNumberOfPendingUpdates(client_id, trigger_action, &pending_updates);
            if(GiM_OK == status)
            {
                if(*list_size >= pending_updates)
                {
                     *list_size = 0;
                    
                     
                     for(subSystemIndex = 0; subSystemIndex < E_GiM_TRIGGER_SUB_SYSTEM_LAST; subSystemIndex++)
                     {
                         updates_perSubSys = (fpTriggerOperation[subSystemIndex].GetNumberOfPendingUpdates)(trigger_action);
                         status = (fpTriggerOperation[subSystemIndex].GetPendingTrigger)(trigger_action, trigger_control, &updates_perSubSys);
                         if (GiM_OK == status)
                         {
                             trigger_control = trigger_control + (updates_perSubSys * sizeof(TRIGGER_CONTROL));                            
                             *list_size += updates_perSubSys;
                         }
                     }
                }
            }
        }
        else
        {
            GiM_ERROR_DBG(("TRIGGERHANDLER_GetPendingTrigger() <ERROR: trigger_control is NULL>"));
        }

        GiM_DBG(("TRIGGERHANDLER_GetPendingTrigger :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_GetPendingTrigger()"));
        return status;
    }

/* **************************************************************************** *
 * Function name: TRIGGERHANDLER_UpdateConfigData
 *
 * Description     : Updates the persisted DU control data about the load status.
 *
 * Caller            : update Manager
 *
 * Input             : duEmmHandle            : unique handle of the perticular DU EMM notification.
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
GiM_STATUS
    TRIGGERHANDLER_UpdateConfigData(_in_ ULONG duEmmHandle, ULONG girgit_action, BOOLEAN is_success)
    {
        GiM_STATUS      status          = GiM_ERROR;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_UpdateConfigData()"));
        GiM_DBG(("TRIGGERHANDLER_UpdateConfigData :: duEmmHandle = 0x%x girgit_action = %d  is_success = %d", duEmmHandle,girgit_action,is_success));

        /* This is hardcoded now - Update config data is called by updateManager only after validating the EMM to update the persisted EMM info
                * This has to be removed.*/
        status = EMMTRIGGER_UpdateConfigData(duEmmHandle,girgit_action,is_success);

        GiM_DBG(("TRIGGERHANDLER_UpdateConfigData :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_UpdateConfigData()"));
        return status;
    }

/*****************************************************************************
 * Function name: TRIGGERHANDLER_ChangeUpdateMode
 *
 * Description     :
 *
 * Caller            :
 *
 * Input             :
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
 ******************************************************************************/
GiM_STATUS
    TRIGGERHANDLER_ChangeUpdateMode(_in_ ULONG duEmmHandle,_in_ UBYTE update_mode)
    {
        GiM_STATUS      status          = GiM_ERROR;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_ChangeUpdateMode()"));
        GiM_DBG(("TRIGGERHANDLER_ChangeUpdateMode() <input param> duEmmHandle =%d", duEmmHandle));

        /* This is hardcoded now - Update config data is called by updateManager only after validating the EMM to update the persisted EMM info
                * This has to be removed.*/
        status = EMMTRIGGER_ChangeUpdateMode(duEmmHandle,update_mode);

        GiM_EXIT_DBG(("TRIGGERHANDLER_UpdateConfigData()"));
        return status;
    }

/* **************************************************************************** *
 * Function name: TRIGGERHANDLER_RegisterClient
 *
 * Description     : Registers the clients who wants the trigger notifications.
 *
 * Caller            : clients who wants the trigger notifications (update Manager)
 *
 * Input             : client_id            : ID of the client who wants the trigger notifications.
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
GiM_STATUS
    TRIGGERHANDLER_RegisterClient(_out_ ULONG* client_id)
    {
        GiM_ENTRY_DBG(("TRIGGERHANDLER_RegisterClient()"));
        GiM_DBG(("TRIGGERHANDLER_RegisterClient :: client_id = %d", client_id));

        if (NULL != client_id)
        {
            *client_id  = 0;
        }
        else
        {
            GiM_ERROR_DBG(("TRIGGERHANDLER_RegisterClient() <ERROR: client_id is NULL>"));
        }

        GiM_DBG(("TRIGGERHANDLER_RegisterClient :: status = %s", GiMLOG_Status(GiM_OK)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_RegisterClient()"));
        return GiM_OK;
    }

/* **************************************************************************** *
 * Function name: TRIGGERHANDLER_UnRegisterClient
 *
 * Description     : un Registers the clients who wants the trigger notifications.
 *
 * Caller            : clients who wants the trigger notifications (update Manager)
 *
 * Input             : client_id            : ID of the client who wants the trigger notifications.
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
GiM_STATUS
    TRIGGERHANDLER_UnRegisterClient(_in_ ULONG client_id)
    {
        GiM_ENTRY_DBG(("TRIGGERHANDLER_RegisterClient()"));

        /* Need to implement the client part */

        GiM_EXIT_DBG(("TRIGGERHANDLER_RegisterClient()"));
        return GiM_OK;
    }

/* **************************************************************************** *
 * Function name: TRIGGERHANDLER_HandleGirgitEMM
 *
 * Description     : Handles EMM notification - validates and persists if found valid.
 *
 * Caller            : update Manager
 *
 * Input             : data            : EMM payload.
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */
GiM_STATUS
    TRIGGERHANDLER_HandleGirgitEMM(_in_ void *data)
    {
        GiM_STATUS      status  = GiM_ERROR;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_HandleGirgitEMM()"));
        GiM_DBG(("TRIGGERHANDLER_HandleGirgitEMM :: data = 0x%x", data));

        status = EMMTRIGGER_HandleGirgitEMM(data);

        GiM_DBG(("TRIGGERHANDLER_HandleGirgitEMM :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_HandleGirgitEMM()"));
        return status;
    }


/* **************************************************************************** *
 * Function name: TRIGGERHANDLER_HandleGirgitURL
 *
 * Description     : Handles URL notification.
 *
 * Caller            : update Manager
 *
 * Input             : data            : EMM payload.
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */

GiM_STATUS
    TRIGGERHANDLER_HandleGirgitURL(_in_ void *data)
    {
        GiM_STATUS      status  = GiM_ERROR;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_HandleGirgitURL()"));
        GiM_DBG(("TRIGGERHANDLER_HandleGirgitURL :: data = 0x%x", data));

        status = URLTRIGGER_HandleGirgitURL(data);

        GiM_DBG(("TRIGGERHANDLER_HandleGirgitURL :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_HandleGirgitURL()"));
        return status;
    }

/* **************************************************************************** *
 * Function name: TRIGGERHANDLER_NotifyTrigger
 *
 * Description     : Notifies to the registeres clients about the valid notifications.
 *
 * Caller            : cupdate Manager
 *
 * Input             : trigger_action    : Trigge action - DU/Theme/ODU/ALL
 *                       triggerCallBack  : call back function
 *                       update_data       : data to be notified
 *                       triggerHandle     : Handle of the perticular notification
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */

GiM_STATUS
    TRIGGERHANDLER_NotifyTrigger(_in_ UBYTE girgit_action,
        _in_ E_GiM_TRIGGER_TYPE trigger_type, _in_ void* update_data)
    {
        GiM_STATUS              status          = GiM_ERROR;
        E_GiM_TRIGGER_ACTION    triggerAction   = E_GiM_TRIGGER_ACTION_INVALID;
        TRIGGER_CONTROL         triggerControl  = {0};

        GiM_ENTRY_DBG(("TRIGGERHANDLER_NotifyTrigger()"));
        GiM_DBG(("TRIGGERHANDLER_NotifyTrigger :: girgit_action = %s \t trigger_type = 0x%x \t update_data = 0x%x",
            GiMLOG_GirgitAction(girgit_action), trigger_type, update_data));

        if(NULL != fp_triggerHandler)
        {
            if(TRUE == isTriggerActionRegistered(girgit_action))
            {
                triggerAction = f_triggerAction;
                switch(trigger_type)
                {
                    case E_GiM_TRIGGER_TYPE_EMM:
                    {
                        triggerControl.control.emm_trigger.type = GIRGIT_CONTROL_SKIN;
                        status = GiM_MemCpy(&(triggerControl.control.emm_trigger.control.skin_control),update_data,sizeof(SKIN_CONTROL));
                    }
                    break;

                    case E_GiM_TRIGGER_TYPE_URL:
                    {
                        status = GiM_MemCpy (&(triggerControl.control.url_trigger), update_data, sizeof(GIRGIT_LOCATOR));
                    }
                    break;

                    default:
                    {
                        GiM_ERROR_DBG(("NotifyToTriggerHandler() <Invalid trigger type> trigger_type =0x%x", trigger_type));
                    }
                    break;
                }
            }
            else
            {
                GiM_ERROR_DBG(("NotifyToTriggerHandler() <Given trigger type is not registered>"));
            }

            if(GiM_OK == status)
            {
                triggerControl.type =   trigger_type;
                status = (fp_triggerHandler)(triggerAction, &triggerControl);
            }
        }

        GiM_DBG(("TRIGGERHANDLER_NotifyTrigger :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_NotifyTrigger()"));

        return status;
    }

GiM_STATUS
    TRIGGERHANDLER_SetEMMActionToRemove(E_GiM_EMM_CATEGORY emm_category)
    {
        GiM_STATUS      status          = GiM_ERROR;

        GiM_ENTRY_DBG(("TRIGGERHANDLER_SetEMMActionToRemove()"));
        GiM_DBG(("TRIGGERHANDLER_SetEMMActionToRemove :: emm_category = 0x%x ", emm_category));

        status = EMMTRIGGER_SetEMMActionToRemove(emm_category);

        GiM_DBG(("TRIGGERHANDLER_SetEMMActionToRemove :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("TRIGGERHANDLER_SetEMMActionToRemove()"));
        return status;
    }


/* **************************************************************************** *
 * Function name: GetRegisteredTriggerAction
 *
 * Description     : gets the registered trigger action..
 *
 * Caller            :
 *
 * Input             : trigger_action    : Trigge action - DU/Theme/ODU/ALL
 *
 * returns          : GiM_STATUS - Gim_OK / GiM_ERROR
 *
  * ***************************************************************************  */

static BOOLEAN
    isTriggerActionRegistered(_in_ UBYTE girgit_action)
    {
        BOOLEAN isRegistered = FALSE;

        GiM_DBG(("isTriggerActionRegistered :: girgit_action = %s", GiMLOG_GirgitAction(girgit_action)));

        switch(girgit_action)
        {
            case GIRGIT_ACTION_LOAD_DU:
            case GIRGIT_ACTION_REMOVE_DU:
            {
                if(f_triggerAction & E_GiM_TRIGGER_ACTION_DU)
                {
                     isRegistered = TRUE;
                }
            }
            break;

            case GIRGIT_ACTION_LOAD_EPG_UPDATE:
            case GIRGIT_ACTION_REMOVE_EPG_UPDATE:
            {
                if(f_triggerAction & E_GiM_TRIGGER_ACTION_EPG_UPDATE)
                {
                 isRegistered = TRUE;
                }
            }
            break;

            case GIRGIT_ACTION_LOAD_THEME:
            case GIRGIT_ACTION_REMOVE_THEME:
            {
                if(f_triggerAction & E_GiM_TRIGGER_ACTION_THEME)
                {
                     isRegistered = TRUE;
                }
            }
            break;

            case GIRGIT_ACTION_CHANGE_THEME_CATALOG_SERVICE:
            {
                if(f_triggerAction & E_GiM_TRIGGER_ACTION_THEME_CATALOG)
                {
                     isRegistered = TRUE;
                }
            }
            break;

            case GIRGIT_ACTION_LOAD_LANGUAGE_PACK:
            case GIRGIT_ACTION_REMOVE_LANGUAGE_PACK:
            {
                if(f_triggerAction & E_GiM_TRIGGER_ACTION_LANGUAGE_PACK)
                {
                     isRegistered = TRUE;
                }
            }
            break;

            default:
            {
                GiM_ERROR_DBG(("GetRegisteredTriggerAction() <Invalid Girgit Action> girgit_action = %d", girgit_action));
            }
            break;
        }

        GiM_DBG(("isTriggerActionRegistered :: isRegistered = %s", GiMLOG_BooleanStatus(isRegistered)));
        return isRegistered;
    }


