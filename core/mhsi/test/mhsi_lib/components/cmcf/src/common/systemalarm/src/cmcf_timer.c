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
* Project Name     : SYSTEM TIME
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_timer.c
* Author           : Sairam G
* Originated       :
*
* Description      : Interface related to STB time.
*
******************************************************************************/
/* ANSI includes */
#include <stdint.h>
#include <stdbool.h>
#include <ucos.h>

/* Intermodule includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemalarm_private.h"
#include "diag_log.h"

#define NUM_OF_MILLI_SECONDS_PER_TICK (10)
#define DUMMY_SOURCE_ID               (100) /* Dummy is given */
#define DUMMY_DESTINATION_ID          (100)

/* declaration for general timers */
typedef struct
{
    enum timer {NOT_SET = 0, TIMER_USER_DATA = 4} timer_set;
    uint32_t delay;
    uint32_t handle; /* Alarm handle */
    union
    {
        struct
        {
            CMCF_TIMER_CALLBACK timer_callback;
            ALARM_TAG user_data;
        } timer_user_data;
   } timer_types;
} TIMER;

#define IS_STATUS_OK(status) (((uint32_t)(status)) == ALARM_OK)

/* Alarm handle macros */

/* max number of timers that RTC support */
#define RTC_NUM_OF_TIMERS CMCF_NUM_OF_TIMERS

#define SET_HANDLE_INVALID(handle) (handle = CMCF_TIMER_ID_INVALID)
#define IS_HANDLE_INVALID(handle)  (handle == CMCF_TIMER_ID_INVALID)

#define END_OF_LIST 0xFFFFU

/* List of alarms that are active in the system */
typedef struct _RTC_ALARM_INFO_
{
    TIMER  alarm_list[RTC_NUM_OF_TIMERS]; /* The data - list of alarms */
    uint16_t alarm_list_sort_next[RTC_NUM_OF_TIMERS]; /* The alarms sort. alarm_list_sort_next[i] is the index of the following element to the i'th element in the alarm list */
    uint16_t alarm_list_sort_prev[RTC_NUM_OF_TIMERS]; /* The alarms sort. alarm_list_sort_prev[i] is the index of the previous element to the i'th element in the alarm list */
    uint16_t alarm_list_sort_head; /* head of the sorted alarm list */
    uint16_t next_free_timer_index; /* stores next free timer index in the alarm_list */
}RTC_ALARM_INFO;

/*!< \brief Component id for debug logs */
extern uint8_t                      g_alarm_logging_id;

/* global valiables */
static RTC_ALARM_INFO   f_alarm_list; /* the alarm list for all timers set to RTC */

/* Internal Functions prototype */
/* Initializing all timer info to default */
static void RTC_AlarmInit(void);
/* Set alarm */
static ALARM_STATUS RTC_SetAlarm(const TIMER *info,uint32_t *handle);
/* Cancels alarm */
static ALARM_STATUS RTC_CancelAlarm(uint32_t handle);
/* find the next free slot in the alarms array */
static ALARM_STATUS RTC_GetFreeTimerId(uint32_t *free_timer_id);
/* remove the alarm with the given index from the alarm sort */
static void RTC_RemoveAlarmFromList(uint16_t timer_index);
/* Add an alarm to the sorted list, calculate timeout for relative alarm */
static void RTC_PerformInsertionSort(uint16_t timer_index);

static ALARM_STATUS RTC_GetTimeDifference(uint32_t systemtime1,
                             uint32_t systemtime2,
                             int32_t *difference);

static void UpdateTimers (void);

 /*******************************************************************************
 *
 *  Function Name : RTC_AlarmInit
 *  Description   : Initiazing the Alarm List to Default.
 *
 *  Parameters    : None
 *  Returns       : None
 *
 ******************************************************************************/
