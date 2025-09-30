/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */
/*
 * Functions for lighttpd use.
 */

#include <lighttpd_systemtime.h>
#include <curl_parsedate.h>
#include <errno.h>
#include <stdlib.h>

#ifdef USE_SYSTEMTIME

void Lighttpd_SYSTEMTIME_strftime(SYSTEMTIME_CLOCK_CALENDAR input_st_cc,
                                  const char * format,
                                  char * output_buffer,
                                  size_t output_buffer_length,
                                  size_t * output_buffer_length_used)
{
    SYSTEM_STATUS l_status = SYSTEMTIME_STATUS_OK;
    uint8_t l_weekday = 0U;
    uint8_t l_month = 0U;

    LIGHTTPD_DEBUG_DECLARE("Lighttpd_SYSTEMTIME_strftime");

    (void)l_status;
    (void)format; /* not taken into account for now */

    /* Check time parameter consistency */
    /* Day of the week (0 = Monday) */
    if(6U >= input_st_cc.day_of_week)
    {
       l_weekday = input_st_cc.day_of_week;
    }

    /*The month of the year (1 = January) */
    if((12U >= input_st_cc.month)
          && (1U <= input_st_cc.month))
    {
       l_month = (input_st_cc.month - 1U);
    }

    if(0 == strcmp(format,"%a, %d %b %Y %H:%M:%S GMT"))
    {
        (void)snprintf(output_buffer,
                       output_buffer_length,
                       "%s, %02d %s %4d %02d:%02d:%02d GMT",
                       Lighttpd_Curl_wkday[l_weekday],
                       input_st_cc.day,
                       Lighttpd_Curl_month[l_month],
                       input_st_cc.year,
                       input_st_cc.hour,
                       input_st_cc.minute,
                       input_st_cc.second);
    }
    else if(0 == strcmp(format,"%Y-%m-%d %H:%M:%S"))
    {
        (void)snprintf(output_buffer,
                       output_buffer_length,
                       "%04d-%02d-%02d %02d:%02d:%02d",
                       input_st_cc.year,
                       input_st_cc.month,
                       input_st_cc.day,
                       input_st_cc.hour,
                       input_st_cc.minute,
                       input_st_cc.second);
    }
    else
    {
        /* Misra */
    }

    *output_buffer_length_used = strlen(output_buffer);
}


int Lighttpd_SYSTEMTIME_strptime(const char * input_buffer,
                                 const char * format,
                                 SYSTEMTIME_CLOCK_CALENDAR * output_st_cc)
{
    SYSTEM_STATUS l_status = SYSTEMTIME_STATUS_OK;
    SYSTEMTIME_TIMEDATE systemtime = SYSTEMTIME_TIMEDATE_INVALID;
    time_t output = 0;
    int rc = -1;
    int ret = 0;

    LIGHTTPD_DEBUG_DECLARE("Lighttpd_SYSTEMTIME_strptime");

    (void)l_status;
    (void)format;
    (void)output_st_cc;

    rc =  Lighttpd_Curl_parsedate(input_buffer,
                                  (time_t *)(&output));
    if(-1 == rc)
    {
        LIGHTTPD_DEBUG_ERROR(("Lighttpd_Curl_parsedate FAILED (rc : %d)",rc));
        ret = -1;
    }
    systemtime = (SYSTEMTIME_TIMEDATE)output;

    l_status = SYSTEMTIME_ConvertTimeDateToClockCalendar(systemtime,
                                                         output_st_cc);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        LIGHTTPD_DEBUG_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar FAILED (status : %#x)",l_status));
        ret = -1;
    }

    return ret;
}

/*
 * Calendar time to broken-down expressed in utc time.
 */
void Lighttpd_SYSTEMTIME_gmtime(SYSTEMTIME_TIMEDATE input_st_td,
                                SYSTEMTIME_CLOCK_CALENDAR * output_st_cc)
{
    SYSTEM_STATUS l_status = SYSTEMTIME_STATUS_OK;

    LIGHTTPD_DEBUG_DECLARE("Lighttpd_SYSTEMTIME_gmtime");

    (void)l_status;

    l_status = SYSTEMTIME_ConvertTimeDateToClockCalendar(input_st_td,
                                                         output_st_cc);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        LIGHTTPD_DEBUG_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar FAILED (status : %#x)",l_status));
    }
}

