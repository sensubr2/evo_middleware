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
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_systemtime_mpf.c
* Author           : Sairam G
* Originated       :
*
* Description      : Interface related to STB time.
*
******************************************************************************/
/* ANSI includes */
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/mman.h>

/* Intermodule includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemtime.h"

#ifdef ENABLE_ANDROID_SUPPORT
#include "ashmem_wrapper.h"
#endif

/* ULive01131650 */
#define SYSTEMTIME_IS_LEAPYEAR(year) (!((year) % 4) && (((year) % 100) || !((year) % 400)))
#define SYSTEMTIME_DAYS_IN_YEAR(year) (SYSTEMTIME_IS_LEAPYEAR(year) ? 366 : 365)

#define SYSTEMTIME_DAYS_IN_NON_LEAP_YEAR (365)
#define TIME_AVAILABLE_IN_MW             (0x01)

/* This definition is based on the value of SYSTEMTIME_MAX_YEAR.
   If SYSTEMTIME_MAX_YEAR changes, then SYSTEMTIME_MAX should be recalculated.
   A handy website for obtaining a systemtime value is here:
   http://www.onlineconversion.com/unix_time.htm
   Note that date entry is of the form mm/dd/year (ie American) */
#define SYSTEMTIME_MAX                      ((SYSTEMTIME_TIMEDATE)4133980799UL)    /* 31/12/SYSTEMTIME_MAX_YEAR, 23:59:59 */

/** \brief Months of the year */
#define SYSTEMTIME_MONTH_JAN                (1u)
#define SYSTEMTIME_MONTH_FEB                (2u)
/** \brief Months _MAR to _NOV unused in code */
#define SYSTEMTIME_MONTH_DEC                (12u)

/* Days in each month for non-leap years and leap years */
static const uint8_t f_days_in_month[2][13] = {
                        { 0u,  31u, 28u, 31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u }, /* Not leap year */
                        { 0u,  31u, 29u, 31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u }  /* Leap year     */
    /*                    -    Jan  Feb  Mar  Apr  May  Jun  Jul  Aug  Sep  Oct  Nov  Dec                     */
};

/* Component id for debug logs */
static uint8_t f_time_logging_id ;
/* timeinitialization should happen only once */
static uint8_t f_time_init_counter = 0;

typedef struct _TIME_RELATED_INFO_
{
    uint32_t utc_time;
    uint32_t local_time;
    uint32_t dst_change_timestamp;
    uint32_t is_time_available;
    uint32_t milli_seconds_offset;
    int32_t  offset;
    int32_t next_offset;
} TIME_RELATED_INFO;

TIME_RELATED_INFO *f_mpf_shared_time_info = NULL;

/*******************************STATIC FUNCTIONS*******************************/
static SYSTEM_STATUS SYSTEMTIME_InitDiag(void);
static SYSTEM_STATUS SYSTEMTIME_TermDiag(void);
static void CreateSharedMemory(void **shared_var, char *var_name, ULONG size);
static bool IsLocalTimeValid( SYSTEMTIME_TIMEDATE local_time);

/*===========================================================================*/
/**
 * \brief SYSTEMTIME_InitDiag
 *
 * \param[in] void.
 *
 * \return #DIAG_LOG_STATUS_SUCCESS - Diag registered successfully.
 * \return #DIAG_LOG_STATUS_FAILURE - Failed to register.
 *
 */
/*===========================================================================*/
static SYSTEM_STATUS SYSTEMTIME_InitDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_SUCCESS;
    uint32_t      time_logging_id = SYSTEMTIME_COMP_ID;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_InitDiag");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("DIAG_LOG_Init Failed"));
    }
    else if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)"CMCF_SystemTime",
                                            0U,
                                            NULL,
                                            &time_logging_id )))
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("DIAG_LOG_RegisterTraceSegment Failed"));
    }
    else
    {
        f_time_logging_id = (uint8_t)time_logging_id;
    }

    return (status);
}

/******************************************************************************
 *  Function Name : SYSTEMTIME_TermDiag
 *****************************************************************************/
 /*!
 *  \brief         This function terminates Diag
 *
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  DIAG_LOG_STATUS_SUCCESS if completed successfully.
 *                  DIAG_LOG_STATUS_FAILURE The function has failed.
 *
 *  \post          It just terminates DIAG
 *****************************************************************************/
