/*
Copyright (c) 2002  : NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y    &    C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
Purpose:    This module processes the byte stream to parse caption commands 
            and data bytes. The bytes processed by this module is defined in 
            section 7 of EIA-708 document.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.5  $$Author:   powerd  $$Date:   Sep 19 2006 17:33:10  $
=========================================================================*/

/*=========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */
#include <string.h>

/* Module-scope Headers. */
#include "type.h" 
#include "ucos.h"
#include "apitype.h"
#include "apirtc.h"
#include "apixdbg.h"

#include "rtc.h"

#include "cctypes.h"
#include "timer.h"

#include "hditype.h"
#include "hdievent.h"
#include "coretask.h"
#include "ccevent.h"
#include "coredbg.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/

#define PRV_MAX_NUMBER_OF_TIMERS    (5 + 8)

/*==========================================================================
File scope macros.
=========================================================================*/

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

typedef struct PRV_TimerData_tag
{
    BOOLEAN active;             /* TRUE if active */
    ULONG   PrivateTimerId;     /* Internal timer ID - from rtc.c */
    UBYTE   timerIndex;         /* External public timer ID - for CC use */
    ULONG   timerEvent;         /* Event message */
    OS_EVENT *destQueue;        /* Destination Queue */
    UBYTE destTask;             /* Destination task ID */
    UBYTE sourceTask;            /* Source task ID */

} PRV_TimerDataT;

/*=========================================================================
File scope function prototypes.
=========================================================================*/

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/
BOOLEAN        f_bInitialised = FALSE;
OS_EVENT       *f_posAccessSemaphore;

/* NOTE 0 uis not a valid index. This counts from 1 to <= PRV_MAX_NUMBER_TIMERS */ 
PRV_TimerDataT f_timers[PRV_MAX_NUMBER_OF_TIMERS + 1] = {{FALSE, 0, 0, 0, NULL, 0, 0}};

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*******************************************************************/
/* f_TimerDestroy 

Destroys an f_timer slot and the associated os timer. 
Not re-entrant so for local use only - needs the f_posAccessSemaphore semaphore
see CCM_TimerDestroy.

Parameters : TimeIndex. As returned when the timer was started

returns
eSuccess   - timer actually found and deleted
eErrorCommandNotDone - timer not found or failed to delete

*/
/*******************************************************************/

static CCS_ReturnT f_TimerDestroy(UBYTE TimerIndex)
{
    STATUS status = NOT_OK;

    if (TimerIndex != 0)
    {
        /* Timer found, stop it can't deal with a failure ?. */
        status = TimerClearTimerEx(OSGetTaskID(), f_timers[TimerIndex].PrivateTimerId);

        /* Always delete the slot as we can nolonger do anything with it */ 
        memset(&f_timers[TimerIndex], 0, sizeof(PRV_TimerDataT));
    }

    return status==OK ? eSuccess : eErrorCommandNotDone;
}


