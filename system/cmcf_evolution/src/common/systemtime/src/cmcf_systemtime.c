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
* File Name        : cmcf_systemtime.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : Interface related to STB time.
*
******************************************************************************/
/* ANSI includes */
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <errno.h>
#include <stdlib.h>
#include <fcntl.h>

#if defined(ENABLE_ANDROID_SUPPORT) 
#include <sys/stat.h>
#endif

/* General includes */
#include "type.h"
#include "stdbool.h"

/* Intramodule includes */
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemconfig.h"
#include "systemtime.h"
#include "systemtime_internal.h"
#include "systemalarm.h"

/* ULive01131650 */
#define SYSTEMTIME_IS_LEAPYEAR(year) (!((year) % 4) && (((year) % 100) || !((year) % 400)))
#define SYSTEMTIME_DAYS_IN_YEAR(year) (SYSTEMTIME_IS_LEAPYEAR(year) ? 366 : 365)

#define SYSTEMTIME_DAYS_IN_NON_LEAP_YEAR (365)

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

/* Number of milli seconds per second */
#define SYSTEMTIME_MILLISECS_PER_SEC       (1000)

#define SYSTEMTIME_RTC_DEVICE               "/dev/nds/rtc"
#define SYSTEMTIME_MAX_DIFFERENCE_COUNT     (5u)

/* definitions for MJD conversion function */
#define SYSTEMTIME_MJD_FIRSTJAN1900         (15020u) /* MJD for 1 Jan 1900 */
#define SYSTEMTIME_NUM_DAYS_IN_JAN_AND_FEB  (31u + 28u)
#define SYSTEMTIME_NUM_DAYS_IN_FOUR_YEARS   ((365u*4u)+1u)

#define SYSTEMTIME_BCD_MASK                 (0xfU)
#define SYSTEMTIME_BITS_IN_BCD              (4U)
#define SYSTEMTIME_BCD_SHIFT                (SYSTEMTIME_BITS_IN_BCD)
#define SYSTEMTIME_BCD_TENS_SEC             (10U)
#define SYSTEMTIME_BCD_MIN                  (60U)
#define SYSTEMTIME_BCD_TENS_MIN             (600U)
#define SYSTEMTIME_BCD_HOURS                (3600U)
#define SYSTEMTIME_BCD_TENS_HOURS           (36000U)

/* Days in each month for non-leap years and leap years */
static const uint8_t f_days_in_month[2][13] = {
                        { 0u,  31u, 28u, 31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u }, /* Not leap year */
                        { 0u,  31u, 29u, 31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u }  /* Leap year     */
    /*                    -    Jan  Feb  Mar  Apr  May  Jun  Jul  Aug  Sep  Oct  Nov  Dec                     */
};

/* Component id for debug logs */
uint8_t f_time_logging_id;
/* time initialization should happen only once */
static uint8_t f_time_init_counter = 0;

/*global variables*/
uint32_t f_systemtime_timestamp_interval = 0U;
bool f_systemtime_time_set_notification = false;
bool g_notification_thread_exit = false; /*flag to exit notification thread*/
SYSTEMALARM_ALARM_HANDLE f_systemtime_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
uint8_t g_systemtime_offset_filename[SYSTEMTIME_OFFSET_FILENAME_LENGTH];/*time_offset file name*/

extern bool f_systemtime_alarm_set_notification;

/*******************************STATIC FUNCTIONS*******************************/
static SYSTEM_STATUS SYSTEMTIME_InitDiag(void);
static SYSTEM_STATUS SYSTEMTIME_TermDiag(void);

/******************************************************************************/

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

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);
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
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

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

/*
 * @brief : open_time_offset_file
 * Helper Function to SYSTEMTIME_OpenOrCreateTimeFile,
 * To open the time offset file and change the permission if its getting created for
 * the first time.
 * @param[out] offset_file_handle
 */
static void open_time_offset_file(int * offset_file_handle)
{

    *offset_file_handle = open(SYSTEMTIME_OFFSET_FILENAME, (int)((uint32_t)O_WRONLY), (mode_t)((uint32_t)S_IWUSR | (uint32_t)S_IRUSR | (uint32_t)S_IRGRP | (uint32_t)S_IWGRP));

    if(*offset_file_handle == -1)
    {
        *offset_file_handle = open(SYSTEMTIME_OFFSET_FILENAME, (int)((uint32_t)O_CREAT |(uint32_t)O_WRONLY), (mode_t)((uint32_t)S_IWUSR | (uint32_t)S_IRUSR | (uint32_t)S_IRGRP | (uint32_t)S_IWGRP));
        if (*offset_file_handle != -1)
        {
            if(chmod(SYSTEMTIME_OFFSET_FILENAME, (mode_t)((uint32_t)S_IWUSR | (uint32_t)S_IRUSR | (uint32_t)S_IRGRP | (uint32_t)S_IWGRP)) == -1)
            {
                *offset_file_handle = -1;
            }
        }
    }

}

/**
 * @brief Open or create file named by SYSTEMTIME_OFFSET_FILENAME for writing
 * @return Handle to the opened file or -1 for error.
 *
 * Opens or creates the file named by SYSTEMTIME_OFFSET_FILENAME. If creating, the file is padded
 * with bytes of value SYSTEMTIME_FILE_FLAG_NOT_READY.
 */