static SYSTEM_STATUS SYSTEMTIME_TermDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_SUCCESS;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_TermDiag");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_UnregisterTraceSegment(f_time_logging_id)))
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("DIAG_LOG_UnregisterTraceSegment Failed 0x%X", status));
    }
    else if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_Term()))
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("DIAG_LOG_Term Failed 0x%X", status));
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);
    return (status);
}

/*===========================================================================*/
/**ULive01131650
 * @brief Counts how many extra days resulting from leap years have occured
 * between 1/1/SYSTEMTIME_MIN_YEAR and the supplied date/time excluding the current year.
 * @param[in] clockcalendar The time/date of the upper limit to check for.
 * @return Returns number of extra days.
 *
 * Returns how many extra days resulting from leap years have occured
 * between 1/1/SYSTEMTIME_MIN_YEAR and the supplied date/time excluding the current year.
 */
 /*===========================================================================*/
static uint32_t SYSTEMTIME_CountLeapYears(const SYSTEMTIME_CLOCK_CALENDAR *clockcalendar)
{
    uint32_t    result = 0u;
    uint16_t    end_year;
    uint16_t    year;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_CountLeapYears");

    /* Exlcude the current year in caclucation here */
    end_year = clockcalendar->year - 1u;

    /* Not very efficient so probably wants a mathematical function here
       instead */
    for (year = SYSTEMTIME_MIN_YEAR; year <= end_year; year++)
    {
        if (SYSTEMTIME_IS_LEAPYEAR(year))
        {
            result++;
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, result);

    return result;
}

/*===========================================================================*/
/**
 * \brief Gets the current system time.
 *
 * Use this function to get the current system date/time. The returned value
 * does not have any local time zone or daylight saving offsets applied.\n
 * If the system time has not yet been set, then
 * #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE will be returned. It is the
 * responsibility of the caller to handle this and retry if necessary.
 *
 * \param[out] systemtime - The current date/time without time zone or
 *                          daylight saving offsets.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if the input parameter is invalid.
 * \retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE if the time has not been set yet.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetTime (
                        SYSTEMTIME_TIMEDATE * systemtime )
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    /*
     * This was used to avoid compilation error in ARM.
     * Dont do any optionmization to this varriable (ansi_time).
     */
    ULONG         ansi_time = 0;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetTime");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    do
    {
        if(!f_time_init_counter)
        {
            DIAG_LOG_INFO(f_time_logging_id, ("time module not initialized"));
            break;
        }

        if (systemtime == NULL)
        {
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            DIAG_LOG_ERROR(f_time_logging_id, ("systemtime is NULL"));
            break;
        }

        if ( f_mpf_shared_time_info->is_time_available != TIME_AVAILABLE_IN_MW )
        {
            status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
            DIAG_LOG_ERROR(f_time_logging_id, ("TDT Not acquired in MW yet"));
            break;
        }

        *systemtime = (SYSTEMTIME_TIMEDATE)f_mpf_shared_time_info->utc_time;
        DIAG_LOG_INFO(f_time_logging_id, ("SYSTEMTIME_GetTime *f_system_time_utc %u\n", f_mpf_shared_time_info->utc_time));
        status = SYSTEMTIME_STATUS_OK;

        DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    }while(false);

    return (status);
}

