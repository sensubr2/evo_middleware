/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     : Simple Network Time Protocol Client
*  File Name            : winpor.c
*  Author               : Arjun Kumar B
*  Originated           : 28 January 2008
*
*  Description          : SNTPClient Porting Layer for Windows.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   felixj  $$Date:   Jan 21 2008 15:12:10  $
*
******************************************************************************/

#if _WINDOWS
#include <winsock2.h>
#include <winuser.h>
#include <winbase.h>
#endif /*  _WINDOWS */

#include <time.h>
#include <stdio.h>
#include <stdarg.h>
#include "sntpcpor.h" /* coresal.h is include in sntpcpor.h */
#include "ucos.h"
#include "coredbg.h"
#include "sntpc.h"
#include "rtc.h"

#define SNTPC_TASK_STACK_SIZE (3 * 1024)

/* Needs to be discussed & finalised */
#define SNTPC_TASK_PRIORITY (251)

static ULONG sntpc_cb_task_stack[SNTPC_TASK_STACK_SIZE / 4];

extern TAG CORE_SetAlarm(ULONG delay, ALARM_CALLBACK_FN AlarmCallback);
extern void CORE_CancelAlarm(TAG handle);

/*******************************************************************************
 *
 *  Function Name : sntpc_printf
 *  Description   : prints the debug statements.
 *  Parameters    : Input : const char *msg_str, ...
 *
 *  Changes       :
 *  Returns       : void.
 *
 ******************************************************************************/
void sntpc_printf(const char *msg_str, ...)
{
    BYTE error_buffer[256];
    va_list argptr;

    /* Error message */
    va_start(argptr, msg_str);
    vsprintf((char *)error_buffer , msg_str, argptr);
    va_end(argptr);

    /* RS232 TX */
    CoreDebug("%s", error_buffer);

    /* SendRs232Info((unsigned char *)error_buffer); */

}

/*******************************************************************************
 *
 *  Function Name : sntpc_create_task
 *  Description   : Creates a thread from the callback registerd.
 *
 *  Parameters    : Input : void (*callback_fn)(void *)
 *
 *  Changes       :
 *  Returns       : 0 on success
 *                  -1 on error
 *
 ******************************************************************************/
int sntpc_create_task(void (*callback_fn)(void *))
{
    SHORT ret_val = 0;

    ret_val = OSAddTask(callback_fn,
                        SNTPC_TASK_PRIORITY,
                        sntpc_cb_task_stack,
                        SNTPC_TASK_STACK_SIZE);


    if(OS_NO_ERR == ret_val)
    {
        SNTPC_MSG(("sntpc_create_task() - Created a thread with return status = %d ", ret_val));
    }
    else
    {
        SNTPC_ERR(("sntpc_create_task() - Unable to create thread errno is %d", ret_val));
        ret_val = -1;
    }

    return (int)ret_val;
}

/*******************************************************************************
 *
 *  Function Name : sntpc_set_alarm
 *  Description   : Creates an allarm with the specified callback function for
 *                  given delay in ms.
 *
 *  Parameters    : Input : int delay_in_ms,
 *                          void (*alarm_callback_fn)(void *)
 *
 *  Changes       :
 *  Returns       : alarm handel of type void*
 *
 ******************************************************************************/
void *sntpc_set_alarm(int delay_in_ms, void (*alarm_callback_fn)(void *))
{
    return (TAG)CORE_SetAlarm(delay_in_ms, alarm_callback_fn);
}


/*******************************************************************************
 *
 *  Function Name : sntpc_cancel_alarm
 *  Description   : Cancels the alarm specified by the alarm id.
 *
 *  Parameters    : Input : void *alarm_id, alarm handeler.
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void sntpc_cancel_alarm(void *alarm_id)
{
    if(alarm_id != NULL)
    {
        CORE_CancelAlarm(alarm_id);
        SNTPC_MSG(("sntpc_cancel_alarm() - Alarm %d is cancelled", alarm_id));
    }
    else
    {
        SNTPC_ERR(("sntpc_cancel_alarm() - FATAL ERROR !!! - NULL Alarm ID passed "));
    }
}

/*******************************************************************************
 *
 *  Function Name : sntpc_create_sem
 *  Description   : Creates a semaphore with specified value.
 *
 *  Parameters    : Input : int value.
 *
 *  Changes       :
 *  Returns       : void* Semaphore handler.
 *
 ******************************************************************************/
void *sntpc_create_sem(int value)
{
    return (void *)OSSemCreate(value);
}

/*******************************************************************************
 *
 *  Function Name : sntpc_sem_pend
 *  Description   : Pends on the semaphore specified.
 *
 *  Parameters    : Input : void *sem,
 *                          int timeout,
 *                          int *err
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void sntpc_sem_pend(void *sem, int timeout, int *err)
{
    OSSemPend((OS_EVENT *)sem, timeout, (UBYTE *)err);
}

/*******************************************************************************
 *
 *  Function Name : sntpc_sem_post
 *  Description   : posts the signal for the specified semaphore.
 *
 *  Parameters    : Input : void *sem.
 *
 *  Changes       :
 *  Returns       : returns status of the semaphore.
 *                  0 if success
 *                  51 on error
 *
 ******************************************************************************/
int sntpc_sem_post(void *sem)
{
    return (int)OSSemPost((OS_EVENT *)sem);
}




