// #define XDEBUG_LEVEL_FATAL_ENABLE
// #define XDEBUG_LEVEL_ERROR_ENABLE
// #define XDEBUG_LEVEL_WARNING_ENABLE
// #define XDEBUG_LEVEL_CAUTION_ENABLE
// #define XDEBUG_LEVEL_MILESTONE_ENABLE
// #define XDEBUG_LEVEL_LOW_REPORT_ENABLE
// #define XDEBUG_LEVEL_HIGH_REPORT_ENABLE
// #define XDEBUG_LEVEL_ALL_OLD_ENABLE
// #define XDEBUG_LEVEL_MSG_ENABLE
// #define XDEBUG_LEVEL_API_ENABLE
// #define XDEBUG_LEVEL_EVN_ENABLE

#include <time.h>
#include <stdio.h>
#include <string.h>
#include "priorities.h"
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xhdebug.h"
#include "xporting.h"
#include "xtvser_common.h"
#include "alarm.h"
#include "harmonizer.h"
//#include "meta_stb.h"
//#include "rtc.h"
XDEBUG_DEFINE_FILE("core.c", HARM)


#define TIMER_TASK_QUEUE_LENGTH    0x10
//#define	_GROUP_ID_           XDEBUG_G_HARM
//#define	_FILE_NAME_          "core.c"
#define NANO_PER_SECOND      1000000000
#define MILI_PER_SECOND      1000
#define NANO_PER_MILI         1000000
typedef int TIMER_TASK_MSG;

static unsigned long				MultiTaskingHandle1;
static unsigned long				MultiTaskingHandle2;
XULONG		holding_thread;
XTIME		acquisition_time;
static struct timespec g_Abstime1;
static struct timespec g_CancelAbsTime;
typedef void (MW_ALARM_CALLBACK) /* \XRPC_CB ASYNC */  (_in_ MW_ALARM_TAG alarm_tag);

static ALARM_REL g_Timer;
static ALARM_REL g_Timer2;
static int cancel=0;

static void TimerTask(void				   *dummy);
static void TimerTask2(void				   *dummy);
static int        s_bInitialized = XFALSE;

XSTATUS XMW_CreateVirtualPMT (_in_ XCDATA *pOriginal_pmt, _in_out_ XDATA *pVirtual_pmt);
void HandleShimMessages(_in_ XBOOL flag);
XSTATUS CreateMessageQueue(_in_ XCONNECTION xconnection);

XSTATUS FreeMessageQueue( _in_ XCONNECTION xconnection);  //can call free without calling clean

XSTATUS CleanMessageQueue(_in_ XCONNECTION xconnection);

XSTATUS ALARM_Init()
{
	XDEBUG_DEFINE_FUNC(ALARM_Init);

	if(s_bInitialized)
	{
		 return XSTATUS_OK;
		if (X_NDS_OS_CreateProcess("Timer",
							 TimerTask2,
							 XTVHARMONIZER_PRIORITY_7,
							 HARM_TASK_STACK_SIZE,
							 TIMER_TASK_QUEUE_LENGTH,
							 sizeof(TIMER_TASK_MSG),
                             &MultiTaskingHandle2) != X_NDS_OS_STATUS_OK)
		 {
			 return XSTATUS_ERROR;
		 }
		 s_bInitialized=7;
		 return XSTATUS_OK;
	}
	else
	{
		s_bInitialized=XTRUE;
		
		//sprintf(result_str,"Tomer ALARM_Init  started");
		//XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, result_str);
         
		
		XDEBUG_HIGH_REPORT_0(0u, "ALARM_Init  started");
		 if (X_NDS_OS_CreateProcess("Timer",
								 TimerTask,
								 XTVHARMONIZER_PRIORITY_7,
								 HARM_TASK_STACK_SIZE,
								 TIMER_TASK_QUEUE_LENGTH,
								 sizeof(TIMER_TASK_MSG),
								 &MultiTaskingHandle1) != X_NDS_OS_STATUS_OK)
		 {
			 return XSTATUS_ERROR;
		 }
		clock_gettime( CLOCK_REALTIME, &g_CancelAbsTime );

		return XSTATUS_OK;
	}
}