/*===========================================================================*/
/**
 * \brief Gets the current system time and the associated milliseconds value.
 *
 * Use this function to get the current system date/time and associated
 * milliseconds value. The returned value does not have any local time zone or
 * daylight saving offsets applied.\n
 * If the system time has not yet been set, then
 * #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE will be returned. It is the
 * responsibility of the caller to handle this and retry if necessary.
 *
 * \param[out] systemtime - The current date/time without time zone or
 *                          daylight saving offsets.
 * \param[out] milliseconds - The associated milliseconds value.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if one of the i/p params is invalid.
 * \retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE if the time has not been set yet.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetTimeMillis (
                        SYSTEMTIME_TIMEDATE * systemtime,
                        uint32_t * milliseconds )
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetTimeMillis");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    do
    {
        if(!f_time_init_counter)
        {
            DIAG_LOG_INFO(f_time_logging_id, ("time module not initialized"));
            break;
        }

        if(milliseconds == NULL)
        {
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            DIAG_LOG_ERROR(f_time_logging_id, ("milliseconds is NULL"));
            break;
        }

        status = SYSTEMTIME_GetTime(systemtime);

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("GetTime Failed"));
            break;
        }

        if ( f_mpf_shared_time_info->is_time_available != TIME_AVAILABLE_IN_MW )
        {
            status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
            DIAG_LOG_ERROR(f_time_logging_id, ("TDT Not acquired in MW yet"));
            break;
        }

        /* Number of MilliSeconds elapsed after the second f_system_time_utc */
        *milliseconds = f_mpf_shared_time_info->milli_seconds_offset;
        DIAG_LOG_INFO(f_time_logging_id, ("SYSTEMTIME_GetTime  milli_seconds_offset[%u]\n", f_mpf_shared_time_info->milli_seconds_offset));

        status = SYSTEMTIME_STATUS_OK;

    }while(false);

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);
    return (status);
}

/**
 * @brief Gets the current local system date/time (time zone and daylight saving offsets applied).
 *
 * Use this function to get the current system date/time. The returned value
 * will have any local time zone and daylight saving offsets applied.\n
 * If the system time has not yet been set, then
 * #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE will be returned. It is the
 * responsibility of the caller to handle this and retry if necessary.
 *
 * @param[out] systemtime - The local date/time.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM if the input parameter is invalid.
 * @retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE if the time has not been set yet.
 */
SYSTEM_STATUS SYSTEMTIME_GetLocalTime(SYSTEMTIME_TIMEDATE *systemtime)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetLocalTime");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    do
    {
        if(!f_time_init_counter)
        {
            DIAG_LOG_INFO(f_time_logging_id, ("time module not initialized"));
            break;
        }

        if(systemtime == NULL)
        {
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            DIAG_LOG_ERROR(f_time_logging_id, ("systemtime is NULL"));
            break;
        }

        if ( f_mpf_shared_time_info->is_time_available != TIME_AVAILABLE_IN_MW )
        {
            status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
            DIAG_LOG_ERROR(f_time_logging_id, ("TDT Not acquired in MW yet"));
            break;
        }

        /* Number of MilliSeconds elapsed after the second f_system_time_utc */
        *systemtime = f_mpf_shared_time_info->local_time;
        DIAG_LOG_INFO(f_time_logging_id, ("SYSTEMTIME_GetTime *f_system_time_local %u\n", f_mpf_shared_time_info->local_time));

        status = SYSTEMTIME_STATUS_OK;

    }while(false);

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);
    return (status);
}

