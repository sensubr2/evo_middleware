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
*  Task/Module Name    :  Statistic Engine Host Port (HP) Module              *
*  File Name           :  setimer.c                                           *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of HP timer util module              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#include <stdio.h>

#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "apirtc.h"

#include "setypes.h"
#include "seevent.h"
#include "hp.h"
#include "setask.h"
#include "selog.h"
#include "setimer.h"

#include "config.h"

#define MAX_SE_TIMER    (5)

#define BASEMENT    (-1)

#define STATENGINE_TIMER  (NULL)

typedef SESTATUS (*Add)(void *list, SEULONG millis, void *AlarmCallback);
typedef SESTATUS (*Remove)(void*list, SEULONG handle);

typedef struct 
    _TIMER_MGR_
    {
        Add     pfAddTimer;
        Remove  pfRemoveTimer;
    }TIMER_MGR;

typedef struct 
    _TIMER_OBJ_
    {
        SEULONG              millis;
        SEULONG              elapsed;
        SEULONG              timer_handle;
        SE_ALARM_CALLBACK_FN AlarmClbk;
    }TIMER_OBJ;

typedef struct 
    _TIMER_OBJ_LIST_
    {
        TIMER_OBJ   timer_object[MAX_SE_TIMER];
        SESHORT     timer_count;
        TIMER_MGR   mgr;
    }TIMER_OBJ_LIST;

_PRIVATE_ TIMER_OBJ_LIST f_timer_list;

_PRIVATE_ TAG f_alarm_handle = 0;

_PRIVATE_ void 
    AlarmClBkFnc(SEULONG timer_id, SE_TAG user_data);

_PRIVATE_ SESTATUS
    RegisterListener(TIMER_OBJ_LIST *list, SEULONG millis, SE_ALARM_CALLBACK_FN AlarmCallback);

_PRIVATE_ SESTATUS
    DeRegisterListener(TIMER_OBJ_LIST *list, SEULONG handle);

_PUBLIC_ SESTATUS 
    SEHPTimer_Init(void)
    {
        SE_INFO_DBG(("\nSE:: SEHPTimer_Init "));

        f_timer_list.timer_count = -1;

        f_timer_list.mgr.pfAddTimer     = (Add)RegisterListener;
        f_timer_list.mgr.pfRemoveTimer  = (Remove)DeRegisterListener;

        return SESTATUS_OK;
    }

_PUBLIC_ SESTATUS 
    SEHPTimer_SetAlarm(SEULONG millis, SE_ALARM_CALLBACK_FN AlarmCallback, SEULONG *handle)
    {
        SESTATUS se_status = SESTATUS_OK;

        SE_INFO_DBG(("\nSE:: calling SEHPTimer_SetAlarm f_timer_list.timer_count %d", f_timer_list.timer_count));
        if (f_timer_list.timer_count == BASEMENT)
        {
            SE_INFO_DBG(("\nSE:: calling SEHPTimer_SetAlarm "));
            se_status = APISetTimerCallback(SE_MAIN_TIMER_LEAST_DELAY, STATENGINE_TIMER, AlarmClBkFnc, &f_alarm_handle);
        }

        if(millis < SE_MAIN_TIMER_LEAST_DELAY)
        {
            se_status = SESTATUS_TOO_SMALL_TIMER_DELAY;
        }

        if(se_status == SESTATUS_OK)
        {
            se_status = f_timer_list.mgr.pfAddTimer((void*)&f_timer_list, millis, (void*)AlarmCallback);

            if((se_status == SESTATUS_OK) && (handle != NULL))
            {
                *handle = (SEULONG)AlarmCallback;
            }
        }

        return se_status;
    }

_PUBLIC_ SESTATUS 
    SEHPTimer_ClearAlarm(SEULONG handle)
    {
        SESTATUS se_status = f_timer_list.mgr.pfRemoveTimer((void*)&f_timer_list, handle);
        SE_INFO_DBG(("\nSE::  setimer.c SEHPTimer_ClearAlarm called f_timer_list.timer_count %d", f_timer_list.timer_count));
        if(se_status == SESTATUS_OK)
        {
            if(f_timer_list.timer_count == (BASEMENT))
            {
                APIClearTimerCallback(f_alarm_handle);
            }
        }

        return se_status;
    }

