#include "pcdb_timer_stub.h"


static XULONG            pcdbTimerHandle;
static XULONG            gTimerSet = 0;
static PCDB_TimerStubST  gTimer[10];

XDEBUG_DEFINE_FILE("pcdb_timer_stub.c", PCDB);

PRVFUNC void PCDB_Test_Timer_Task(void* pdata);


XSTATUS PCDB_Timer_Stub_INIT(void)
{
	XDEBUG_DEFINE_FUNC(PCDB_Timer_Stub_INIT)
	XSTATUS	taskStatus = X_ERROR;
	XSTATUS status = X_ERROR;
	XDEBUG_LOW_REPORT_0(0u, "timer task init\n");

	/*Create A Timer Task*/
	taskStatus = X_NDS_OS_CreateProcess(PCDB_TIMER_TASK_NAME, 
		PCDB_Test_Timer_Task, PCDB_TIMER_TASK_PRIORITY,PCDB_TIMER_TASK_STACK_SIZE, 
		PCDB_TIMER_MESSAGE_QUEUE_SIZE, PCDB_TIMER_TASK_MSG_SIZE, &pcdbTimerHandle);

	return 	X_OK;
}


PUBFUNC XSTATUS PCDB_Timer_Stub_SetTimer(PCDB_TimerStubST timer)
{
    XULONG      itr = 0;
    XSTATUS     status  = X_ERROR;
    
    while((10>itr) && (XTRUE == gTimer[itr].bIsSsnUsed))    {
        itr++;
    }
    if((10>itr) && (XFALSE == gTimer[itr].bIsSsnUsed))  {
        gTimer[itr].StartTime        = X_NDS_OS_Get_Time_In_Mseconds();
        gTimer[itr].milli            = timer.milli;  
        gTimer[itr].userdata         = timer.userdata;
        gTimer[itr].timer_proc_clbk  = timer.timer_proc_clbk;
        gTimer[itr].bTimerRunning    = XFALSE;
        gTimer[itr].bIsSsnUsed       = XTRUE;
        status = X_OK;
    }
    else    {
        status = XSTATUS_BUSY;
    }
    return status;
}

PUBFUNC XSTATUS PCDB_Timer_Stub_ClearTimer(PCDB_TimerStubST timer)
{
    XULONG      itr = 0;
    XSTATUS     status  = X_ERROR;
    
    while((10>itr) && 
          (gTimer[itr].userdata == timer.userdata) &&
          (XTRUE == gTimer[itr].bIsSsnUsed))    {
        itr++;
    }
    if((10>itr) && (XFALSE == gTimer[itr].bIsSsnUsed))  {
        gTimer[itr].StartTime        = X_NDS_OS_Get_Time_In_Mseconds();
        gTimer[itr].milli            = timer.milli;  
        gTimer[itr].userdata         = timer.userdata;
        gTimer[itr].timer_proc_clbk  = timer.timer_proc_clbk;
        gTimer[itr].bTimerRunning    = XFALSE;
        gTimer[itr].bIsSsnUsed       = XTRUE;
        status = X_OK;
    }
    else    {
        status = XSTATUS_BUSY;
    }
    return status;
}


PRVFUNC void PCDB_Test_Timer_Task(void* pdata)
{
	XDEBUG_DEFINE_FUNC(PCDB_Test_Timer_Task) 
	XULONG 			itr = 0;
	XULONG			EndTime	  = 0;
	XULONG			ticksPerSec	= 0;
	
	ticksPerSec		= X_NDS_OS_Time_Tick_Per_Sec();
	XDEBUG_LOW_REPORT_0(0u, "PCDB Timer Task entered \n");
	while(XTRUE)
	{
		X_NDS_OS_Time_Delay(ticksPerSec/50);
		itr = 0;
		while((10>itr))	{
			if(XTRUE == gTimer[itr].bIsSsnUsed){
				if(XFALSE == gTimer[itr].bTimerRunning){
					gTimer[itr].bTimerRunning = XTRUE;	
				}
				else	{
					EndTime = X_NDS_OS_Get_Time_In_Mseconds();
					if(EndTime >=(gTimer[itr].StartTime + gTimer[itr].milli))	{
                        gTimer[itr].timer_proc_clbk(&(gTimer[itr]));
                        gTimer[itr].bTimerRunning = XFALSE;
						gTimer[itr].bIsSsnUsed    = XFALSE;
						gTimer[itr].milli         = 0;
						gTimer[itr].StartTime     = 0;
                        gTimer[itr].userdata      = NULL;
					}
				}
			}
			itr++;
		}
	}
}

XSTATUS ALARM_ClearREL(ALARM_REL *pTimer)
{
    XSTATUS		status 	= X_OK;
    
    PCDB_TimerStubST alarm_timer;

    alarm_timer.milli = pTimer->milli; 
    alarm_timer.timer_proc_clbk = pTimer->timer_proc;
    alarm_timer.userdata  = (void*)pTimer;
    PCDB_Timer_Stub_ClearTimer(alarm_timer);
	return status;

}
XSTATUS ALARM_SetREL(ALARM_REL *pTimer)
{
    XSTATUS		status 	= X_OK;
    
    PCDB_TimerStubST alarm_timer;

    alarm_timer.milli = pTimer->milli; 
    alarm_timer.timer_proc_clbk = pTimer->timer_proc;
    alarm_timer.userdata  = (void*)pTimer;
    PCDB_Timer_Stub_SetTimer(alarm_timer);
	return status;

}

PRVFUNC XSTATUS ALARM_SetREL_ClBk(PCDB_TimerStubST*  timer)
{
    ALARM_REL* pTimer = timer->userdata;

    pTimer->timer_proc(pTimer);
}
    