/*===========================================================================*/
/**
 * \brief Function to get the version string of SYSTEMTIME
 *
 * This method returns the version string of the SYSTEMTIME component.
 *
 * \param[out] pStaticVersionString Pointer to buffer to hold the version information,
 *                                  must be of size #COMPONENT_MAX_VERSION_STRING_LENGTH.
 *
 * \return #SYSTEMTIME_VERSION_STATUS_OK When the function completes correctly
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetVersionString(char *pStaticVersionString)
{
    CREATE_VERSION_STRING("SYSTEM_TIME",__DATE__, "0.0", pStaticVersionString);
    return (SYSTEMTIME_VERSION_STATUS_OK);
}

/*===========================================================================*/
/* ULive01131650
 * \brief Converts a #SYSTEMTIME_TIMEDATE value into the #SYSTEMTIME_CLOCK_CALENDAR struct format.
 *
 * This function will convert a SYSTEMTIME_TIMEDATE value into clock/calendar
 * values. The time and date information is filled into a
 * #SYSTEMTIME_CLOCK_CALENDAR struct.
 *
 * \param[in] systemtime - The system date/time for conversion.
 * \param[out] clockcalendar - The converted system date/time.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if one of the input parameters is invalid.
 * \retval #SYSTEMTIME_STATUS_OUT_OF_RANGE if the supplied date was outside the range #SYSTEMTIME_MIN_YEAR to #SYSTEMTIME_MAX_YEAR.
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_ConvertTimeDateToClockCalendar(SYSTEMTIME_TIMEDATE systemtime,
                                                        SYSTEMTIME_CLOCK_CALENDAR *clockcalendar)
{
    SYSTEM_STATUS       status = SYSTEMTIME_STATUS_OK;
    uint16_t            year_index = 0;
    uint32_t dayclock = 0, dayno = 0;
    uint16_t year = SYSTEMTIME_MIN_YEAR;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_ConvertTimeDateToClockCalendar");

    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if (clockcalendar == NULL)
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("clockcalendar == NULL pointer"));
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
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
            DIAG_LOG_WARN(f_time_logging_id, ("Calculated date is out-of-range"));
            status = SYSTEMTIME_STATUS_OUT_OF_RANGE;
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

    DIAG_LOG_FN_EXIT(f_time_logging_id,status);

    return status;
}

/*===========================================================================*/
/* ULive01131650
 * \brief Converts a #SYSTEMTIME_CLOCK_CALENDAR struct into the a #SYSTEMTIME_TIMEDATE value.
 *
 * This function will convert a set of clock/calendar values (stored in a
 * #SYSTEMTIME_CLOCK_CALENDAR struct) into a #SYSTEMTIME_TIMEDATE timestamp
 * value that takes up less memory and is easier to perform calculations on.
 *
 * \param[in] clockcalendar - The absolute date and time for conversion.
 * \param[out] systemtime - The converted date and time.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if one of the input parameters is invalid.
 * \retval #SYSTEMTIME_STATUS_OUT_OF_RANGE if the supplied date was outside the range #SYSTEMTIME_MIN_YEAR to #SYSTEMTIME_MAX_YEAR.
 * \retval #SYSTEMTIME_STATUS_TIME_INVALID if the supplied #SYSTEMTIME_CLOCK_CALENDAR struct contained an invalid date or time.
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_ConvertClockCalendarToTimeDate(const SYSTEMTIME_CLOCK_CALENDAR *clockcalendar,
                                                        SYSTEMTIME_TIMEDATE *systemtime)
{
    SYSTEM_STATUS       status = SYSTEMTIME_STATUS_OK;
    SYSTEMTIME_TIMEDATE seconds = 0u;
    uint8_t             dim_index;
    uint8_t             month;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_ConvertClockCalendarToTimeDate");

    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if ((clockcalendar == NULL) || (systemtime == NULL))
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_ConvertClockCalendarToTimeDate(clockcalendar=0x%p, systemtime=0x%p): NULL pointer", clockcalendar, systemtime));
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    else
    {
        /* Set index into f_days_in_month array, depending on whether the year
           provided is a leap year or not. */
        dim_index = SYSTEMTIME_IS_LEAPYEAR(clockcalendar->year);

        /* Only dealing with dates between SYSTEMTIME_MIN_YEAR and
           SYSTEMTIME_MAX_YEAR */
        if ((clockcalendar->year < SYSTEMTIME_MIN_YEAR) || (clockcalendar->year > SYSTEMTIME_MAX_YEAR ))
        {
            DIAG_LOG_WARN(f_time_logging_id, ("Calculated date is out-of-range"));
            status = SYSTEMTIME_STATUS_OUT_OF_RANGE;
        }
        /* Check for valid date and time */
        else if ( ((clockcalendar->month < SYSTEMTIME_MONTH_JAN) || (clockcalendar->month > SYSTEMTIME_MONTH_DEC))
                  || ((clockcalendar->day < 1u) || (clockcalendar->day > f_days_in_month[dim_index][clockcalendar->month]))
                  || (clockcalendar->hour > 23u)
                  || (clockcalendar->minute > 59u)
                  || (clockcalendar->second > 59u) )
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("clockcalendar contains an invalid date/time"));
            status = SYSTEMTIME_STATUS_TIME_INVALID;
        }
        else
        {
            /* Add whole years */
            seconds += ((SYSTEMTIME_TIMEDATE)clockcalendar->year - SYSTEMTIME_MIN_YEAR) * SYSTEMTIME_SECS_IN_DAY * SYSTEMTIME_DAYS_IN_NON_LEAP_YEAR;

            /* Add extra days due to leap years */
            seconds += (SYSTEMTIME_TIMEDATE)(SYSTEMTIME_CountLeapYears(clockcalendar) * SYSTEMTIME_SECS_IN_DAY);

            /* Add partial year */
            for (month = SYSTEMTIME_MONTH_JAN; month < clockcalendar->month; month++)
            {
                seconds += (SYSTEMTIME_TIMEDATE)f_days_in_month[dim_index][month] * SYSTEMTIME_SECS_IN_DAY;
            }

            /* Add seconds for all days excluding the current day */
            seconds += ((SYSTEMTIME_TIMEDATE)clockcalendar->day - 1u) * SYSTEMTIME_SECS_IN_DAY;

            /* Add time */
            seconds += (SYSTEMTIME_TIMEDATE)clockcalendar->hour * SYSTEMTIME_SECS_IN_HOUR;
            seconds += (SYSTEMTIME_TIMEDATE)clockcalendar->minute * SYSTEMTIME_SECS_IN_MIN;
            seconds += clockcalendar->second;

            *systemtime = seconds;
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id,status);

    return status;
}

