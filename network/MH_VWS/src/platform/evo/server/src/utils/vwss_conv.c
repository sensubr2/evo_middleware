/*
 * Copyright (c) NDS Limited 2013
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

#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <stdio.h>

#include "nds/xstd.h"

#include "system_common.h"
#include "systemstring.h"
#include "systemlang.h"
#include "systemtime.h"
#include "systemlocator.h"
#include "systemutil_xml.h"

#include "vws.h"
#include "vwss_private.h"
#include "vwss_diag.h"

#include "vwss_conv.h"
#include "vws_mem.h"
#include "dstring.h"

/** SIM UINT price is 24 bits so this is the maximum value */
#define MAX_SIM_UINT_PRICE (uint32_t)(0xFFFFFFL)

/** We convert price to 2 decimal places so exponent is always -2 i.e. 0xFE */
#define SIM_PRICE_EXPONENT  (0xFE000000UL)

/** Maximum number of digits in whole part of price */
#define MAX_PRICE_WHOLE_DIGITS (6)

/** Storage for uint price */
#define PRICE_UINT_STORAGE (9u)

/** Iterator structure for CSV list */
struct vwss_csv_iterator
{
    const DOMString input;
    uint32_t in_pos;
    DOMString buffer;
    uint32_t buffer_size;
};


/** Number of milliseconds in an hour.
 *
 * 60 minutes in an hour * 60 seconds per minute * 1000 ms per second.
 */
#define MS_PER_HOUR (60u * 60u * 1000u)

/** Number of seconds in an hour.
 *
 * 60 minutes in an hour * 60 seconds per minute.
 */
#define S_PER_HOUR (60u * 60u)

/** Number of seconds in an minute.
 *
 * 60 seconds per minute.
 */
#define S_PER_MINUTE (60u)

/** Maximum number of hours supported by duration (ms) */
#define MAX_HOURS_MS (UINT32_MAX / MS_PER_HOUR)

/** Maximum number of hours supported by duration (s) */
#define MAX_HOURS_S (UINT32_MAX / S_PER_HOUR)

/** Time type */
typedef enum _time_type
{
    VWSS_TIME_UTC,
    VWSS_TIME_LOCAL
}vwss_time_type ;


/** Divide and modulo two 64 bit numbers and provide the result and remainder as
 * 64 bit numbers.
 *
 * @param[in] a - 64 bit dividend
 * @param[in] b - 64 bit divisor
 * @param[out] quotient - 64 bit quotient
 * @param[out] remainder - 64 bit remainder
 */
static void vwss_xuint64_t_div_mod(const xuint64_t *const a,
                                  const xuint64_t *const b,
                                  xuint64_t *quotient,
                                  xuint64_t *remainder)
{
    xuint64_t divide, mult;

    /* Care must be taken not to assign prematurely to return parameters... a
     * and b may be the same pointers as quotient or remainder.
     */

    /* divide then multiply to lose the division remainder. */
    divide = xuint64_t_div(a, b);
    mult = xuint64_t_mult(&divide, b);

    /* subtract result from a to obtain remainder. */
    *remainder = xuint64_t_sub(a, &mult);

    *quotient = divide;
}

/** Convert a text string to a UTC or a local time
 *
 * @param[in] value - NULL terminated string
 *
 * @param[in] must_be_valid - set to true if \p value should be a
 * valid time. This will cause warnings to be output if an invalid
 * format is detected. Set to false to silence warnings.
 *
 * @param[in] type - use to specify #VWSS_TIME_UTC or #VWSS_TIME_LOCAL time conversion
 *
 * @param[out] timedate - pointer to storage for the
 * TIMEDATE. Allocated by caller.
 *
 * @retval #VWS_STATUS_OK - successfully converted time.
 * @retval #VWS_STATUS_FAILED - failed to convert time. See note above.
 */
