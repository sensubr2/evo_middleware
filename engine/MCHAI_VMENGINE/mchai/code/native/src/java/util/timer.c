/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa phase 2
*  Task/Module Name    :  java.util.Timer native methods
*  File Name           :  Timer.c
*  Author              :  James Wilson
*  Originated          :  Steven Coul
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   smitht  $$Date:   May 17 2004 15:54:22  $
*
******************************************************************************/

#include "vm_defs.h"
#include "mchai.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrevent.h"

#include "nds_comm.h"
#include "nat.h"
#include "applog.h"
#include "startup.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_TIMER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Global variable which holds the VM Alarm client handle registered with App manager */
extern ULONG g_vm_alarm_client_handle;

static FDMethod *fTimerMethp = NULL;
static jobject  fTimerHandler = 0;

NATEXPORT void NATCALL Java_java_util_Timer_natAddListener(NatEnv* env, jclass thisClass, jobject callback)
{
    Class *clsp;

    EPGE_ENTRY_DBG((" Timer_natAddListener "));
    EPGE_DBG(("Timer_natAddListener -> callback = %d ", callback));

    if (callback == 0)
    {
        fTimerHandler = 0;
        fTimerMethp = NULL;
    }
    else
    {
        clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(callback));
        if (clsp != NULL)
        {
            fTimerHandler = callback;
            fTimerMethp = get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
        }
    }

    EPGE_EXIT_DBG((" Timer_natAddListener "));

}

NATEXPORT void NATCALL Java_java_util_Timer_natSetTimeout(NatEnv* env, jclass thisClass, i32 ms_timeout)
{
}

void timerWakeup(void)
{
    MCError ret;
    u32 sec, usec;
    jlong curr_time;
    i32 curr_time_hi;
    i32 curr_time_lo;

    EPGE_ENTRY_DBG((" timerWakeup "));

    /* make sure we have a valid callback method ptr and ID */
    if ((fTimerMethp != NULL) && (fTimerHandler != 0))
    {
        EPGE_DBG(("timerWakeup -> fTimerMethp = %x, fTimerHandler = %d ", fTimerMethp, fTimerHandler));

        PDget_calendar_time(g_mchai_gp, &sec, &usec);

#ifdef USE_SIMULATED_LONG
        {
            i64 l1, l2;
            i64 thou = I64_MAKE(1000, 0);

            l1 = I64_MAKE(sec, 0);
            l1 = I64_MUL(l1, thou);
            l2 = I64_MAKE((usec+999)/1000, 0);

            curr_time = I64_ADD(l1, l2);
        }
#else
        curr_time = 1000 * (i64) sec + (usec+999)/1000;
#endif

        curr_time_hi = I64_HI(curr_time);
        curr_time_lo = I64_LO(curr_time);

        ret = (MCError)CallVoidMethod(fTimerMethp,
                             fTimerHandler,
                             0, /* refs mask */
                             2, /* num params */
                             curr_time_hi,
                             curr_time_lo);

        CheckCallVoidMethodReturn(ret);

    EPGE_EXIT_DBG((" timerWakeup "));

    }
}

/* Called by platform shutdown code on VM exit. Kill all timers and stop
   the timer running */
void java_util_Timer_shutdown(void)
{    
    EPGE_ENTRY_DBG((" Timer_shutdown "));

    /* Stop the alarm timer by setting 0 duration */
    APPMGRSetAlarmCall(g_vm_alarm_client_handle, 0);
    
    /* UnRegister with App Manager as a client */
    APPMGRUnRegisterForAlarmEvent(g_vm_alarm_client_handle);
    
    fTimerMethp = NULL;
    fTimerHandler = 0;
    g_vm_alarm_client_handle = 0;
    EPGE_EXIT_DBG((" Timer_shutdown "));
}

