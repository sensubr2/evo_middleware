/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/* A wrapper which would register with XINIT for DB ready notification . Later
 it should be getting this notification from PCDB itself */

#include "aggregator_pcdb_wrap.h"
#include "x37_init.h"
#include "magtype.h"
#include "mag_common.h"
#include "aggregator_debug.h"

MAG_HANDLE_DEV_ENTRY_MODE f_notification_callback = NULL;

static XSTATUS MAG_DB_WRAP_EnteringModeClBk(XINIT_MODE_BITMASK mode,
                                            XULONG  user_data)
{
    MAG_DECLARE_FN();

    MAG_LOG_PARAMS(("Entered mode %lu",mode));

    switch(mode)
    {
        /*lint -e655 */
        case XINIT_MODE_FULL_PVR:
        {
            if(f_notification_callback)
            {
                (*f_notification_callback)((void*)user_data);
            }
        }
        break;

        default:
        break;
    }

    return XSTATUS_OK;
}

MAG_STATUS Mag_RegisterForDBReady(MAG_DB_NOTIFICATION_REG_PARAMS *req_params)
{
    MAG_STATUS status = MAG_STATUS_OK;
    XSTATUS x_status = XSTATUS_ERROR;
    XINIT_COMMAND_FUNCS command_funcs;
    XINIT_USER_HANDLE handle;

    MAG_DECLARE_FN();

    command_funcs.entering_mode_func = MAG_DB_WRAP_EnteringModeClBk;
    command_funcs.stop_device_activity_func = NULL;

    f_notification_callback = req_params->callback;

    /* Register a common callback for all clients as the handling is common */
    x_status = XINIT_RegisterCommandFuncs((XCHAR *)req_params->client_name,
                                            command_funcs,
                                            (XULONG)req_params->params,
                                            &handle);
    if(x_status != XSTATUS_OK)
    {
        MAG_LOG_ERROR(("Failed to register with XINIT for notification \n"));
        status = MAG_STATUS_ERR;
    }

    MAG_FN_EXIT(status);

    return status;
}