/*===========================================================================*/
/** ULive01131650
 * \brief Returns the system data/time after adding a specified number of seconds.
 *
 * Use this function to add a specific number of seconds onto a date/time. Note
 * that the @a seconds parameter can be negative to allow time to be
 * subtracted.\n
 * The SYSTEMTIME_SECS_IN definitions may help to calculate the desired
 * number of seconds.
 *
 * \param[in,out] systemtime - The system date/time to which the seconds should be added.
 * \param[in] seconds - The number of seconds to be added (may be negative).
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if one of the input parameters is invalid.
 * \retval #SYSTEMTIME_STATUS_OUT_OF_RANGE if the calculated date is outside the range #SYSTEMTIME_MIN_YEAR to #SYSTEMTIME_MAX_YEAR.
 *
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_AddSeconds(SYSTEMTIME_TIMEDATE *systemtime, int32_t seconds)
{
    SYSTEM_STATUS   status = SYSTEMTIME_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_AddSeconds");

    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if (systemtime == NULL)
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("systemtime == NULL pointer"));
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    /* Check for out-of-range results */
    /* We can't just add 'seconds' and see if it wraps as SYSTEMTIME_MAX is not
       0xffffffff. It all looks a bit complicated because the calculations must
       stay within 32 bits. This is what it's doing:
            If seconds_to_add is positive, and
                seconds_to_add is greater than the difference between maximum
                allowed time (SYSTEMTIME_MAX) and the supplied systemtime,
            or
            If seconds_to_add is negative, and
                seconds_to_add is greater than the difference between minimum
                allowed time (0) and the supplied systemtime,
            then result will by out-of-range.
    */
    else if ( ((seconds > 0) && ((uint32_t)seconds > (SYSTEMTIME_MAX - *systemtime)))
              || ((seconds < 0) && ((0u - (uint32_t)seconds) > *systemtime)) )
    {
        DIAG_LOG_WARN(f_time_logging_id, ("Calculated date is out-of-range"));
        status = SYSTEMTIME_STATUS_OUT_OF_RANGE;
    }
    else
    {
        *systemtime += (SYSTEMTIME_TIMEDATE)seconds;
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id,status);

    return status;
}

/*===========================================================================*/
/** ULive01131650
 * \brief Compares two dates/times.
 *
 * This function will compare two date/times.\n
 * If @a systemtime1 comes before @a systemtime2, then @a result will be -1.\n
 * If @a systemtime1 is equal to @a systemtime2, then @a result will be 0.\n
 * If @a systemtime1 comes after @a systemtime2, then @a result will be 1.
 *
 * \param[in] systemtime1 - The first system date/time to be compared.
 * \param[in] systemtime2 - The second system date/time to be compared.
 * \param[out] result - -1 if @a systemtime1 < @a systemtime2,
 *                      0 if equal,
 *                      1 if @a systemtime1 > @a systemtime2.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if one of the input parameters is invalid.
 *
 */
 /*===========================================================================*/