static int SYSTEMTIME_OpenOrCreateTimeFile(void)
{
    uint8_t padding = SYSTEMTIME_FILE_FLAG_NOT_READY;
    int file_handle;
    off_t size;
    uint32_t ii;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_OpenOrCreateTimeFile");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    open_time_offset_file(&file_handle);
    if(file_handle == -1)
    {
        DIAG_LOG_ERROR(f_time_logging_id,("Failed to open or create the file, errno=%d", errno));
    }
    else
    {
        /* Check if the file has just been created */
        size = lseek(file_handle, 0, SEEK_END);
        if (size == -1)
        {
            DIAG_LOG_ERROR(f_time_logging_id,("lseek failed to get to the end of the file, errno=%d", errno));
            (void)close(file_handle);
            file_handle = -1;
        }

        if (size == 0)
        {
            /* Pad all the bytes to SYSTEMTIME_FILE_FLAG_NOT_READY */
            for(ii = 0u; ii < SYSTEMTIME_TIME_FILE_SIZE; ii += SYSTEMTIME_ENTRY_FLAG_SIZE)
            {
                if (write(file_handle, &padding, SYSTEMTIME_ENTRY_FLAG_SIZE) != (ssize_t)sizeof(uint8_t))
                {
                    DIAG_LOG_ERROR(f_time_logging_id,("Failed to write the padding, errno=%d", errno));
                    (void)close(file_handle);
                    file_handle = -1;
                    break;
                }
            }

            /* Rewind file */
            if(file_handle != -1)
            {
                if (lseek(file_handle, 0, SEEK_SET) == -1)
                {
                    DIAG_LOG_ERROR(f_time_logging_id,("lseek failed to get to the beginning of the file, errno=%d", errno));
                    (void)close(file_handle);
                    file_handle = -1;
                }
            }
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, file_handle);

    return file_handle;
}

/**
 * @brief Read the offsets from Posix time for actual and local time/dates
 * @param[out] offsets Offsets as read from the time_offset file
 * @return Returns one of the following values:
 *         SYSTEMTIME_STATUS_OK, SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE, SYSTEMTIME_STATUS_IO_ERROR,
 *         SYSTEMTIME_STATUS_IO_ERROR
 *
 * This function tries to open the time_offset file and read the actual and
 * local offsets from the Posix time as read by clock_gettime(). The values
 * are returned in the \a offsets struct.
 */
static SYSTEM_STATUS SYSTEMTIME_GetTimeOffsets(SYSTEMTIME_TIME_OFFSETS *offsets)
{
    SYSTEM_STATUS   status = SYSTEMTIME_STATUS_OK;
    int             fd;
    uint8_t         file_entry_to_use;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetTimeOffsets");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    /* Does time file exist? */
    fd = open(SYSTEMTIME_OFFSET_FILENAME, O_RDONLY);
    if (fd == -1)
    {
        if (errno == ENOENT)
        {
            /* File not found */
            DIAG_LOG_INFO(f_time_logging_id, ("Time_offset file not found"));
            status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
        }
        else
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("open(\" %s \") FAILED errno=%i", SYSTEMTIME_OFFSET_FILENAME,errno));
            status = SYSTEMTIME_STATUS_IO_ERROR;
        }
    }
    else
    {
        if (read(fd, &file_entry_to_use, SYSTEMTIME_ENTRY_FLAG_SIZE) == -1)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("Failed to read the entry offset errno=%d", errno));
            status = SYSTEMTIME_STATUS_IO_ERROR;
        }
        else
        {
            if (file_entry_to_use == SYSTEMTIME_FILE_FLAG_NOT_READY)
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("File not ready errno=%d", errno));
                status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
            }
            else
            {
                /* If we are using entry 1 then skip over entry 0 */
                if (file_entry_to_use != 0u)
                {
                    if (lseek(fd, SYSTEMTIME_SECOND_ENTRY_OFFSET, SEEK_SET) == -1)
                    {
                        DIAG_LOG_ERROR(f_time_logging_id, ("Failed to lseek correctly"));
                        status = SYSTEMTIME_STATUS_IO_ERROR;
                    }
                }

                /* If we are after the first entry there is no need to seek as we are already there */
                if (read(fd, &offsets->offset, sizeof(int32_t)) == -1)
                {
                    DIAG_LOG_ERROR(f_time_logging_id, ("Failed to read the utc time offset errno=%d", errno));
                    status = SYSTEMTIME_STATUS_IO_ERROR;
                }
                else
                {
                    if (read(fd, &offsets->local_offset, sizeof(int32_t)) == -1)
                    {
                        DIAG_LOG_ERROR(f_time_logging_id, ("Failed to read the local time offset errno=%d", errno));
                        status = SYSTEMTIME_STATUS_IO_ERROR;
                    }
                }
            }
        }

        (void)close(fd);
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}

/* TODO: Need to modified properly to set RTC time */
#if 0
/**
 * @brief Convert 24-bit BCD Time format to a number of seconds
 * @param[in] bcd - 24 bits representing time in BCD format
 * @retval Number of seconds
 */
static uint32_t SYSTEMTIME_BcdTimeToSeconds(uint32_t bcd)
{
    uint32_t nseconds;

    nseconds = (bcd & SYSTEMTIME_BCD_MASK);
    bcd >>= SYSTEMTIME_BCD_SHIFT;
    nseconds += ((bcd & SYSTEMTIME_BCD_MASK) * SYSTEMTIME_BCD_TENS_SEC);
    bcd >>= SYSTEMTIME_BCD_SHIFT;
    nseconds += ((bcd & SYSTEMTIME_BCD_MASK) * SYSTEMTIME_BCD_MIN);
    bcd >>= SYSTEMTIME_BCD_SHIFT;
    nseconds += ((bcd & SYSTEMTIME_BCD_MASK) * SYSTEMTIME_BCD_TENS_MIN);
    bcd >>= SYSTEMTIME_BCD_SHIFT;
    nseconds += ((bcd & SYSTEMTIME_BCD_MASK) * SYSTEMTIME_BCD_HOURS);
    bcd >>= SYSTEMTIME_BCD_SHIFT;
    nseconds += ((bcd & SYSTEMTIME_BCD_MASK) * SYSTEMTIME_BCD_TENS_HOURS);

    return nseconds;
}

/**
 * @brief Convert a number of seconds to 24-bit BCD Time format
 * @param[in] seconds - number of seconds
 * @retval 24 bits representing time in BCD format
 */
static uint32_t SYSTEMTIME_HoursMinutesSecondsToBcdTime(uint8_t hour, uint8_t minute, uint8_t second)
{
    uint32_t bcd_time;

    bcd_time = ((uint32_t)hour / 10u);
    bcd_time <<= SYSTEMTIME_BCD_SHIFT;
    bcd_time |= ((uint32_t)hour % 10u);
    bcd_time <<= SYSTEMTIME_BCD_SHIFT;
    bcd_time |= ((uint32_t)minute / 10u);
    bcd_time <<= SYSTEMTIME_BCD_SHIFT;
    bcd_time |= ((uint32_t)minute % 10u);
    bcd_time <<= SYSTEMTIME_BCD_SHIFT;
    bcd_time |= ((uint32_t)second / 10u);
    bcd_time <<= SYSTEMTIME_BCD_SHIFT;
    bcd_time |= ((uint32_t)second % 10u);

    return bcd_time;
}

/**
 * @brief Converts a #SYSTEMTIME_CLOCK_CALENDAR struct into the a RTCValue struct.
 *
 * This function will convert a set of clock/calendar values (stored in a
 * #SYSTEMTIME_CLOCK_CALENDAR struct) into a RTCValue struct (Modified Julian Date
 * and UTC as the number of seconds since 00:00:00 on that day).
 *
 * @param[in] clockcalendar - The absolute date and time for conversion.
 * @param[out] rtc_value - The converted date and time.
  */
static void SYSTEMTIME_ConvertClockCalendarToRTCValue(SYSTEMTIME_CLOCK_CALENDAR clockcalendar,
                                                      RTCValue *rtc_value)
{
    uint32_t temp;
    uint16_t year = clockcalendar.year;
    uint8_t month = clockcalendar.month;
    uint8_t day = clockcalendar.day;
    /* This is well tested legacy code. The magic number definitions are unknown. */

    year -= 1900u;
    month--;

    temp = (((month == 0u) || (month == 1u)) ? 1u : 0u);

    rtc_value->MJD =  14956u + (uint32_t)day;
    rtc_value->MJD += ((((uint32_t)year - temp) * 36525u) / 100u); /* 365.25 days a year */
    rtc_value->MJD += ((((uint32_t)month + 2u + (temp * 12u)) * 306001u) / 10000u);

    rtc_value->UTC = SYSTEMTIME_HoursMinutesSecondsToBcdTime(clockcalendar.hour, clockcalendar.minute, clockcalendar.second);
}

