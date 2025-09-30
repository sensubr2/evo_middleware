/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemtime.h"

#include "ustring.h"
#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_conv.h"
#include "ums_mem.h"

#include "ums_bm.h"
#include "ums_mdate.h"

/** Day range string length i.e. 'MON-FRI' or 'MON-SAT' */
#define DAY_RANGE_STR_LEN   (7u)

/** Single day string length e.g. 'MON' */
#define DAY_STR_LEN (3u)

/** date-time has format 'yyyy-mm-ddTHH:MM:SS+HH:MM' */
#define MAX_DATE_TIME_STR_LEN (25)

/** UTC date-time has format 'yyyy-mm-ddTHH:MM:SSZ' */
#define MAX_DATE_TIME_UTC_STR_LEN (20u)

/** UTC day-of-yr-time has format 'mm-ddTHH:MM:SSZ' */
#define MAX_DAY_OF_YR_UTC_TIME_STR_LEN (15u)

/** UTC T-labelled-time has format 'THH:MM:SSZ' */
#define MAX_LABELLED_TIME_UTC_STR_LEN (10u)

/** Largest number of named days without using 'MON-FRI' or 'MON-SAT' is 6 i.e
 * TUE, WED, THU, FRI, SAT, SUN. MON is not included as this would then become
 * a daily frequency.
 */
#define MAX_AS_STRING_INDEX 6u

/** Number of entries in f_day_map */
#define NUM_DAY_MAP_ENTRIES (9u)

/** Index of last pre-defined name ranges in f_day_map */
#define PRE_DEFINED_DAY_RANGE_LAST_INDEX (1U)

/** Number of seconds in a day */
#define SECONDS_IN_DAY (60 * 60 * 24)

/** Number of seconds in a week */
#define SECONDS_IN_WEEK (SECONDS_IN_DAY * 7)

/* Macros to check for specific day ranges */
#define IS_MON_TO_SAT(days) ((days & UMS_BM_DAY_MON_SAT) == UMS_BM_DAY_MON_SAT)
#define IS_MON_TO_FRI(days) ((days & UMS_BM_DAY_MON_FRI) == UMS_BM_DAY_MON_FRI)

/***************/
/* Local types */
/***************/

/** Supported time formats */
enum time_formats
{
    UMS_TF_DATE_TIME = 0,
    UMS_TF_NOW,
    UMS_TF_DAY_OF_YR_TIME,
    UMS_TF_NAMED_DAY_TIME,
    UMS_TF_T_LABELLED_TIME,
    UMS_TF_LASTVALUE
};


/** Used to map a named day to the corresponding day bitmask */
struct named_day_map
{
    char      *day_name;
    uint8_t   day;
};


/*******************/
/* Local variables */
/*******************/

/** Maps day string to corresponding bit map */
static const struct named_day_map f_day_map[NUM_DAY_MAP_ENTRIES] =
{{"MON-SAT", UMS_BM_DAY_MON_SAT},
 {"MON-FRI", UMS_BM_DAY_MON_FRI},
 {"MON",     UMS_BM_DAY_MON},
 {"TUE",     UMS_BM_DAY_TUE},
 {"WED",     UMS_BM_DAY_WED},
 {"THU",     UMS_BM_DAY_THU},
 {"FRI",     UMS_BM_DAY_FRI},
 {"SAT",     UMS_BM_DAY_SAT},
 {"SUN",     UMS_BM_DAY_SUN}};


/*******************/
/* Local functions */
/*******************/

/** Checks supplied named-day string starts with a day and returns appropriate
 *  day bitmask.
 *
 * @param[in] day_str - named-day string to check.
 *
 * @param[in] day_len - length of day string.
 *
 * @param[out] day - corresponding day bitmask.
 *
 * @retval #UMS_STATUS_OK - check passed.
 *
 * @retval #UMS_STATUS_FAILED - check failed.
 */
