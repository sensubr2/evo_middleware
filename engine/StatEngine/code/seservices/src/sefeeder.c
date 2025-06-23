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
*  File Name           :  sefeeder.c										  *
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
#include "setask.h"
#include "sefeeder.h"

_PUBLIC_ SESTATUS
    SEFEEDERAPI_LogChannelChange(SE_CHANNEL_CHANGE_LOG_PL *payload)
    {
        return SEAPI_SendSelfEvent(SE_EV_CHANNEL_CHANGE, payload, sizeof(SE_CHANNEL_CHANGE_LOG_PL));
    }

SESTATUS
    SEFEEDERAPI_LogStandby(SE_STANDBY_LOG_PL *payload)
    {
        return SEAPI_SendSelfEvent(SE_EV_STANDBY, payload, sizeof(SE_STANDBY_LOG_PL));
    }

SESTATUS
    SEFEEDERAPI_LogConfigUpdate(SE_AUTO_FAV_CONFIG_LOG_PL *payload)
    {
        return SEAPI_SendSelfEvent(SE_EV_CONFIG_UPDATE, payload, sizeof(SE_AUTO_FAV_CONFIG_LOG_PL));
    }

SESTATUS
    SEFEEDERAPI_LogAllSDTAcquired(SEUBYTE *payload)
    {
        return SEAPI_SendSelfEvent(SE_EV_SDT_ACQUISITION_COMPLETE, payload, sizeof(SEUBYTE));
    }

SESTATUS
    SEFEEDERAPI_LogBATUpdate(SEUBYTE *payload)
    {
        return SEAPI_SendSelfEvent(SE_EV_BAT_UPDATED, payload, sizeof(SEUBYTE));
    }

SESTATUS
    SEFEEDERAPI_LogSuspendLogging(SE_SUSPEND_LOG *payload)
    {
        return SEAPI_SendSelfEvent(SE_EV_SUSPEND_LOGGING, payload, sizeof(SE_SUSPEND_LOG));
    }