/*
 * broken-down time expressed in localtime to calendar time.
 */
void Lighttpd_SYSTEMTIME_mktime(SYSTEMTIME_CLOCK_CALENDAR input_st_cc,
                                SYSTEMTIME_TIMEDATE * output_st_td)
{
    SYSTEM_STATUS l_status = SYSTEMTIME_STATUS_OK;

    LIGHTTPD_DEBUG_DECLARE("Lighttpd_SYSTEMTIME_mktime");

    (void)l_status;

    /* Convert */
    l_status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&input_st_cc,
                                                         output_st_td);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        LIGHTTPD_DEBUG_ERROR(("SYSTEMTIME_ConvertClockCalendarToTimeDate FAILED (status : %#x)",l_status));
    }
}

#if 0 /* commented as no longer used*/
void Lighttpd_SYSTEMTIME_time(SYSTEMTIME_TIMEDATE * output_st_td)
{
    SYSTEM_STATUS l_status = SYSTEMTIME_STATUS_OK;

    LIGHTTPD_DEBUG_DECLARE("Lighttpd_SYSTEMTIME_time");

    (void)l_status;

    *output_st_td = 0; //CSCO: set to 1/1/1970 by default
    l_status = SYSTEMTIME_GetTime(output_st_td);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
    	*output_st_td = 0;
        LIGHTTPD_DEBUG_ERROR(("SYSTEMTIME_GetTime FAILED (status : %#x)",l_status));
    }
}
#endif /*0*/

/*
 * Use Localtime function as gmtime function.
 * This approximation means that the local time is the utc time.
 * This is ok here as long as localtime is used only for logs.
 *
 * Calendar time to broken-down expressed in local time.
 */
void Lighttpd_SYSTEMTIME_localtime(SYSTEMTIME_TIMEDATE input_st_td,
                                   SYSTEMTIME_CLOCK_CALENDAR * output_st_cc)
{
    Lighttpd_SYSTEMTIME_gmtime(input_st_td,
                               output_st_cc);
}

#if 0 /* commented as no longer used*/
void Lighttpd_SYSTEMTIME_Fix_Posix_Time_Diff(SYSTEMTIME_TIMEDATE * timetochange)
{

    SYSTEM_STATUS l_status = SYSTEMTIME_STATUS_OK;
    SYSTEMTIME_TIMEDATE timedate = SYSTEMTIME_TIMEDATE_INVALID;
    struct timespec ts;
    int res = -1;
    int l_errno = -1;
    int32_t time_offset_secs = 0;
    SYSTEMTIME_TIMEDATE timetochange_int = *timetochange;

#ifdef LIGHTTPD_DEBUG_TRACES
    LIGHTTPD_DEBUG_DECLARE("Lighttpd_SYSTEMTIME_Fix_Posix_Time_Diff");
#endif

    (void)l_status;
    (void)res;
    (void)l_errno;
    (void)timetochange;

    l_status = SYSTEMTIME_GetTime(&timedate);
#ifdef LIGHTTPD_DEBUG_TRACES
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        LIGHTTPD_DEBUG_ERROR(("SYSTEMTIME_GetTime FAILED (status : %#x)",l_status));
    }
#endif

    res = clock_gettime(CLOCK_REALTIME, &ts);
#ifdef LIGHTTPD_DEBUG_TRACES
    if(-1 == res)
    {
        l_errno = errno;
        LIGHTTPD_DEBUG_ERROR(("clock_gettime failed (errno : %d)",l_errno));
    }
#endif

    if((-1 != res)
            && (SYSTEMTIME_TIMEDATE_INVALID != timedate))
    {
        time_offset_secs = (int32_t)((time_t)(timedate) - (ts.tv_sec));
    }

    if(0 <= time_offset_secs)
    {
       timetochange_int += (uint32_t)time_offset_secs;
    }
    else
    {
       int absval = abs((int)time_offset_secs);
       timetochange_int = (uint32_t)(timetochange_int - (uint32_t)absval);
    }

    *timetochange = timetochange_int;
}
#endif

#endif
