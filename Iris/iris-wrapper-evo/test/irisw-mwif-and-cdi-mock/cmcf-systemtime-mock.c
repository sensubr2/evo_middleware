
/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-IMPL-TEST
*  File Name           : cmcf-systemtime-mock.c
*  Author              :
*  Originated          :
*
*  Description         : Implementation of IRIS-IMPL system time mock
******************************************************************************/
/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include "systemtime.h"
#include "iris-impl-types.h"

#include "cmcf-systemtime-mock.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define SYSTEMTIME_IS_LEAPYEAR(year) (!((year) % 4) && (((year) % 100) || !((year) % 400)))
#define SYSTEMTIME_DAYS_IN_YEAR(year) (SYSTEMTIME_IS_LEAPYEAR(year) ? 366 : 365)

/** @brief Minimum valid year supported by this library. */
#define SYSTEMTIME_MIN_YEAR                     (1970u)

/* NOTE: Changing the value of DAI_TIME_MAX_YEAR will require DAI_TIME_MAX
         in systetime.c to be altered accordingly. */
/** @brief Maximum valid year supported by this library (inclusive). */
#define SYSTEMTIME_MAX_YEAR                     (2100u)

/* Some definitions to aid calculations on variables containing time in seconds. */
#define SYSTEMTIME_SECS_IN_MIN      (60u)                              /*!< @brief Seconds in a minute. */
#define SYSTEMTIME_SECS_IN_HOUR     (SYSTEMTIME_SECS_IN_MIN * 60u)       /*!< @brief Seconds in an hour. */
#define SYSTEMTIME_SECS_IN_DAY      (SYSTEMTIME_SECS_IN_HOUR * 24u)      /*!< @brief Seconds in a day. */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static const uint8_t f_days_in_month[2][13] = {
                        { 0u,  31u, 28u, 31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u }, /* Not leap year */
                        { 0u,  31u, 29u, 31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u }  /* Leap year     */
    /*                    -    Jan  Feb  Mar  Apr  May  Jun  Jul  Aug  Sep  Oct  Nov  Dec                     */
};

static SYSTEM_STATUS f_gettime_retstat = SYSTEMTIME_STATUS_OK;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
IRIS_IMPL_STATUS SYSTEMTIME_GetTimeMillis (
                        uint32_t * systemtime,
                        uint32_t * milliseconds );
IRIS_IMPL_STATUS SYSTEMTIME_ConvertTimeDateToClockCalendar(uint32_t systemtime,
                                                        SYSTEMTIME_CLOCK_CALENDAR *clockcalendar);

/* ========================================================================= */
/*                   IRIS-IMPL GLOBAL API FUNCTIONS                          */
/* ========================================================================= */

/** @link SYSTEMTIME_GetClockCalenderStr */
IRIS_IMPL_STATUS SYSTEMTIME_GetClockCalenderStr(int32_t size, char* timeBuffer)
{
    uint32_t         systime_secs;
    uint32_t                    systime_ms;
    SYSTEMTIME_CLOCK_CALENDAR   clock_cal;

    (void) SYSTEMTIME_GetTimeMillis(&systime_secs, &systime_ms);
    (void) SYSTEMTIME_ConvertTimeDateToClockCalendar(systime_secs, &clock_cal);

    /* Format example: 08/04/2022 10:25:38:360 */
    snprintf(timeBuffer, size, "%02u/%02u/%04u %02u:%02u:%02u:%03u",
                clock_cal.day, clock_cal.month, clock_cal.year,
                clock_cal.hour, clock_cal.minute, clock_cal.second,
                systime_ms);

    return IRIS_IMPL_STATUS_OK;
}

/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/** @link SYSTEMTIME_GetTimeMillis */
SYSTEM_STATUS SYSTEMTIME_GetTimeMillis (
                        SYSTEMTIME_TIMEDATE * systemtime,
                        uint32_t * milliseconds )
{
    if (SYSTEM_STATUS_IS_OK(f_gettime_retstat))
    {
        struct timespec ts;

        (void)clock_gettime(CLOCK_REALTIME, &ts);

        *systemtime = (SYSTEMTIME_TIMEDATE) ts.tv_sec;
        *milliseconds = (uint32_t) (ts.tv_nsec / (1000 * 1000));
    }

    return f_gettime_retstat;
}

/** @link SYSTEMTIME_ConvertTimeDateToClockCalendar */
IRIS_IMPL_STATUS SYSTEMTIME_ConvertTimeDateToClockCalendar(uint32_t systemtime,
                                                        SYSTEMTIME_CLOCK_CALENDAR *clockcalendar)
{
    IRIS_IMPL_STATUS       status = IRIS_IMPL_STATUS_OK;
    uint16_t            year_index = 0;
    uint32_t dayclock = 0, dayno = 0;
    uint16_t year = SYSTEMTIME_MIN_YEAR;

    if (clockcalendar == NULL)
    {
        status = IRIS_IMPL_STATUS_INVALID_PARAM;
    }
    else
    {
        /* No. of seconds elapsed in the current day since midnight */
        dayclock = systemtime % SYSTEMTIME_SECS_IN_DAY;
        /* Number of days since 1970 */
        dayno = systemtime / SYSTEMTIME_SECS_IN_DAY;

        /* No. of secs after the minute (0 , 59) */
        clockcalendar->second = dayclock % SYSTEMTIME_SECS_IN_MIN;
        /* No. of minutes after the hour (0, 59) */
        clockcalendar->minute = (dayclock % SYSTEMTIME_SECS_IN_HOUR) / SYSTEMTIME_SECS_IN_MIN;
        /* No. of hours since midnight (0, 23) */
        clockcalendar->hour = dayclock / SYSTEMTIME_SECS_IN_HOUR;
        /* 0 = Monday and , Jan 1st 1970 is thursday so +3 is done  */
        clockcalendar->day_of_week = (dayno + 3) % 7;

        /* calculate no. of years since 1970 */
        while (dayno >= SYSTEMTIME_DAYS_IN_YEAR(year))
        {
            dayno -= SYSTEMTIME_DAYS_IN_YEAR(year);
            year++;
        }

        if (year > SYSTEMTIME_MAX_YEAR)
        {
            status = IRIS_IMPL_STATUS_INTERNAL_ERROR;
        }
        else
        {
            clockcalendar->year = year;

            clockcalendar->month = 0;

            year_index = SYSTEMTIME_IS_LEAPYEAR(year);

            /* cacluate current month  in the current year */
            while(dayno >= f_days_in_month[year_index][clockcalendar->month])
            {
                dayno -= f_days_in_month[year_index][clockcalendar->month];
                clockcalendar->month++;
            }

            /* day of the current month , dayno starts with 0 so +1 is done */
            clockcalendar->day = dayno + 1;
        }
    }

    return status;
}


void IRIS_SYSTIME_MOCK_GetTime_SetRetVal(SYSTEM_STATUS ret_stat)
{
    f_gettime_retstat = ret_stat;
}


