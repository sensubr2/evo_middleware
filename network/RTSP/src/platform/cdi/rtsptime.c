/*****************************************************************************
*  Copyright (c) 1996-2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  METRO
*  Task/Module Name    : RTSP CLIENT
*  File Name           : rtsptime.c
*  Author              :  Mohammed Nazeel
*  Originated          :
*
*  Description         : Timer module for rtsp.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*
******************************************************************************/

#include <time.h>
#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "ucos.h"
#include "rtsptype.h"
#include "rtspdef.h"
#include "rtspintf.h"
#include "rtsptime.h"
#include "rtspmain.h"
#include "rtc.h"

/*******************************************************************************
 *
 *  Important Note : This wrapper is implemented for metro. This see ucos as OS though
 *  underlying layer is linux. Hence UCOS api's used in this wrapper. This will be modified
 *
 *
 *
 *
 *
 ******************************************************************************/

#ifdef NDS_HARMONIZER

#include <signal.h>
#include <unistd.h>

extern uint32_t RTSP_MESSAGE_QUEUE_TAG;
typedef struct _rtsp_timer
{
uint32_t timer_val;
uint32_t timeout;
}RTSP_TIMER;

RTSP_TIMER rtsp_timers[10];

uint32_t RtspTimerCreate(uint32_t delay )
{
	uint16_t i=0;
	for(i=0;i<10;i++)
		{
			if(!rtsp_timers[i].timer_val)
				{
					rtsp_timers[i].timer_val=(i+1);
					rtsp_timers[i].timeout=(delay/1000);
					break;
				}
		}
	if(i==10)
		{
			return -1;
		}
		return (rtsp_timers[i].timer_val);

}

void RtspTimerDelete( uint32_t timer_id )
{
	if(timer_id)
		{
			rtsp_timers[(timer_id-1)].timer_val=0;
			rtsp_timers[(timer_id-1)].timeout=0;
		}


}

void RtspGetCurrentTimeDate(struct tm * td)
{

	uint16_t status;
	//status=RTCGetAnsiTimeDate(td);

}


void RTSPTimerCallBack(uint32_t timer_id)
{
	/* For MHCore do nothing*/
	/* for other platforms make sure you call
	RTSPMesaageQueuePost with the RTSP_TIMER_EVENT*/
}

void RtspMainTimerCB(int value)
{
	uint16_t i=0;


	for(i=0;i<10;i++)
		{
			if(rtsp_timers[i].timer_val)
				{
					rtsp_timers[i].timeout--;
					if(!rtsp_timers[i].timeout)
						{
							RTSP_PAYLOAD payload;
							payload.event=EV_RTSP_TIMER;
							payload.pld.timer_exp.timer_id=rtsp_timers[i].timer_val;
							RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG,(const char *)&payload, sizeof(RTSP_PAYLOAD), 0);
							RtspTimerDelete( rtsp_timers[i].timer_val );
						}
				}
		}
	signal(SIGALRM , RtspMainTimerCB);
	alarm(1);

}

void RtspStartMainTimer()
{
uint16_t i=0;
for(i=0;i<10;i++)
		{

		rtsp_timers[i].timer_val=0;
		rtsp_timers[i].timeout=0;


		}

signal(SIGALRM , RtspMainTimerCB);
alarm(1);

}

#else

extern OS_EVENT * RTSP_EV_QUEUE ;
uint32_t RtspTimerCreate(uint32_t delay )
{

	uint16_t status;
	uint32_t timer_id;
	delay=(delay )/20;
	status=TimerSetTimerEx((ULONG*)&timer_id,  delay,RTSP_EV_QUEUE, 200, 200,	EV_RTSP_TIMER);
	return timer_id;

}

void RtspTimerDelete( uint32_t timer_id )
{

	uint16_t status;
	status=TimerClearTimerEx(200,  timer_id);

}

void RtspGetCurrentTimeDate(RTSP_TM * td)
{

	uint16_t status;
	status=RTCGetAnsiTimeDate((struct tm *)td);

}


void RTSPTimerCallBack(uint32_t timer_id)
{
	/* For MHCore do nothing*/
	/* for other platforms make sure you call
	RTSPMesaageQueuePost with the RTSP_TIMER_EVENT*/
}

void RtspStartMainTimer()
{
}


#endif








