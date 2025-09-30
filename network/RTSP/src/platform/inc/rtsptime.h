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
*  File Name           : rtsptime.h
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

#ifndef RTSP_TIME_H
#define RTSP_TIME_H
typedef struct _rtsp_tm
{
int    tm_sec;
int    tm_min;
int    tm_hour;
int    tm_mday;
int    tm_mon;
int    tm_year;
int    tm_wday;
int    tm_yday;
int    tm_isdst;
}RTSP_TM;

uint32_t RtspTimerCreate(uint32_t delay ) ;
void RTSPTimerCallBack(uint32_t timer_id);
void RtspStartMainTimer(void) ;

void RtspTimerDelete( uint32_t timer_id );
void RtspGetCurrentTimeDate(RTSP_TM * td);
#endif  /* RTSP_TIME_H*/



















