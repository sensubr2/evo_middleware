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
*  Task/Module Name    :  URL Trigger Handler                                 *
*  File Name           :  URLTrigger.c                                        *
*  Author              :  Gokulakrishnan R                                    *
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
#include "urltrigger.h"

#if 0 /*GOK -20112009  test*/
#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_URLTRIGGER_DBG(params)
#else
    #define GiM_DBG(params)
#endif
#else
#define GiM_DBG(params)
#endif /* #if 0 */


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
    URLTRIGGER_Initialize(void)
    {
        GiM_ENTRY_DBG(("URLTRIGGER_Initialize()"));

        GiM_EXIT_DBG(("URLTRIGGER_Initialize()"));
        return GiM_OK;
    }

GiM_STATUS
    URLTRIGGER_HandleTimeNotification(void)
    {
       GiM_ENTRY_DBG(("URLTRIGGER_HandleTimeNotification()"));

       /* URL trigger can not be pending. */

       GiM_EXIT_DBG(("URLTRIGGER_HandleTimeNotification()"));

       return GiM_OK;
    }

GiM_STATUS
    URLTRIGGER_HandleResolutionChange(ULONG skin_id,E_GiM_RESOLUTION resolution)
    {
       GiM_ENTRY_DBG(("URLTRIGGER_HandleResolutionChange()"));

       /* URL trigger can not be pending. */

       GiM_EXIT_DBG(("URLTRIGGER_HandleResolutionChange()"));

       return GiM_OK;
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
UBYTE
    URLTRIGGER_GetNumberOfPendingUpdates(_in_ E_GiM_TRIGGER_ACTION trigger_action)
    {
        GiM_ENTRY_DBG(("URLTRIGGER_GetNumberOfPendingUpdates()"));

        /* URL trigger can not be pending. */

        GiM_EXIT_DBG(("URLTRIGGER_GetNumberOfPendingUpdates()"));

        return GiM_OK;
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

    URLTRIGGER_GetPendingTrigger(_in_ E_GiM_TRIGGER_ACTION trigger_action,
        _out_ TRIGGER_CONTROL* trigger_control, _in_out_ UBYTE* list_size)
    {
        GiM_STATUS              status      = GiM_ERROR;

        GiM_ENTRY_DBG(("URLTRIGGER_GetPendingTrigger()"));
        GiM_DBG(("URLTRIGGER_GetPendingTrigger :: trigger_action =0x%x \t trigger_control = 0x%x \t list_size = %d",
            trigger_action, trigger_control, *list_size));

        /* URL trigger can not be pending. */
        if(NULL != trigger_control)
        {
            if( (E_GiM_TRIGGER_ACTION_DU == (trigger_action  & E_GiM_TRIGGER_ACTION_DU)) ||
				(E_GiM_TRIGGER_ACTION_EPG_UPDATE == (trigger_action  & E_GiM_TRIGGER_ACTION_EPG_UPDATE)))
            {
                status = GiM_OK;
            }
            else
            {
                GiM_ERROR_DBG(("URLTRIGGER_GetPendingTrigger() <Invalid Trigger Action> trigger_action =0x%x",
                    trigger_action ));
            }
        }
        else
        {
            GiM_ERROR_DBG(("URLTRIGGER_GetPendingTrigger() <ERROR: trigger_control is NULL>"));
        }

        GiM_DBG(("URLTRIGGER_GetPendingTrigger :: status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("URLTRIGGER_GetPendingTrigger()"));
        return status;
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
    URLTRIGGER_UnInitialize(void)
    {
        GiM_ENTRY_DBG(("URLTRIGGER_UnInitialize()"));

        GiM_EXIT_DBG(("URLTRIGGER_UnInitialize()"));
        return GiM_OK;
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
    URLTRIGGER_UpdateConfigData(_in_ UBYTE urlHandle)
    {
        GiM_ENTRY_DBG(("URLTRIGGER_UpdateConfigData()"));

        GiM_EXIT_DBG(("URLTRIGGER_UpdateConfigData()"));
        return GiM_ERROR;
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
    URLTRIGGER_HandleGirgitURL(_in_ void *data)
    {
        GiM_STATUS      status      = GiM_ERROR;
        GIRGIT_LOCATOR  girgitURL   = {0};

        GiM_ENTRY_DBG(("URLTRIGGER_HandleGirgitURL()"));
        GiM_DBG(("URLTRIGGER_HandleGirgitURL :: data = 0x%x", data));

        /* fill the url trigger */
        girgitURL.mode      = GIRGIT_LOCATE_MODE_URI_REF;
        GiM_DBG(("URLTRIGGER_HandleGirgitURL :: mode = %s", GiMLOG_LocateMode(girgitURL.mode)));

        if (NULL != data)
        {
            girgitURL.loc.uri   = *((GIRGIT_URI *)data);
        }
        else
        {
            /* data should be NULL at timeout scenario */
            girgitURL.loc.uri.uriLen    = 0;
            girgitURL.loc.uri.URI[0]    = '\0';
        }

        /* there is a chance to get NULL data on tune time out scenario */
        GiM_DBG(("URLTRIGGER_HandleGirgitURL :: payload info - uriLen = %d URI_Ref = %s",
            girgitURL.loc.uri.uriLen, girgitURL.loc.uri.URI));

        /* Notify to trigger Handler */
        status = TRIGGERHANDLER_NotifyTrigger(GIRGIT_ACTION_LOAD_THEME, /* How to get the girgit_action ??*/
                    E_GiM_TRIGGER_TYPE_URL, &girgitURL);

        GiM_DBG(("URLTRIGGER_HandleGirgitURL:: status of TRIGGERHANDLER_NotifyTrigger - status = %s", GiMLOG_Status(status)));
        GiM_EXIT_DBG(("URLTRIGGER_HandleGirgitURL()"));

        return status;
    }