SYSTEM_STATUS SYSTEMTIME_Compare(SYSTEMTIME_TIMEDATE systemtime1,
                                 SYSTEMTIME_TIMEDATE systemtime2,
                                 int32_t *result)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_Compare");

    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if (result == NULL)
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("result == NULL pointer"));
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    else if (systemtime1 < systemtime2)
    {
        *result = -1;
    }
    else if (systemtime1 > systemtime2)
    {
        *result = 1;
    }
    else
    {
        *result = 0;
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id,status);

    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateUlongSharedMemory
 *  Description   : This created shared memory
 *
 *  Parameters    : [out]shared_var - shared memory variable
 *                  [in] var_name   - shared memory name
 *  Returns       : None
 *
 ******************************************************************************/
#ifdef ENABLE_ANDROID_SUPPORT
static void CreateSharedMemory(void **shared_var, char *var_name, ULONG size)
{
    int fd = -1;

    DIAG_DECLARE_FUNCTION("CreateSharedMemory");

    if(NULL == *shared_var)
    {
        fd = android_shm_open((const char*)var_name, size, true);
        if(fd == -1)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("CreateSharedMemory Error opening file %s for writing", var_name));
        }

        *shared_var = (ULONG *)mmap(0, size, (int)PROT_READ, MAP_SHARED, fd, 0);
        if(MAP_FAILED == *shared_var)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("Error mmapping the file %s", var_name));
        }
    }
}
#else
static void CreateSharedMemory(void **shared_var, char *var_name, ULONG size)
{
    int fd = -1;

    DIAG_DECLARE_FUNCTION("CreateSharedMemory");

    if(NULL == *shared_var)
    {
        mode_t l_mode = (mode_t)((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IXUSR |
                        (uint32_t)S_IRGRP | (uint32_t)S_IWGRP | (uint32_t)S_IXGRP |
                        (uint32_t)S_IROTH | (uint32_t)S_IWOTH | (uint32_t)S_IXOTH);
        fd = shm_open(var_name, (int)((uint32_t)O_RDONLY | (uint32_t)O_CREAT), l_mode);
        if(fd == -1)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("CreateSharedMemory Error opening file %s for writing", var_name));
        }

        ftruncate(fd, (off_t)size);

        *shared_var = (ULONG *)mmap(0, size, (int)PROT_READ, MAP_SHARED, fd, 0);
        if(MAP_FAILED == *shared_var)
        {
            close(fd);
            DIAG_LOG_ERROR(f_time_logging_id, ("Error mmapping the file %s", var_name));
        }
    }
}
#endif

