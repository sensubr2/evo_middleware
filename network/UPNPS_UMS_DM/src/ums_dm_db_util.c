/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Companion Device
*  Task/Module Name       : UMS Data Manager
*  File Name              : ums_dm_db_util.c
*  Author                 : Madhusudhan Nagaraju
*  Originated             :
*
*  Description            :
*
******************************************************************************/

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "type.h"
#include "ucos.h"
#include "device.h"
#include "xtvtypes.h"

#include "apitype.h"
#include "apievent.h"
#include "api_cmm.h"
#include "apixdbg.h"

#include "coredbg.h"
#include "coretask.h"
#include "execreq.h"

#include "x37_init.h"

#include "ums_dm_db_util.h"

/* Max no. of clients currently Planner plugin and SRS plugin */
#define UMS_DM_DB_UTIL_MAX_CLIENTS (2u)

UMS_DM_DB_UTIL_CLIENT f_client_list[UMS_DM_DB_UTIL_MAX_CLIENTS] = {{0,0}};

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/* Static Declarations */
static UMS_DM_DB_UTIL_CLIENT *UMS_DM_DB_UTIL_GetClientSlot(void);
static void UMS_DM_DB_UTIL_FreeClientSlot(UMS_DM_DB_UTIL_CLIENT *slot);
static void UMS_DM_DB_UTIL_Copy_ReqParams(UMS_DM_DB_UTIL_CLIENT *client_slot,
                                          UMS_DM_DB_UTIL_DB_READY_PARAMS *req_params);
static XSTATUS UMS_DM_DB_UTIL_EnteringModeClBk(XINIT_MODE_BITMASK mode,
                                               XULONG  user_data);

/*******************************************************************************
 *  Function Name : UMS_DM_DB_UTIL_GetClientSlot
 *  Description   : gets a free slot from the client list
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : UMS_DM_DB_UTIL_CLIENT * - pointer to the client slot if successful
 *                  NULL - On Failure
 ******************************************************************************/
static UMS_DM_DB_UTIL_CLIENT *UMS_DM_DB_UTIL_GetClientSlot()
{
    UBYTE indx = 0;
    UMS_DM_DB_UTIL_CLIENT *slot = NULL;

    for(indx = 0; indx < UMS_DM_DB_UTIL_MAX_CLIENTS; indx++)
    {
        if(f_client_list[indx].callback_fn == NULL)
        {
            slot = &f_client_list[indx];
            break;
        }
    }

    return slot;
}

/*******************************************************************************
 *  Function Name : UMS_DM_DB_UTIL_FreeClientSlot
 *  Description   : Frees a clinet slot to be reused
 *  Parameters    : slot => Pointer to the slot to be freed.
 *
 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/
static void UMS_DM_DB_UTIL_FreeClientSlot(UMS_DM_DB_UTIL_CLIENT *slot)
{
    if(NULL != slot)
    {
        slot->callback_fn = NULL;
        slot->params = NULL;
        slot->params_size = 0u;
        slot->db_handle = 0u;
    }
}

/*******************************************************************************
 *  Function Name : UMS_DM_DB_UTIL_Copy_ReqParams
 *  Description   : Copies the request params in the client slot
 *  Parameters    : client_slot => Pointer to Client slot where the req params are copied to
 *                  req_params => Pointer to the req_params to be copied
 *
 *
 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/
static void UMS_DM_DB_UTIL_Copy_ReqParams(UMS_DM_DB_UTIL_CLIENT *client_slot,
                                          UMS_DM_DB_UTIL_DB_READY_PARAMS *req_params)
{
    client_slot->callback_fn = req_params->callback;
    client_slot->params = req_params->params;
    client_slot->params_size = req_params->params_size;
}

/*******************************************************************************
 *  Function Name : UMS_DM_DB_UTIL_EnteringModeClBk
 *  Description   : Common callback registered with XINIT for PVR ready notification
 *                  for all the clients
 *  Parameters    : mode => XINIT mode.
 *                  user_data => user data passed while registering using XINIT_RegisterCommandFuncs
 *
 *
 *  Changes       : None
 *  Returns       : XSTATUS_ASYNCHRONOUS
 *
 ******************************************************************************/
static XSTATUS UMS_DM_DB_UTIL_EnteringModeClBk(XINIT_MODE_BITMASK mode,
                                               XULONG  user_data)
{
    UMS_DM_DB_UTIL_CLIENT *client_data =
                                (UMS_DM_DB_UTIL_CLIENT *)user_data;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_DB_UTIL_EnteringModeClBk",
                      "Entered"));

    if (NULL != client_data)
    {
        switch(mode)
        {
            /*lint -e655 */
            case XINIT_MODE_FULL_PVR:
            {
                /* Execute the client registered callback in the UPNP manager task context
                   The below call abstracts the UPNP manager from what the event is because
                   it is not exposed to internals of UMS DM namely PVR container , SRS plugin etc */
                if(EXECCONTEXT_Request(UPNP_MGR_TASK,
                                       UPNP_MGR_EV_QUEUE,
                                       client_data->callback_fn,
                                       client_data->params,
                                       client_data->params_size) != OK)
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                      "UMS_DM_DB_UTIL_EnteringModeClBk",
                                      "EXECCONTEXT_Request failed !!! "));
                }
            }
            break;

            default:
            break;
        }
    }
    return XSTATUS_ASYNCHRONOUS;
}

/*******************************************************************************
 *  Function Name : UMS_DM_DB_UTIL_RegisterForDBReady
 *  Description   : Checks the validity of list handle passed by UMS. This will
 *                  be called before accessing the list passed by UMS.
 *  Parameters    : *list_handle => List handle passed by UMS
 *
 *
 *
 *  Changes       : None
 *  Returns       : OK - If successful
 *                  NOT_OK - On Failure
 ******************************************************************************/
STATUS UMS_DM_DB_UTIL_RegisterForDBReady(UMS_DM_DB_UTIL_DB_READY_PARAMS *req_params)
{
    STATUS status = NOT_OK;
    XSTATUS x_status = XSTATUS_ERROR;
    XINIT_COMMAND_FUNCS command_funcs;
    UMS_DM_DB_UTIL_CLIENT *client_slot = NULL;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_DB_UTIL_RegisterForDBReady",
                      "Entered"));

    /* Get a free slot to store the client request details */
    client_slot = UMS_DM_DB_UTIL_GetClientSlot();

    if(NULL != client_slot)
    {
        command_funcs.entering_mode_func = UMS_DM_DB_UTIL_EnteringModeClBk;
        command_funcs.stop_device_activity_func = NULL;

        /* Copy req params to use later */
        UMS_DM_DB_UTIL_Copy_ReqParams(client_slot, req_params);

        /* Register a common callback for all clients as the handling is common */
        x_status = XINIT_RegisterCommandFuncs((XCHAR *)req_params->client_name,
                                              command_funcs,
                                              (XULONG)client_slot,
                                              &(client_slot->db_handle));
        if(x_status != XSTATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                             "UMS_DM_DB_UTIL_RegisterForDBReady",
                             "XINIT_RegisterCommandFuncs failed status = %u ",
                             x_status));

            /* Free the client slot if a failure occurs */
            UMS_DM_DB_UTIL_FreeClientSlot(client_slot);
        }
        else
        {
            status = OK;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                         "UMS_DM_DB_UTIL_RegisterForDBReady",
                         "Max clients reached !!!"));
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "UMS_DM_DB_UTIL_RegisterForDBReady",
                      "Exit status = %u ",status));


    return status;
}