static SYSTEM_STATUS parseTime(const DOMString value,
                               bool must_be_valid,
                               vwss_time_type type,
                               SYSTEMTIME_TIMEDATE *timedate)
{
    SYSTEMTIME_CLOCK_CALENDAR t;
    SYSTEM_STATUS status;
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;
    bool reset_time = false;

    VWSS_DECLARE_FN();

    if (value != NULL)
    {
        uint32_t year = SYSTEMTIME_MIN_YEAR;
        uint32_t month = 1u;
        uint32_t day = 1u;
        uint32_t hour = 0u;
        uint32_t minute = 0u;
        uint32_t second = 0u;
        char z;
        int  rv;

        rv = sscanf((const char *)value, "%4u-%2u-%2uT%2u:%2u:%2u%c",
                    &year, &month, &day,
                    &hour, &minute, &second,
                    &z);

        if (rv <= 0)
        {
            if (must_be_valid)
            {
                VWSS_LOG_WARN(("Invalid time format %s", value));
            }
            ret_status = VWS_STATUS_FAILED;
        }

        /* If sscanf fails, assume the outputs are untouched, and
         * write the default time. This also deals with missing
         * trailing fields. */
        t.year   = (uint16_t)year;
        t.month  = (uint8_t)month;
        t.day    = (uint8_t)day;
        t.hour   = (uint8_t)hour;
        t.minute = (uint8_t)minute;
        t.second = (uint8_t)second;

        status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&t, timedate);

        if (status != SYSTEMTIME_STATUS_OK)
        {
            if (must_be_valid)
            {
                VWSS_LOG_WARN(("Invalid date/time range %s (0x%x)",
                              value, status));
            }
            ret_status = VWS_STATUS_FAILED;
            reset_time = true;
        }
        else if (type == VWSS_TIME_UTC)
        {
            if ((rv == 7) &&
                ((z == '+') || (z == '-')))
            {
                int32_t hours = 0;
                int32_t mins = 0;

                /* Read time zone offset */
                rv = sscanf((const char *)(&value[20]), "%2u:%2u",
                            &hours, &mins);

                if (rv < 0)
                {
                    if (must_be_valid)
                    {
                        VWSS_LOG_WARN(("Invalid TZ offset %s. Assuming UTC",
                                      &value[20]));
                    }
                    ret_status = VWS_STATUS_FAILED;
                }
                else
                {
                    int32_t offset_secs;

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
                        if (must_be_valid)
                        {
                            VWSS_LOG_WARN(("Can't convert time to UTC %s (0x%x)",
                                          value, status));
                        }
                        ret_status = VWS_STATUS_FAILED;
                    }
                }
            }
            else if ((rv == 7) && ((z == 'Z') || (z == 'z')))
            {
                /* The time is already UTC */
            }
            else if (rv == 6)
            {
                /* Converts local time to UTC time. */
                status = SYSTEMTIME_LocalToUtc(timedate);

                if ((status != SYSTEMTIME_STATUS_OK) &&
                    (status != SYSTEMTIME_STATUS_LOCAL_TIME_AMBIGUOUS) &&
                    (status != SYSTEMTIME_STATUS_LOCAL_TIME_IMPOSSIBLE))
                {
                    if (must_be_valid)
                    {
                        VWSS_LOG_WARN((
                                   "Can't convert local time to UTC %s (0x%x)",
                                   value, status));
                    }
                    ret_status = VWS_STATUS_FAILED;
                }
                else
                {
                    /* Continue if the return status was okay,
                     * ambiguous (due to a DST local time shift backwards) or
                     * impossible (due to a DST local time shift forwards) */
                }
            }
            else
            {
                if (must_be_valid)
                {
                    VWSS_LOG_WARN(("Incomplete time or invalid TZ %s. Assuming UTC",
                                  value));
                }
                ret_status = VWS_STATUS_FAILED;
            }
        }
        else if (type == VWSS_TIME_LOCAL)
        {
            if ((must_be_valid) && (rv == 7) && ((z == 'Z') || (z == 'z')))
            {
                VWSS_LOG_ERROR(("Cannot determine local time from UTC time"));
                ret_status = VWS_STATUS_FAILED;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Invalid time conversion type specified: %d", type));
            ret_status = VWS_STATUS_FAILED;
        }
    }
    else
    {
        reset_time = true;
        ret_status = VWS_STATUS_FAILED;
    }

    if (reset_time)
    {
        /* Output a default time */
        t.year   = SYSTEMTIME_MIN_YEAR;
        t.month  = 1u;
        t.day    = 1u;
        t.hour   = 0u;
        t.minute = 0u;
        t.second = 0u;

        status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&t, timedate);
        if (status != SYSTEMTIME_STATUS_OK)
        {
            VWSS_LOG_WARN(("Error setting default time %s (0x%x)",
                          value, status));
        }
    }

    return ret_status;
}

/* Convert UTF-8 XML strings to values we can drop into PCAT */

bool VWSS_parseBool(const DOMString value)
{
    bool result = false;

    if (value != NULL)
    {
        int v_on;
        int v_true;

        v_on = dstrcasecmp(D("on"), value);
        v_true = dstrcasecmp(D("true"), value);

        if ((v_on == 0) || (v_true == 0))
        {
            result = true;
        }
        else
        {
            long n = 0;

            /* Try read as a number */
            n = dstrtol(value, NULL, 10);

            if (n != 0)
            {
                result = true;
            }
        }
    }

    return result;
}

uint32_t VWSS_parseUint32(const DOMString value)
{
    uint32_t result = 0u;

    VWSS_DECLARE_FN();

    if (value != NULL)
    {
        /* Check for negative sign. For now we are not concerned about any other
         * formatting issues in the DOMString passed for conversion.
         */
        if (*value != (uint8_t)'-')
        {
            result = strtoul((char *)value, NULL, 10);
        }
    }
    return result;
}

void VWSS_parseXuint64(const DOMString value, xuint64_t *out)
{
    xuint64_t max_div_10;
    xuint64_t max;
    xuint64_t ten;
    xuint64_t add_limit;
    xuint64_t result;
    xuint64_t units_digit;
    uint32_t digit;

    VWSS_DECLARE_FN();

    if (out == NULL)
    {
        VWSS_LOG_INFO(("Invalid arguments received, ignoring conversion to "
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

        while (isdigit((int)*value))
        {
            digit = *value - (uint32_t)'0';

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
                }

            }
            else
            {
                result = max;
            }

            if (xuint64_t_cmp(&result,&max) == 0)
            {
                break;
            }

            value++;
        }
        *out = result;
    }
}

void VWSS_parseString(const DOMString value, SYSTEMSTRING_Handle *str_handle)
{
    SYSTEM_STATUS status;
    size_t len;
    uint16_t blen;
    VWSS_DECLARE_FN();

    if (value != NULL)
    {
        len = dstrlen(value);

        if (len > (size_t)UINT16_MAX)
        {
            blen = (uint16_t)UINT16_MAX;
        }
        else
        {
            blen = (uint16_t)len;
        }
    }
    else
    {
        value = D("");
        blen = 0u;
    }


    status = SYSTEMSTRING_CreateLong(value,
                                 blen,
                                 SYSTEMSTRING_ENCODING_UTF8,
                                 *SYSTEMLANG_ISO639_ANY,
                                 true, str_handle);


    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (str_handle != NULL)
        {
            *str_handle = SYSTEMSTRING_NULL_HANDLE;
        }

        VWSS_LOG_WARN(("Failed to create SYSTEMSTRING (0x%x)",
                      status));
    }
}

