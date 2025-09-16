/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */



#ifdef _POSIX
	#include <sys/time.h>
	#include <time.h>
	#include <signal.h>
#else
	#ifdef _MSC_VER
	#include <windows.h>
	#endif
#endif


#include <stdio.h>
/* project include files */
#include "gms_time.h"
#include "xporting.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* defines from gms_test_support.h */
#define XSTATUS_GMS_TIME_MODE_NOT_SUPPORTED		((XSTATUS)(500))	/*!< @brief ERROR -   */
#define GMS_TIME_MODE_SYS_TIME					1
#define GMS_TIME_MODE_USER_TIME_FIX				2
#define GMS_TIME_MODE_USER_TIME_PROGRESSIVE		3
/***/

/* XTV main process definitions */
#define ILLEGAL_TASK_HANDLE				0		/* This should be defined in the Xporting */
#define GMS_ALARM_TASK_NAME				"GMS_ALARM"  /* control task */
#define GMS_ALARM_TASK_PRIORITY			X_NDS_OS_PRIORITY_69
#define GMS_ALARM_STACK_SIZE			(1024*8)	//2048
#define GMS_ALARM_MAX_MSGS_IN_QUEUE		20
#define GMS_ALARM_MSG_SIZE				sizeof(MSG)

#ifdef _POSIX
	#define CALLBACK  
#else
	#define MIN_JULIAN ((unsigned short)40587) /* earliest date supported by this module (January 1 1970) */
	#define MAX_JULIAN ((unsigned short)65423) /* latest date supported by this module (December 31 2037) */
#endif

#define REF_TIME_SEC		1167609600	/* 1.1.2007 00:00*/

#define	MAX_ALARMS				10
#define ILLEGAL_TIMER_ID		0
#define ILLEGAL_TIMER_HANDLE	0
#define MW_SET_TIMER			1001
#define MW_MANUAL_TRIGGER		1002

typedef struct _GMS_TIME_TIMER
{
	XULONG						timer_handle;	/* the logic timer handle */
	XULONG						timer_id;		/* used by windows */
	XDURATION					time_offset;
	XTIME						end_time;
	GMS_TIME_ALARM_CALLBACK*	cb_func;
}GMS_TIME_TIMER;

#ifdef _POSIX
	typedef struct tagMSG {					
  		unsigned int  message;
 		unsigned int  lParam;
  	} MSG;
#endif


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Time  */
static XBOOL IsStartTimeInit = XFALSE;
static XTIME StartTime;
static int	 TimeMode = GMS_TIME_MODE_SYS_TIME; 
static XTIME CurrentTimeForFixMode;

static XULONG			GmsAlarmTaskHandle = ILLEGAL_TASK_HANDLE;
static unsigned long			MainGmsAlarmThreadId = 0;

static void				*TimerSemaphore = NULL;	
static GMS_TIME_TIMER	Timers[MAX_ALARMS];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void GMS_TIME_AlarmMain(_in_ void *pData);
PRVFUNC void GMS_TIME_HandleMsg(void);

PUBFUNC XSTATUS GetRealCurrentTime(XTIME *pTime);

#ifndef _POSIX

	PRVFUNC XSTATUS GregorianToXtime(_in_  SYSTEMTIME	*pGregorian,
								 _out_ XTIME		*pDate_time);

	PRVFUNC XSTATUS Ymd2Mjd(_in_  XUSHORT year,
						_in_  XUSHORT month,
						_in_  XUSHORT day,
						_out_ XUSHORT *pMjd);

	PRVFUNC XSTATUS Mjd2Ansi(_in_  XUSHORT mjd,
						 _out_ XULONG *pAnsi);
#endif

PRVFUNC	void InitTimers(void);
PRVFUNC GMS_TIME_TIMER* GetNewTimer(void);
PRVFUNC GMS_TIME_TIMER* FineTimerById(_in_ XULONG timer_id);
PRVFUNC GMS_TIME_TIMER* FineTimerByHandle(_in_ XULONG timer_handle);


