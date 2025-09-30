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
#include "ums_diag.h"

#include "system_common.h"
#include "systemstring.h"
#include "systemtime.h"

#include "ustring.h"
#include "ums_conv.h"
#include "ums_fmt.h"
#include "ums_format.h"

SYSTEM_STATUS UMS_FMT_Init()
{
    UMS_LOG_FN_ENTRY();

    UMS_LOG_FN_EXIT(UMS_FMT_STATUS_OK);

    return UMS_FMT_STATUS_OK;


}

SYSTEM_STATUS UMS_FMT_Term()
{
    UMS_LOG_FN_ENTRY();

    UMS_LOG_FN_EXIT(UMS_FMT_STATUS_OK);

    return UMS_FMT_STATUS_OK;

}

SYSTEM_STATUS UMS_FMT_FormatUint32(uint32_t value, UMS_String str_buf)
{
    SYSTEM_STATUS ret_status = UMS_FMT_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("value=%u str_buf=%x", value, str_buf));

    if (str_buf != NULL)
    {
        UMS_FormatUint32(value, str_buf);
        ret_status = UMS_FMT_STATUS_OK;
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_FMT_FormatXuint64(xuint64_t value, UMS_String str_buf)
{
    SYSTEM_STATUS ret_status = UMS_FMT_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("value=%u  str_buf=%x", value, str_buf));

    if (str_buf != NULL)
    {
        UMS_FormatXuint64(value, str_buf);
        ret_status = UMS_FMT_STATUS_OK;
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_FMT_FormatUtcTime(SYSTEMTIME_TIMEDATE timedate, UMS_String str_buf)
{
    SYSTEM_STATUS ret_status = UMS_FMT_STATUS_INVALID_PARAMETER;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("timedate=%u str_buf=%x", timedate, str_buf));

    if (str_buf != NULL)
    {
        if (UMS_FormatUtcTime(timedate, str_buf) == UMS_STATUS_OK)
        {
            ret_status = UMS_FMT_STATUS_OK;
        }
        else
        {
            ret_status = UMS_FMT_STATUS_FAILED;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_FMT_FormatDuration(uint32_t duration_s, UMS_String str_buf)
{
    SYSTEM_STATUS ret_status = UMS_FMT_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("duration_s=%u str_buf=%x", duration_s, str_buf));

    if (str_buf != NULL)
    {
        UMS_FormatDuration(duration_s, str_buf);
        ret_status = UMS_FMT_STATUS_OK;
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_FMT_ParseUtcTime(const UMS_String value,
                                   bool must_be_valid,
                                   SYSTEMTIME_TIMEDATE *timedate)
{
    SYSTEM_STATUS ret_status = UMS_FMT_STATUS_INVALID_PARAMETER;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("value=%s must_be_valid=%d timedate=%u",
                     value, must_be_valid, timedate));

    if ((value != NULL) && (timedate != NULL))
    {
        if (UMS_parseUtcTime(value, must_be_valid, timedate)== UMS_STATUS_OK)
        {
            ret_status = UMS_FMT_STATUS_OK;
        }
        else
        {
            ret_status = UMS_FMT_STATUS_FAILED;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_FMT_FormatResDuration(uint32_t duration_ms, UMS_String str_buf)
{
    SYSTEM_STATUS ret_status = UMS_FMT_STATUS_INVALID_PARAMETER;
    uint32_t duration_s;
    uint32_t num_hours;
    uint32_t num_minutes;
    uint32_t num_seconds;
    uint32_t num_ms;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("duration_ms=%u str_buf=%x", duration_ms, str_buf));

    if (str_buf != NULL)
    {
        duration_s = duration_ms / 1000u;
        num_hours = duration_s / 3600u;
        num_minutes = (duration_s % 3600u) / 60u;
        num_seconds = duration_s % 60u;
        num_ms = duration_ms % 1000u;

        if (num_ms == 0u)
        {
            (void)snprintf((char *)str_buf,
                           (size_t)UMS_FMT_STR_FORMATTED_RES_DUR_STORAGE,
                           "%u:%02u:%02u",
                           num_hours, num_minutes, num_seconds);
        }
        else
        {
            (void)snprintf((char *)str_buf,
                           (size_t)UMS_FMT_STR_FORMATTED_RES_DUR_STORAGE,
                           "%u:%02u:%02u.%03u",
                           num_hours, num_minutes, num_seconds, num_ms);
        }
        ret_status = UMS_FMT_STATUS_OK;
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