static void RTC_AlarmInit(void)
{
    uint16_t list_index = 0U;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    /* initialize the alarm list */
    f_alarm_list.alarm_list_sort_head = END_OF_LIST;
    f_alarm_list.next_free_timer_index = 0; /* This is the first free timer index for timers created more than 255 */

    for (list_index = 0U ; list_index < RTC_NUM_OF_TIMERS ; list_index++)
    {
        f_alarm_list.alarm_list_sort_prev[list_index] = END_OF_LIST; /* A random initialization, which is unused */
            /* Init Next array to maintain next free timer index */
        f_alarm_list.alarm_list_sort_next[list_index] = list_index + 1;
        SET_HANDLE_INVALID(f_alarm_list.alarm_list[list_index].handle);
    }
    /* Assign the next free index to last timer id as invalid */
    f_alarm_list.alarm_list_sort_next[list_index - 1] = END_OF_LIST;

    DIAG_LOG_FN_EXIT(g_alarm_logging_id, SYSTEMALARM_STATUS_OK);
}

/*******************************************************************************
 *
 *  Function Name : RTC_SetAlarm
 *  Description   : This function sets the alarm for the requested time and
 *                  returns handle to client
 *
 *  Parameters    : [IN] info - Alarm info of the client
 *                  [OUT] handle - the alarm handle for the timer
 *
 *  Returns       : ALARM_OK - Success
 *                  ALARM_NOT_OK - any other error
 *                  ALARM_TIMER_NOT_SET - max timers reached
 *
 ******************************************************************************/
