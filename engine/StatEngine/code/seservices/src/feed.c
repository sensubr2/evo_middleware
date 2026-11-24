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
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Services Module					  *
*  File Name           :  feeder.c											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation Statistic Engine's feeder module     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#include <stdio.h>

#include "seevent.h"
#include "setypes.h"
/*#include "seinit.h"*/
#include "hp.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "selog.h"
#include "feed.h"
#include "sefeeder.h"

_PUBLIC_ SESTATUS
    FEED_HandleChannelChange(SEULONG event, void *payload)
    {
        SESTATUS            se_status           = SESTATUS_ERROR;
        SE_DVB_SERVICE_INFO se_srv_info         = {0};
        SE_SUSPEND_LOG      suspend_log_pyload  = {0};

        SE_INFO_DBG(("SE :: FEED_HandleChannelChange() Channel Change event received"));

        se_status = SEHPQuery_Get(SERVICE_INFO, payload, &se_srv_info);
        if(se_status == SESTATUS_OK)
        {
            se_status = SEDBM_AddToTable(CHANNEL_CHANGE, &se_srv_info, &(((SE_CHANNEL_CHANGE_LOG_PL*)payload)->time_stamp));
        }
        else
        {
            /* Request outgoing-session invalidation when the new service is unknown,
             * preventing viewing time from being credited to the previous channel
             * Requires NULL-input handling in SEDBM_AddToTable. */
            SEDBM_AddToTable(CHANNEL_CHANGE, NULL, NULL);
            suspend_log_pyload.suspend_logging = SE_TRUE;
            suspend_log_pyload.reason = SE_SUSPEND_LOGGING_REASON_CH_VALIDATION;
            se_status = SEDBM_HandleSuspendLogging(&suspend_log_pyload);
        }
        SE_INFO_DBG(("\n SE :: FEED_HandleChannelChange() return."));

        return SESTATUS_OK;
    }

