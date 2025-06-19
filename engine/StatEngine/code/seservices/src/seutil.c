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
*  File Name           :  seutil.c											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of Statistic Engine's DB module	  *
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
#include <string.h>

#include "config.h"
#include "setypes.h"
#include "seutil.h"

void
    SEUTIL_GetTimeDifferenceInSeconds(SE_TIME_STAMP *time_stamp_1, SE_TIME_STAMP *time_stamp_2, SEULONG *diff)
    {
        SEULONG secs_1 = 0;
        SEULONG secs_2 = 0;
        
        SEUTIL_ConvertTimeStampToSeconds(time_stamp_1, &secs_1);
        SEUTIL_ConvertTimeStampToSeconds(time_stamp_2, &secs_2);
        *diff = (secs_1 - secs_2);
    }

void
    SEUTIL_GetTimeDifferenceInMinutes(SE_TIME_STAMP *time_stamp_1, SE_TIME_STAMP *time_stamp_2, SEULONG *diff)
    {
        SEULONG mins_1 = 0;
        SEULONG mins_2 = 0;
        
        SEUTIL_ConvertTimeStampToMinutes(time_stamp_1, &mins_1);
        SEUTIL_ConvertTimeStampToMinutes(time_stamp_2, &mins_2);
        *diff = (mins_1 - mins_2);
    }

void
    SEUTIL_ConvertTimeStampToSeconds(SE_TIME_STAMP *time_stamp_1, SEULONG *secs_1)
    {
        *secs_1  = (time_stamp_1->secs + (time_stamp_1->day - SEDBM_MJD_01JAN1970) * SEDBM_SECOND_PER_DAY);
    }

void
    SEUTIL_ConvertTimeStampToMinutes(SE_TIME_STAMP *time_stamp_1, SEULONG *mins_1)
    {
        *mins_1 = (time_stamp_1->mins + (time_stamp_1->day - SEDBM_MJD_01JAN1970) * SEDBM_MINS_PER_DAY);
    }

void 
    SEUTIL_ConvertSecondsToTimeStamp(SEULONG time_in_sec, SE_TIME_STAMP *p_ndsTime)
    {
      p_ndsTime->day  = (SEUSHORT)(time_in_sec / SEDBM_SECOND_PER_DAY) + SEDBM_MJD_01JAN1970;
      p_ndsTime->secs = time_in_sec % SEDBM_SECOND_PER_DAY;
    }