XSTATUS ALARM_ClearREL(ALARM_REL *pTimer)
{
	XDEBUG_DEFINE_FUNC(ALARM_ClearREL);
	cancel=1;
	clock_gettime( CLOCK_REALTIME, &g_CancelAbsTime );
	
	//XDEBUG_HIGH_REPORT_2(0u, "pTimer=%lu ::: %lu", g_CancelAbsTime.tv_sec,g_CancelAbsTime.tv_nsec);
	/*sprintf(result_str,"Tomer Timer ALARM_ClearREL pTimer=%lu ::: %lu",g_CancelAbsTime.tv_sec,g_CancelAbsTime.tv_nsec);
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, result_str);*/

	return XSTATUS_OK;
}

XSTATUS ALARM_SetREL(_in_out_ ALARM_REL *pTimer)
{
	struct timespec abstime;
	long nano;
	long second;
	XDEBUG_DEFINE_FUNC(ALARM_SetREL);
	if(s_bInitialized==7)
	{
		g_Timer2=*pTimer;
		X_NDS_OS_Send_Message (MultiTaskingHandle2,0);
		s_bInitialized=1;
		return XSTATUS_OK;
	}
	//XDEBUG_HIGH_REPORT_2(0u, "Tomer Timer=%lu ::: %d", pTimer.milli,pTimer.timer_proc);
	g_Timer=*pTimer;

	
	second=g_Timer.milli/MILI_PER_SECOND;	
	nano=(g_Timer.milli*NANO_PER_MILI)-(second * (unsigned long)(NANO_PER_SECOND));
	
	clock_gettime( CLOCK_REALTIME, &abstime );
	
	//XDEBUG_HIGH_REPORT_2(0u, "pTimer=%lu ::: %lu", g_CancelAbsTime.tv_sec,g_CancelAbsTime.tv_nsec);

	/*sprintf(result_str,"Tomer Timer ALARM_SetREL pTimer=%lu ::: %lu",abstime.tv_sec,abstime.tv_nsec);
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, result_str);*/


	g_Abstime1.tv_sec=abstime.tv_sec+second;
	g_Abstime1.tv_nsec=abstime.tv_nsec+nano;
	
	X_NDS_OS_Send_Message (MultiTaskingHandle1,0);

	return XSTATUS_OK;
}
static void TimerTask(void				   *dummy)
{
	//char result_str[HARM_MSG_DATA_LEN];
	struct timespec abstime;
	unsigned long message;
	XBOOL  xTrue = XTRUE;
	int delay;
	//XDEBUG_DEFINE_FUNC(TimerTask);
	delay=X_NDS_OS_Time_Tick_Per_Sec();
	//XDEBUG_HIGH_REPORT_0(0u, "TimerTask started");
	while(xTrue)
	{
		
        if(!(X_NDS_OS_Get_Message  (MultiTaskingHandle1,&message)==X_NDS_OS_STATUS_OK))
			return /*XSTATUS_ERROR*/;		
		while(cancel==0)
		{
			X_NDS_OS_Time_Delay(delay/100);
			if(cancel==1)
				break;
			clock_gettime( CLOCK_REALTIME, &abstime );				
			if(	(  g_Abstime1.tv_sec < abstime.tv_sec ) ||
				( (g_Abstime1.tv_sec == abstime.tv_sec ) && (g_Abstime1.tv_nsec < abstime.tv_nsec) ) ) 
			{
				if(	(( (abstime.tv_sec - g_CancelAbsTime.tv_sec) == 0  ) && (abstime.tv_nsec - g_CancelAbsTime.tv_nsec <= 10 * NANO_PER_MILI ))||
					(( (abstime.tv_sec - g_CancelAbsTime.tv_sec) == 1  ) && ((abstime.tv_nsec + NANO_PER_SECOND) - g_CancelAbsTime.tv_nsec <= 10 * NANO_PER_MILI )) ) 
				{
					//XDEBUG_HIGH_REPORT_2(0u, "race condition Canceled pTimer=%lu ::: %lu", g_CancelAbsTime.tv_sec,g_CancelAbsTime.tv_nsec);
					/*sprintf(result_str,"race condition Canceled pTimer=%lu ::: %lu",g_CancelAbsTime.tv_sec,g_CancelAbsTime.tv_nsec);
					XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, result_str);*/
					break;					
				}
				else
				{
					//XDEBUG_HIGH_REPORT_2(0u, "WAKE_UP pTimer=%lu ::: %lu", abstime.tv_sec,abstime.tv_nsec);
					/*sprintf(result_str,"Tomer Timer WAKE_UP pTimer=%lu ::: %lu",abstime.tv_sec,abstime.tv_nsec);
					XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, result_str);*/
					(g_Timer.timer_proc)(&g_Timer);
					break;
				}
			}
			
		}
		if(cancel==1)
		{
			//XDEBUG_HIGH_REPORT_2(0u, "WAKE_UP pTimer=%lu ::: %lu", g_CancelAbsTime.tv_sec,g_CancelAbsTime.tv_nsec);
			/*sprintf(result_str,"Timer Canceled pTimer=%lu ::: %lu",g_CancelAbsTime.tv_sec,g_CancelAbsTime.tv_nsec);
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, result_str);*/
		}
		cancel = 0;
	}
}
static void TimerTask2(void				   *dummy)
{
	//char result_str[HARM_MSG_DATA_LEN];
	unsigned long message;
	XBOOL  xTrue = XTRUE;
	int delay;
	//XDEBUG_DEFINE_FUNC(TimerTask);
	delay=X_NDS_OS_Time_Tick_Per_Sec();
	delay=delay/1000;//in mili
	//XDEBUG_HIGH_REPORT_0(0u, "TimerTask started");
	while(xTrue)
	{	
		
		if(!(X_NDS_OS_Get_Message  (MultiTaskingHandle2,&message)==X_NDS_OS_STATUS_OK))		
			return /*XSTATUS_ERROR*/;	
		//if(g_Timer2.milli==/*META_FLUSH_PERIOD*/15000 / 13/*META_MAX_CONTEXTS*//*15000/8*/)
		//{
		//	while(xTrue)
		//	{
		//		X_NDS_OS_Time_Delay(delay*g_Timer2.milli);
		//		//(g_Timer2.timer_proc)(&g_Timer2);
		//	}
		//}
		
	}
}
XSTATUS XMW_CreateVirtualPMT (_in_ XCDATA *pOriginal_pmt, _in_out_ XDATA *pVirtual_pmt)
{
	int length = pOriginal_pmt->length;
	memcpy(pVirtual_pmt->data, pOriginal_pmt->data, length);
	pVirtual_pmt->length = length;
	*(pVirtual_pmt->data) = 'v';

	return X_OK;
}
/*
void HandleShimMessages(_in_ XBOOL flag)
{
//	XDEBUG_DEFINE_FUNC(HandleShimMessages);
////	XDEBUG_APIENTER_1(0u,"flag = %d",flag);
//	handleMessagesFlag = flag;
}
XSTATUS CreateMessageQueue(_in_ XCONNECTION xconnection)
{
	return XSTATUS_OK;
}
XSTATUS FreeMessageQueue( _in_ XCONNECTION xconnection)  //can call free without calling clean
{
	return XSTATUS_OK;
}
XSTATUS CleanMessageQueue(_in_ XCONNECTION xconnection)
{
	return XSTATUS_OK;
}
*/