#ifdef _POSIX
PRVFUNC	 void CALLBACK TimerCallBackPsx(int signo);
#else 
PRVFUNC void CALLBACK TimerCallBack(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime);
#endif

PRVFUNC void ChangeAllAlarmsToFixMode(void);
PRVFUNC void ChangeAllAlarmsToSysMode(void);
PRVFUNC void ManualTriggerTimers(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/

PUBFUNC void GMS_TIME_Init(void)
{
	int	task_state;
	InitTimers();

	#ifdef _POSIX
		X_NDS_OS_CreateSemaphore( &TimerSemaphore, 1 );
	#else
		TimerSemaphore = CreateSemaphore(NULL, 0, 999999, NULL);
	#endif

	printf("*** Create the GMS task ***\n");
	task_state = X_NDS_OS_CreateProcess(GMS_ALARM_TASK_NAME,
										GMS_TIME_AlarmMain,
										GMS_ALARM_TASK_PRIORITY,
										GMS_ALARM_STACK_SIZE,
										GMS_ALARM_MAX_MSGS_IN_QUEUE,
										GMS_ALARM_MSG_SIZE,
										&GmsAlarmTaskHandle);
}

/*===========================================================================*/
PUBFUNC XSTATUS GMS_TIME_GetCurrent(XTIME *pTime)
{
	XSTATUS		status = XSTATUS_ERROR;
	XLONG		temp;

	if (TimeMode == GMS_TIME_MODE_SYS_TIME) 
        {
		status = GetRealCurrentTime(pTime);
		if (IsStartTimeInit == XFALSE) 
                {
			IsStartTimeInit = XTRUE;
			StartTime.time  = pTime->time;
			StartTime.milli = pTime->milli;
		}

		temp = (pTime->milli - StartTime.milli);
		pTime->milli = (1000 + temp) % 1000;
		pTime->time  = (pTime->time - StartTime.time)+ ((temp-999)/1000) + REF_TIME_SEC;
	 } 
         else if (TimeMode == GMS_TIME_MODE_USER_TIME_FIX)	
         {
		/* return fix time*/
		pTime->milli = CurrentTimeForFixMode.milli;
		pTime->time  = CurrentTimeForFixMode.time;
		status = XSTATUS_OK;
	 }

	 return (status);
}

/*===========================================================================*/
PUBFUNC XULONG GMS_TIME_GetTimeZoneInfo(void)
{
	#ifndef _POSIX
		TIME_ZONE_INFORMATION time_zone_info;
	#endif
	
	XULONG time;

	#ifdef _POSIX
		tzset() ;
		if (_timezone <= 0) {
			_timezone = -(_timezone);         
		} 
		if(_daylight) {
			_timezone -= 3600;
			if (_timezone <= 0) {
				_timezone = -(_timezone);         
			} 
		}
		time = (unsigned long)_timezone;
	#else
		GetTimeZoneInformation(&time_zone_info);
		time  = time_zone_info.Bias * 60;
	#endif

	return (time);
}

/*===========================================================================*/
PUBFUNC XSTATUS GMS_TIME_SetAlarm(_in_  const XDURATION			time_offset,
								  _in_  GMS_TIME_ALARM_CALLBACK	*pCb_function,
								  _out_ XULONG					*pAlarm_tag)
{
	static XULONG	next_timer_handle = 1;
	XSTATUS			status = XSTATUS_OK;
	GMS_TIME_TIMER* timer;
	XULONG			temp;

	#ifdef _POSIX
		MSG *msg;
		msg = (MSG*)malloc(sizeof(MSG));
	#endif

	timer = GetNewTimer();
	if (timer == NULL)
		return (XSTATUS_ERROR);

	if (TimeMode == GMS_TIME_MODE_SYS_TIME)
	{
		GetRealCurrentTime(&timer->end_time);
		temp = timer->end_time.milli + time_offset;
		timer->end_time.time += temp/1000;
		timer->end_time.milli = temp%1000;

		timer->time_offset	= time_offset;
		timer->cb_func		= pCb_function;
		timer->timer_handle	= next_timer_handle++;

		#ifdef _POSIX
			msg->message = MW_SET_TIMER;
			msg->lParam = timer;
			X_NDS_OS_Send_MessageEx (GmsAlarmTaskHandle, msg, sizeof(MSG));
		#else
			PostThreadMessage(MainGmsAlarmThreadId, MW_SET_TIMER, 0, (ULONG)timer);
			WaitForSingleObject((HANDLE)TimerSemaphore, (DWORD)INFINITE);
		#endif
		*pAlarm_tag = timer->timer_handle;
	}
	else if (TimeMode == GMS_TIME_MODE_USER_TIME_FIX)
	{
		temp = CurrentTimeForFixMode.milli + time_offset;
		timer->end_time.time  = CurrentTimeForFixMode.time + temp/1000;
		timer->end_time.milli = temp%1000;
		timer->time_offset	= time_offset;
		timer->timer_handle	= next_timer_handle++;
		timer->cb_func		= pCb_function;

		*pAlarm_tag = timer->timer_handle;
	}
	else
	{
		status = XSTATUS_ERROR;
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS GMS_TIME_QueryAlarm(_in_  XULONG					alarm_tag,
									_out_ XDURATION					*remaining_time,
									_out_ GMS_TIME_ALARM_CALLBACK	**ppCb_function)
{
	XSTATUS			status = XSTATUS_OK;
	GMS_TIME_TIMER* timer;
	XTIME			current_time;

	timer = FineTimerByHandle(alarm_tag);
	if (timer == NULL)
		return (XSTATUS_ERROR);
	
	if (TimeMode == GMS_TIME_MODE_SYS_TIME)
	{
		GetRealCurrentTime(&current_time);
		*remaining_time = ((timer->end_time.time - current_time.time) * 1000) + 
						  (timer->end_time.milli - current_time.milli);
		*ppCb_function  = timer->cb_func;
	}
	else if (TimeMode == GMS_TIME_MODE_USER_TIME_FIX)
	{
		*remaining_time = ((timer->end_time.time - CurrentTimeForFixMode.time) * 1000) + 
						  (timer->end_time.milli - CurrentTimeForFixMode.milli);
		*ppCb_function  = timer->cb_func;
	}
	else
	{
		status = XSTATUS_ERROR;
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC void GMS_TIME_CancelAlarm(_in_ XULONG	alarm_tag)
{
	GMS_TIME_TIMER* timer;
	
	timer = FineTimerByHandle(alarm_tag);
	if (timer != NULL)
	{
		if (TimeMode == GMS_TIME_MODE_SYS_TIME)
		{
			#ifdef _POSIX
				alarm(0);
			#else
				KillTimer(NULL, timer->timer_id);
			#endif			
			timer->timer_id		= ILLEGAL_TIMER_ID;
			timer->timer_handle = ILLEGAL_TIMER_HANDLE;
		}
		else if (TimeMode == GMS_TIME_MODE_USER_TIME_FIX)
		{
			timer->timer_id		= ILLEGAL_TIMER_ID;
			timer->timer_handle = ILLEGAL_TIMER_HANDLE;
		}
	}
}

/*===========================================================================*/
PUBFUNC void GMS_TIME_CancelAllAlarms(void)
{
	int i;

	for (i=0; i<MAX_ALARMS; i++)
	{
		if (Timers[i].timer_id != ILLEGAL_TIMER_ID)
		{
			GMS_TIME_CancelAlarm(Timers[i].timer_id);
		}
	}
}

/*****************************************************************************/
/***********************	Test support functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS GMS_TIME_SetTimeMode(_in_ int time_mode)
{
	XSTATUS status = XSTATUS_OK;
	XTIME	current_time;
	XLONG	temp;

	if ( (time_mode != GMS_TIME_MODE_SYS_TIME) && 
		 (time_mode != GMS_TIME_MODE_USER_TIME_FIX) )
	{
		return (XSTATUS_GMS_TIME_MODE_NOT_SUPPORTED);
	}
	else
	{
		if (time_mode == GMS_TIME_MODE_SYS_TIME)
		{
			ChangeAllAlarmsToSysMode();

			status = GetRealCurrentTime(&current_time);
			temp = (current_time.milli - CurrentTimeForFixMode.milli);
			StartTime.milli = (1000 + temp) % 1000;
			StartTime.time  = current_time.time - (CurrentTimeForFixMode.time - REF_TIME_SEC - ((temp-999)/1000) );
		}
		else if (time_mode == GMS_TIME_MODE_USER_TIME_FIX)
		{
			status = GMS_TIME_GetCurrent(&CurrentTimeForFixMode);
			if (status != XSTATUS_OK)
			{
				printf("GMS_TIME_SetTimeMode: *** ERROR *** GMS_TIME_GetCurrent failed. status = %d\n", status);
				CurrentTimeForFixMode.time	= REF_TIME_SEC;
				CurrentTimeForFixMode.milli	= 0;
			}
			ChangeAllAlarmsToFixMode();
		}
		/* Set the new time mode */
		TimeMode = time_mode;
	}

	return(status);
}

/*===========================================================================*/
PUBFUNC void GMS_TIME_TimeJumpForward(_in_ int sec, _in_ int milli)
{
	XULONG temp;
	#ifdef _POSIX
		MSG *msg;
	#endif

	temp = milli + CurrentTimeForFixMode.milli;
	CurrentTimeForFixMode.time += sec + (temp/1000);
	CurrentTimeForFixMode.milli = (temp%1000);

	#ifdef _POSIX
		msg = (MSG *)malloc(sizeof(MSG));
		msg->message = MW_MANUAL_TRIGGER;
		X_NDS_OS_Send_MessageEx (GmsAlarmTaskHandle, msg, sizeof(MSG));
	#else
		PostThreadMessage(MainGmsAlarmThreadId, MW_MANUAL_TRIGGER, 0, 0);
	#endif	
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief This function is use to implemt the alarem mechanism. 
			This is the main function of this task.
    @param[in] pData not used
    @return none
*/
PRVFUNC void GMS_TIME_AlarmMain(_in_ void *pData)
/*---------------------------------------------------------------------------*/
{
	printf("*** Run GMS_ALARM task ***\n");

	#ifdef _POSIX
	   	MainGmsAlarmThreadId = X_NDS_OS_Get_Task_Handle();
	#else
		MainGmsAlarmThreadId = GetCurrentThreadId();
	#endif
	
	/* Wait till the task is ready */
	while (GmsAlarmTaskHandle == ILLEGAL_TASK_HANDLE)
    	{
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()/2);		/* sleep for half second */
	}

       /* This is the task's main message loop */
       while ( XTRUE )
	{
		GMS_TIME_HandleMsg();
	}
}

/*---------------------------------------------------------------------------*/
/** @brief Handle a message.
    @return XSTATUS_OK for success, or XSTATUS_ERROR otherwise.
*/
PRVFUNC void GMS_TIME_HandleMsg(void)
/*---------------------------------------------------------------------------*/
{
	#ifdef _POSIX
		struct itimerval timer_val;
	#endif
	GMS_TIME_TIMER* timer;
	MSG msg;

	#ifdef _POSIX
		X_NDS_OS_Get_MessageEx (GmsAlarmTaskHandle, (void *)&msg, sizeof(MSG));
	#else
		GetMessage(&msg, NULL, 0, 0 );
	#endif
	switch(msg.message) 
	{
	#ifndef _POSIX 
        case WM_QUIT:
			printf("*** WM_QUIT ***\n");
            break;

        case WM_TIMER:
			printf("*** WM_TIMER (%d, 0x%x)***\n", msg.wParam, msg.lParam);
                        /*if (msg.lParam != NULL)
			{
				callback = msg.lParam;
//				callback(0,0,msg.wParam,0);
			}
			KillTimer(NULL, msg.wParam);
			*/
			TranslateMessage(&msg);
			DispatchMessage(&msg);
			break;
	#endif
	
        case MW_SET_TIMER:
			timer = msg.lParam;
			#ifdef _POSIX
				timer->timer_id = 10;
				timer_val.it_value.tv_sec = timer->time_offset/1000; 
				timer_val.it_value.tv_usec = (timer->time_offset * 1000) % 1000000; 
				timer_val.it_interval.tv_sec = 0; 
				timer_val.it_interval.tv_usec = 0; 
  				signal( SIGALRM, (void (*)(int))TimerCallBackPsx); 
  				setitimer( ITIMER_REAL, &timer_val, (struct itimerval *)0 );
				X_NDS_OS_ReleaseSemaphore (TimerSemaphore);
			#else
                                printf("*** PRINCE : MW_SET_TIMER (%d, 0x%x)***\n", msg.wParam, msg.lParam);
				timer->timer_id	= SetTimer(NULL, 0, timer->time_offset, TimerCallBack);
				ReleaseSemaphore ( (HANDLE)TimerSemaphore, 1, NULL);
			#endif			
			break;

	case MW_MANUAL_TRIGGER:
			ManualTriggerTimers();
			break;
        default:
            break;
    }
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS GetRealCurrentTime(XTIME *pTime)
{
	XSTATUS	 status;

	#ifdef _POSIX
		struct timeval tv;
		gettimeofday(&tv, NULL); 
		pTime->time = tv.tv_sec;
		pTime->milli = (tv.tv_usec /1000) + ( ((tv.tv_usec%1000) > 500)?1:0) ;
		if(pTime->milli == 1000) {
			pTime->time++;
			pTime->milli =0;
		}
		status = XSTATUS_OK;										
	#else
		SYSTEMTIME	st;
		GetSystemTime(&st);			/* gets current system time */
		status = GregorianToXtime(&st, pTime);
	#endif
	
	return (status);
}


#ifndef _POSIX
	/*---------------------------------------------------------------------------*/
	PRVFUNC XSTATUS GregorianToXtime(_in_  SYSTEMTIME	*pGregorian,
											 _out_ XTIME		*pDate_time)
	{
		XSTATUS status;
		XUSHORT mjd;

		status = Ymd2Mjd(pGregorian->wYear, pGregorian->wMonth, pGregorian->wDay, &mjd);
		if (status == XSTATUS_OK)                 
			status = Mjd2Ansi(mjd, &pDate_time->time);
		
		if (status != XSTATUS_OK) 
                {
			return (XSTATUS_ERROR);
	        }

		pDate_time->time += pGregorian->wHour * (60 * 60) +
		pGregorian->wMinute * 60 +
		pGregorian->wSecond;

		pDate_time->milli = pGregorian->wMilliseconds;

		return (XSTATUS_OK);
	}

	/*---------------------------------------------------------------------------*/
	PRVFUNC XSTATUS Ymd2Mjd(_in_  XUSHORT year,
				_in_  XUSHORT month,
				_in_  XUSHORT day,
				_out_ XUSHORT *pMjd)
	{
		XLONG jul;

		if ( (year < 1970) || (year > 2038) ) 	
                     {
			return (XSTATUS_ERROR);
		}

		if (month > 2) 
                    {
			month++;
		} 
                else 
                       {
			--year;
			month += 13;
		}

		jul = (XLONG)(((XLONG)(365.25 * year)) + ((XLONG)(30.6001 * month)) + day - 679018.5);
		*pMjd = (XUSHORT)jul;
		return (XSTATUS_OK);
	}

/*---------------------------------------------------------------------------*/
	PRVFUNC XSTATUS Mjd2Ansi(_in_  XUSHORT mjd,
				                    _out_ XULONG *pAnsi)
	{
		if ( (mjd < MIN_JULIAN) || (mjd > MAX_JULIAN) ) 
                    {
			return (XSTATUS_ERROR);
		}
		*pAnsi = (mjd - MIN_JULIAN) * 24 * 60 * 60UL;
		return (XSTATUS_OK);
    	}
	
#endif
/*---------------------------------------------------------------------------*/
PRVFUNC	void InitTimers(void)
{
	int i;

	for (i=0; i<MAX_ALARMS; i++) 
        {
		Timers[i].timer_id = ILLEGAL_TIMER_ID;
		Timers[i].timer_handle = ILLEGAL_TIMER_HANDLE;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC GMS_TIME_TIMER* GetNewTimer(void)
{
	int				i = 0;
	GMS_TIME_TIMER	*pTimer;

	while ( (i < MAX_ALARMS) && (Timers[i].timer_handle != ILLEGAL_TIMER_HANDLE) ) 
        {
		i++;
	}
	
	pTimer = (i < MAX_ALARMS) ? &Timers[i] : NULL;
	return (pTimer);
}

/*---------------------------------------------------------------------------*/
PRVFUNC GMS_TIME_TIMER* FineTimerById(_in_ XULONG timer_id)
{
	int				i=0;
	GMS_TIME_TIMER	*pTimer=NULL;

	if (timer_id != ILLEGAL_TIMER_ID) 
	{
		while ( (i < MAX_ALARMS) && 
			    ((Timers[i].timer_handle == ILLEGAL_TIMER_HANDLE) || (Timers[i].timer_id != timer_id)) )
		{
			i++;
		}
		pTimer = (i < MAX_ALARMS) ? &Timers[i] : NULL;
	}

	return (pTimer);
}

/*---------------------------------------------------------------------------*/
PRVFUNC GMS_TIME_TIMER* FineTimerByHandle(_in_ XULONG timer_handle)
{
	int				i=0;
	GMS_TIME_TIMER	*pTimer=NULL;

	if (timer_handle != ILLEGAL_TIMER_HANDLE)
	{
		while ( (i < MAX_ALARMS) && (Timers[i].timer_handle != timer_handle) )
		{
			i++;
		}
		pTimer = (i < MAX_ALARMS) ? &Timers[i] : NULL;
	}

	return (pTimer);
}


/*===========================================================================*/

#ifdef _POSIX

	PRVFUNC void CALLBACK TimerCallBackPsx (int signo) {
		printf("\nSUN: Entering TimerCallBackPsx\n");
		GMS_TIME_TIMER *timer;
		timer = FineTimerById(10);
		if(timer != NULL) {
			printf("SUN: Timer CallBack\n");
			timer->cb_func(timer->timer_handle);
			timer->timer_id = ILLEGAL_TIMER_ID;
			timer->timer_handle = ILLEGAL_TIMER_HANDLE;
		}
		printf("\nExiting TimerCallBackPsx\n");
	}


#else

	PRVFUNC void CALLBACK TimerCallBack(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime)
	{
		GMS_TIME_TIMER* timer;

		timer = FineTimerById(idEvent);
		printf(" SUN : TimerCallBack umsg %d  idEvnt %d dwTime %d \n",uMsg,idEvent,dwTime);
		if (timer != NULL)
		{	

		printf(" SUN: TimerCallBack \n");
			timer->cb_func(timer->timer_handle);
			//timer->timer_id = ILLEGAL_TIMER_ID;
			//timer->timer_handle = ILLEGAL_TIMER_HANDLE;
		}
	}
#endif
/*---------------------------------------------------------------------------*/
/** @brief  
    @return none
*/
PRVFUNC void ChangeAllAlarmsToFixMode(void)
/*---------------------------------------------------------------------------*/
{
	int		remaining_time;
	XTIME	current_time;
	int		i;
	
	GetRealCurrentTime(&current_time);
	#ifdef _POSIX
		alarm(0);
	#endif	
	for (i=0; i<MAX_ALARMS; i++)
	{
		if (Timers[i].timer_handle != ILLEGAL_TIMER_HANDLE)
		{
			/* Cancel the windows alarm */

			#ifndef _POSIX
				KillTimer(NULL, Timers[i].timer_id); 
			#endif						
			/* Recalc alarm end_time */
			remaining_time = ((Timers[i].end_time.time - current_time.time) * 1000) + 
							 (Timers[i].end_time.milli - current_time.milli);
			remaining_time += CurrentTimeForFixMode.milli;
			remaining_time = (remaining_time > 0) ? remaining_time : 0;

			Timers[i].end_time.milli = remaining_time % 1000;
			Timers[i].end_time.time  = CurrentTimeForFixMode.time + (remaining_time/1000);
		}
	}
}

/*---------------------------------------------------------------------------*/
/** @brief  
    @return none
*/
PRVFUNC void ChangeAllAlarmsToSysMode(void)
/*---------------------------------------------------------------------------*/
{
	int		remaining_time;
	XTIME	current_time;
	int		i;

	#ifdef _POSIX
		MSG *msg;
	#endif
	
	for (i=0; i<MAX_ALARMS; i++)
	{	
		
		if (Timers[i].timer_handle != ILLEGAL_TIMER_HANDLE)
		{
			#ifdef _POSIX
				msg = (MSG *)malloc(sizeof(MSG));	
			#endif			
			/* Recalc alarm end_time */
			GetRealCurrentTime(&current_time);
			remaining_time = ((Timers[i].end_time.time - CurrentTimeForFixMode.time) * 1000) + 
							 (Timers[i].end_time.milli - CurrentTimeForFixMode.milli);
			remaining_time += current_time.milli;
			remaining_time = (remaining_time > 0) ? remaining_time : 0;
			Timers[i].time_offset = remaining_time;
			Timers[i].end_time.milli = remaining_time % 1000;
			Timers[i].end_time.time  = current_time.time + (remaining_time/1000);

			#ifdef _POSIX
				msg->message = MW_SET_TIMER;
				msg->lParam = &(Timers[i]);
				X_NDS_OS_Send_MessageEx (GmsAlarmTaskHandle, msg, sizeof(MSG));
			#else
				/* Reset the windows alarm */
				PostThreadMessage(MainGmsAlarmThreadId, MW_SET_TIMER, 0, (ULONG)(&Timers[i]));
				WaitForSingleObject((HANDLE)TimerSemaphore, (DWORD)INFINITE);
			#endif			
		}
	}
}

/*---------------------------------------------------------------------------*/
/** @brief  
    @return none
	@note Work only in GMS_TIME_MODE_USER_TIME_FIX mode
*/
PRVFUNC void ManualTriggerTimers(void)
/*---------------------------------------------------------------------------*/
{
	int i;

	if (TimeMode == GMS_TIME_MODE_USER_TIME_FIX)
	{
		for (i=0; i<MAX_ALARMS; i++)
		{
			if ( (Timers[i].timer_handle != ILLEGAL_TIMER_HANDLE) &&
				 ( (Timers[i].end_time.time < CurrentTimeForFixMode.time) ||
				   ( (Timers[i].end_time.time == CurrentTimeForFixMode.time) && 
				     (Timers[i].end_time.milli < CurrentTimeForFixMode.milli) ) ) )
			{
				Timers[i].cb_func(Timers[i].timer_handle);
				Timers[i].timer_id		= ILLEGAL_TIMER_ID;
				Timers[i].timer_handle  = ILLEGAL_TIMER_HANDLE;
			}
		}
	}
}

