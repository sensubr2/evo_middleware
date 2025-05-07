/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: Allocation Watchdog
*  File Name           :  allocwdg.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Watchdog task to time the acquisition of PSI-SI tables.
*                         Object ALLOCATION_WATCHDOG and its internal methods.
*                         This is a multistreaming Core so we can have WD timers
*                         to monitor tables from different xconnections (demux).
*                         All are managed in the same way and xconnection is one
*                         of the fields in the structure WATCHDOG.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.18  $$Author:   cerqueia  $$Date:   Dec 04 2006 14:57:18  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"

/* Intermodule includes */
#include "coretask.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "schduler.h"
#include "filtctl.h"
#include "allocwdg.h"


/*******************************************************************************
    LOCAL LABELS AND VARIABLES
*******************************************************************************/

#define TD_30_MS  (3U)
#define TD_100_MS (10U)

#define MAX_NUM_OF_WATCHDOGS (XC_MAX_NUM_DEMUXES * MAX_NUM_OF_PSI_FILTERS)

static WATCHDOG watchdogs[MAX_NUM_OF_WATCHDOGS];


/*******************************************************************************
    LOCAL FUNCTION PROTOTYPES
*******************************************************************************/

static void SetTimeout(USHORT timeout,
                       USHORT event_qualifier,
                       TAG allocation_tag,
                       TAG *timeout_tag);

static void ResetTimeout(TAG timeout_tag);


/*******************************************************************************
    OBJECTS
*******************************************************************************/

/* allocation watchdog object */
ALLOCATION_WATCHDOG allocation_watchdog =
{
    SetTimeout,
    ResetTimeout,
    watchdogs
};



/*******************************************************************************
 *
 *  Function Name : SetTimeout
 *  Description   : Inserts a timeout in the list.
 *
 *  Parameters    : USHORT timeout
 *                  USHORT event_qualifier
 *                  TAG allocation_tag
 *                  TAG *timeout_tag
 *  Changes       : watchdogs
 *  Returns       : void
 *
 ******************************************************************************/
static void SetTimeout(USHORT timeout,
                       USHORT event_qualifier,
                       TAG allocation_tag,
                       TAG *timeout_tag)
{
    int x;
    WATCHDOG *watchdog_ptr;

    if (timeout == AWD_INFINITE_TIMEOUT)
    {
        *timeout_tag = NULL; /* Infinite timeout */
    }
    else
    {
        watchdog_ptr = allocation_watchdog.watchdog;
        /* The DBManager has responsibility for only setting the correct number
           of timeouts, so the watchdog may assume that the invocation is valid */
        for (x = 0; x < MAX_NUM_OF_WATCHDOGS; x++, watchdog_ptr++)
        {
            if (watchdog_ptr->active != TRUE)
            {
                watchdog_ptr->allocation_tag = allocation_tag;
                watchdog_ptr->timeout_count = timeout;
                watchdog_ptr->event_qualifier = event_qualifier;
                *timeout_tag = watchdog_ptr;
                watchdog_ptr->active = TRUE;
                break;
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : ResetTimeout
 *  Description   : Removes the timeout from the list.
 *
 *  Parameters    : TAG timeout_tag
 *  Changes       : watchdogs
 *  Returns       : None.
 *
 ******************************************************************************/
static void ResetTimeout(TAG timeout_tag)
{
    if (timeout_tag != NULL)
    {
        ((WATCHDOG *)timeout_tag)->active = FALSE;
    }
}


/*******************************************************************************
 *
 *  Function Name : DBManagerWatchdogTask
 *  Description   : Used to time the acquisition of sub-table sections.
 *                  If a subtable section is not acquired within a pre-set time,
 *                  an event (DBM_EV_ALLOCATION_TIMEOUT) is generated and
 *                  signaled to the DB Manager task. The DB Manager task must
 *                  act on this event by deallocating the subtable concerned
 *                  which will also reset (remove) the timeout.
 *
 *  Parameters    : void *pdata
 *  Changes       : watchdogs
 *  Returns       : void
 *
 ******************************************************************************/
void DbmWatchdogTask(void *pdata)
{
    ULONG x;
    UBYTE err;
    OSMsg *mesg;
    DBM_PL_ALLOCATION_TIMEOUT *timeout;
    BOOLEAN message_sent;
    WATCHDOG *watchdog_ptr;

    OSSemPend(task_sync_sem, 0, &err);

    for (x = 0; x < MAX_NUM_OF_WATCHDOGS; x++)
    {
        watchdogs[x].active = FALSE;
        watchdogs[x].timeout_count = 0;
        watchdogs[x].event_qualifier = 0;
        watchdogs[x].allocation_tag = NULL;
    }

    (void)OSSemPost(task_sync_sem);

    for (;;)
    {
        OSTimeDly(TD_100_MS);
        watchdog_ptr = allocation_watchdog.watchdog;
        for (x = 0; x < filter_control.total_section_filters; x++, watchdog_ptr++)
        {
            if ((watchdog_ptr->active == TRUE) &&
                (watchdog_ptr->timeout_count != 0))
            {
                watchdog_ptr->timeout_count--;
                if (watchdog_ptr->timeout_count == 0)
                {
                    message_sent = FALSE;
                    do
                    {
                        mesg = OSGetMsgBuffer((USHORT)sizeof(DBM_PL_ALLOCATION_TIMEOUT),
                                              &err);

                        if (err == OS_NO_ERR)
                        {
                            timeout = mesg->msg_pl;
                            timeout->event_qualifier = watchdog_ptr->event_qualifier;
                            timeout->allocation_tag = watchdog_ptr->allocation_tag;

                            if (OSQPost(DBM_EV_QUEUE,
                                        mesg,
                                        DMW_TASK,
                                        DBM_TASK,
                                        DBM_EV_ALLOCATION_TIMEOUT) == OS_NO_ERR)
                            {
                                message_sent = TRUE;
                            }
                            else
                            {
                                OSFreeMsgBuffer(mesg);
                            }
                        }

                        if (message_sent != TRUE)
                        {
                            OSTimeDly(TD_30_MS);
                        }
                    }
                    while (message_sent != TRUE);
                }
            }
        }
    }
}