SYSTEM_STATUS VWSS_convSysStrToString(SYSTEMSTRING_Handle str_handle, uint8_t **value)
{
    uint32_t actual_len = 0U;
    uint32_t max_len = 0U;
    uint8_t *tmp_value;
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();

    if (SYSTEM_STATUS_IS_OK(SYSTEMSTRING_GetByteLength(str_handle,
                                                       SYSTEMSTRING_ENCODING_UNCHANGED,
                                                       &max_len)))
    {
        max_len += 1U; /* space for null terminator */

        tmp_value = VWS_alloc((size_t)max_len);

        if (tmp_value != NULL)
        {
            /* SYSTEMSTRING_GetBytes does not concatenate the NULL terminator in   *
             * the end. So, manually adding terminator on the returned string      */
            if (SYSTEM_STATUS_IS_OK(SYSTEMSTRING_GetBytes(str_handle,
                                                          SYSTEMSTRING_ENCODING_UNCHANGED,
                                                          max_len,
                                                          &actual_len,
                                                          tmp_value)))
            {
                tmp_value[actual_len] = 0U;
                *value = tmp_value;
                status = VWS_STATUS_OK;
            }
            else
            {
                (void)VWS_free(tmp_value);
            }
        }
        else
        {
            VWSS_LOG_WARN(("Failed to allocate memory of size lu%", max_len));
        }
    }

    return status;
}

SYSTEM_STATUS VWSS_parseUtcTime(const DOMString value,
                                 bool must_be_valid,
                                 SYSTEMTIME_TIMEDATE *timedate)
{
    return parseTime(value, must_be_valid, VWSS_TIME_UTC, timedate);
}

SYSTEM_STATUS VWSS_parseLocalTime(const DOMString value,
                                 bool must_be_valid,
                                 SYSTEMTIME_TIMEDATE *timedate)
{
    return parseTime(value, must_be_valid, VWSS_TIME_LOCAL, timedate);
}

/* Note this implementation parses a superset of the required
 * formats. In particular:
 *
 * - The P1D specifiers can be combined with hours > 23.
 *
 * - The P1D specifiers can be combined with either fractional second
 *   specifier.
 */
uint32_t VWSS_parseDuration_ms(const DOMString value)
{
    uint32_t duration = 0u;

    VWSS_DECLARE_FN();

    if (value != NULL)
    {
        bool valid = true;
        const char *p;
        unsigned int days = 0u;
        unsigned int hours = 0u;
        unsigned int minutes = 0u;
        unsigned int seconds = 0u;
        unsigned int fraction_ms = 0u;
        int rv = 0;

        p = (const char *)value;

        if (*p == '+')
        {
            p++;
        }
        else if (*p == '-')
        {
            VWSS_LOG_WARN(("Negative duration detected %s",
                          value));
            valid = false;
        }
        else if (*p == 'P')
        {
            /* Appendix D format */
            p++;
            rv = sscanf(p, "%1uD%u", &days, &hours);

            hours = 0u; /* Always reset hours. We will read it again
                         * later. */
            if (rv == 2)
            {
                p += 2;
            }
            else if (rv == 1)
            {
                /* 'D' is not present. Reset day count. Don't move
                 * pointer */
                days = 0u;
            }
            else
            {
                /* No integer */
                valid = false;
            }
        }
        else
        {
            /* No sign */
        }

        if (valid)
        {
            /* In CDSv1, the hour field is optional, so read it in first so
             * that failure to find hours does not prevent us reading the
             * minutes and seconds. */
            rv = sscanf(p, "%u", &hours);

            /* Move the pointer to the initial : */
            p = strchr(p, ':');
            if (p == NULL)
            {
                VWSS_LOG_WARN(("Invalid duration format %s", value));
                valid = false;
            }
            else
            {
                unsigned int f0;
                unsigned int f1;

                rv = sscanf(p, ":%2u:%2u.%u/%u", &minutes, &seconds,
                            &f0, &f1);

                if (rv > 3)
                {
                    /* We have a fractional format */
                    if (f0 >= f1)
                    {
                        VWSS_LOG_WARN(("Invalid fraction specification in "
                                      "duration %s",
                                      value));
                        valid = false;
                    }
                    else
                    {
                        fraction_ms = (f0 * 1000u) / f1;
                    }
                }
                else if (rv == 3)
                {
                    /* Decimal format. We can't rely on f0, as leading zeroes
                     * will have been stripped. */
                    size_t len;

                    /* Move our pointer to the fraction */
                    p = strchr(p, '.');

                    if (p != NULL)
                    {
                        /* The odd structure and casting in this function is a
                         * result of trying satisfy PC-Lint. This could be done
                         * in a much more compact, and understandable form
                         * otherwise.
                         */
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
            }
        }

        if (valid)
        {
            if (rv < 2)
            {
                VWSS_LOG_WARN(("Invalid duration format %s", value));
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
                    VWSS_LOG_WARN(("Duration longer than supported %s",
                                 value));

                    duration = UINT32_MAX;
                }
                else if ((minutes >= 60u) ||
                         (seconds >= 60u))
                {
                    duration = 0u;
                    VWSS_LOG_WARN(("Invalid duration field value %s", value));
                }
                else
                {
                    /* If the above checks passed, we can't overflow */
                    /* minutes */
                    duration = (uint32_t) ((duration * 60u) + minutes);
                    /* seconds */
                    duration = (uint32_t) ((duration * 60u) + seconds);
                    /* ms */
                    duration = (uint32_t) ((duration * 1000u) + fraction_ms);
                }
            }
        }
    }

    return duration;
}

uint32_t VWSS_parseDuration(const DOMString value)
{
    uint32_t duration = 0u;

    VWSS_DECLARE_FN();

    if (value != NULL)
    {
        bool valid = true;
        const char *p;
        unsigned int days = 0u;
        unsigned int hours = 0u;
        unsigned int minutes = 0u;
        unsigned int seconds = 0u;
        int rv = 0;

        p = (const char *)value;

        if (*p == '+')
        {
            p++;
        }
        else if (*p == '-')
        {
            VWSS_LOG_WARN(("Negative duration detected %s",
                          value));
            valid = false;
        }
        else if (*p == 'P')
        {
            /* Appendix D format */
            p++;
            rv = sscanf(p, "%1uD%u", &days, &hours);

            hours = 0u; /* Always reset hours. We will read it again
                         * later. */
            if (rv == 2)
            {
                p += 2;
            }
            else if (rv == 1)
            {
                /* 'D' is not present. Reset day count. Don't move
                 * pointer */
                days = 0u;
            }
            else
            {
                /* No integer */
                valid = false;
            }
        }
        else
        {
            /* No sign */
        }

        if (valid)
        {
            /* In CDSv1, the hour field is optional, so read it in first so
             * that failure to find hours does not prevent us reading the
             * minutes and seconds. */
            rv = sscanf(p, "%u", &hours);

            /* Move the pointer to the initial : */
            p = strchr(p, ':');
            if (p == NULL)
            {
                VWSS_LOG_WARN(("Invalid duration format %s", value));
                valid = false;
            }
            else
            {
                rv = sscanf(p, ":%2u:%2u", &minutes, &seconds);
            }
        }

        if (valid)
        {
            if (rv < 2)
            {
                VWSS_LOG_WARN(("Invalid duration format %s", value));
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
                    VWSS_LOG_WARN(("Duration longer than supported %s",
                                 value));

                    duration = UINT32_MAX;
                }
                else if ((minutes >= 60u) ||
                         (seconds >= 60u))
                {
                    duration = 0u;
                    VWSS_LOG_WARN(("Invalid duration field value %s", value));
                }
                else
                {
                    /* If the above checks passed, we can't overflow */
                    /* minutes */
                    duration = (uint32_t) ((duration * 60u) + minutes);
                    /* seconds */
                    duration = (uint32_t) ((duration * 60u) + seconds);
                }
            }
        }
    }

    return duration;
}

