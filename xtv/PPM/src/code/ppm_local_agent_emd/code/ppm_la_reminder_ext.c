/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_la_reminder_ext.c
 *       Author       : Mazahir Andaleeb
 *       Created      : 19/10/2014 12:24:20 PM
 *       Originated   :
 *       Description  : Reminder Auto Acceptance code for open app
 *
 *******************************************************************************/
#ifdef ACCEPT_REMINDER_BY_DEFAULT
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "type.h"
#include "device.h"
#include "time.h"
#include "xtv1_037.h"

/* cmcf includes */
#include "diag_log.h"

#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apirtc.h"
#include "apisienq.h"
#include "system_common.h"
#include "locator.h"
#include "service_common.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"

#include "lpsapi_common.h"
#include "lpsapi_list.h"
#include "lpsapi_util.h"
#include "lps_config.h"
#include "lps_util.h"
#include "xwrap_setup.h"

#include "apippm.h"
#include "ppm_internal.h"
#include "ppm_task.h"
#include "ppm_dp.h"
#include "ppm_la_reminder.h"


/*This API is to accept reminders internally and set auto tune flag.
Reason for this change is there is no mandate for EPG to respond in response
to reminder notification for HTML EPG (Open App Support).
Call this API internally immediately after sending reminder notification.*/
PPM_INT_STATUS PPM_LA_REMINDER_HandleReminderAutoAcceptance(ULONG program_id)
{
    PPM_INT_STATUS status = PPM_INT_STATUS_OK;
    DBP_CONTENT_PROPERTY *update_prop = NULL;
    USHORT no_of_update_mask = 2; /*One for PPM_UPDATE_MASK_REMINDER_ACCEPTED and one for PPM_UPDATE_MASK_AUTOTUNE_OPTION*/
    USHORT indx = 0;

    PPM_DECLARE_FUNCTION(("PPM_LA_REMINDER_HandleReminderAutoAcceptance"));
    PPM_LOG_FN_ENTRY();

    update_prop = (DBP_CONTENT_PROPERTY *)APIMalloc(no_of_update_mask * sizeof(DBP_CONTENT_PROPERTY));
    if(update_prop != NULL)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_REMINDER_SHOWN,
                                        true, indx);

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_AUTO_TUNE,
                                        true, indx);

        status = PPM_DP_UpdateContentProperties(program_id, update_prop, indx, PPM_API_TARGET_TYPE_LOCAL_PVR);

        PPM_LA_REMINDER_ClearReminderInformation(program_id);
        PPM_LA_REMINDER_UpdateNextReminderEvent();
        PPM_LA_REMINDER_UpdateReminders();

        status |= PPM_LA_REMINER_SetXTVEventReminderInfo(program_id);

        if(status != PPM_INT_STATUS_OK)
        {
            status = PPM_INT_STATUS_NOT_OK;
            PPM_LOG_WARN(("PPM_LA_REMINDER_HandleReminderAutoAcceptance : failed "));
        }

        APIFree(update_prop);
    }
    else
    {
        status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
        PPM_LOG_WARN(("PPM_LA_REMINDER_HandleReminderAutoAcceptance : memory allocation failedfailed "));
    }

    PPM_LOG_FN_EXIT(status);

    return status;
}

#endif /*ACCEPT_REMINDER_BY_DEFAULT*/