/*===========================================================================*/
/**
 * \brief SYSTEMTIME initialisation function.
 *
 * This function should be called by a client once
 * to initialise the SYSTEMTIME component.
 *
 *  \retval #SYSTEMTIME_STATUS_OK upon successful completion.
 *  \retval #SYSTEMTIME_STATUS_FAILED on any error.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_Init(void)
{
    char *name = "CMCF_Time_Information";

    if(!f_time_init_counter)
    {
        (void)SYSTEMTIME_InitDiag();

        CreateSharedMemory((void**)&f_mpf_shared_time_info, name, sizeof(TIME_RELATED_INFO));
    }
    f_time_init_counter++;

    return (SYSTEMTIME_STATUS_OK);
}

/*===========================================================================*/
/**
 * \brief Terminates the SYSTEMTIME component.
 *
 * All clients should call this after they have finished with the interface.
 *
 *  \retval #SYSTEMTIME_STATUS_OK upon successful completion.
 *  \retval #SYSTEMTIME_STATUS_FAILED on any error.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_Term(void)
{
    f_time_init_counter--;
    if(0U == f_time_init_counter)
    {
        (void)SYSTEMTIME_TermDiag();
    }

    return (SYSTEMTIME_STATUS_OK);
}

/*===========================================================================*/
/**
 * \brief Converts local time to UTC time.
 *
 *
 * \param[in, out] time_to_convert - The time to be converted.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_TIME_INVALID utcTime is not a valid time.
 * \retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE local time offset not available.
 * \retval #SYSTEMTIME_STATUS_LOCAL_TIME_AMBIGUOUS
 *         local time exists both before and after a daylight saving change.
 * \retval #SYSTEMTIME_STATUS_LOCAL_TIME_IMPOSSIBLE
 *         local time does not exist because of a daylight saving change.
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_LocalToUtc(SYSTEMTIME_TIMEDATE *time_to_convert)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_LocalToUtc");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    do
    {
        if(!f_time_init_counter)
        {
            DIAG_LOG_FATAL(f_time_logging_id, ("time module not initialized"));
            break;
        }

        if(time_to_convert == NULL)
        {
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            DIAG_LOG_ERROR(f_time_logging_id, ("time_to_convert is NULL"));
            break;
        }

        if ( f_mpf_shared_time_info->is_time_available != TIME_AVAILABLE_IN_MW )
        {
            status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
            DIAG_LOG_ERROR(f_time_logging_id, ("TDT Not acquired in MW yet"));
            break;
        }


        if(!(IsLocalTimeValid(*time_to_convert)))
        {
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            DIAG_LOG_ERROR(f_time_logging_id, ("Invalid local time"));
            break;
        }

        DIAG_LOG_INFO(f_time_logging_id, ("local_time[%u] dst_change_timestamp[%u]\n", *time_to_convert,f_mpf_shared_time_info->dst_change_timestamp));
        DIAG_LOG_INFO(f_time_logging_id, ("next_offset[%u] offset[%u]\n", f_mpf_shared_time_info->next_offset,f_mpf_shared_time_info->offset));

        if ( *time_to_convert >= f_mpf_shared_time_info->dst_change_timestamp )
        {
            *time_to_convert = *time_to_convert - f_mpf_shared_time_info->next_offset;
        }
        else
        {
            *time_to_convert = *time_to_convert - f_mpf_shared_time_info->offset;
        }

        DIAG_LOG_INFO(f_time_logging_id, ("time_to_convert %u\n", *time_to_convert));

        status = SYSTEMTIME_STATUS_OK;

    }while(false);

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);
    return (status);
}

/*===========================================================================*/
/**
 * @brief Converts UTC time to local time.
 *
 * This method will convert a UTC time to a local time if possible.
 * This method does not work for times in the past or beyond the end of the next transition
 *
 * @param[in, out] time_to_convert - The time to be converted.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM utcTime is not a valid time.
 * @retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE local time offset not available.
 * @retval #SYSTEMTIME_STATUS_INTERNAL_ERROR API to convert to NDS_TIME failed
 * @retval #SYSTEMTIME_STATUS_LOCAL_TIME_IMPOSSIBLE Core API to convert failed
 */
 /*===========================================================================*/

SYSTEM_STATUS SYSTEMTIME_UtcToLocal(SYSTEMTIME_TIMEDATE *time_to_convert )
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    bool loop_flag = false;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_UtcToLocal");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    do
    {
        if(!f_time_init_counter)
        {
            DIAG_LOG_FATAL(f_time_logging_id, ("time module not initialized"));
            break;
        }

        if(time_to_convert == NULL)
        {
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            DIAG_LOG_ERROR(f_time_logging_id, ("time_to_convert is NULL"));
            break;
        }

        if ( f_mpf_shared_time_info->is_time_available != TIME_AVAILABLE_IN_MW )
        {
            status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
            DIAG_LOG_ERROR(f_time_logging_id, ("TDT Not acquired in MW yet"));
            break;
        }


        DIAG_LOG_INFO(f_time_logging_id, ("local_time[%u] dst_change_timestamp[%u]\n", *time_to_convert,f_mpf_shared_time_info->dst_change_timestamp));
        DIAG_LOG_INFO(f_time_logging_id, ("next_offset[%u] offset[%u]\n", f_mpf_shared_time_info->next_offset,f_mpf_shared_time_info->offset));

        if ( *time_to_convert >= f_mpf_shared_time_info->dst_change_timestamp)
        {
            *time_to_convert = *time_to_convert + f_mpf_shared_time_info->next_offset;
        }
        else
        {
            *time_to_convert = *time_to_convert + f_mpf_shared_time_info->offset;
        }

        DIAG_LOG_INFO(f_time_logging_id, ("local_time %u\n", *time_to_convert));

        status = SYSTEMTIME_STATUS_OK;

    }while(loop_flag);

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);
    return (status);
}