SESTATUS 
    SEHPTimer_HandleTimerEvent(SEULONG event, void *payload)
    {
        SESHORT     t_index     = 0;

        for (t_index = 0; t_index < (f_timer_list.timer_count+1); t_index++)
        {
            if (f_timer_list.timer_object[t_index].elapsed <= SE_MAIN_TIMER_LEAST_DELAY)
            {
                f_timer_list.timer_object[t_index].elapsed = f_timer_list.timer_object[t_index].millis;
                SE_INFO_DBG(("\nSE:: SEHPTimer_HandleTimerEvent -> AlarmClbk for index %d", t_index));
                f_timer_list.timer_object[t_index].AlarmClbk(payload);
                SE_INFO_DBG(("SE:: SEHPTimer_HandleTimerEvent -> AlarmClbk completed"));
            }
            else
            {
                f_timer_list.timer_object[t_index].elapsed -= SE_MAIN_TIMER_LEAST_DELAY;
            }
        }

        APIClearTimerCallback(f_alarm_handle);
        APISetTimerCallback(SE_MAIN_TIMER_LEAST_DELAY,
                            STATENGINE_TIMER,
                            AlarmClBkFnc,
                            &f_alarm_handle);

        return SESTATUS_OK;
    }

_PRIVATE_ void 
    AlarmClBkFnc(SEULONG timer_id, SE_TAG user_data)
    {
        TIMER_PAYLOAD    payload ;

        payload.timer_id = timer_id;
        SEAPI_SendSelfEvent(SE_EV_TIMER, &payload, sizeof(payload));
    }

_PRIVATE_ SESTATUS
    RegisterListener(TIMER_OBJ_LIST *list, SEULONG millis, SE_ALARM_CALLBACK_FN AlarmCallback)
    {
        SESTATUS se_status = SESTATUS_TABLE_FULL;

        SE_INFO_DBG(("\nSE::  RegisterListener B'4 list->timer_count %u", list->timer_count));
        if(list->timer_count < (MAX_SE_TIMER - 1))
        {
            list->timer_object[++(list->timer_count)].millis  = millis;
            list->timer_object[(list->timer_count)].elapsed = millis;
            list->timer_object[list->timer_count].AlarmClbk = AlarmCallback;
            list->timer_object[list->timer_count].timer_handle = (SEULONG)AlarmCallback;

            se_status = SESTATUS_OK;
        }
        SE_INFO_DBG(("\nSE::  RegisterListener After list->timer_count %u", list->timer_count));

        return se_status;
    }

_PRIVATE_ SESTATUS
    DeRegisterListener(TIMER_OBJ_LIST *list, SEULONG handle)
    {
        SESTATUS    se_status   = SESTATUS_TABLE_EMPTY;
        SESHORT     t_index     = 0;
        SE_BOOLEAN  replace     = SE_FALSE;

        SE_INFO_DBG(("\nSE::  DeRegisterListener B'4 list->timer_count %u", list->timer_count));
        if (list->timer_count > BASEMENT)
        {
            for (t_index = 0; t_index <= list->timer_count; t_index++)
            {
                if(list->timer_object[t_index].timer_handle == handle)
                {
                    replace = SE_TRUE;
                    break;
                }
            }

            if (replace == SE_TRUE)
            {
                for(; t_index < (MAX_SE_TIMER - 1); t_index++)
                {
                    if((replace == SE_TRUE) && (t_index < (MAX_SE_TIMER - 1)))
                    {
                        list->timer_object[t_index].millis          = list->timer_object[t_index+1].millis;
                        list->timer_object[t_index].AlarmClbk       = list->timer_object[t_index+1].AlarmClbk;
                        list->timer_object[t_index].timer_handle    = list->timer_object[t_index+1].timer_handle;
                        list->timer_object[t_index].elapsed         = list->timer_object[t_index+1].elapsed;
                    }
                }
                list->timer_count--;
                se_status = SESTATUS_OK;
            }
            else
            {
                se_status   = SESTATUS_ERROR;
            }

        }
        SE_INFO_DBG(("\nSE:: DeRegisterListener After list->timer_count %u", list->timer_count));

        return se_status;
    }