uint32_t VWSS_parseRating(const DOMString rat_system, const DOMString value)
{
    uint32_t result = 0u;

    if (rat_system == NULL)
    {
        /* Unspecified ratings system, assume NDS internal */
        result = VWSS_parseUint32(value);
    }
    /* else we need to cope with the specific rating system, which
     * might be mpaa.org, tvguidelines.org, riaa.org, bbfc.co.uk, or
     * some other country specific ratings body.
     */

    return result;
}

SYSTEM_STATUS VWSS_parseURILocator(const DOMString d_str,
                                  SYSTEMLOCATOR_Handle *handle)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    SYSTEM_STATUS sys_status;

    VWSS_DECLARE_FN();

    if ((d_str != NULL) && (handle != NULL))
    {
        sys_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_URI,
                                               SYSTEMLOCATOR_TYPE_URI_RESOURCE,
                                               handle);
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            sys_status = SYSTEMLOCATOR_SetStringProperty(*handle,
                                                SYSTEMLOCATOR_PROPID_S_URI,
                                                (uint8_t *)d_str);
            if (SYSTEM_STATUS_IS_OK(sys_status))
            {
                status = VWS_STATUS_OK;
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to set string property of locator[0x%08x]",
                               sys_status));
                (void)SYSTEMLOCATOR_Delete(*handle);
                *handle = SYSTEMLOCATOR_ILLEGAL_HANDLE;

            }

        }
        else
        {
            VWSS_LOG_ERROR(("Failed to create empty locator[0x%08x]",
                           sys_status));
        }
    }
    return status;
}

SYSTEM_STATUS VWSS_parseLocator(const DOMString ext_rep, SYSTEMLOCATOR_Handle *handle)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();

    if (ext_rep != NULL)
    {
        if (SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Create((uint8_t *)ext_rep, handle)))
        {
            status = VWS_STATUS_OK;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid parameter: NULL external representation of \
                        locator"));
    }

    return status;
}