static bool IsLocalTimeValid( SYSTEMTIME_TIMEDATE local_time)
{
    bool ret_value = TRUE;
    LONG offset_difference;
    SYSTEMTIME_TIMEDATE utc_time;

    DIAG_DECLARE_FUNCTION("IsLocalTimeValid");

    offset_difference = f_mpf_shared_time_info->next_offset - f_mpf_shared_time_info->offset;

    if ( offset_difference > 0 )
    {
        utc_time = local_time - f_mpf_shared_time_info->offset;

        if ( ( utc_time >= f_mpf_shared_time_info->dst_change_timestamp) &&
             ( utc_time  < (f_mpf_shared_time_info->dst_change_timestamp + offset_difference) ) )
        {
            ret_value = FALSE;
        }
    }


    DIAG_LOG_INFO(f_time_logging_id, ("IsLocalTimeValid local_time[%u] next_offset[%u] offset[%u] dst_change_timestamp[%u] ret_value[%u]\n",
                 local_time,f_mpf_shared_time_info->next_offset,f_mpf_shared_time_info->offset,
                 f_mpf_shared_time_info->dst_change_timestamp,ret_value));

    return (ret_value);
}

#ifdef TEST_READ_SHARED_MEMORY
void Test_All_Time_Functions()
{
    SYSTEMTIME_TIMEDATE a;
    uint32_t b;
    SYSTEM_STATUS status;

    status = SYSTEMTIME_GetTime(&a);
    printf("[F:%s L:%d %s T:%d] status[%d] time[%d]\n",__FILE__,__LINE__,__FUNCTION__,OSTimeGet(),status,a);
    status = SYSTEMTIME_GetTimeMillis(&a,&b);
    printf("[F:%s L:%d %s T:%d] status[%d] time[%d %d]\n",__FILE__,__LINE__,__FUNCTION__,OSTimeGet(),status,a,b);
    status = SYSTEMTIME_GetLocalTime(&a);
    printf("[F:%s L:%d %s T:%d] status[%d] time[%d]\n",__FILE__,__LINE__,__FUNCTION__,OSTimeGet(),status,a);
}

/* NOTE::::
 * To use this function, the Test_sharedmemoryvalues() must be called in MW process & then call Test_UtcLocal() in app process.
 * Each time you call 1 case in Test_sharedmemoryvalues will be execute. So you should call this 6 times to execute all cases.
 * Using for loop is not possible since we are across 2 processes.
 *
 *
 * USAGE:::::
 * Test_sharedmemoryvalues shall set the test values for offset, next offset & polarity; & set the shared variables
 * accordingly.
 * By giving some input here, we check if the logic of conversion in SYSTEMTIME_UtcToLocal & SYSTEMTIME_LocalToUtc are working
 * correctly.
 */
void Test_UtcLocal(void)
{
    SYSTEMTIME_TIMEDATE local_time,utc_time,input_time;
    static UBYTE indx = 1;
    SYSTEM_STATUS status;

    SYSTEMTIME_Init();

    printf("[F:%s L:%d %s T:%d] \n",__FILE__,__LINE__,__FUNCTION__,OSTimeGet());
        utc_time = 1375198200;
    status= SYSTEMTIME_UtcToLocal(&utc_time);
    printf("[F:%s L:%d %s T:%d] status[%d] indx[%d] in[1375198200] out[%d]\n",__FILE__,__LINE__,__FUNCTION__,OSTimeGet(), status,indx,utc_time);

        local_time = 1375198200;
    status = SYSTEMTIME_LocalToUtc(&local_time);
    printf("[F:%s L:%d %s T:%d] status[%d] indx[%d] in[1375198200] out[%d]\n",__FILE__,__LINE__,__FUNCTION__,OSTimeGet(), status,indx,local_time);

        utc_time = 1388417400;
    status = SYSTEMTIME_UtcToLocal(&utc_time);
    printf("[F:%s L:%d %s T:%d] status[%d] indx[%d] in[1388417400] out[%d]\n",__FILE__,__LINE__,__FUNCTION__,OSTimeGet(), status,indx,utc_time);

        local_time = 1388417400;
    status = SYSTEMTIME_LocalToUtc(&local_time);
    printf("[F:%s L:%d %s T:%d] status[%d] indx[%d] in[1388417400] out[%d]\n",__FILE__,__LINE__,__FUNCTION__,OSTimeGet(), status,indx,local_time);

    indx++;

    SYSTEMTIME_Term();

}
#endif
