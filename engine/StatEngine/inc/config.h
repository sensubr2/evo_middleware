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
*  Task/Module Name    :  Statistic Engine configuration Module               *
*  File Name           :  config.h											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to configure Statistic Engine			  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _CONFIG_H_
#define _CONFIG_H_

#define MILLI_SECS_PER_TIMER_TICKS (20)

#define MILLI_SECS_PER_MINUTE 60*1000

#ifndef SE_TASK_WAKE_UP_TIME
#define SE_TASK_WAKE_UP_TIME (1)
#endif

/* Alarm duration set to 1 mins, this value should come from config file */
#define SE_MAIN_TIMER_LEAST_DELAY ((SE_TASK_WAKE_UP_TIME*MILLI_SECS_PER_MINUTE)/MILLI_SECS_PER_TIMER_TICKS)

/* Default Idle time in minutes */
#define SE_STANDBY_TIMER_DELAY (10)

#define SEDBM_MJD_01JAN1970 (40587)

#define SEDBM_MINS_PER_DAY  (24 * 60)

#define SEDBM_SECOND_PER_DAY  (24 * 60 * 60)

#define SEDBM_ONE_MINUTE	(60)

#define SE_DAYS_A_WEEK (7)

#define SE_SEC_A_WEEK (7*24*60*60)

#define DEFAULT_CH_CHANGE_DATA_OVERRIDE_DURATION_NONE (0x80) /* Sign bit of a byte */

#endif