static SYSTEM_STATUS GetNamedDay(const UMS_String day_str,
                                 size_t day_len,
                                 uint8_t *day)
{

    uint32_t idx;
    uint32_t start_idx = 0u;
    uint32_t end_idx = 0u;
    bool valid_day_len = true;

    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    /* we only expect a single day or a day range */
    if (day_len == DAY_STR_LEN)
    {
        /* just check single days in table */
        start_idx = PRE_DEFINED_DAY_RANGE_LAST_INDEX + 1u;
        end_idx = NUM_DAY_MAP_ENTRIES - 1u;
    }
    else if (day_len == DAY_RANGE_STR_LEN)
    {
        /* just check day ranges in table*/
        start_idx = 0u;
        end_idx = PRE_DEFINED_DAY_RANGE_LAST_INDEX;
    }
    else
    {
        /* not a valid day */
        valid_day_len = false;
    }

    if (valid_day_len)
    {
        for (idx = start_idx ; idx <= end_idx; idx++)
        {
            if (ustrncmp(day_str,
                         f_day_map[idx].day_name,
                         day_len) == 0)
            {
                *day = f_day_map[idx].day;
                ret_status = UMS_STATUS_OK;
                break;
            }
        }
    }

    return ret_status;
}

/** Outputs a named-day string.
 *
 * @param[in] md_time - time.
 *
 * @param[in] md_days - days bitmask.
 *
 * @param[in] n - output n'th day.
 *
 * @param[out] upnp_string - named-day string.
 *
 * @retval #UMS_STATUS_OK - sucessfully output string.
 *
 * @retval #UMS_STATUS_FAILED - failed to output string.
 */
static SYSTEM_STATUS AsStringWeekly(SYSTEMTIME_CLOCK_CALENDAR md_time,
                                    uint8_t md_days,
                                    uint32_t n,
                                    UMS_String *upnp_string)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    const char *day_str = "";
    char *date_str;
    size_t day_str_len = 0u;
    uint32_t idx = 0u;
    uint32_t str_num = 0u;

    /* f_day_map defines the valid day strings including day ranges e.g.
     * MON-FRI, so find the n'th day based on the supplied bit map
     */
    do
    {
        if ((md_days & f_day_map[idx].day) == f_day_map[idx].day)
        {
            if (str_num == n)
            {
                ret_status = UMS_STATUS_OK;
                break;
            }
            else
            {
                /* clear the bits we've found a match for. This is important
                 * for the day range strings so we don't match MON twice e.g.
                 * with MON-FRI and MON.
                 */
                md_days &= (uint8_t)~f_day_map[idx].day;
                str_num++;
            }
        }
        idx++;
    } while (idx < NUM_DAY_MAP_ENTRIES);

    if (idx < NUM_DAY_MAP_ENTRIES)
    {
        day_str = f_day_map[idx].day_name;
        day_str_len = MAX_LABELLED_TIME_UTC_STR_LEN + strlen(day_str);

        /* add 1 for NULL terminator */
        date_str = UMS_SV_alloc(day_str_len + 1u);

        if (date_str != NULL)
        {
            (void)snprintf(date_str, day_str_len + 1u,
                "%sT%02u:%02u:%02uZ",
                day_str,
                md_time.hour, md_time.minute, md_time.second);
            *upnp_string = (UMS_String)date_str;
        }
        else
        {
            ret_status = UMS_STATUS_FAILED;
        }

    }

    return ret_status;
}

/**********************/
/* Exported functions */
/**********************/

struct UMS_BM_Mdate *UMS_MD_Create(SYSTEMTIME_TIMEDATE timedate,
                                   uint8_t days,
                                   enum UMS_BM_Freq signup_freq)
{
    struct UMS_BM_Mdate *ret_mdate = NULL;
    UMS_DECLARE_FN();

    if (timedate != SYSTEMTIME_TIMEDATE_INVALID)
    {
        ret_mdate = UMS_SV_alloc(sizeof(*ret_mdate));

        if (ret_mdate != NULL)
        {
            SYSTEM_STATUS status = UMS_STATUS_FAILED;
            ret_mdate->time = timedate;
            ret_mdate->days = UMS_BM_DAY_UNDEF;
            ret_mdate->freq = UMS_BM_FREQ_ONCE;

            switch (signup_freq)
            {
                case UMS_BM_FREQ_ONCE:
                    /* nothing to do, one off by default */
                    status = UMS_STATUS_OK;
                    break;

                case UMS_BM_FREQ_DAILY:
                    status = UMS_MD_Daily(ret_mdate);
                    break;

                case UMS_BM_FREQ_WEEKLY:
                {
                    SYSTEMTIME_CLOCK_CALENDAR clock_cal;

                    if (days == UMS_BM_DAY_UNDEF)
                    {
                        if (SYSTEMTIME_ConvertTimeDateToClockCalendar(timedate,
                                                                      &clock_cal)
                                == SYSTEMTIME_STATUS_OK)
                        {
                            days = UMS_MD_DAY_OF_WEEK_TO_UMS_DY(clock_cal.day_of_week);
                            status = UMS_STATUS_OK;
                        }
                    }
                    else
                    {
                        status = UMS_STATUS_OK;
                    }

                    if (status == UMS_STATUS_OK)
                    {
                        status = UMS_MD_Weekly(ret_mdate, days);
                    }
                    break;
                }

                case UMS_BM_FREQ_ANNUALLY:
                    status = UMS_MD_Annually(ret_mdate);
                    break;

                default:
                    UMS_LOG_ERROR(("Unknown signup freq %d", signup_freq));
                    break;
            }

            if (status != UMS_STATUS_OK)
            {
                (void)UMS_MD_Destroy(ret_mdate);
                ret_mdate = NULL;
            }
        }
    }

