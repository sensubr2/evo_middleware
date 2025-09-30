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
 *
 * File :        convert_utils.c
 * Description :
 */

#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "nds/xstd.h"

#ifdef UMS_MEMWATCH
#include "memwatch.h"
#endif

#include "convert_utils.h"
#include "system_common.h"
#include "systemtime.h"
#include "ums_test.h"

/** Number of milliseconds in an hour.
 *
 * 60 minutes in an hour * 60 seconds per minute * 1000 ms per second.
 */
#define MS_PER_HOUR (60u * 60u * 1000u)

/* Maximum number of hours supported by duration */
#define MAX_HOURS_MS (UINT32_MAX / MS_PER_HOUR)

/** Number of seconds in an hour.
 *
 * 60 minutes in an hour * 60 seconds per minute.
 */
#define S_PER_HOUR (60u * 60u)

/* Maximum number of hours supported by duration */
#define MAX_HOURS_S (UINT32_MAX / S_PER_HOUR)

/** Divide and modulo two 64 bit numbers and provide the result and remainder as
 * 64 bit numbers.
 *
 * @param[in] a - 64 bit dividend
 * @param[in] b - 64 bit divisor
 * @param[out] quotient - 64 bit quotient
 * @param[out] rem - 64 bit remainder
 */
static void UMSTest_xuint64_t_div_mod(const xuint64_t *const a,
                                      const xuint64_t *const b,
                                      xuint64_t *quotient,
                                      xuint64_t *rem)
{
    xuint64_t divide, mult;

    /* Care must be taken not to assign prematurely to return parameters... a
     * and b may be the same pointers as quotient or remainder.
     */

    /* divide then multiply to lose the division remainder. */
    divide = xuint64_t_div(a, b);
    mult = xuint64_t_mult(&divide, b);

    /* subtract result from a to obtain remainder. */
    *rem = xuint64_t_sub(a, &mult);

    *quotient = divide;
}

void UMSTest_formatUtcTime(SYSTEMTIME_TIMEDATE timedate,
                          char *string, size_t string_len)
{
    SYSTEMTIME_CLOCK_CALENDAR t;

    (void) SYSTEMTIME_ConvertTimeDateToClockCalendar(timedate, &t);

    (void) snprintf(string, string_len,
                    "%04u-%02u-%02uT%02u:%02u:%02uZ",
                    t.year, t.month, t.day,
                    t.hour, t.minute, t.second);
    return;
}

void UMSTest_parseUtcTime(const char *value,
                                 SYSTEMTIME_TIMEDATE *timedate)
{
    SYSTEM_STATUS status;
    SYSTEMTIME_CLOCK_CALENDAR t;
    char      z;
    int       rv;
    uint32_t  year;
    uint32_t  month;
    uint32_t  day;
    uint32_t  hour;
    uint32_t  minute;
    uint32_t  second;

    rv = sscanf(value, "%4u-%2u-%2uT%2u:%2u:%2u%c",
                &year, &month, &day,
                &hour, &minute, &second,
                &z);

    if (rv > 5)
    {
        t.year   = (uint16_t)year;
        t.month  = (uint8_t)month;
        t.day    = (uint8_t)day;
        t.hour   = (uint8_t)hour;
        t.minute = (uint8_t)minute;
        t.second = (uint8_t)second;

        status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&t, timedate);

        if (status != SYSTEMTIME_STATUS_OK)
        {
            DBG(("Invalid date/time range %s (0x%x)",
                           value, status));

            goto error;
        }
        else
        {
            if ((rv == 7) &&
                ((z == '+') || (z == '-')))
            {
                int32_t hours;
                int32_t mins;
                int32_t offset_secs;

                /* Read time zone offset */
                rv = sscanf(&value[20], "%2u:%2u", &hours, &mins);

                offset_secs = ((hours * 60) + mins) * 60;

                if (z == '+')
                {
                    /* 14:30:00Z is 18:30:00+04:00 */
                    status = SYSTEMTIME_AddSeconds(timedate, -offset_secs);
                }
                else /* (z == '-') */
                {
                    /* 14:30:00Z is 10:30:00-04:00 */
                    status = SYSTEMTIME_AddSeconds(timedate, offset_secs);
                }

                if (status != SYSTEMTIME_STATUS_OK)
                {
                    DBG(("Can't convert time to UTC %s (0x%x)",
                                   value, status));
                }
            }
            else if ((rv < 7) ||
                     ((z != 'Z') && (z != 'z')))
            {
                int32_t offset = 0;

                /* This is local time. Adjust for current offset.
                 *
                 * TODO: The following logic applies the current UTC
                 * offset to the provided UTC time to get the local
                 * time. We should actually adjust for the UTC offset
                 * AT the provided time. i.e. If the start time of the
                 * program included BST, you ought to apply the BST
                 * offset; if the start time was GMT, you'd apply the
                 * GMT offset. This is only an issue for countries with
                 * daylight savings.
                 */

                /* This gives us the offset of local time from UTC */
                status = SYSTEMTIME_GetLocalTimeOffset(&offset);
                if (status != SYSTEMTIME_STATUS_OK)
                {
                    DBG(("Can't get local time offset (0x%x)",
                                   status));
                }

                /* We want to convert a 'local' time to UTC, so we need to
                 * negate the offset */
                status = SYSTEMTIME_AddSeconds(timedate, -offset);
                if (status != SYSTEMTIME_STATUS_OK)
                {
                    DBG(("Can't convert local time to UTC %s (0x%x)",
                                   value, status));
                }
            }
            else
            {
                /* The time is already UTC */
            }
        }
    }
    else
    {
        DBG(("Invalid time format %s", value));

        goto error;
    }

    return;

 error:
    t.year = 2009u;
    t.month = 1u;
    t.day = 1u;
    t.hour = 12u;
    t.minute = 12u;
    t.second = 0u;

    /* Try set a sensible value */
    (void) SYSTEMTIME_ConvertClockCalendarToTimeDate(&t, timedate);

    return;
}

