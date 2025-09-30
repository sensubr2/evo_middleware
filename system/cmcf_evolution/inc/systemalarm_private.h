/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : CMCF
* Task/Module Name : Common Middleware Components Framework.
* File Name        : systemalarm_private.h
* Author           : Sairam G
* Originated       :
*
* Description      : Internal defines related to alarm .
*
******************************************************************************/

#ifndef __SYSTEMALARM_PRIVATE_
#define __SYSTEMALARM_PRIVATE_

/*!< \brief Name of the SYSTEMALARM component */
#define SYSTEMALARM_NAME "SYSTEMALARM"

#define CMCF_NUM_OF_TIMERS (255)
#define CMCF_NUM_OF_TICKS_PER_20ms (2)
#define CMCF_TIMER_UNITS_MS  (20)   /* Intervals specified in 20ms units */

/*!< \brief number of ticks per second */
#define TICKS_PER_SECOND        (100)

/*!< \brief Invalid timer id */
#define CMCF_TIMER_ID_INVALID (0xFFFFFFFF)

/* general purpose return values */
#define ALARM_OK            (0)
#define ALARM_NOT_OK        (1)
#define ALARM_TIMER_NOT_SET (2)

#define SIGNED_LONG_MAX      2147483647L   /* maximum (signed) long value */

/* 
 * The higher two bytes are used to set unique to timer index
 * So, the max value is used for invalid Index
*/
#define INVALID_UNIQUE_NUMBER (0xFFFF) /* Invalid Unique Number  */
#define FIRST_UNIQUE_NUMBER   (0x0001) /* Unique number starts from here */
#define UNIQUE_NUMBER_BITS_POSITION (16) /* Number of bits to shift to place uer in unique handle */
#define TIMER_INDEX_OFFSET    (0xFFFF)  /* Offest to retrieve timer index in timer list from ULONG */

#define GET_TIMER_INDEX_FROM_HANDLE(timer_handle) ((ULONG)timer_handle & TIMER_INDEX_OFFSET)

typedef uint32_t ALARM_STATUS;

typedef void* ALARM_TAG;

/*! \brief Callback to be used for registerting a timer using APISetTimerCallback */
typedef void (*CMCF_TIMER_CALLBACK)(uint32_t timer_id, ALARM_TAG user_data);

void *AlarmThread(void *pdata);

ALARM_STATUS SetTimerCallbackWithUserData(uint32_t delay,
                                    ALARM_TAG user_data,
                                    CMCF_TIMER_CALLBACK timer_callback,
                                    uint32_t *timer_id);

ALARM_STATUS CancelAlarmWithUserData(uint32_t handle);

extern void CoreDebugLog ( ULONG  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);

#endif    /* __SYSTEMALARM_PRIVATE_ */