    return ret_mdate;
}

struct UMS_BM_Mdate *UMS_MD_Read(const UMS_String upnp_string)
{
    bool found_format = false;
    struct UMS_BM_Mdate *ret_mdate = NULL;
    enum time_formats format = UMS_TF_DATE_TIME;
    uint8_t named_day = UMS_BM_DAY_UNDEF;
    enum UMS_BM_Freq freq = UMS_BM_FREQ_UNDEF;
    int rv;
    SYSTEMTIME_TIMEDATE timedate = SYSTEMTIME_TIMEDATE_INVALID;
    SYSTEMTIME_TIMEDATE time_now = SYSTEMTIME_TIMEDATE_INVALID;
    SYSTEMTIME_CLOCK_CALENDAR now = { 0u };

    UMS_DECLARE_FN();

    if ((upnp_string != NULL) && (upnp_string[0] != 0u))
    {
        do
        {
            switch (format)
            {
            case UMS_TF_DATE_TIME:
                if (UMS_parseUtcTime(upnp_string, false, &timedate)
                    == UMS_STATUS_OK)
                {
                    freq = UMS_BM_FREQ_ONCE;
                    found_format = true;
                }
                else
                {
                    SYSTEM_STATUS status;

                    /* Get current time for use in other checks */
                    status = SYSTEMTIME_GetTime(&time_now);
                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        UMS_LOG_ERROR(("SYSTEMTIME_GetTime failed (0x%08x)",
                                       status));
                        format = UMS_TF_LASTVALUE;
                    }
                    else
                    {
                        status = SYSTEMTIME_ConvertTimeDateToClockCalendar(time_now, &now);
                        if (!SYSTEM_STATUS_IS_OK(status))
                        {
                            UMS_LOG_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar "
                                           "failed (0x%08x)",
                                           status));
                            format = UMS_TF_LASTVALUE;
                        }
                    }
                }
                break;

            case UMS_TF_NOW:
                if (ucstrcmp("NOW", upnp_string) == 0)
                {
                    timedate = time_now;
                    freq = UMS_BM_FREQ_ONCE;
                    found_format = true;
                }
                break;

            case UMS_TF_DAY_OF_YR_TIME:
            {
                char day_time_str[MAX_DATE_TIME_STR_LEN + 1];

                /* Parse assuming current year */
                rv = snprintf(day_time_str, sizeof(day_time_str),
                              "%u-%s", now.year, upnp_string);
                if (rv > 0)
                {
                    if (UMS_parseUtcTime((UMS_String)day_time_str, false,
                                         &timedate)
                        == UMS_STATUS_OK)
                    {
                        freq = UMS_BM_FREQ_ANNUALLY;
                        found_format = true;
                    }
                }
                break;
            }

            case UMS_TF_NAMED_DAY_TIME:
            {
                size_t day_len = 0u;
                char day_time_str[MAX_DATE_TIME_STR_LEN + 1];

                /* find end of name of day - day is followed by 'T'
                 * then time digits. */
                do
                {
                    if (isdigit((int)upnp_string[day_len]))
                    {
                        break;
                    }
                    day_len++;
                } while ((upnp_string[day_len] != 0u) &&
                         (day_len < (DAY_RANGE_STR_LEN + 1u)));

                if (day_len != 0u)
                {
                    /* length will include 'T' so ... */
                    day_len--;

                    if (GetNamedDay(upnp_string, day_len, &named_day)
                        == UMS_STATUS_OK)
                    {
                        /* Parse assuming today */
                        (void) snprintf(day_time_str, sizeof(day_time_str),
                                        "%4u-%02u-%02u%s", now.year, now.month,
                                        now.day, upnp_string + day_len);
                        if (UMS_parseUtcTime((UMS_String)day_time_str,
                                             false,
                                             &timedate)
                            == UMS_STATUS_OK)
                        {
                            freq = UMS_BM_FREQ_WEEKLY;
                            found_format = true;
                        }
                        else
                        {
                            format = UMS_TF_LASTVALUE;
                        }
                    }
                }
            }
            break;

