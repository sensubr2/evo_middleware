/*
 * Copyright (c) NDS Limited 2011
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

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "nds/xstd.h"

#include "system_common.h"
#include "systemstring.h"
#include "systemtime.h"

#include "ustring.h"
#include "ums_diag.h"
#include "ums_mem.h"
#include "ums_fmt.h"
#include "ums_format.h"

/** Divide and modulo two 64 bit numbers and provide the result and remainder as
 * 64 bit numbers.
 *
 * @param[in] a - 64 bit dividend
 * @param[in] b - 64 bit divisor
 * @param[out] quotient - 64 bit quotient
 * @param[out] remainder - 64 bit remainder
 */
static void ums_xuint64_t_div_mod(const xuint64_t *const a,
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

void UMS_FormatUint32(uint32_t value, UMS_String str_buf)
{
    (void)snprintf((char *)str_buf, (size_t)UMS_FMT_STR_FORMATTED_UINT_STORAGE,
                   "%u", value);
}

void UMS_FormatXuint64(xuint64_t value, UMS_String str_buf)
{
    if (xuint64_t_cmp(&value, &u64zero) == 0)
    {
        str_buf[0] = (uint8_t)'0';
        str_buf[1] = 0u;
    }
    else
    {
        xuint64_t ten = u32_to_xuint64_t(0u, 10u);
        uint8_t temp[UMS_FMT_STR_FORMATTED_UINT64_STORAGE];
        int32_t pos = UMS_FMT_STR_FORMATTED_UINT64_STORAGE - 1;

        temp[pos] = 0u;

        while (xuint64_t_cmp(&value, &u64zero) != 0)
        {
            xuint64_t digit;

            ums_xuint64_t_div_mod(&value, &ten, &value, &digit);
            pos--;

            temp[pos] = (uint8_t)(xuint64_t_low(&digit)) + (uint8_t)'0';
        }

        strncpy((char *)str_buf, (char *)&(temp[pos]),
                (uint32_t)UMS_FMT_STR_FORMATTED_UINT64_STORAGE);
    }
}

SYSTEM_STATUS UMS_FormatUtcTime(SYSTEMTIME_TIMEDATE timedate, UMS_String str_buf)
{
    SYSTEMTIME_CLOCK_CALENDAR cal;
    SYSTEM_STATUS status = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    if (SYSTEM_STATUS_IS_OK(
            SYSTEMTIME_ConvertTimeDateToClockCalendar(timedate, &cal)))
    {
        (void)snprintf((char *)str_buf,
                       (size_t)UMS_FMT_STR_FORMATTED_DATE_TIME_STORAGE,
                       "%04u-%02u-%02uT%02u:%02u:%02uZ",
                       cal.year, cal.month, cal.day,
                       cal.hour, cal.minute, cal.second);
    }
    else
    {
        UMS_LOG_ERROR(("Failed to convert time: %ul", timedate));
        status = UMS_STATUS_FAILED;
    }

    return status;
}

void UMS_FormatDuration(uint32_t duration_s, UMS_String str_buf)
{
    uint32_t num_days = duration_s / (24u * 3600u);
    uint32_t num_hours = (duration_s % (24u * 3600u)) / 3600u;
    uint32_t num_minutes = (duration_s % 3600u) / 60u;
    uint32_t num_seconds = duration_s % 60u;

    (void)snprintf((char *)str_buf,
                   (size_t)UMS_FMT_STR_FORMATTED_DURATION_STORAGE,
                   "P%01uD%02u:%02u:%02u",
                   num_days, num_hours, num_minutes, num_seconds);
}



