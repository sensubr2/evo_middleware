/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  NetFront Timer
*  File Name           :  netfronttimer.c
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apievent.h"

#include "appmgr.h"
#include "appmgrevent.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "netappdef.h"
#include "netfunctdec.h"

#include "netfrontdebug.h"
#include "netfronttimer.h"


#ifdef NF_DEBUG
    #define NF_DBG(x) NF_TIMER_DBG(x)
#else
    #define NF_DBG(x)
#endif

/* defines */
#define MIN_OS_TICK_COUNT   (1)
#define  CONVERT_TO_OSTICK  (10)

/* Global variables */
static slim_int f_final_timeout_value = SLIM_INT_MAX;
static BOOLEAN f_enable_timeout_filter = FALSE;

/* Static functions */
static void NetFrontTimer_SetTimer(slim_int timeout_in_ticks);

/* Set Timer Function for NetFrontEngine */
void NetFrontTimer_SetTimeOut(void* arg, slim_int timeout)
{
    slim_int actual_timeout = timeout/CONVERT_TO_OSTICK;

    NF_ENTRY_DBG(("NetFrontTimer_SetTimeOut - [%d] Ticks", actual_timeout));

    /* Check if NetFront_SetTimeOut is being called when multiple timeout is disabled */
    if (f_enable_timeout_filter == TRUE)
    {
        NF_DBG(("NetFrontTimer_SetTimeOut: Requetsed time out [%d], Previous timeout [%d]",
                 actual_timeout, f_final_timeout_value));

        if (f_final_timeout_value > actual_timeout)
        {
            f_final_timeout_value = actual_timeout;
        }
    }
    else
    {
        /* If called when multiple timeout is enabled, allow the requested timeout */
        NF_DBG(("NetFrontTimer_SetTimeOut: Setting requetsed time out [%d]", actual_timeout));
        NetFrontTimer_SetTimer(actual_timeout);
    }
    NF_EXIT_DBG(("NetFrontTimer_SetTimeOut"));
}

/* Called from Engine init, called when timer expired  */
STATUS NetFrontTimer_EventAlarmCall(void)
{
    STATUS status = OK;

    NF_ENTRY_DBG(("NetFrontTimer_EventAlarmCall"));
    NetFrontEng_EngineProgress();

    if(Netfront_IsOverlayApp() == TRUE)
    {
        status = STATUS_DEFER_DEFAULT;
    }
    NF_EXIT_DBG(("NetFrontTimer_EventAlarmCall"));
    return status;
}

void NetFrontTimer_EnableFilter(void)
{
    NF_ENTRY_DBG(("NetFrontTimer_EnableFilter"));
    f_enable_timeout_filter = TRUE;
    f_final_timeout_value = SLIM_INT_MAX;
    NF_EXIT_DBG(("NetFrontTimer_EnableFilter"));
}

void NetFrontTimer_DisableFilterAndSetTimeout(void)
{
    NF_ENTRY_DBG(("NetFrontTimer_DisableFilterAndSetTimeout"));
    NetFrontTimer_SetTimer(f_final_timeout_value);
    f_final_timeout_value = SLIM_INT_MAX;
    f_enable_timeout_filter = FALSE;
    NF_EXIT_DBG(("NetFrontTimer_DisableFilterAndSetTimeout"));
}

/* Called from NetFrontTimer_SetTimeOut callback */
static void NetFrontTimer_SetTimer(slim_int timeout_in_ticks)
{
    NF_ENTRY_DBG(("NetFrontTimer_SetTimer - [%d] Ticks", timeout_in_ticks));
   /** timeout is in mili seconds , our timeout is in OS ticks which are 10 ms **/
    if (timeout_in_ticks  < MIN_OS_TICK_COUNT)
    {
                timeout_in_ticks = MIN_OS_TICK_COUNT;
        }
        APPMGRSetAlarmCall(Netfront_GetAlarmClientHandle(), timeout_in_ticks);
    NF_EXIT_DBG(("NetFrontTimer_SetTimer"));
}