uint32_t UMSTest_parseDuration_ms(const char *value)
{
    const char *p;
    uint32_t duration = 0u;
    unsigned int days = 0u;
    unsigned int hours;
    unsigned int minutes;
    unsigned int seconds;
    unsigned int fraction_ms;
    unsigned int f0;
    unsigned int f1;
    int rv;

    p = value;

    if (*p == '+')
    {
        p++;
    }
    else if (*p == '-')
    {
        DBG(("Negative duration detected %s",
                      value));

        goto out;
    }
    else if (*p == 'P')
    {
        /* Appendix D format */
        p++;
        rv = sscanf(p, "%1uD", &days);

        if (rv == 1)
        {
            p += 2;
        }
    }
    else
    {
        /* No sign */
    }

    rv = sscanf(p, "%u:%2u:%2u.%u/%u", &hours, &minutes, &seconds,
                &f0, &f1);
    fraction_ms = 0u;

    if (rv > 4)
    {
        /* We have a fractional format */
        if (f0 >= f1)
        {
            DBG(("Invalid fraction specification in duration %s",
                           value));
        }
        else
        {
            fraction_ms = (f0 * 1000u) / f1;
        }
    }
    else if (rv == 4)
    {
        /* Decimal format. We can't rely on f0, as leading zeroes will
         * have been stripped. */
        size_t len;

        /* Move our pointer to the fraction */
        p = strchr(p, '.');

        if (p != NULL)
        {
            /* The odd structure and casting in this function is a
             * result of trying satisfy PC-Lint. This could be done in
             * a much more compact, and understandable form otherwise. */
            int hundreds = 0;
            int tens = 0;
            int units = 0;

            p++;

            len = strlen(p);

            /* We only need ms resolution */
            if (len > 0u)
            {
                if (isdigit((int) p[0]))
                {
                    hundreds = ((int) p[0] - '0');

                    if (len > 1u)
                    {
                        if (isdigit((int) p[1]))
                        {
                            tens = ((int) p[1] - '0');

                            if (len > 2u)
                            {
                                if (isdigit((int) p[2]))
                                {
                                    units = ((int) p[2] - '0');
                                }
                            }
                        }
                    }
                }
            }

            fraction_ms = (((unsigned int) hundreds * 100u) +
                           ((unsigned int) tens * 10u) + (unsigned int) units);
        }
    }
    else
    {
        /* No sub second resolution */
    }

    if (rv < 3)
    {
        DBG(("Invalid duration format %s", value));
    }
    else
    {
        /* Put everything together */

        /* From above, days can only be less than 10. Combine it with
         * hours to do the range check together. Note this may
         * overflow but will be detected next. */
        duration = (uint32_t) ((days * 24u) + hours); /* hours */

        /* Do a few checks */
        if ((hours > MAX_HOURS_MS) || (duration > MAX_HOURS_MS))
        {
            DBG(("Duration longer than supported %s",
                          value));

            duration = UINT32_MAX;
        }
        else if ((minutes >= 60u) ||
                 (seconds >= 60u))
        {
            DBG(("Invalid duration field value %s", value));
        }
        else
        {
            /* If the above checks passed, we can't overflow */
            duration = (uint32_t) ((duration * 60u) + minutes); /* minutes */
            duration = (uint32_t) ((duration * 60u) + seconds); /* seconds */
            duration = (uint32_t) ((duration * 1000u) + fraction_ms); /* ms */
        }
    }

 out:
    return duration;
}

