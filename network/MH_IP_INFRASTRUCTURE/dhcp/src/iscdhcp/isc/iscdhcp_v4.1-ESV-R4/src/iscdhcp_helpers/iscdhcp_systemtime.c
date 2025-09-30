/*
Copyright (c) NDS Limited 2012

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
 * iscdhcp_systemtime.h contains the time functions that overrides the opensource time functions.
 */

#include <iscdhcp_systemtime.h>
#include <curl_parsedate.h>

#ifdef USE_SYSTEMTIME

void Iscdhcp_SYSTEMTIME_strftime(SYSTEMTIME_CLOCK_CALENDAR input_st_cc,
                                 const char * format,
                                 char * output_buffer,
                                 size_t output_buffer_length,
                                 size_t * output_buffer_length_used)
{
    SYSTEM_STATUS l_status = SYSTEMTIME_STATUS_OK;

    ISCDHCP_DIAG_LOG_DECLARE("Iscdhcp_SYSTEMTIME_strftime");

    (void)l_status;
    (void)format; /* not taken into account for now */

    /* Check parameter validity */
    if((0 > input_st_cc.day_of_week)
            || (6 < input_st_cc.day_of_week))
    {
        /* Time value given is wrong setting default one */
        input_st_cc.day_of_week = 0;
    }
    else if((1 > input_st_cc.month)
            || (7 < input_st_cc.month))
    {
        /* Time value given is wrong setting default one */
        input_st_cc.month = 1;
    }
    else
    {
        /* Misra */
    }

    if(0 == strcmp(format,"%a, %d %b %Y %H:%M:%S GMT"))
    {
        (void)snprintf(output_buffer,
                       output_buffer_length,
                       "%s, %02d %s %4d %02d:%02d:%02d GMT",
                       Iscdhcp_Curl_wkday[input_st_cc.day_of_week],
                       input_st_cc.day,
                       Iscdhcp_Curl_month[input_st_cc.month-1U],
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


int Iscdhcp_SYSTEMTIME_strptime(const char * input_buffer,
                                const char * format,
                                SYSTEMTIME_CLOCK_CALENDAR * output_st_cc)
{
    SYSTEM_STATUS l_status = SYSTEMTIME_STATUS_OK;
    SYSTEMTIME_TIMEDATE systemtime = SYSTEMTIME_TIMEDATE_INVALID;
    int rc = -1;
    int ret = 0;

    ISCDHCP_DIAG_LOG_DECLARE("Iscdhcp_SYSTEMTIME_strptime");

    (void)l_status;
    (void)format;
    (void)output_st_cc;

    rc =  Iscdhcp_Curl_parsedate(input_buffer,
                                 (time_t *)(&systemtime));
    if(-1 == rc)
    {
        ISCDHCP_DIAG_LOG_ERROR(("Iscdhcp_Curl_parsedate FAILED (rc : %d)",rc));
        ret = -1;
    }

    l_status = SYSTEMTIME_ConvertTimeDateToClockCalendar(systemtime,
                                                         output_st_cc);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ISCDHCP_DIAG_LOG_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar FAILED (status : %#x)",l_status));
        ret = -1;
    }

    return ret;
}

/*
 * Calendar time to broken-down expressed in utc time.
 */
void Iscdhcp_SYSTEMTIME_gmtime(SYSTEMTIME_TIMEDATE input_st_td,
                               SYSTEMTIME_CLOCK_CALENDAR * output_st_cc)
{
    SYSTEM_STATUS l_status = SYSTEMTIME_STATUS_OK;

    ISCDHCP_DIAG_LOG_DECLARE("Iscdhcp_SYSTEMTIME_gmtime");

    (void)l_status;

    l_status = SYSTEMTIME_ConvertTimeDateToClockCalendar(input_st_td,
                                                         output_st_cc);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ISCDHCP_DIAG_LOG_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar FAILED (status : %#x)",l_status));
    }
}

/*
 * broken-down time expressed in localtime to calendar time.
 */
void Iscdhcp_SYSTEMTIME_mktime(SYSTEMTIME_CLOCK_CALENDAR input_st_cc,
                               SYSTEMTIME_TIMEDATE * output_st_td)
{
    SYSTEM_STATUS l_status = SYSTEMTIME_STATUS_OK;

    ISCDHCP_DIAG_LOG_DECLARE("Iscdhcp_SYSTEMTIME_mktime");

    (void)l_status;

    /* Convert */
    l_status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&input_st_cc,
                                                         output_st_td);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ISCDHCP_DIAG_LOG_ERROR(("SYSTEMTIME_ConvertClockCalendarToTimeDate FAILED (status : %#x)",l_status));
    }
}

void Iscdhcp_SYSTEMTIME_time(SYSTEMTIME_TIMEDATE * output_st_td)
{
    SYSTEM_STATUS l_status = SYSTEMTIME_STATUS_OK;

    ISCDHCP_DIAG_LOG_DECLARE("Iscdhcp_SYSTEMTIME_time");

    (void)l_status;

    l_status = SYSTEMTIME_GetTime(output_st_td);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ISCDHCP_DIAG_LOG_ERROR(("SYSTEMTIME_GetTime FAILED (status : %#x)",l_status));
    }
}

/*
 * Use Localtime function as gmtime function.
 * This approximation means that the local time is the utc time.
 * This is ok here as long as localtime is used only for logs.
 *
 * Calendar time to broken-down expressed in local time.
 */
void Iscdhcp_SYSTEMTIME_localtime(SYSTEMTIME_TIMEDATE input_st_td,
                                  SYSTEMTIME_CLOCK_CALENDAR * output_st_cc)
{
    Iscdhcp_SYSTEMTIME_gmtime(input_st_td,
                              output_st_cc);
}

#endif
