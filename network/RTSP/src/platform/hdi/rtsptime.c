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