uint32_t UMSTest_parseDuration(const char *value)
{
    const char *p;
    uint32_t duration = 0u;
    unsigned int days = 0u;
    unsigned int hours;
    unsigned int minutes;
    unsigned int seconds;
    int rv;

    p = value;

    if (*p == '+')
    {
        p++;
    }
    else if (*p == '-')
    {
        DBG(("Negative duration detected %s", value));

        goto out;
    }
    else if (*p == 'P')
    {
        /* Appendix D format */
        p++;
        rv = sscanf(p, "%1uD", &days);

        if (rv == 1)
        {
            p += 2;
        }
    }
    else
    {
        /* No sign */
    }

    rv = sscanf(p, "%u:%2u:%2u", &hours, &minutes, &seconds);

    if (rv < 3)
    {
        DBG(("Invalid duration format %s", value));
    }
    else
    {
        /* Put everything together */

        /* From above, days can only be less than 10. Combine it with
         * hours to do the range check together. Note this may
         * overflow but will be detected next. */
        duration = (uint32_t) ((days * 24u) + hours); /* hours */

        /* Do a few checks */
        if ((hours > MAX_HOURS_S) || (duration > MAX_HOURS_S))
        {
            DBG(("Duration longer than supported %s", value));

            duration = UINT32_MAX;
        }
        else if ((minutes >= 60u) ||
                 (seconds >= 60u))
        {
            DBG(("Invalid duration field value %s", value));
        }
        else
        {
            /* If the above checks passed, we can't overflow */
            duration = (uint32_t) ((duration * 60u) + minutes); /* minutes */
            duration = (uint32_t) ((duration * 60u) + seconds); /* seconds */
        }
    }

 out:
    return duration;
}

const char *UMSTest_formatXuint64(xuint64_t value)
{
    char *str_buf = malloc((size_t)STR_FORMATTED_UINT64_STORAGE);
    xuint64_t ten = u32_to_xuint64_t(0u, 10u);

    if (str_buf != NULL)
    {
        if (xuint64_t_cmp(&value, &u64zero) == 0)
        {
            str_buf[0] = '0';
            str_buf[1] = 0;
        }
        else
        {
            uint8_t temp[STR_FORMATTED_UINT64_STORAGE];
            int32_t pos = STR_FORMATTED_UINT64_STORAGE - 1;

            temp[pos] = 0u;

            while (xuint64_t_cmp(&value, &u64zero) != 0)
            {
                xuint64_t digit;

                UMSTest_xuint64_t_div_mod(&value, &ten, &value, &digit);
                pos--;

                temp[pos] = (uint8_t)(xuint64_t_low(&digit)) + (uint8_t)'0';
            }

            strncpy(str_buf, (char *)&(temp[pos]),
                    (size_t)STR_FORMATTED_UINT64_STORAGE);
        }
    }

    return str_buf;
}

void UMSTest_parseXuint64(const char *value, xuint64_t *out)
{
    xuint64_t max_div_10;
    xuint64_t max;
    xuint64_t ten;
    xuint64_t add_limit;
    xuint64_t result;
    xuint64_t units_digit;
    uint32_t digit;

    if (out == NULL)
    {
        DBG(("Invalid arguments received, ignoring conversion to "
             "64-bit value"));
    }
    else if (value == NULL)
    {
        *out = u32_to_xuint64_t(0u, 0u);
    }
    else
    {
        /* Get the MAX 64-bit value. */
        max = u32_to_xuint64_t(UINT32_MAX, UINT32_MAX);
        ten = u32_to_xuint64_t(0u, 10u);
        max_div_10 = xuint64_t_div(&max, &ten);
        result = u32_to_xuint64_t(0u, 0u);

        while (*value != '\0')
        {
            int val = *value;

            /* Is this value between 0 and 9 (inclusive). */
            if (isdigit(val))
            {
                val -= '0';
                digit = (uint32_t) val;

                /* See if we can satisfy the multiplication part of the
                 * operation. */
                if (xuint64_t_cmp(&result, &max_div_10) < 1)
                {
                    result = xuint64_t_mult(&result, &ten);

                    /* See if we can update units place as well. */
                    units_digit = u32_to_xuint64_t(0u, digit);
                    add_limit = xuint64_t_sub(&max, &units_digit);

                    if (xuint64_t_cmp(&result, &add_limit) < 0)
                    {
                        result = xuint64_t_add(&result, &units_digit);
                    }
                    else
                    {
                        result = max;
                        break;
                    }

                }
                else
                {
                    result = max;
                    break;
                }
            }
            else
            {
                break;
            }

            value++;
        }
        *out = result;
    }
}
