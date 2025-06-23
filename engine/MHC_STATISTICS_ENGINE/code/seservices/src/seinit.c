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
*  File Name           :  seinit.c											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of Statistic Engine's init module  *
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

#include "type.h"
#include "apitype.h"

#include "seevent.h"
#include "setypes.h"
#include "sequery.h"
#include "sedbm.h"
#include "setimer.h"
#include "seconfig.h"
#include "sefeeder.h"
#include "feed.h"
#include "seinit.h"
#include "setask.h"

_PRIVATE_ const EVENTHDL evnt_hndl_start[] = {
    {SE_EV_CHANNEL_CHANGE,							SE_EVENT_MASK_NONE,		FEED_HandleChannelChange},
    {SE_EV_STANDBY,									SE_EVENT_MASK_NONE,		SEDBM_HandleStandby},
    {SE_EV_TIMER,									SE_EVENT_MASK_NONE,		SEHPTimer_HandleTimerEvent},
    {SE_EV_ENABLE_LOGGING,							SE_EVENT_MASK_NONE,		SECONFIGAPI_Handler},
    {SE_EV_CONFIG_UPDATE,							SE_EVENT_MASK_NONE,		SEDBM_HandleAutoFavConfigUpdate},
    {SE_EV_SUPPRESSION_LIST_UPDATE,					SE_EVENT_MASK_NONE,		SEDBM_HandleSuppressionListUpdate},

    /* catch all 'un-terminated' events */
    {SE_EV_NONE,								SE_EVENT_MASK_NONE,			NULL}
};

_PUBLIC_ void
    SEINIT_InitSe(void)
    {
        SEAPI_SetHandlerList(&(evnt_hndl_start[0]));
        SEHPTimer_Init();
        SEDBM_Init();
        SECONFIGAPI_Init();
    }