            case UMS_TF_T_LABELLED_TIME:
            {
                char day_time_str[MAX_DATE_TIME_STR_LEN + 1];

                /* Parse assuming today */
                (void) snprintf(day_time_str, sizeof(day_time_str),
                                "%4u-%02u-%02u%s", now.year, now.month,
                                now.day, upnp_string);

                if (UMS_parseUtcTime((UMS_String)day_time_str, false, &timedate)
                    == UMS_STATUS_OK)
                {
                    freq = UMS_BM_FREQ_DAILY;
                    found_format = true;
                }
                break;
            }

            default:
                break;

            }

            format++;
        } while ((format < UMS_TF_LASTVALUE) && (found_format == false));
    }

    if (found_format)
    {
        ret_mdate = UMS_SV_alloc(sizeof(struct UMS_BM_Mdate));

        if (ret_mdate != NULL)
        {
            ret_mdate->time = timedate;
            ret_mdate->days = named_day;
            ret_mdate->freq = freq;
        }
    }
    else
    {
        UMS_LOG_ERROR(("Unable to parse MDate %s",
                       upnp_string));
    }

    return ret_mdate;
}


SYSTEM_STATUS UMS_MD_Destroy(struct UMS_BM_Mdate *mdate)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    if (mdate != NULL)
    {
        (void)UMS_SV_free(mdate);
        ret_status = UMS_STATUS_OK;
    }

    return ret_status;
}

SYSTEM_STATUS UMS_MD_NumStrings(const struct UMS_BM_Mdate *mdate, uint32_t *n)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    if ((mdate != NULL) && (n != NULL))
    {
        /* if it's not weekly which may include a set of days then there's only
         * a single string
         */
        if (mdate->freq != UMS_BM_FREQ_WEEKLY)
        {
            *n = 1u;
            ret_status = UMS_STATUS_OK;
        }
        else
        {
            uint8_t md_days = mdate->days;
            uint8_t day_idx;
            uint32_t num_strings = 0u;

            /* Go through our table of valid days and count the number of
             * matches. The table also includes day ranges e.g. MON-FRI, so
             * these will be catered for as well.
             */
            for (day_idx = 0u;
                 (day_idx < NUM_DAY_MAP_ENTRIES) && (md_days != 0u);
                 day_idx++)
            {
                if ((md_days & f_day_map[day_idx].day) == f_day_map[day_idx].day)
                {
                    /* clear the bits so that days included in day ranges aren't
                     * counted again. */
                    md_days &= (uint8_t)~f_day_map[day_idx].day;
                    num_strings++;
                }
            }

            if (num_strings != 0u)
            {
                *n = num_strings;
                ret_status = UMS_STATUS_OK;
            }
        }
    }

    return ret_status;
}