SYSTEM_STATUS VWSS_parseSubgenre(const DOMString value,
                                uint32_t *genre, uint32_t *subgenre)
{
    uint32_t gen;
    uint32_t subgen;
    int rv = 0;
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();

    rv = sscanf((const char *)value, "%u,%u", &gen, &subgen);

    if (rv < 2)
    {
        VWSS_LOG_WARN(("Invalid genre,subgenre format %s", value));
    }
    else
    {
        if (genre != NULL)
        {
            *genre = gen;
        }
        if (subgenre != NULL)
        {
            *subgenre = subgen;
        }
        status = VWS_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS VWSS_CSVIteratorCreate(const DOMString input,
                                    struct vwss_csv_iterator **iter)
{
    struct vwss_csv_iterator *tmp;
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    VWSS_DECLARE_FN();

    tmp = VWS_alloc(sizeof(*tmp));
    if (tmp != NULL)
    {
        tmp->input = input;
        tmp->in_pos = 0u;
        tmp->buffer = NULL;
        tmp->buffer_size = 0u;

        *iter = tmp;
        status = VWS_STATUS_OK;
    }
    else
    {
        VWSS_LOG_ERROR(("Failed to allocate memory for iterator"));
    }

    return status;
}

SYSTEM_STATUS VWSS_CSVIteratorNext(struct vwss_csv_iterator *iter,
                                  DOMString *output)
{
    uint32_t start_pos = 0u;
    uint32_t esc_chr = 0u;
    uint32_t num_bytes = 0u;
    uint32_t input_len = 0u;
    uint32_t token_len = 0u;
    int i = 0;
    const DOMString str;
    const DOMString orig_str;
    const DOMString rem_str;
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    bool token_found = false;

    VWSS_DECLARE_FN();
    ALLOW_POINTER_ARITHMETIC();

    start_pos = iter->in_pos;
    str = iter->input;
    input_len = dstrlen(iter->input);

    if (start_pos != input_len)
    {
        str = str + start_pos;
        orig_str = str;

        /* try to locate the end of the next token */
        while (!token_found)
        {
            if (*str != 0u)
            {
                esc_chr = 0u;
                rem_str = dstrchr(str, ',');

                if (rem_str != NULL)
                {
                    /* get the length of the token */
                    num_bytes = rem_str - orig_str;
                    i = (int)num_bytes;
                    i--;

                    while ((i >= 0) && (orig_str[i] == (uint8_t)'\\'))
                    {
                        esc_chr++;
                        i--;
                    }

                    if ((esc_chr % 2u) == 0u)
                    {
                        token_found = true;

                        /* increase the start position by the num of bytes
                         * of the token plus an additional byte for the comma
                         * delimiter                                          */

                        start_pos = start_pos + num_bytes + 1u;

                        token_len = num_bytes;
                    }
                    else
                    {
                       str = rem_str + 1u;
                    }
                }
                else
                {
                    /* found the last token */
                    token_found = true;

                    token_len = input_len - start_pos;

                    start_pos = input_len;
                }
            }
            else
            {
                /* this is to capture the case where a comma is found at the
                 * end of the last token of the input list                   */
                token_found = true;

                token_len = input_len - start_pos;

                start_pos = input_len;
            }
        }

        /* having found a token, parse the token to remove escape characters */
        if (token_found)
        {
            uint32_t bytes_read = 0u;
            uint32_t k = 0u;
            uint32_t idx = 0u;
            const DOMString tmp_str;

            if (iter->buffer_size < token_len)
            {
                /* if previous buffer if not null */
                if (iter->buffer != NULL)
                {
                    (void)VWS_free(iter->buffer);
                }

                iter->buffer_size = token_len;

                /* allocate a new buffer length */
                iter->buffer = VWS_alloc((size_t)iter->buffer_size + 1u);
            }

            if (iter->buffer != NULL)
            {
                k = iter->in_pos;
                tmp_str = iter->input;

                if (token_len == 0u)
                {
                    iter->buffer[token_len] = 0u;
                }
                else
                {
                    while (bytes_read < token_len)
                    {
                        /* omit the first escape character, ignore this
                         * character and move on to the next one             */
                        if (tmp_str[k] == (uint8_t)'\\')
                        {
                            k++;
                            bytes_read++;
                        }
                        iter->buffer[idx] = tmp_str[k];

                        bytes_read++;
                        idx++;
                        k++;
                    }

                    iter->buffer[idx] = 0u;
                }

                *output = iter->buffer;

                status = VWS_STATUS_OK;
            }
        }

        iter->in_pos = start_pos;

        VWSS_PLOG_INFO(("Found token %s, token_len: %d "
                       "input_len: %d, start_pos: %d",
                       *output, token_len, input_len, start_pos));

    }
    else
    {
        *output = 0u;
        iter->buffer_size = 0u;
        VWSS_LOG_INFO(("No more tokens to be extracted"));
    }

    return status;
}

SYSTEM_STATUS VWSS_CSVIteratorDestroy(struct vwss_csv_iterator *iter)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    SYSTEM_STATUS status1 = VWS_STATUS_OK;
    SYSTEM_STATUS status2 = VWS_STATUS_OK;

    if (iter->buffer != NULL)
    {
        status1 = VWS_free(iter->buffer);
    }

    status2 = VWS_free(iter);

    if (SYSTEM_STATUS_IS_OK(status1) &&
        SYSTEM_STATUS_IS_OK(status2))
    {
        status = VWS_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS VWSS_formatPrice(uint32_t price, DOMString str_buf)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    /* Buffer required to store maximum 24-bit value. */
    char temp_val[STR_FORMATTED_UINT_STORAGE] = "";

    uint32_t mantissa = price & MAX_SIM_UINT_PRICE;
    int8_t exponent;
    int digits = snprintf(temp_val, sizeof(temp_val) - 1u, "%u", mantissa);

    VWSS_DECLARE_FN();

    /* Extract exponent. */
    price = price >> 24u;
    exponent = (int8_t)price;

    if ((exponent < -6) || (exponent > 6))
    {
        /* Since exponent is an 8-bit value(sign bit + 7 bits), so it will take
         * 4 bytes at max. for its decimal representation. So total bytes to be
         * written turns out to be digits + 4(max bytes for exponent) + 1(for E)
         * which will always be less than our buffer size.
         */
        (void)snprintf((char *)str_buf, (uint32_t)STR_FORMATTED_PRICE_STORAGE,
                       "%sE%d", temp_val, exponent);
    }
    else if ((mantissa != 0u) && (digits > 0))
    {
        int i;

        /* Default position of decimal point is at the end of price. Now
         * exponent defines whether the decimal point needs to move towards left
         *  or right, since exponent can be positive or negative. The sum of
         *  exponent and number of digits in price does two things:
         *  -   It conceptually makes start of price as our reference/default
         *      position of the decimal point.
         *  -   From the new default position of decimal point, we can use
         *      decimal_pt_pos to proceed to set the final position of decimal
         *      point.
         */
        int decimal_pt_pos = digits + exponent;

        if (decimal_pt_pos <= 0)
        {
            /*
             * This block handles the scenarios where final values can be of
             * following forms:
             * -    0.<decimal_pt_pos number of zeros><price>
             * where decimal_pt_pos can be [0, -6]
             */

            /* Set decimal point in the string. */
            (void)strncpy((char *)str_buf, "0.", sizeof("0."));

            /* Set zeros after the decimal point in the string. */
            for (i = decimal_pt_pos; i < 0; i++)
            {
                (void)STRCAT((char *)str_buf, "0");
            }

            /* Copy value now. */
            (void)strncat((char *)str_buf, temp_val, (size_t)digits);
        }
        else
        {
            /*
             * This block handles the scenarios where final values can be of
             * following forms:
             * -    Decimal point is somewhere within the price.
             * -    Decimal point is after the price,
             *             e.g. <price><decimal_pt_pos number of zeros>
             * where decimal_pt_pos can be [0, +6]
             */

            if (decimal_pt_pos < digits)
            {
                i = digits - decimal_pt_pos;

                (void)strncpy((char *)str_buf, temp_val, (size_t)decimal_pt_pos);
                str_buf[decimal_pt_pos] = 0u;
                (void)STRCAT((char *)str_buf, ".");
                (void)strncat((char *)str_buf, &temp_val[decimal_pt_pos],
                              (size_t)i);
            }
            else
            {
                (void)strncpy((char *)str_buf, temp_val, (size_t)digits + 1u);
                str_buf[digits + 1u] = 0u;
                for (i = decimal_pt_pos - digits; i > 0; i--)
                {
                    (void)STRCAT((char *)str_buf, "0");
                }
            }
        }
    }
    else
    {
        (void)strncpy((char *)str_buf, "0", sizeof("0"));
    }

    if (digits < 0)
    {
        VWSS_LOG_WARN(("Failed to successfully extract mantissa"));
    }
    else
    {
        status = VWS_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS VWSS_parsePrice(const DOMString value, uint32_t *sim_price)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_FAILED;
    uint32_t uint_price;
    size_t num_dec_places;
    char price_str[PRICE_UINT_STORAGE] = {0};
    const char *price = (const char *)value;
    const char *dec_pt;
    const char *exponent1;
    const char *exponent2;
    const char *negative;
    ALLOW_POINTER_ARITHMETIC();

    if ((price != NULL) && (sim_price != NULL))
    {
        /* we don't accept negative prices or ones with an exponent */
        exponent1 = strchr(price, 'E');
        exponent2 = strchr(price, 'e');
        negative = strchr(price, '-');

        if ((exponent1 == NULL) && (exponent2 == NULL) && (negative == NULL))
        {
            dec_pt = strchr(price, '.');

            /* decimal point in number? */
            if (dec_pt == NULL)
            {
                /* no, check we haven't got too many digits */
                if (strlen(price) <= (size_t)MAX_PRICE_WHOLE_DIGITS)
                {
                    strncpy(price_str, price, sizeof(price_str));
                    /* price is 10 EXP -2 so add 00 */
                    (void)STRCAT(price_str, "00");
                    ret_status = VWS_STATUS_OK;
                }
            }
            else
            {
                /* check we haven't got too many whole digits */
                if ((dec_pt - price) <= MAX_PRICE_WHOLE_DIGITS)
                {
                    strncat(price_str, price, dec_pt - price);
                    num_dec_places = strlen(dec_pt + 1u);

                    if (num_dec_places == 0u)
                    {
                        /* price is 10 EXP -2 and no dec so add 00 */
                        strcat(price_str, "00");
                    }
                    else if (num_dec_places == 1u)
                    {
                        /* copy the dec number */
                        strncat(price_str, dec_pt + 1u, 1u);
                        /* price is 10 EXP -2 and 1 dec so add 0 */
                        strcat(price_str, "0");                        
                    }
                    else
                    {
                        /* if over than 2 dec places we need not pad with zeros */
                        strncat(price_str, dec_pt + 1u, 2u);
                    }

                    ret_status = VWS_STATUS_OK;
                }
            }

            if (ret_status == VWS_STATUS_OK)
            {
                uint_price = strtoul(price_str, NULL, 10);

                if (uint_price <= MAX_SIM_UINT_PRICE)
                {
                    *sim_price = (uint_price | SIM_PRICE_EXPONENT);
                }
                else
                {
                    ret_status = VWS_STATUS_FAILED;
                }
            }
        }

    }

    return ret_status;
}

void VWSS_formatUint32(uint32_t value, DOMString str_buf)
{
    (void)snprintf((char *)str_buf, (size_t)STR_FORMATTED_UINT_STORAGE,
                   "%u", value);
}

void VWSS_formatInt32(int32_t value, DOMString str_buf)
{
    (void)snprintf((char *)str_buf, (size_t)STR_FORMATTED_INT_STORAGE,
                   "%d", value);
}

void VWSS_formatXuint64(xuint64_t value, DOMString str_buf)
{
    if (xuint64_t_cmp(&value, &u64zero) == 0)
    {
        str_buf[0] = (uint8_t)'0';
        str_buf[1] = 0u;
    }
    else
    {
        xuint64_t ten = u32_to_xuint64_t(0u, 10u);
        uint8_t temp[STR_FORMATTED_UINT64_STORAGE];
        int32_t pos = STR_FORMATTED_UINT64_STORAGE - 1;

        temp[pos] = 0u;

        while (xuint64_t_cmp(&value, &u64zero) != 0)
        {
            xuint64_t digit;

            vwss_xuint64_t_div_mod(&value, &ten, &value, &digit);
            pos--;

            temp[pos] = (uint8_t)(xuint64_t_low(&digit)) + (uint8_t)'0';
        }

        strncpy((char *)str_buf, (char *)&(temp[pos]),
                (uint32_t)STR_FORMATTED_UINT64_STORAGE);
    }
}

DOMString VWSS_formatString(SYSTEMSTRING_Handle str_handle)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    SYSTEM_STATUS sys_status;
    uint32_t string_len = 0u;
    DOMString str_buf = NULL;

    VWSS_DECLARE_FN();

    /* SYSTEMSTRING_NULL_HANDLE is not necessarily an error, the calling
     * external module should trap it if it is.
     */
    if (str_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_GetByteLength(str_handle,
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                &string_len);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VWSS_LOG_ERROR(("SYSTEMSTRING_GetByteLength failed (0x%08x)",
                           sys_status));
            status = VWS_STATUS_FAILED;
        }
        else
        {
            if (string_len == 0u)
            {
                /* this is not an error */
#ifdef VWSS_CONV_DEBUG
                VWSS_LOG_INFO(("SYSTEMSTRING_GetByteLength is zero"));
#endif
            }
        }
    }
    else
    {
        VWSS_LOG_WARN(("System string handle == SYSTEMSTRING_NULL_HANDLE"));
        status = VWS_STATUS_FAILED;
    }

    if (status == VWS_STATUS_OK)
    {
        str_buf = VWS_alloc((size_t)(string_len + 1u));

        if (str_buf == NULL)
        {
            VWSS_LOG_ERROR(("VWS_alloc failed (%u bytes).", string_len + 1u));
            status = VWS_STATUS_FAILED;
        }
        else if (string_len == 0u)
        {
            str_buf[0] = 0u;
        }
        else
        {
            uint32_t actualLength;

            sys_status = SYSTEMSTRING_GetBytes(str_handle,
                                               SYSTEMSTRING_ENCODING_UTF8,
                                               string_len,
                                               &actualLength,
                                               (uint8_t *)str_buf);

            if (!SYSTEM_STATUS_IS_OK(sys_status))
            {
                VWSS_LOG_ERROR(("SYSTEMSTRING_GetBytes failed (0x%08x)",
                        sys_status));
                status = VWS_STATUS_FAILED;
            }
            else
            {
                /* add NULL terminator */
                str_buf[string_len] = 0u;
            }
        }
    }

    if ((status == VWS_STATUS_FAILED) &&
        (str_buf != NULL))
    {
        (void)VWS_free(str_buf);
        str_buf = NULL;
    }

    return str_buf;
}

SYSTEM_STATUS VWSS_formatUtcTime(SYSTEMTIME_TIMEDATE timedate, DOMString str_buf)
{
    SYSTEMTIME_CLOCK_CALENDAR cal;
    SYSTEM_STATUS status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    if (SYSTEM_STATUS_IS_OK(
            SYSTEMTIME_ConvertTimeDateToClockCalendar(timedate, &cal)))
    {
        (void)snprintf((char *)str_buf,
                       (size_t)STR_FORMATTED_DATE_TIME_STORAGE,
                       "%04u-%02u-%02uT%02u:%02u:%02uZ",
                       cal.year, cal.month, cal.day,
                       cal.hour, cal.minute, cal.second);
    }
    else
    {
        VWSS_LOG_ERROR(("Failed to convert time: %ul", timedate));
        status = VWS_STATUS_FAILED;
    }

    return status;
}

SYSTEM_STATUS VWSS_formatLocalTime(SYSTEMTIME_TIMEDATE local_time,
                                  SYSTEMTIME_TIMEDATE utc_time,
                                  DOMString str_buf)
{
    SYSTEMTIME_CLOCK_CALENDAR cal;
    int32_t diff_secs = 0;
    uint32_t offset_secs = 0u;
    uint32_t offset_mins = 0u;
    uint32_t offset_hours = 0u;
    char offset_sign;
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    SYSTEM_STATUS ret;

    VWSS_DECLARE_FN();

    ret = SYSTEMTIME_ConvertTimeDateToClockCalendar(local_time, &cal);

    if (!SYSTEM_STATUS_IS_OK(ret))
    {
        VWSS_LOG_ERROR(("Failed to convert local time: %ul", local_time));
    }
    else
    {
        ret = SYSTEMTIME_GetDifference(utc_time, local_time, &diff_secs);

        if (!SYSTEM_STATUS_IS_OK(ret))
        {
            VWSS_LOG_ERROR(("Failed to compare local time: %ul, utc time: %ul",
                           local_time, utc_time));
        }
        else
        {
            if (diff_secs < 0)
            {
                offset_sign = '-';
                diff_secs *= -1;
                offset_secs = (uint32_t)diff_secs;
            }
            else
            {
                offset_sign = '+';
                offset_secs = (uint32_t)diff_secs;
            }

            /* integer division truncates towards zero */
            offset_hours = offset_secs / S_PER_HOUR;
            offset_mins = (offset_secs % S_PER_HOUR) / S_PER_MINUTE;

            /* Always format in local time, even if offset_secs == 0.
             * This makes it clear that the local time is UTC.
             */
            (void)snprintf((char *)str_buf,
                       (size_t)STR_FORMATTED_DATE_TIME_STORAGE,
                       "%04u-%02u-%02uT%02u:%02u:%02u%c%02u:%02u",
                       cal.year, cal.month, cal.day,
                       cal.hour, cal.minute, cal.second,
                       offset_sign, offset_hours, offset_mins);

            status = VWS_STATUS_OK;
        }
    }

    return status;
}

void VWSS_formatDuration_ms(uint32_t duration_ms, DOMString str_buf)
{
    uint32_t duration_s = duration_ms / 1000u;

    VWSS_formatDuration(duration_s, str_buf);
}

void VWSS_formatDuration(uint32_t duration_s, DOMString str_buf)
{
    uint32_t num_days = duration_s / (24u * 3600u);
    uint32_t num_hours = (duration_s % (24u * 3600u)) / 3600u;
    uint32_t num_minutes = (duration_s % 3600u) / 60u;
    uint32_t num_seconds = duration_s % 60u;

    (void)snprintf((char *)str_buf,
                   (size_t)STR_FORMATTED_DURATION_STORAGE,
                   "P%01uD%02u:%02u:%02u",
                   num_days, num_hours, num_minutes, num_seconds);
}

void VWSS_formatRating(const DOMString rat_system,
                      uint32_t rating,
                      DOMString str_buf)
{
    /* For now, we only have one NDS proprietary rating system, whereby we
     * output the rating as an unsigned integer.
     */
    UNUSED(rat_system);

    VWSS_formatUint32(rating, str_buf);
}

DOMString VWSS_formatInternalURI(SYSTEMLOCATOR_Handle handle)
{
    DOMString ext_rep = NULL;
    uint32_t size;
    SYSTEM_STATUS status;

    VWSS_DECLARE_FN();

    if (handle != SYSTEMLOCATOR_NULL_HANDLE)
    {
        status = SYSTEMLOCATOR_GetSize(handle, &size);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            ext_rep = VWS_alloc((size_t)size);

            if (ext_rep != NULL)
            {
                status = SYSTEMLOCATOR_GetURI(handle, size, ext_rep);

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    VWSS_LOG_ERROR(("Failed to get external representation of "
                                    "locator of size %u [0x%08x]", size, status));
                    (void)VWS_free(ext_rep);
                    ext_rep = NULL;
                }
                else
                {
#ifdef VWSS_CONV_DEBUG
                    VWSS_LOG_INFO(("Retrieved sys locator representation of "
                                    "size %u : %s", size, ext_rep));
#endif
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to allocate memory for external "
                               "representation buffer"));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Failed to get size of locator[0x%08x]", status));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid parameter: NULL sys locator handle"));
    }

    return ext_rep;
}