/**
 * @brief Converts a RTCValue struct into the #SYSTEMTIME_CLOCK_CALENDAR struct format.
 *
 * This function will convert a RTCValue (UTC/Modified Julien Date) into clock/calendar
 * values. The time and date information is filled into a
 * #SYSTEMTIME_CLOCK_CALENDAR struct.
 *
 * @param[in] rtc_value - The UTC/MJD for conversion.
 * @param[out] clockcalendar - The converted system date/time.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_OUT_OF_RANGE if the supplied date was outside the range #SYSTEMTIME_MIN_YEAR to #SYSTEMTIME_MAX_YEAR.
 */
static SYSTEM_STATUS SYSTEMTIME_ConvertRTCValueToClockCalendar(RTCValue rtc_value,
                                                               SYSTEMTIME_CLOCK_CALENDAR *clockcalendar)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;
    uint32_t mjd = rtc_value.MJD;
    uint32_t temp;
    uint16_t year;
    uint8_t month, day;
    const uint16_t rtc_mthday[] =
      { 31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u, 31u, 29u };
    /*  Mar Apr May Jun Jul Aug Sep Oct Nov Dec Jan Feb */

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_RTCGetClock");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    mjd -= SYSTEMTIME_MJD_FIRSTJAN1900;
    mjd -= SYSTEMTIME_NUM_DAYS_IN_JAN_AND_FEB;        /* adjust to make things easier */

    temp = (mjd / SYSTEMTIME_NUM_DAYS_IN_FOUR_YEARS);
    mjd -= (temp * SYSTEMTIME_NUM_DAYS_IN_FOUR_YEARS);

    if ((year = (uint16_t)(mjd / 365u)) > 3u)
    {
        year = 3u;
    }

    mjd -= ((uint32_t)year * 365u);

    year += (uint16_t)(temp * 4u);

    for (temp = 0u; temp < 12u; temp++)
    {
        if (mjd < rtc_mthday[temp])
        {
            break;
        }
        else
        {
            mjd -= rtc_mthday[temp];
        }
    }

    day = (uint8_t)(mjd + 1u);
    if ((temp += 3u) > 12u)
    {
        temp -= 12u;
        year++;
    }

    month = (uint8_t)temp;

    year += 1900u;

    if ((year < SYSTEMTIME_MIN_YEAR) || (year > SYSTEMTIME_MAX_YEAR))
    {
        DIAG_LOG_WARN(f_time_logging_id, ("Calculated date is out-of-range"));
        status = SYSTEMTIME_STATUS_OUT_OF_RANGE;
    }
    else
    {
        clockcalendar->year = year;
        clockcalendar->month = month;
        clockcalendar->day = day;

        /* convert the UTC in BCD format to a binary format */
        temp = SYSTEMTIME_BcdTimeToSeconds(rtc_value.UTC);
        clockcalendar->hour     = (uint8_t)(temp / SYSTEMTIME_SECS_IN_HOUR);
        temp                    %= SYSTEMTIME_SECS_IN_HOUR;
        clockcalendar->minute   = (uint8_t)(temp / SYSTEMTIME_SECS_IN_MIN);
        temp                    %= SYSTEMTIME_SECS_IN_MIN;
        clockcalendar->second   = (uint8_t)temp;
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}

/**
 * @brief Converts a RTCValue struct into a #SYSTEMTIME_TIMEDATE timestamp value.
 *
 * This function will convert a RTCValue (UTC/Modified Julien Date) into a
 * #SYSTEMTIME_TIMEDATE timestamp value that takes up less memory and is easier
 * to perform calculations on.
 *
 * @param[in] rtc_value - The UTC/MJD for conversion.
 * @param[out] systemtime - The converted system date/time.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_OUT_OF_RANGE if the supplied date was outside the range #SYSTEMTIME_MIN_YEAR to #SYSTEMTIME_MAX_YEAR.
 * @retval #SYSTEMTIME_STATUS_TIME_INVALID if the #SYSTEMTIME_CLOCK_CALENDAR struct calculated from systemtime contained an invalid date or time.
 */
static SYSTEM_STATUS SYSTEMTIME_ConvertRTCValueToTimeDate(RTCValue rtc_value,
                                                          SYSTEMTIME_TIMEDATE *systemtime)
{
    SYSTEM_STATUS status;
    SYSTEMTIME_CLOCK_CALENDAR clockcalendar;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_RTCGetClock");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    status = SYSTEMTIME_ConvertRTCValueToClockCalendar(rtc_value, &clockcalendar);
    if (status == SYSTEMTIME_STATUS_OK)
    {
        status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&clockcalendar, systemtime);
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}

/**
 * @brief Converts a #SYSTEMTIME_TIMEDATE value into the a RTCValue struct.
 *
 * This function will convert #SYSTEMTIME_TIMEDATE value into a RTCValue struct
 * (Modified Julian Date and UTC as the number of seconds since 00:00:00
 * on that day).
 *
 * @param[in] systemtime - The absolute date and time for conversion.
 * @param[out] rtc_value - The converted date and time.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_OUT_OF_RANGE if the supplied date was outside the range #SYSTEMTIME_MIN_YEAR to #SYSTEMTIME_MAX_YEAR.
 */
static SYSTEM_STATUS SYSTEMTIME_ConvertTimeDateToRTCValue(SYSTEMTIME_TIMEDATE systemtime,
                                                          RTCValue *rtc_value)
{
    SYSTEM_STATUS status;
    SYSTEMTIME_CLOCK_CALENDAR clockcalendar;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_RTCGetClock");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    status = SYSTEMTIME_ConvertTimeDateToClockCalendar(systemtime, &clockcalendar);
    if (status == SYSTEMTIME_STATUS_OK)
    {
        SYSTEMTIME_ConvertClockCalendarToRTCValue(clockcalendar, rtc_value);
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}

/**
 * @brief Gets the UTC time from the RTC device.
 * @param[out] utc_time UTC date/time retrieved from the RTC device.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE if there is no RTC device.
 * @retval #SYSTEMTIME_STATUS_IO_ERROR if there was an internal IO error.
 */
static SYSTEM_STATUS SYSTEMTIME_RTCGetClock(uint32_t *utc_time)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;
    int           fd;
    RTCValue      rtc_value;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_RTCGetClock");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    fd = open(SYSTEMTIME_RTC_DEVICE, O_RDONLY);
    if (fd == -1)
    {
        DIAG_LOG_INFO(f_time_logging_id, ("Could not open RTC device, errno %d", errno));
        status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    }
    else
    {
        if (ioctl(fd, RTC_GET_CLOCK, &rtc_value) == -1)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("Failed to get time from RTC device with errno %d", errno));
            status = SYSTEMTIME_STATUS_IO_ERROR;
        }
        else
        {
            /* Check if the UTC time is in a valid range (year 1970-2100).
               This is already checked by the following function. */
            status = SYSTEMTIME_ConvertRTCValueToTimeDate(rtc_value, utc_time);
            if (status != SYSTEMTIME_STATUS_OK)
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_ConvertRTCValueToClockCalendar() FAILED with status 0x%x", status));
                status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
            }
        }

        (void)close(fd);
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}