static ALARM_STATUS RTC_SetAlarm(const TIMER *info, uint32_t *handle)
{
    uint32_t   free_timer_id;
    uint16_t  timer_index;
    ALARM_STATUS  status = ALARM_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    OSEnterCritical();

    /* Get next location in the alarm data */
    status = RTC_GetFreeTimerId(&free_timer_id);

    if(IS_STATUS_OK(status))
    {
        timer_index = GET_TIMER_INDEX_FROM_HANDLE(free_timer_id);
        /* copy the alarm data */
        f_alarm_list.alarm_list[timer_index] = *info;

        f_alarm_list.alarm_list[timer_index].handle = free_timer_id;
        *handle = free_timer_id;

        DIAG_LOG_INFO(g_alarm_logging_id, ("set new handle 0x%X timer_index %d by %u",
                        f_alarm_list.alarm_list[timer_index].handle,
                        timer_index,
                        OSGetTaskID()));

        RTC_PerformInsertionSort(timer_index);

    }
    else
    {
        DIAG_LOG_INFO(g_alarm_logging_id, ("RTC_GetFreeTimerId returned error = 0x%x",status));
    }

    OSExitCritical();

    DIAG_LOG_FN_EXIT(g_alarm_logging_id, status);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RTC_CancelAlarm
 *  Description   : This function cancels the alarm
 *
 *  Parameters    : [IN] handle - the alarm handle
 *
 *  Returns       : ALARM_OK - Success
 *                  ALARM_NOT_OK - any other error
 *
 ******************************************************************************/
static ALARM_STATUS RTC_CancelAlarm(uint32_t handle)
{
    ALARM_STATUS status = ALARM_OK;
    uint16_t timer_index = GET_TIMER_INDEX_FROM_HANDLE(handle);

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    if((IS_HANDLE_INVALID(handle)) || (f_alarm_list.alarm_list[timer_index].handle != handle))
    {
        /* the alarm index was not found */
        status = ALARM_NOT_OK;
        DIAG_LOG_ERROR(g_alarm_logging_id, ("Alarm not found"));
    }
    else /* remove the alarm from the list */
    {
        RTC_RemoveAlarmFromList(timer_index);
        SET_HANDLE_INVALID(f_alarm_list.alarm_list[timer_index].handle);
        DIAG_LOG_INFO(g_alarm_logging_id, ("Alarm found and deleted"));
    }

    DIAG_LOG_INFO(g_alarm_logging_id,
                ("By %u handle 0x%X Index %u sta %u",
                OSGetTaskID(), handle, GET_TIMER_INDEX_FROM_HANDLE(handle), status));

    DIAG_LOG_FN_EXIT(g_alarm_logging_id, status);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RTC_GetFreeTimerId
 *  Description   : This function finds the free alarm from the global alarm list
 *
 *  Parameters    : [OUT] free_timer_id - the alarm handle
 *
 *  Returns       : ALARM_OK - Success
 *                  ALARM_NOT_OK - any other error
 *                  ALARM_TIMER_NOT_SET - max timers reached
 *
 ******************************************************************************/
static ALARM_STATUS RTC_GetFreeTimerId(uint32_t *free_timer_id)
{
    ALARM_STATUS status = ALARM_OK;
    uint16_t timer_index = END_OF_LIST;
    static uint32_t unique_number = 0;
    uint32_t unique_timer_handle;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    timer_index = f_alarm_list.next_free_timer_index;
    if(END_OF_LIST != timer_index)
    {
        f_alarm_list.next_free_timer_index = f_alarm_list.alarm_list_sort_next[timer_index];
        /*
         * Generate an unique number and join with free index to give a
         * unique timer id and to avoid problems in timers
         */
        /* Refer rtc.h for defines */
        if(unique_number == INVALID_UNIQUE_NUMBER)
        {
            unique_number = FIRST_UNIQUE_NUMBER;
        }
        else
        {
            /*
             *  UNIQUE NUMBER for TIMER ID
             * |    4th Byte    |   3rd Byte    |   2nd Byte       |   1st Byte      |
             * |    UNIQUE NUMBER (uint16_t)      | Timer Index Location in alarm List |
             *  The Unique number values 0 and 65535 are considered invalid
             * '0' is invalid as both timer id, unique nuber number generates timer id '0'
             * 65535 is to identify invalid timer id as it joins with max timer id Value
             */
            unique_number++;
        }
        unique_timer_handle = (unique_number << UNIQUE_NUMBER_BITS_POSITION);
        unique_timer_handle |= timer_index;

        *free_timer_id = unique_timer_handle;
        DIAG_LOG_INFO(g_alarm_logging_id,
                      ("Timer Given %u unique_number %u *free_timer_id 0x%X Next Free Timer %u",
                                timer_index,
                                unique_number,
                                *free_timer_id,
                                f_alarm_list.next_free_timer_index));
    }
    else
    {
        status = ALARM_TIMER_NOT_SET;
        DIAG_LOG_INFO(g_alarm_logging_id,
                        ("Alarm max alarms limit reached %u",
                                        RTC_NUM_OF_TIMERS));
    }

    DIAG_LOG_FN_EXIT(g_alarm_logging_id, status);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RTC_RemoveAlarmFromList
 *  Description   : This function removes the alarm from sorted alarm list
 *
 *  Parameters    : [IN] timer_index - the alarm handle
 *
 *  Returns       : None
 *
 ******************************************************************************/
void RTC_RemoveAlarmFromList(uint16_t timer_index)
{
    uint16_t next_timer_index;
    uint16_t prev_timer_index;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    next_timer_index = f_alarm_list.alarm_list_sort_next[timer_index];
    prev_timer_index = f_alarm_list.alarm_list_sort_prev[timer_index];

    if (next_timer_index != END_OF_LIST)
    {
        f_alarm_list.alarm_list_sort_prev[next_timer_index] = prev_timer_index;
    }
    if (prev_timer_index != END_OF_LIST)
    {
        f_alarm_list.alarm_list_sort_next[prev_timer_index] = next_timer_index;
    }
    else /* the deleted element is the top element in the list */
    {
        f_alarm_list.alarm_list_sort_head = f_alarm_list.alarm_list_sort_next[timer_index];
    }

    /*
     * Always keep the deleted one is the next free index not the immediate to avoid
     * giving the same timer id to the client
     */
    DIAG_LOG_INFO(g_alarm_logging_id,
                    ("Timer Deleted %u alarm_list_sort_head %u",
                                    timer_index,
                                    f_alarm_list.alarm_list_sort_head));

    /* keep the latest freed timer index as the free_timer_index */
    f_alarm_list.alarm_list_sort_prev[timer_index] = END_OF_LIST;
    f_alarm_list.alarm_list_sort_next[timer_index] = f_alarm_list.next_free_timer_index;
    f_alarm_list.next_free_timer_index = timer_index;
}

/*******************************************************************************
 *
 *  Function Name : RTC_PerformInsertionSort
 *  Description   : This function adds the alarm to sorted list
 *                  It compares ewith every timer delay in sorted list and inserts
 *                  the sorting technique used is Insertion Sort
 *                  Either reaching the end of the sorted list or if current
 *                  timer is greater than the new allows you to add the timer
 *                  to the list
 *
 *  Parameters    : [IN] timer_index - the alarm handle
 *
 *  Returns       : None
 *
 ******************************************************************************/
void RTC_PerformInsertionSort(uint16_t timer_index)
{
    uint16_t  current_timer_index;
    uint16_t  prev_timer_index;
    bool add_to_list = false;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    current_timer_index = f_alarm_list.alarm_list_sort_head;
    prev_timer_index = END_OF_LIST;

    /* add the alarm to the sorted list */
    for (;;)
    {

        if(current_timer_index != END_OF_LIST)
        {
            if (f_alarm_list.alarm_list[current_timer_index].delay >
                     f_alarm_list.alarm_list[timer_index].delay)
            {
                add_to_list = true;
            }
        }

        if(current_timer_index != TIMER_INDEX_OFFSET)
        {
            DIAG_LOG_INFO(g_alarm_logging_id, ("PrevIndex %u NextIndex %u",
                            f_alarm_list.alarm_list_sort_prev[current_timer_index],
                            f_alarm_list.alarm_list_sort_next[current_timer_index]));
        }

        if ((current_timer_index == END_OF_LIST) || (add_to_list == true))
        {
            /* index comes before current_timer_index */
            /* insert the element to the list */
            f_alarm_list.alarm_list_sort_next[timer_index] = current_timer_index;
            f_alarm_list.alarm_list_sort_prev[timer_index] = prev_timer_index;
            if (current_timer_index != END_OF_LIST)
            {
                f_alarm_list.alarm_list_sort_prev[current_timer_index] = timer_index;
            }
            if (prev_timer_index != END_OF_LIST)
            {
                f_alarm_list.alarm_list_sort_next[prev_timer_index] = timer_index;
            }
            else /* this is the top element in the heap */
            {
                f_alarm_list.alarm_list_sort_head = timer_index;
            }
            DIAG_LOG_INFO(g_alarm_logging_id, ("PrevIndex %u NextIndex %u",
                            f_alarm_list.alarm_list_sort_prev[timer_index],
                            f_alarm_list.alarm_list_sort_next[timer_index]));
            break;
        }
        else /* go to next element */
        {
            prev_timer_index = current_timer_index;
            current_timer_index = f_alarm_list.alarm_list_sort_next[current_timer_index];
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : RTC_GetTimeDifference
 *  Description   : This function gives difference between the two timers
 *
 *  Parameters    : [IN] systemtime1 - alarm time of one timer
 *                  [IN] systemtime2 - alarm time of another timer
 *                  [OUT] difference - difference between two timer delays
 *
 *  Returns       : ALARM_OK - Success
 *                  ALARM_NOT_OK - if long max exceeded
 *
 ******************************************************************************/
static ALARM_STATUS RTC_GetTimeDifference(uint32_t systemtime1,
                                    uint32_t systemtime2,
                                    int32_t *difference)
{
    ALARM_STATUS status = ALARM_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    DIAG_LOG_INFO(g_alarm_logging_id, ("systemtime1 %u systemtime2 %u", systemtime1, systemtime2));

    /* Check for out-of-range result. */
    if( ((systemtime2 > systemtime1) && ((systemtime2 - systemtime1) > (uint32_t)SIGNED_LONG_MAX))
              || ((systemtime2 < systemtime1) && ((systemtime1 - systemtime2) > (uint32_t)SIGNED_LONG_MAX)) )
    {
        DIAG_LOG_INFO(g_alarm_logging_id, ("Calculated difference exceeds +/-SIGNED_LONG_MAX %u %u", systemtime1, systemtime2));
        status = ALARM_NOT_OK;
    }
    else
    {
        *difference = ((int32_t)systemtime2 - (int32_t)systemtime1);
    }

    DIAG_LOG_FN_EXIT(g_alarm_logging_id, status);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UpdateTimers
 *  Description   : This function checks the least timer delay with current time
 *                  and fires the timer if reached. And then removes the timer
 *                  from the list
 *                  NB This function needs to be called every 20ms
 *
 *  Parameters    : None
 *  Changes       : fires the timers which are expired
 *  Returns       : None
 *
 ******************************************************************************/
static void UpdateTimers(void)
{
    int32_t                abs_sec_timeout;
    uint32_t               current_time;
    static uint32_t no_posts_failed = 0;
    TIMER               *timer_info = NULL;
    uint16_t              timer_index;
    ALARM_STATUS              status = ALARM_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    DIAG_LOG_INFO(g_alarm_logging_id, ("sort head 0x%X status %u", f_alarm_list.alarm_list_sort_head, status));

    /* TBD: need to check whether we need to introduce a statement in RTc or ignore PCLint warning */
    no_posts_failed = no_posts_failed;
    /* go over the absolute alarm list and get timeout of the first element in the list */
    timer_index = f_alarm_list.alarm_list_sort_head;
    while((timer_index != END_OF_LIST) && IS_STATUS_OK(status))
    {
        current_time = OSTimeGet(); /* we can change this to get time only once outside for loop: wat do u say ? */
        timer_info = &(f_alarm_list.alarm_list[timer_index]);

        status = RTC_GetTimeDifference(current_time,
                                       timer_info->delay,
                                       &abs_sec_timeout);

        DIAG_LOG_INFO(g_alarm_logging_id,
                      ("timer_index %u Absolute time arrived for alarm handle 0x%x, nex %u prev %u diff %ld timer %u delay %u",
                        timer_index,
                        timer_info->handle,
                        f_alarm_list.alarm_list_sort_next[timer_index],
                        f_alarm_list.alarm_list_sort_prev[timer_index],
                        abs_sec_timeout,
                        timer_info->timer_set,
                        timer_info->delay));
        if((IS_STATUS_OK(status)) && (abs_sec_timeout <= 0))
        {
            DIAG_LOG_INFO(g_alarm_logging_id,
                           ("Absolute time arrived for timer_index %u alarm handle 0x%X, diff %ld timer %u delay %u",
                            timer_index,
                            timer_info->handle,
                            abs_sec_timeout,
                            timer_info->timer_set,
                            timer_info->delay));

            /* execute callback and delete the alarm */
            switch (timer_info->timer_set)
            {
                case TIMER_USER_DATA:
                {
                    /* release timer resource immediately */
                    timer_info->timer_set = NOT_SET;
                    /* call PSC function with alarm tag */
                    (*timer_info->timer_types.timer_user_data.timer_callback)
                            (timer_info->handle,
                             timer_info->timer_types.timer_user_data.user_data);
                }
                break;

                default:
                    break;
            }
            DIAG_LOG_INFO(g_alarm_logging_id,
                            ("timer_info->handle 0x%X timer_index %u no_posts_failed %u",
                             timer_info->handle,
                             timer_index,
                             no_posts_failed));

            if(timer_info->timer_set == NOT_SET)
            {
                status = RTC_CancelAlarm(timer_info->handle);
                /* start from the beginning of the list.*/
                timer_index = f_alarm_list.alarm_list_sort_head;
            }
            else
            {
                /* This should enter only when there is a OSQEasyPost failure */
                /* This should be resolved next time when this function is called atleast */
                timer_index = f_alarm_list.alarm_list_sort_next[timer_index];
            }
        }
        else
        {
            break;
        }
    }

    DIAG_LOG_FN_EXIT(g_alarm_logging_id, SYSTEMALARM_STATUS_OK);
}

/*******************************************************************************
 *
 *  Function Name : AlarmThread
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void *AlarmThread(void *pdata)
{
    uint8_t os_err;
    uint32_t tick = 0;
    uint32_t timer_tick = 0;
    uint32_t old_ticks = 0;
    uint32_t ticks_elapsed = 0;
    uint8_t time_elapsed_mask;
    SYSTEMTIME_TIMEDATE prev_time_value;
    SYSTEMTIME_TIMEDATE current_time_value;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    /*Remove warnings as parameter pdata is only required for uniform signature*/
    pdata = pdata;

    prev_time_value = OSTimeGet();

    RTC_AlarmInit();

    for (;;)
    {
        OSTimeDly(1);

        current_time_value = OSTimeGet();

        timer_tick += (current_time_value - prev_time_value);
        prev_time_value = current_time_value;

        if (timer_tick >= CMCF_NUM_OF_TICKS_PER_20ms)
        {
            timer_tick -= CMCF_NUM_OF_TICKS_PER_20ms;
            OSEnterCritical();
            UpdateTimers();
            OSExitCritical();
        }
    }
}

/****************************************************************************
 *  Function Name       : SetTimerCallbackWithUserData
 ****************************************************************************/
 /*!
 *  \brief                 This function sets the alarm with user data and
 *                         returns an unique handle
 *
 *  \param[In]             delay     - Delay set in milli sec
 *                                    [the least resolution is 20ms & also the
 *                                     delay must be in multiple of 20ms]
 *  \param[In]             user_data - User data to be returned in the
 *                                     registered callback by client.
 *  \param[In]             callback  - Callback to be registered by client
 *                                     which will be fired when timer elapses
 *  \param[Out]            timer_id  - Timer id value returned during Set &
 *                                     same will be returned to client in
 *                                     callback when timer elapses
 *
 *  \return                 ALARM_STATUS
 *                          ALARM_OK - success,
 *                          ALARM_TIMER_NOT_SET - max timers are used,
 *                          ALARM_NOT_OK - unknown error,
 *                          ILLEGAL_PARAMETER - Invalid Parameter
 *                                     (If timer id or Callback is a NULL pointer)
 *
 ********************************************************************************/
ALARM_STATUS SetTimerCallbackWithUserData(uint32_t delay,
                                    ALARM_TAG user_data,
                                    CMCF_TIMER_CALLBACK timer_callback,
                                    uint32_t *timer_id)
{
    TIMER timer_info;
    ALARM_STATUS status = ALARM_NOT_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    DIAG_LOG_INFO(g_alarm_logging_id, ("entry delay %u", delay));

    status = status; /* to satisfy PCLint */
    /* flag timer has been set */
    timer_info.timer_set = TIMER_USER_DATA;
    /* set timer delay */
    /* divide the time by 10ms. So that the delay will be set in ticks */
    timer_info.delay     = OSTimeGet() + (delay / NUM_OF_MILLI_SECONDS_PER_TICK);
    /* set alarm function & store data */
    timer_info.timer_types.timer_user_data.timer_callback = timer_callback;
    timer_info.timer_types.timer_user_data.user_data = user_data;

    status = RTC_SetAlarm(&timer_info, timer_id);

    DIAG_LOG_INFO(g_alarm_logging_id,
                            ("By %u delay %u handle 0x%X Timer_index %u sta %u",
                             OSGetTaskID(),
                             timer_info.delay,
                             *timer_id,
                             GET_TIMER_INDEX_FROM_HANDLE(*timer_id),
                             status));

    DIAG_LOG_FN_EXIT(g_alarm_logging_id, status);

    return(status);
}

/****************************************************************************
 *  Function Name       : CancelAlarmWithUserData
 ****************************************************************************/
 /*!
 *  \brief                 This function is used to cancel a timer that was already
 *                         set using SetTimerCallbackWithUserData.
 *
 *  \param[In]             timer_id  - timer id to eb cancelled
 *
 *  \return                 ALARM_STATUS
 *                          ALARM_OK - success,
 *                          ALARM_TIMER_NOT_SET - timer is not set,
 *                          ALARM_NOT_OK - unknown error,
 *
 ********************************************************************************/
ALARM_STATUS CancelAlarmWithUserData(uint32_t handle)
{
    ALARM_STATUS status = ALARM_TIMER_NOT_SET;
    uint16_t timer_index = (handle & TIMER_INDEX_OFFSET);

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    OSEnterCritical();
    /* only task who creates timer may clear it */
    if((f_alarm_list.alarm_list[timer_index].timer_set == TIMER_USER_DATA) &&
       (f_alarm_list.alarm_list[timer_index].handle == handle))
    {
        status = RTC_CancelAlarm(handle);
    }
    else
    {
        DIAG_LOG_INFO(g_alarm_logging_id,
                    ("By %u Could not cancel alarm 0x%X timer_index %u",
                            OSGetTaskID(), handle, timer_index));
    }
    OSExitCritical();

    DIAG_LOG_FN_EXIT(g_alarm_logging_id, status);

    return status;
}

