/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Services Module					  *
*  File Name           :  setimer.h											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface for Statistic Engine's Timer utility	  *
*						  module											  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _SE_TIMER_H_
#define _SE_TIMER_H_

typedef void (*SE_ALARM_CALLBACK_FN)(void *);

SESTATUS 
	SEHPTimer_SetAlarm(SEULONG millis, SE_ALARM_CALLBACK_FN AlarmCallback, SEULONG *handle);

SESTATUS 
	SEHPTimer_ClearAlarm(SEULONG handle);

SESTATUS 
	SEHPTimer_HandleTimerEvent(SEULONG event, void *payload);

typedef struct _TIMER_PAYLOAD
{
    SEULONG timer_id;
    SE_TAG   user_data;
}TIMER_PAYLOAD;


#endif