/**
 * @brief Sets the UTC time of the RTC device.
 * @param[in] utc_time UTC time to set in the RTC device.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE if there is no RTC device.
 * @retval #SYSTEMTIME_STATUS_IO_ERROR if there was an internal IO error.
 */
static SYSTEM_STATUS SYSTEMTIME_RTCSetClock(uint32_t utc_time)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;
    int           fd;
    RTCValue      rtc_value;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_RTCSetClock");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    fd = open(SYSTEMTIME_RTC_DEVICE, O_RDONLY);
    if (fd == -1)
    {
        DIAG_LOG_INFO(f_time_logging_id, ("Could not open RTC device, errno %d", errno));
        status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    }
    else
    {
        /* Get the current date */
        status = SYSTEMTIME_ConvertTimeDateToRTCValue(utc_time, &rtc_value);
        if (status != SYSTEMTIME_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_ConvertTimeDateToRTCValue() failed with status 0x%x", status));
            status = SYSTEMTIME_STATUS_IO_ERROR;
        }
        else
        {
            if (ioctl(fd, RTC_SET_CLOCK, &rtc_value) == -1)
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("Failed to get time from RTC device with errno %d", errno));
                status = SYSTEMTIME_STATUS_IO_ERROR;
            }
        }

        (void)close(fd);
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}
#endif /* 0 */