SYSTEM_STATUS UMS_MD_AsString(const struct UMS_BM_Mdate *mdate,
                              uint32_t n,
                              UMS_String *upnp_string)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    char *date_str;

    if ((mdate != NULL) && (upnp_string != NULL) && (n <= MAX_AS_STRING_INDEX))
    {
        SYSTEMTIME_CLOCK_CALENDAR md_time;

        if (SYSTEMTIME_ConvertTimeDateToClockCalendar(mdate->time, &md_time)
                == SYSTEMTIME_STATUS_OK)
        {
            switch (mdate->freq)
            {
                case UMS_BM_FREQ_ONCE:
                    /* only 1 string for one off times */
                    if (n == 0u)
                    {
                        date_str = UMS_SV_alloc(MAX_DATE_TIME_UTC_STR_LEN + 1u);

                        if (date_str != NULL)
                        {
                            (void)snprintf(date_str, MAX_DATE_TIME_UTC_STR_LEN + 1u,
                                "%4u-%02u-%02uT%02u:%02u:%02uZ",
                                md_time.year, md_time.month, md_time.day,
                                md_time.hour, md_time.minute, md_time.second);
                            *upnp_string = (UMS_String)date_str;
                            ret_status = UMS_STATUS_OK;
                        }
                    }
                    break;

                case UMS_BM_FREQ_DAILY:
                    /* only 1 string for daily times */
                    if (n == 0u)
                    {
                        date_str = UMS_SV_alloc(MAX_LABELLED_TIME_UTC_STR_LEN + 1u);

                        if (date_str != NULL)
                        {
                            (void)snprintf(date_str, MAX_LABELLED_TIME_UTC_STR_LEN + 1u,
                                "T%02u:%02u:%02uZ",
                                md_time.hour, md_time.minute, md_time.second);
                            *upnp_string = (UMS_String)date_str;
                            ret_status = UMS_STATUS_OK;
                        }
                    }
                    break;

                case UMS_BM_FREQ_ANNUALLY:
                    /* only 1 string for annual times */
                    if (n == 0u)
                    {
                        date_str = UMS_SV_alloc(MAX_DAY_OF_YR_UTC_TIME_STR_LEN + 1u);

                        if (date_str != NULL)
                        {
                            (void)snprintf(date_str, MAX_DAY_OF_YR_UTC_TIME_STR_LEN + 1u,
                                "%02u-%02uT%02u:%02u:%02uZ",
                                md_time.month, md_time.day,
                                md_time.hour, md_time.minute, md_time.second);
                            *upnp_string = (UMS_String)date_str;
                            ret_status = UMS_STATUS_OK;
                        }
                    }
                    break;

                case UMS_BM_FREQ_WEEKLY:
                {
                    ret_status = AsStringWeekly(md_time, mdate->days, n, upnp_string);
                    break;
                }
                default:
                    break;
            }

        }
    }

    return ret_status;
}


SYSTEM_STATUS UMS_MD_Merge(struct UMS_BM_Mdate *tgt, const struct UMS_BM_Mdate *mdate)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    if ((tgt != NULL) && (mdate != NULL) &&
        (tgt->freq == UMS_BM_FREQ_WEEKLY) && (mdate->freq == UMS_BM_FREQ_WEEKLY))
    {
        SYSTEMTIME_CLOCK_CALENDAR tgt_time;
        SYSTEMTIME_CLOCK_CALENDAR mdate_time;

        /* need to check that they're identical times */
        if (SYSTEMTIME_ConvertTimeDateToClockCalendar(tgt->time, &tgt_time)
                != SYSTEMTIME_STATUS_OK)
        {
            /* failed to convert time */
        }
        else if (SYSTEMTIME_ConvertTimeDateToClockCalendar(mdate->time, &mdate_time)
                != SYSTEMTIME_STATUS_OK)
        {
            /* failed to convert time */
        }
        else
        {
            if ((tgt_time.hour == mdate_time.hour) &&
                 (tgt_time.minute == mdate_time.minute) &&
                 (tgt_time.second == mdate_time.second))
            {
                tgt->days |= mdate->days;
                ret_status = UMS_STATUS_OK;

                /* if all days have been set then we can change this to daily */
                if (tgt->days == (UMS_BM_DAY_MON_SAT | UMS_BM_DAY_SUN))
                {
                    ret_status = UMS_MD_Daily(tgt);
                }
            }
        }

    }

    return ret_status;
}


SYSTEM_STATUS UMS_MD_Annually(struct UMS_BM_Mdate *mdate)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    if ((mdate != NULL) &&
        ((mdate->freq == UMS_BM_FREQ_ANNUALLY) || (mdate->freq == UMS_BM_FREQ_ONCE)))
    {
        mdate->freq = UMS_BM_FREQ_ANNUALLY;
        ret_status = UMS_STATUS_OK;
    }

    return ret_status;
}

SYSTEM_STATUS UMS_MD_Weekly(struct UMS_BM_Mdate *mdate, uint8_t days)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    if ((mdate != NULL) && (days > UMS_BM_DAY_UNDEF))
    {
        if (days == UMS_BM_DAY_MAX_DAYS)
        {
            ret_status = UMS_MD_Daily(mdate);
        }
        else if (days < UMS_BM_DAY_MAX_DAYS)
        {
            mdate->freq = UMS_BM_FREQ_WEEKLY;
            mdate->days = days;
            ret_status = UMS_STATUS_OK;
        }
        else
        {
            /* do nothing */
        }
    }

    return ret_status;
}


SYSTEM_STATUS UMS_MD_Daily(struct UMS_BM_Mdate *mdate)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    if (mdate != NULL)
    {
        mdate->freq = UMS_BM_FREQ_DAILY;
        ret_status = UMS_STATUS_OK;
    }

    return ret_status;

}