/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: CCM_TimerInitialise
*/
CCS_ReturnT CCM_TimerInitialise(void)
{
    CCS_ReturnT tReturn = eSuccess;

    if (!f_bInitialised)
    {
        /* Once created, semaphore cant be deleted. */
        f_posAccessSemaphore = OSSemCreate(1);
        f_bInitialised      = TRUE;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_TimerTerminate
*/
CCS_ReturnT CCM_TimerTerminate(void)
{
    /* Do nothing. */
    return eSuccess;
}

/*--------------------------------------------------------------------------
Function Name: CCM_TimerCreate

Create and start a single instance of a timer. 
I.e. Create a ulTimerEvent in ulTimeout ticks time
If an existing slot is allocated to this event then delete this timer and clear 
before creating, this can never mean anything else.

The event is associated with a PrivateId which is the underlying OsTimer id and a
Public Id which is used to identify the event for windows and calling processes etc.

The public id is the f_timer array index for convenience. 
The bRestartTimer determines if we can re-start an existing timer of the same 
timerEvent type. 
An existing timer event will be cancelled and re-started. 
otherwise
new instance of the timed event is created and a new public id is returned. It is up 
to the higher level to deliberatley delete existing events of this type as determined 
by the public id.

*pubPublicTimerId if not 0 must be a valid timer index.


returns 
eSucces timer is unique and is setup
eErrorCommandNotDone request was unable to complete

*/
    CCS_ReturnT CCM_TimerCreate(
                                ULONG       ulTimeOut, 
                                ULONG       ulTimerEvent,
                                OS_EVENT *pDestinationEventQueue, 
                                UBYTE       ubDestinationEventTask,
                                UBYTE       *pubPublicTimerId)
    {
        UBYTE      ubSemaphoreReturn;
        CCS_ReturnT tReturn = eErrorCommandNotDone;
        USHORT      usSearchIndex   = 0;
        USHORT      indx = 0;
    
        /* Sanity Checks */ 
        if ((ulTimeOut == 0) || (pDestinationEventQueue == NULL) || (pubPublicTimerId == NULL))
        {
            return eErrorBadParameter;
        }
    
        indx = *pubPublicTimerId;

        /* None of this is re-entrant  !! */
        OSSemPend(f_posAccessSemaphore, 0, &ubSemaphoreReturn);
    
        /* If the timer for index is active kill it - non semaphore version */
        if (indx != 0 && f_timers[indx].active == TRUE)
        {
            f_TimerDestroy (indx);
            usSearchIndex = indx;
        }
        else
        {
            indx = 1234; /* Set to something else */ 
            /* Find an Empty Slot */
            for (usSearchIndex=1; usSearchIndex<=PRV_MAX_NUMBER_OF_TIMERS; usSearchIndex++)
            {
                if (f_timers[usSearchIndex].active == FALSE)
                    break;
            }
        }
    
        if (usSearchIndex <= PRV_MAX_NUMBER_OF_TIMERS)
        {
            STATUS status = NOT_OK;
            /* The set up the timer */ 
#if 0
            status = TimerSetTimerEx(
                                    &f_timers[usSearchIndex].PrivateTimerId,
                                    ulTimeOut,
                                    SDF_EV_QUEUE, SDF_TASK,
                                    OSGetTaskID(),
                                    SDF_EV_CC_TIMER_EXPIRED);
#endif
    
            if ( status == OK)
            {
                /* Create a unique ID which is used externally by windows and processes */ 
                *pubPublicTimerId = usSearchIndex;
    
                f_timers[usSearchIndex].active= TRUE;
                f_timers[usSearchIndex].timerIndex = usSearchIndex;
                f_timers[usSearchIndex].timerEvent = ulTimerEvent;
                f_timers[usSearchIndex].destQueue = pDestinationEventQueue;
                f_timers[usSearchIndex].destTask   = ubDestinationEventTask;
                f_timers[usSearchIndex].sourceTask = OSGetTaskID();
    
                /* result */ 
                tReturn = eSuccess;
            }
        }
    
    
        (void) OSSemPost(f_posAccessSemaphore);

        return tReturn;
    }

/*--------------------------------------------------------------------------
Function Name: CCM_TimerDestroy

Destroy a pending TimerEvent refferenced by its ID / Index.

Calls the non semphore protected version

*/
CCS_ReturnT CCM_TimerDestroy(UBYTE TimerIndex)
{
    UBYTE           ubSemaphoreReturn;
    CCS_ReturnT tReturn;

    OSSemPend(f_posAccessSemaphore, 0, &ubSemaphoreReturn);

    tReturn = f_TimerDestroy (TimerIndex);

    (void) OSSemPost(f_posAccessSemaphore);

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_TimerAcquireTimerId

Deprecated ?
*/
CCS_ReturnT CCM_TimerAcquireTimerId(ULONG ulTimerEvent,
                                        UBYTE *pubTimerIndex)
{
    UBYTE       ubSemaphoreReturn;
    CCS_ReturnT tReturn = eErrorCommandNotDone;
    USHORT      indx;

    /* Sanity Check */ 
    if (pubTimerIndex == NULL)
    {
        return eErrorBadParameter;
    }

    /* 0 is invalid */ 
    *pubTimerIndex = 0;
        
    /* Not Re-Entrant */ 
    OSSemPend(f_posAccessSemaphore, 0, &ubSemaphoreReturn);

    /* Find timer. */
    for(indx = 0; indx < PRV_MAX_NUMBER_OF_TIMERS; indx++)
    {
        if (    (f_timers[indx].active == TRUE) &&
                (f_timers[indx].timerEvent == ulTimerEvent))
        {
            *pubTimerIndex = f_timers[indx].timerIndex;
            tReturn = eSuccess;

            break;
        }
    }

    (void) OSSemPost(f_posAccessSemaphore);

    return tReturn;
}


/****************************************************************************
 *
 *  Function Name : CCM_TimerFired
 *  Description   : Called by the filter task when a timer fires.
 *                  It translates the CORE timer ID into a CC public timer ID
 *                  before posting it to the destination queue.
 *
 *  Arguments In  : payload     The message payload received.
 *                   
 *  Modifies      :
 *  Returns       : 
 *    
 *****************************************************************************/
void CCM_TimerFired(void *payload)
{
    UBYTE ubSemaphoreReturn;
    ULONG private_timer_id;
    BOOLEAN bTimerFound   = FALSE;
    USHORT  usSearchIndex = 0;

    private_timer_id = (((EV_PL_TIMER_TIMEOUT*)payload)->TimerId);

    OSSemPend(f_posAccessSemaphore, 0, &ubSemaphoreReturn);

    /* Find timer. */
    do
    {
        if (f_timers[usSearchIndex].PrivateTimerId == private_timer_id)
        {
            EV_PL_TIMER_TIMEOUT CurrentTimer;

            /* Post the timer to the destination queue using the public timer ID */
            CurrentTimer.TimerId = (ULONG)f_timers[usSearchIndex].timerIndex;
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_TimerFired" ,"Notifying EV(0x%X) to dst_q, timer_id - %d", f_timers[usSearchIndex].timerEvent, CurrentTimer.TimerId));

            OSQEasyPost (&CurrentTimer,
            sizeof(CurrentTimer),
            f_timers[usSearchIndex].destQueue,
            f_timers[usSearchIndex].sourceTask,
            f_timers[usSearchIndex].destTask,
            f_timers[usSearchIndex].timerEvent);

            /* Reset data. */
            memset(&f_timers[usSearchIndex], 0, sizeof(PRV_TimerDataT));

            bTimerFound = TRUE;
        }
                         
        usSearchIndex++;

    } while ((!bTimerFound) && (usSearchIndex < PRV_MAX_NUMBER_OF_TIMERS));

    (void) OSSemPost(f_posAccessSemaphore);
}


/*=========================================================================
End of File.
=========================================================================*/