/** @link SYSTEMTIME_GetDifference SYSTEMTIME_GetDifference @endlink */
SYSTEM_STATUS SYSTEMTIME_GetDifference(SYSTEMTIME_TIMEDATE systemtime1,
                                       SYSTEMTIME_TIMEDATE systemtime2,
                                       int32_t *difference)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetDifference");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if (difference == NULL)
    {
        DIAG_LOG_ERROR(f_time_logging_id,("difference == NULL pointer"));
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    /* Check for out-of-range result. */
    else if ( ((systemtime2 > systemtime1) && ((systemtime2 - systemtime1) > (SYSTEMTIME_TIMEDATE)SYSTEMTIME_MAX))
              || ((systemtime2 < systemtime1) && ((systemtime1 - systemtime2) > (SYSTEMTIME_TIMEDATE)SYSTEMTIME_MAX)) )
    {
        DIAG_LOG_WARN(f_time_logging_id,("Calculated difference exceeds +/-LONG_MAX"));
        status = SYSTEMTIME_STATUS_OUT_OF_RANGE;
    }
    else
    {
        *difference = ((int32_t)systemtime2 - (int32_t)systemtime1);
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}

/** @link SYSTEMTIME_GetLocalTimeOffset SYSTEMTIME_GetLocalTimeOffset @endlink */
SYSTEM_STATUS SYSTEMTIME_GetLocalTimeOffset(int32_t *offset_secs)
{
    SYSTEM_STATUS           status = SYSTEMTIME_STATUS_OK;
    SYSTEMTIME_TIME_OFFSETS offsets = { 0 };
    SYSTEM_STATUS           gettime_status;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetLocalTimeOffset");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if (offset_secs == NULL)
    {
        DIAG_LOG_ERROR(f_time_logging_id,("offset_secs == NULL pointer"));
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    else
    {
        gettime_status = SYSTEMTIME_GetTimeOffsets(&offsets);
        if (gettime_status != SYSTEMTIME_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id,("SYSTEMTIME_GetTimeOffsets()=0x%08x FAILED", gettime_status));
            status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
        }
        else
        {
            *offset_secs = offsets.local_offset;
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}

/** @link SYSTEMTIME_SetFutureOffset SYSTEMTIME_SetFutureOffset @endlink */
SYSTEM_STATUS SYSTEMTIME_SetFutureOffset(const SYSTEMTIME_CLOCK_CALENDAR *time_of_change,
                                         int32_t offset_secs)
{
    SYSTEM_STATUS       status;
    int                 file_handle = -1;
    SYSTEMTIME_TIMEDATE td = 0u;
    off_t               entry_offset;
    static uint8_t      s_file_entry_to_use = 0u;
    static SYSTEMTIME_TIMEDATE  s_time_of_change = 0u;
    static int32_t              s_offset_secs = 0;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_SetFutureOffset");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    /* Check parameters */
    if(time_of_change == NULL)
    {
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    else
    {
        status = SYSTEMTIME_ConvertClockCalendarToTimeDate(time_of_change, &td);
    }

    if ((status == SYSTEMTIME_STATUS_OK) &&
        ((td != s_time_of_change) ||
         (offset_secs != s_offset_secs)))
    {
        s_time_of_change = td;
        s_offset_secs = offset_secs;

        /* Open the time file */
        file_handle = SYSTEMTIME_OpenOrCreateTimeFile();
        if (file_handle == -1)
        {
            DIAG_LOG_ERROR(f_time_logging_id,("Could not open time_offset file for writing"));
            status = SYSTEMTIME_STATUS_IO_ERROR;
        }
        else/* Write the entry */
        {
            entry_offset = (s_file_entry_to_use == 0u) ? SYSTEMTIME_FUTURE_FIRST_ENTRY_OFFSET : SYSTEMTIME_FUTURE_SECOND_ENTRY_OFFSET;
            if (lseek(file_handle, entry_offset, SEEK_SET) == -1)
            {
                DIAG_LOG_ERROR(f_time_logging_id,("lseek failed to get to entry offset, errno=%d", errno));
                status = SYSTEMTIME_STATUS_IO_ERROR;
            }

            if (status == SYSTEMTIME_STATUS_OK)
            {
                if (write(file_handle, &td, sizeof(SYSTEMTIME_TIMEDATE)) != (ssize_t)sizeof(SYSTEMTIME_TIMEDATE))
                {
                    DIAG_LOG_ERROR(f_time_logging_id,("Failed to write the time of change, errno=%d", errno));
                    status = SYSTEMTIME_STATUS_IO_ERROR;
                }
                else if (write(file_handle, &offset_secs, sizeof(int32_t)) != (ssize_t)sizeof(int32_t))
                {
                    DIAG_LOG_ERROR(f_time_logging_id,("Failed to write the future offset, errno=%d", errno));
                    status = SYSTEMTIME_STATUS_IO_ERROR;
                }
                else if (lseek(file_handle, SYSTEMTIME_FUTURE_FLAG_OFFSET, SEEK_SET) == -1)
                {
                    DIAG_LOG_ERROR(f_time_logging_id,("lseek failed to get back to SYSTEMTIME_FUTURE_FLAG_OFFSET, errno=%d", errno));
                    status = SYSTEMTIME_STATUS_IO_ERROR;
                }
                else if (write(file_handle, &s_file_entry_to_use, SYSTEMTIME_ENTRY_FLAG_SIZE) != (ssize_t)SYSTEMTIME_ENTRY_FLAG_SIZE)
                {
                    DIAG_LOG_ERROR(f_time_logging_id,("failed to write the flag byte, errno=%d", errno));
                    status = SYSTEMTIME_STATUS_IO_ERROR;
                }
                else
                {
                    status = SYSTEMTIME_STATUS_OK;
                    s_file_entry_to_use = (s_file_entry_to_use == 0u) ? 1u : 0u;
                }
            }

            (void)close(file_handle);
        }
    }
    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}

/** @link SYSTEMTIME_SetTime SYSTEMTIME_SetTime @endlink */
SYSTEM_STATUS SYSTEMTIME_SetTime(const SYSTEMTIME_CLOCK_CALENDAR *utc_time, int32_t local_offset)
{
    SYSTEM_STATUS               status = SYSTEMTIME_STATUS_INVALID_PARAM;
    SYSTEMTIME_TIMEDATE         systemtime;
    struct timespec             ts;
    int32_t                     utc_offset = 0;
    int                         fd = -1;
    static uint8_t              file_entry_to_use = 0u;
    SYSTEMTIME_TIME_OFFSETS     offsets;
    bool                        read_offset_from_file = true;
    bool                        update_file = false;
    int32_t                     utc_offset_to_write = 0;
    uint32_t                    utc_time_from_rtc;
    int32_t                     drift = 0;
    /* number of consecutive times a positive difference of one second is
       observed between the offset saved in the time offset file and the offset
       re-calculated between the POSIX time and the UTC time supplied by SIM */
    static uint8_t nconsecutive_positive_diff = 0u;
    /* number of consecutive times a negative difference of one second is
       observed between the offset saved in the time offset file and the offset
       re-calculated between the POSIX time and the UTC time supplied by SIM */
    static uint8_t nconsecutive_negative_diff = 0u;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_SetTime");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if (utc_time != NULL)
    {
        if (SYSTEMTIME_STATUS_OK != SYSTEMTIME_GetTimeOffsets(&offsets))
        {
            read_offset_from_file = false;
        }

        status = SYSTEMTIME_ConvertClockCalendarToTimeDate(utc_time, &systemtime);
        if (status != SYSTEMTIME_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_ConvertClockCalendarToTimeDate()=0x%08x FAILED", status));
        }
        else
        {
            (void)clock_gettime(CLOCK_REALTIME, &ts);
            /* tv_sec may be signed or unsigned, hence the cast */
            utc_offset = (int32_t)systemtime - (int32_t)ts.tv_sec;

            /* Set the time if there is no time file */
            if (false == read_offset_from_file)
            {
                nconsecutive_positive_diff = 0U;
                nconsecutive_negative_diff = 0U;
                utc_offset_to_write = utc_offset;
                update_file = true;
            }
            else
            {
                if(SYSTEMTIME_INVALID_LOCAL_OFFSET != local_offset)
                {
                    /* Update the time offset file if the local time offset is being
                       changed */
                    if (local_offset != offsets.local_offset)
                    {
                        update_file = true;
                    }
                }
                /* Let's set utc_offset_to_write to the current value in the file.
                   It will be updated if necessary */
                utc_offset_to_write = offsets.offset;

                drift = utc_offset - offsets.offset;
                /* If the absolute value of the difference between the offsets
                   is two seconds or more, SYSTEMTIME shall update the offset
                   in the time offset file immediately. */
                if (abs((int)(drift)) > 1)
                {
                    nconsecutive_positive_diff = 0U;
                    nconsecutive_negative_diff = 0U;
                    utc_offset_to_write = utc_offset;
                    update_file = true;
                }
                else if (drift == 1)
                {
                    nconsecutive_positive_diff++;
                    nconsecutive_negative_diff = 0U;
                }
                else if (drift == -1)
                {
                    nconsecutive_negative_diff++;
                    nconsecutive_positive_diff = 0U;
                }
                else
                {
                    /* same values, clear the counts */
                    nconsecutive_positive_diff = 0U;
                    nconsecutive_negative_diff = 0U;
                }

                /* SYSTEMTIME shall maintain a count of how many consecutive
                   times a positive difference of one second has been observed
                   and a count of how many consecutive times a negative
                   difference of one second is observed. If either of these two
                   counts reaches 5, SYSTEMTIME shall update the offset in the
                   time offset file and shall clear the counts. */
                if ((nconsecutive_positive_diff >= SYSTEMTIME_MAX_DIFFERENCE_COUNT) ||
                            (nconsecutive_negative_diff >= SYSTEMTIME_MAX_DIFFERENCE_COUNT))
                {
                    nconsecutive_positive_diff = 0U;
                    nconsecutive_negative_diff = 0U;
                    utc_offset_to_write = utc_offset;
                    update_file = true;
                }
            }

            /* Set the time if there is no time file, or if the values from the
               time file are different to those calculated */
            if (update_file == true)
            {
#if 0
                /* If an RTC device is present SYSTEMTIME shall read the RTC time
                   and correct it if it differs more than 2 seconds from the time
                   received from SIM. */
                if (SYSTEMTIME_RTCGetClock(&utc_time_from_rtc) == SYSTEMTIME_STATUS_OK)
                {
                    if (abs((int)((int32_t)utc_time_from_rtc - (int32_t)systemtime)) > 2)
                    {

                        status = SYSTEMTIME_RTCSetClock(systemtime);
                        if (status != SYSTEMTIME_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_RTCSetClock() FAILED with status 0x%x", status));
                            status = SYSTEMTIME_STATUS_IO_ERROR;
                        }
                    }
                }
#endif /* 0 */

                fd = SYSTEMTIME_OpenOrCreateTimeFile();
                if (fd == -1)
                {
                    DIAG_LOG_ERROR(f_time_logging_id, ("Could not open time_offset file for writing"));
                    status = SYSTEMTIME_STATUS_IO_ERROR;
                }

                if (status == SYSTEMTIME_STATUS_OK)
                {
                    /* Skip to the correct entry */
                    if (file_entry_to_use == 0u)
                    {
                        /* Seek to the first entry */
                        if (lseek(fd, SYSTEMTIME_FIRST_ENTRY_OFFSET, SEEK_SET) == -1)
                        {
                            DIAG_LOG_ERROR(f_time_logging_id, ("lseek failed to get to SYSTEMTIME_FIRST_ENTRY_OFFSET, errno=%d", errno));
                            status = SYSTEMTIME_STATUS_IO_ERROR;
                        }
                    }
                    else
                    {
                        if (lseek(fd, SYSTEMTIME_SECOND_ENTRY_OFFSET, SEEK_SET) == -1)
                        {
                            DIAG_LOG_ERROR(f_time_logging_id, ("lseek failed to get to SYSTEMTIME_SECOND_ENTRY_OFFSET, errno=%d", errno));
                            status = SYSTEMTIME_STATUS_IO_ERROR;
                        }
                    }

                    if (status == SYSTEMTIME_STATUS_OK)
                    {
                        if (write(fd, &utc_offset_to_write, sizeof(int32_t)) != (ssize_t)sizeof(int32_t))
                        {
                            DIAG_LOG_ERROR(f_time_logging_id, ("Write failed to write the utc offset, errno=%d", errno));
                            status = SYSTEMTIME_STATUS_IO_ERROR;
                        }
                        else if (SYSTEMTIME_INVALID_LOCAL_OFFSET != local_offset)
                        {
                            if(write(fd, &local_offset, sizeof(int32_t)) != (ssize_t)sizeof(int32_t))
                            {
                                DIAG_LOG_ERROR(f_time_logging_id, ("Write failed to write the local offset, errno=%d", errno));
                                status = SYSTEMTIME_STATUS_IO_ERROR;
                            }
                        }
                        else
                        {
                            /*in case new value of local offset is invalid value, write the previous value of local offset*/
                            if(write(fd, &(offsets.local_offset), sizeof(int32_t)) != (ssize_t)sizeof(int32_t))
                            {
                                DIAG_LOG_ERROR(f_time_logging_id, ("Write failed to write the local offset, errno=%d", errno));
                                status = SYSTEMTIME_STATUS_IO_ERROR;
                            }
                        }

                        if (status == SYSTEMTIME_STATUS_OK)
                        {
                            if (lseek(fd, 0, SEEK_SET) == -1)
                            {
                                DIAG_LOG_ERROR(f_time_logging_id, ("lseek failed to get back to the beginning of the file, errno=%d", errno));
                                status = SYSTEMTIME_STATUS_IO_ERROR;
                            }
                            else if (write(fd, &file_entry_to_use, SYSTEMTIME_ENTRY_FLAG_SIZE) != (ssize_t)SYSTEMTIME_ENTRY_FLAG_SIZE)
                            {
                                DIAG_LOG_ERROR(f_time_logging_id, ("Write failed to write the entry to use byte, errno=%d", errno));
                                status = SYSTEMTIME_STATUS_IO_ERROR;
                            }
                            else
                            {
                                status = SYSTEMTIME_STATUS_OK;
                            }
                        }
                    }

                    /* Finally set the flag so that the next update is put in the other entry */
                    if (file_entry_to_use != 0u)
                    {
                        file_entry_to_use = 0u;
                    }
                    else
                    {
                        file_entry_to_use = 1u;
                    }

                    (void)close(fd);

                }

                if(SYSTEMTIME_STATUS_OK==status)
                {
                   DIAG_LOG_MIL(f_time_logging_id,("Time has been updated to (Year:Month:Day:Hour:Min:Sec) %d:%d:%d:%d:%d:%d",
                                     utc_time->year,utc_time->month,utc_time->day,utc_time->hour,utc_time->minute,utc_time->second));

                    f_systemtime_time_set_notification = true;
                }

            }
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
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
 * \retval #SYSTEMTIME_STATUS_IO_ERROR if there was an internal IO error.
 * \retval #SYSTEMTIME_STATUS_INTERNAL_ERROR if there was
 *                                           an unspecified internal error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetTime (
                        SYSTEMTIME_TIMEDATE * systemtime )
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;
    ULONG         ansi_time_t = 0;
    NDS_TIME      nds_time;
    bool          flag = false;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetTime");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    do
    {
        if(!f_time_init_counter)
        {
            status = SYSTEMTIME_STATUS_FAILED;
            DIAG_LOG_INFO(f_time_logging_id, ("time module not initialized"));
            break;
        }

        if(NULL == systemtime)
        {
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            DIAG_LOG_ERROR(f_time_logging_id, ("Invalid input"));
            break;
        }

        status = APIGetUtcNdsCurrentTime(&nds_time);
        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("APIGetUtcNdsCurrentTime Failed status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        status = APINdsTimeToAnsiTimeType(&nds_time, &ansi_time_t);
        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("APINdsTimeToAnsiTimeType Failed status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        *systemtime = ansi_time_t;
        DIAG_LOG_INFO(f_time_logging_id, ("Time Sec %u status = %x", ansi_time_t));

        status = SYSTEMTIME_STATUS_OK;

        DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    }while(flag);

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
 * \retval #SYSTEMTIME_STATUS_IO_ERROR if there was an internal IO error.
 * \retval #SYSTEMTIME_STATUS_INTERNAL_ERROR if there was
 *                                           an unspecified internal error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetTimeMillis (
                        SYSTEMTIME_TIMEDATE * systemtime,
                        uint32_t * milliseconds )
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;
    ULONG         ansi_time_t = 0;
    ULONG         time_in_ms = 0;
    USHORT        date = 0;
    NDS_TIME      nds_time;
    bool          flag = false;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetTimeMillis");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    do
    {
        if(!f_time_init_counter)
        {
            status = SYSTEMTIME_STATUS_FAILED;
            DIAG_LOG_INFO(f_time_logging_id, ("time module not initialized"));
            break;
        }

        if((NULL == systemtime) || (NULL == milliseconds))
        {
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            DIAG_LOG_ERROR(f_time_logging_id, ("Invalid input"));
            break;
        }

        status = APIGetUtcNdsCurrentTime(&nds_time);
        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("APIGetUtcNdsCurrentTime Failed status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        status = APINdsTimeToAnsiTimeType(&nds_time, &ansi_time_t);
        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("APINdsTimeToAnsiTimeType Failed status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        status = APIGetUtcNdsCurrentTimeInMs(&date, &time_in_ms);
        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("Get Time in MS Failed status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        *systemtime = (SYSTEMTIME_TIMEDATE)ansi_time_t;

        *milliseconds = (time_in_ms % SYSTEMTIME_MILLISECS_PER_SEC);
        DIAG_LOG_INFO(f_time_logging_id, ("Time Sec %u Milli %u status = %x", ansi_time_t, time_in_ms));

        status = SYSTEMTIME_STATUS_OK;

        DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    }while(flag);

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
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;
    ULONG         ansi_time_t = 0;
    NDS_TIME      nds_time;
    bool          flag = false;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetLocalTime");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    do
    {
        if(!f_time_init_counter)
        {
            status = SYSTEMTIME_STATUS_FAILED;
            DIAG_LOG_INFO(f_time_logging_id, ("time module not initialized"));
            break;
        }

        if (NULL == systemtime)
        {
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            DIAG_LOG_ERROR(f_time_logging_id, ("Invalid input"));
            break;
        }

        status = APIGetLocalNdsCurrentTime(&nds_time);
        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("APIGetUtcNdsCurrentTime Failed status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        status = APINdsTimeToAnsiTimeType(&nds_time, &ansi_time_t);
        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("APINdsTimeToAnsiTimeType Failed status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        *systemtime = ansi_time_t;
        DIAG_LOG_INFO(f_time_logging_id, ("Time Sec %u status = %x", ansi_time_t));

        status = SYSTEMTIME_STATUS_OK;

        DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    }while(flag);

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

/*===========================================================================*/
/** ULive01131650
 * \brief Converts local time to UTC time.
 *
 *
 * \param[in, out] time_to_convert - The time to be converted.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_TIME_INVALID utcTime is not a valid time.
 * \retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE local time offset not available.
 * \retval #SYSTEMTIME_STATUS_INTERNAL_ERROR
 *         If failed to convert to UTC time
 * \retval #SYSTEMTIME_STATUS_LOCAL_TIME_IMPOSSIBLE
 *         local time does not exist because of a daylight saving change.
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_LocalToUtc(SYSTEMTIME_TIMEDATE *time_to_convert)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;
    NDS_TIME nds_time;
    bool     flag = false;
    ULONG l_time_to_convert = 0;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_LocalToUtc");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    do
    {
        if(!f_time_init_counter)
        {
            DIAG_LOG_INFO(f_time_logging_id, ("time module not initialized"));
            break;
        }
        if (time_to_convert == NULL)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("time == NULL pointer"));
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            break;
        }

        l_time_to_convert = (ULONG) *time_to_convert;

        status = APIAnsiTimeTypeToNdsTime(&l_time_to_convert , &nds_time);

        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("APIConvertLocalTimeToUtcTime fails status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        status = APIConvertLocalTimeToUtcTime(&nds_time);
        if (status == LOCAL_TIME_NON_EXISTENT)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("Local time doesn't exist"));
            status = SYSTEMTIME_STATUS_LOCAL_TIME_IMPOSSIBLE;
            break;
        }
        else if (status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("APIConvertLocalTimeToUtcTime fails status = %u", status));
            status = SYSTEMTIME_STATUS_LOCAL_TIME_IMPOSSIBLE;
            break;
        }
        else
        {
            status = APINdsTimeToAnsiTimeType(&nds_time, &l_time_to_convert);

            if (status != OK)
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("APINdsTimeToAnsiTimeType fails status = %u", status));
                status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
                break;
            }
            *time_to_convert = (SYSTEMTIME_TIMEDATE) l_time_to_convert;
        }

        status = SYSTEMTIME_STATUS_OK;
    }while(flag);

    DIAG_LOG_FN_EXIT(f_time_logging_id,status);

    return(status);
}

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
    SYSTEM_STATUS sysconf_status;
    SYSTEMCONFIG_HANDLE cfg_file_handle;
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;
    uint32_t maximum_length = SYSTEMTIME_OFFSET_FILENAME_LENGTH;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_Init");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if(!f_time_init_counter)
    {
        (void)SYSTEMTIME_InitDiag();

        sysconf_status = SYSTEMCONFIG_OpenFile(SYSTEMTIME_CONFIG_FILENAME,
                                           &cfg_file_handle);
        if (SYSTEMCONFIG_STATUS_OK != sysconf_status)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("Could not open SYSTEMTIME config file, sysconf_status=0X%08x", sysconf_status));
            status = SYSTEMTIME_STATUS_FAILED;
        }
        else
        {
            sysconf_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                          "SYSTEMTIME_CONFIGURATION",
                                                          "SYSTEMTIME_TIMESTAMP_INTERVAL",
                                                          &f_systemtime_timestamp_interval);
            if (sysconf_status != SYSTEMCONFIG_STATUS_OK)
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME config file could not be read (SYSTEMTIME_TIMESTAMP_INTERVAL), sysconf_status=0X%08x", sysconf_status));
                status = SYSTEMTIME_STATUS_FAILED;
            }
            else
            {
                sysconf_status = SYSTEMCONFIG_GetStringValue(cfg_file_handle,
                                                           (char*)"SET_TIMEOFFSET_FILE_PATH",
                                                           (char*)"DEFAULT_TIMEOFFSET_FILE_PATH",
                                                           (uint32_t*)&maximum_length,
                                                           (char*)g_systemtime_offset_filename);
                if (sysconf_status != SYSTEMCONFIG_STATUS_OK)
                {
                    DIAG_LOG_ERROR(f_time_logging_id,("SYSTEMTIME config file could not be read (DEFAULT_TIMEOFFSET_FILE_PATH), sysconf_status=0X%08x", sysconf_status));
                    status = SYSTEMTIME_STATUS_FAILED;
                }
            }

            SYSTEMCONFIG_CloseFile(cfg_file_handle);

            if(SYSTEMTIME_STATUS_OK == status)
            {
                g_notification_thread_exit = false;
                status = SYSTEMTIME_InitNotifications();
                if (status != SYSTEMTIME_STATUS_OK)
                {
                    DIAG_LOG_ERROR(f_time_logging_id,("SYSTEMTIME_InitNotifications()=0x%08x FAILED", status));
                }
                else
                {
                    f_time_init_counter++;
                }
            }
        }
    }
    else
    {
        f_time_init_counter++;
    }

    return status;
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
        g_notification_thread_exit = true;
        (void)SYSTEMTIME_TermNotifications();
        (void)SYSTEMTIME_TermDiag();
        if(f_systemtime_alarm_set_notification == true)
        {
            (void)SYSTEMALARM_Cancel(f_systemtime_alarm_handle);
        }
    }

    return (SYSTEMTIME_STATUS_OK);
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
    NDS_TIME nds_time;
    bool     flag = false;
    ULONG l_time_to_convert = 0;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_UtcToLocal");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    do
    {
        if(!f_time_init_counter)
        {
            DIAG_LOG_INFO(f_time_logging_id, ("time module not initialized"));
            break;
        }

        if (time_to_convert == NULL)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("time == NULL pointer"));
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            break;
        }

        l_time_to_convert = (ULONG) *time_to_convert;

        status = APIAnsiTimeTypeToNdsTime(&l_time_to_convert, &nds_time);

        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("APIConvertLocalTimeToUtcTime fails status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        status = APIConvertUtcTimeToLocalTime(&nds_time);
        if (status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("APIConvertLocalTimeToUtcTime fails status = %u", status));
            status = SYSTEMTIME_STATUS_LOCAL_TIME_IMPOSSIBLE;
            break;
        }
        else
        {
            status = APINdsTimeToAnsiTimeType(&nds_time, &l_time_to_convert);

            if (status != OK)
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("APINdsTimeToAnsiTimeType fails status = %u", status));
                status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
                break;
            }

            *time_to_convert = (SYSTEMTIME_TIMEDATE) l_time_to_convert;

        }

        status = SYSTEMTIME_STATUS_OK;
    }while(flag);

    DIAG_LOG_FN_EXIT(f_time_logging_id,status);

    return(status);
}

/*===========================================================================*/
/**
 * @brief Add system time in the debug string.
 *
 * This method will Date/time in the given buffer
 *
 * @param[in] systemtime - Time to be added it Dtae/time format.
 * @param[in] buffer - buffer to fill the data.
 * @param[in] size - Size to be add.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM utcTime is not a valid time.
 */
 /*===========================================================================*/
 SYSTEM_STATUS SYSTEMTIME_DebugString(SYSTEMTIME_TIMEDATE systemtime,
                                     char *buffer,
                                     int32_t *size)
{
    SYSTEM_STATUS               status = SYSTEMTIME_STATUS_OK;
    SYSTEMTIME_CLOCK_CALENDAR   clock_calendar;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_DebugString");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if ((buffer == NULL) || (size == NULL))
    {
        DIAG_LOG_ERROR(f_time_logging_id,("SYSTEMTIME_DebugString(buffer=0x%p, size=0x%p): NULL pointer", buffer, size));
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    else if (*size < SYSTEMTIME_MIN_STRING_BUFFER_SIZE)
    {
        DIAG_LOG_ERROR(f_time_logging_id,("SYSTEMTIME_DebugString(size=%i): Too small. Min 'size' = %i defined in SYSTEMTIME_MIN_STRING_BUFFER_SIZE" , *size, SYSTEMTIME_MIN_STRING_BUFFER_SIZE));
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    else
    {
        if((status = SYSTEMTIME_ConvertTimeDateToClockCalendar(systemtime, &clock_calendar)) == SYSTEMTIME_STATUS_OK)
        {
            (void)sprintf(buffer, "%02d/%02d/%04d %02d:%02d:%02d",
                        clock_calendar.day,
                        clock_calendar.month,
                        clock_calendar.year,
                        clock_calendar.hour,
                        clock_calendar.minute,
                        clock_calendar.second);

            *size = SYSTEMTIME_MIN_STRING_BUFFER_SIZE;
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id,status);

    return status;
}

/*===========================================================================*/
/**
 * \brief Convert Systemtime to clock calender format.
 * This function converts timestamp to human date
 * Example: unix timestamp = 1595996892, human date=29/07/2020 09:59:37
 *
 * @param[in] size - Size to be add.
 * @param[out] timeBuffer - buffer to fill the data.
 *  timeBuffer=Human readable format- on success (Ex-29/07/2020 09:59:37)
 *  timeBuffer=Time_Not_Available   - Error while getting system time
 *  timeBuffer=Time_Convert_Failed  - Error while converting time
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM if size is very small and timebuffer is NULL.
 * @retval #SYSTEMTIME_STATUS_FAILURE if system time is not retrived.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetClockCalenderStr(int32_t size,char* timeBuffer)
{
    SYSTEM_STATUS               status      = SYSTEMTIME_STATUS_FAILED;
    SYSTEMTIME_TIMEDATE         system_time = SYSTEMTIME_TIMEDATE_INVALID;
    uint32_t                    milliseconds = 0;
    SYSTEMTIME_CLOCK_CALENDAR   clockcalendar;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetClockCalenderStr");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if(timeBuffer == NULL)
    {
        DIAG_LOG_ERROR(f_time_logging_id,("(buffer=0x%p): NULL pointer", timeBuffer));
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    else if (size < SYSTEMTIME_MILLI_STRING_BUFFER_SIZE)
    {
        DIAG_LOG_ERROR(f_time_logging_id,("(size=%i): Too small. Min 'size' = %i defined in SYSTEMTIME_MILLI_STRING_BUFFER_SIZE" ,size, SYSTEMTIME_MILLI_STRING_BUFFER_SIZE));
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    else
    {
        if(SYSTEMTIME_STATUS_OK!=SYSTEMTIME_GetTimeMillis(&system_time, &milliseconds))
        {
            DIAG_LOG_ERROR(f_time_logging_id,("Failed to get System time"));
            snprintf(timeBuffer,size,"%s","Time_Not_Available");
        }
        else if(SYSTEMTIME_STATUS_OK!=SYSTEMTIME_ConvertTimeDateToClockCalendar(system_time, &clockcalendar))
        {
            DIAG_LOG_ERROR(f_time_logging_id,("Failed to convert time to clock calendar format"));
            snprintf(timeBuffer,size,"%s","Time_Convert_Failed");
        }
        else
        {
            snprintf(timeBuffer,size, "%02u/%02u/%04u %02u:%02u:%02u:%03u",
                                        clockcalendar.day,
                                        clockcalendar.month,
                                        clockcalendar.year,
                                        clockcalendar.hour,
                                        clockcalendar.minute,
                                        clockcalendar.second,
                                        milliseconds);
            status = SYSTEMTIME_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id,status);
    return status;
}

/*===========================================================================*/
/**
 * \brief get clock time and copy to a given buffer
 *
 * @param[in] size - Size to be add.
 * @param[out] timeBuffer - buffer to fill the data.
 *  timeBuffer=Human readable format- on success (Ex-0946685090.271)
 *  timeBuffer=Time_Not_Available   - Error while getting clock time
 *  timeBuffer=Time_Convert_Failed  - Error while converting time
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM if size is very small and timebuffer is NULL.
 * @retval #SYSTEMTIME_STATUS_FAILURE if system time is not retrived.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetClockTimeStr(int32_t size,char* timeBuffer)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_FAILED;
    struct timespec time_stamp ={0};

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetClockTimeStr");
    DIAG_LOG_FN_ENTRY(f_time_logging_id);

    if(timeBuffer == NULL)
    {
        DIAG_LOG_ERROR(f_time_logging_id,("(buffer=0x%p): NULL pointer", timeBuffer));
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    else if (size < SYSTEMTIME_CLOCK_TIME_STRING_BUFFER_SIZE)
    {
        DIAG_LOG_ERROR(f_time_logging_id,("(size=%i): Too small. Min 'size' = %i defined in SYSTEMTIME_CLOCK_TIME_STRING_BUFFER_SIZE" ,size, SYSTEMTIME_CLOCK_TIME_STRING_BUFFER_SIZE));
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    else
    {
/* for new platforms this is not defined, so we will use monotonic! */
#ifndef MSCQ189287_CLOCK_MONOTONIC_NOT_SUPPORTED
        if (clock_gettime(CLOCK_MONOTONIC,&time_stamp) != 0)
#else
        if (clock_gettime(CLOCK_REALTIME,&time_stamp) != 0)
#endif
        {
            DIAG_LOG_ERROR(f_time_logging_id,("clock_gettime() failed: %s", strerror(errno)));
        }
        else
        {
            snprintf(timeBuffer, size, "%.010lu.%.03lu",
                (unsigned long) time_stamp.tv_sec,
                (unsigned long) (time_stamp.tv_nsec / 1000000));

            status = SYSTEMTIME_STATUS_OK;
        }
    }

    return status;
}
#ifdef TEST_UTC_TO_LOCAL
void Test_UtcLocal(void)
{
    SYSTEMTIME_TIMEDATE local_time,utc_time,input_time;
    UBYTE i;

    printf("Test_UtcLocal entry\n");

    SYSTEMTIME_Init();

    for ( i=1; i < 7; i++)
    {
        Test_SetNewValue(i);

        utc_time = 1375198200;
        SYSTEMTIME_UtcToLocal(&utc_time);
        printf("test case:%d for SYSTEMTIME_UtcToLocal; input:1375198200; output:%d\n",i,utc_time);

        utc_time = 1388417400;
        SYSTEMTIME_UtcToLocal(&utc_time);
        printf("test case:%d for SYSTEMTIME_UtcToLocal; input:1388417400; output:%d\n",i,utc_time);

        local_time = 1375198200;
        SYSTEMTIME_LocalToUtc(&local_time);
        printf("test case:%d for SYSTEMTIME_LocalToUtc; input:1375198200; output:%d\n",i,local_time);

        local_time = 1388417400;
        SYSTEMTIME_LocalToUtc(&local_time);
        printf("test case:%d for SYSTEMTIME_LocalToUtc; input:1388417400; output:%d\n",i,local_time);

        if ( i == 4 )
        {
            local_time = 1382657400;
            SYSTEMTIME_LocalToUtc(&local_time);
            printf("test case:%d for special SYSTEMTIME_LocalToUtc; input:1382657400; output:%d\n",i,local_time);

        }

        if ( i == 5 )
        {
            local_time = 1382661000;
            SYSTEMTIME_LocalToUtc(&local_time);
            printf("test case:%d for special SYSTEMTIME_LocalToUtc; input:1382661000; output:%d\n",i,local_time);

        }
    }


    SYSTEMTIME_Term();

}
#endif