DOMString VWSS_formatPublicURI(SYSTEMLOCATOR_Handle handle)
{
    DOMString ext_rep = NULL;
    uint32_t size = 0;
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_FAILED;

    VWSS_DECLARE_FN();

    if (handle != SYSTEMLOCATOR_NULL_HANDLE)
    {
#if 0 /* SYSTEMLOCATOR_GetPublicURISize is no-where defined ..Needs to taken up in clean-up activity.*/
        status = SYSTEMLOCATOR_GetPublicURISize(handle, &size);
#endif /* SYSTEMLOCATOR_GetPublicURISize is no-where defined ..Needs to taken up in clean-up activity.*/
        if (SYSTEM_STATUS_IS_OK(status))
        {
            ext_rep = VWS_alloc((size_t)size);

            if (ext_rep != NULL)
            {
#if 0 //* SYSTEMLOCATOR_GetPublicURI is no-where defined ..Needs to taken up in clean-up activity.*/
                status = SYSTEMLOCATOR_GetPublicURI(handle, size, ext_rep);
#endif /* SYSTEMLOCATOR_GetPublicURI is no-where defined ..Needs to taken up in clean-up activity.*/

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    VWSS_LOG_INFO(("Failed to get external representation of "
                                    "locator of size %u [0x%08x]", size, status));
                    (void)VWS_free(ext_rep);
                    ext_rep = NULL;
                }
                else
                {
#ifdef VWSS_CONV_DEBUG
                    VWSS_LOG_INFO(("Retrieved sys locator representation of size %u : %s",
                                   size, ext_rep));
#endif
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to allocate memory for external "
                               "representation buffer"));
            }
        }
        else
        {
            VWSS_LOG_INFO(("Failed to get size of locator[0x%08x]", status));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid parameter: NULL sys locator handle"));
    }

    return ext_rep;
}

DOMString VWSS_formatSubgenre(uint32_t genre, uint32_t sub_genre)
{
    DOMString str_buf = VWS_alloc((size_t)STR_FORMATTED_UINT_STORAGE * 2u);

    if (str_buf != NULL)
    {
        (void)snprintf((char *)str_buf, (size_t)STR_FORMATTED_UINT_STORAGE * 2u,
                       "%u,%u", genre, sub_genre);
    }

    return str_buf;
}

DOMString VWSS_formatLocator(SYSTEMLOCATOR_Handle handle)
{
    DOMString result = NULL;

    /* Always use the public format for locators and fallback to the internal
       format if no public format exists.
    */
    result = VWSS_formatPublicURI(handle);

    /* If public URI is not available then use internal URI */
    if (result == NULL)
    {
        result = VWSS_formatInternalURI(handle);
    }

    return result;
}

