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
#include <stddef.h>

#include "system_common.h"

#include "ustring.h"
#include "ums_diag.h"
#include "ums_common.h"
#include "ums_common_priv.h"

#include "ums_conv.h"
#include "ums_mem.h"


/*****************/
/* Local defines */
/*****************/

/** Number of seconds in an hour.
 *
 * 60 minutes in an hour * 60 seconds per minute.
 */
#define S_PER_HOUR (60u * 60u)

/** Maximum number of hours supported by duration (s) */
#define MAX_HOURS_S (UINT32_MAX / S_PER_HOUR)

/***************/
/* Local types */
/***************/

/** Iterator structure for CSV list */
struct ums_csv_iterator
{
    const UMS_String input;
    uint32_t in_pos;
    bool empty_last_token;
    UMS_String buffer;
    uint32_t buffer_size;
};

/*******************/
/* Local variables */
/*******************/

/** Whether locators should be formated using GetPublicURI or GetURI */
static bool f_locator_use_public_uri = false;


/*******************/
/* Local functions */
/*******************/


/** Converts an ASCII hex character to the corresponding nibble.
 *
 * Only hex characters are supported. Therefore the input character must belong
 * to the following set: ‘0’, ‘1’, ‘2’, ‘3’, ‘4’, ‘5’, ‘6’, ‘7’, ‘8’, ‘9’, ‘A’,
 * ‘B’, ‘C’, ‘D’, ‘E’, ‘F’.
 *
 * @param[in] value - character to convert.
 * @param[out] nibble - storage for the nibble (nibble will be stored in
 * least significant 4 bits).
 *
 * @retval #UMS_STATUS_OK upon successful completion else #UMS_STATUS_FAILED.
 */
static SYSTEM_STATUS asciiHexToNibble(uint8_t value, uint8_t *nibble)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    if ((value >= (uint8_t)'0') && (value <= (uint8_t)'9'))
    {
        *nibble = (value - (uint8_t)'0');
    }
    else if ((value >= (uint8_t)'A') && (value <= (uint8_t)'F'))
    {
        *nibble = ((value - (uint8_t)'A') + 10u) ;
    }
    else
    {
        UMS_LOG_WARN(("Failed to convert character (code: %u) "
                       "to nibble", value));
        status = UMS_STATUS_FAILED;
    }

    return status;
}

/** Construct a byte from two hex characters.
 *
 * @param[in] left_value - a character that will be converted to
 * the most significant nibble.
 * @param[in] right_value - a character that will be converted to
 * the least significant nibble.
 * @param[out] byte - storage for the assembled byte.
 *
 * @retval #UMS_STATUS_OK upon successful completion else #UMS_STATUS_FAILED.
 */
static SYSTEM_STATUS asciiHexCharsToByte(uint8_t left_value,
                                         uint8_t right_value,
                                         uint8_t *byte)
{
    SYSTEM_STATUS status;
    uint8_t nibble;

    status = asciiHexToNibble(left_value, &nibble);
    if (status == UMS_STATUS_OK)
    {
        *byte = ((uint8_t)(nibble << 4u)) & 0xF0u;

        status = asciiHexToNibble(right_value, &nibble);
        if (status == UMS_STATUS_OK)
        {
            *byte |= (nibble & 0x0Fu);
        }
    }

    return status;
}

/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS UMS_CSVIteratorCreate(const UMS_String input,
                                    struct ums_csv_iterator **iter)
{
    struct ums_csv_iterator *tmp;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    UMS_DECLARE_FN();

    tmp = UMS_SV_alloc(sizeof(*tmp));
    if (tmp != NULL)
    {
        tmp->input = input;
        tmp->in_pos = 0u;

        /* if the input is an empty string then we'll return an empty string as
         * the token. */
        if ((input != NULL) && (input[0] == 0u))
        {
            tmp->buffer = UMS_SV_alloc(1u);
            tmp->buffer_size = 1u;
            tmp->buffer[0] = 0u;
            tmp->empty_last_token = true;
        }
        else
        {
            tmp->buffer = NULL;
            tmp->buffer_size = 0u;
            tmp->empty_last_token = false;
        }
        *iter = tmp;
        status = UMS_STATUS_OK;
    }
    else
    {
        UMS_LOG_ERROR(("Failed to allocate memory for iterator"));
    }

    return status;
}

SYSTEM_STATUS UMS_CSVIteratorNext(struct ums_csv_iterator *iter,
                                  UMS_String *output)
{
    uint32_t start_pos = 0u;
    uint32_t esc_chr = 0u;
    uint32_t num_bytes = 0u;
    uint32_t input_len = 0u;
    uint32_t token_len = 0u;
    int i = 0;
    const UMS_String str;
    const UMS_String orig_str;
    const UMS_String rem_str;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    bool token_found = false;

    UMS_DECLARE_FN();
    ALLOW_POINTER_ARITHMETIC();

    start_pos = iter->in_pos;
    str = iter->input;
    input_len = ustrlen(iter->input);

    if (start_pos != input_len)
    {
        str = str + start_pos;
        orig_str = str;

        /* try to locate the end of the next token */
        while (!token_found)
        {
            esc_chr = 0u;
            rem_str = ustrchr(str, ',');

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

                    /* we found a comma and after consuming it we are at the
                     * end of the input string so we need to return an empty last
                     * token. */
                    if (start_pos == input_len)
                    {
                        iter->empty_last_token = true;
                    }
                    token_len = num_bytes;
                    break;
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
                break;
            }
        }

        /* having found a token, parse the token to remove escape characters */
        if (token_found)
        {
            uint32_t bytes_read = 0u;
            uint32_t k = 0u;
            uint32_t idx = 0u;
            const UMS_String tmp_str;

            /* must have been an empty token i.e ",," */
            if (token_len == 0u)
            {
                if (iter->buffer == NULL)
                {
                    iter->buffer = UMS_SV_alloc(1u);
                    iter->buffer_size = 1u;
                }
            }
            else
            {
                if (iter->buffer_size < token_len)
                {
                    iter->buffer_size = token_len;

                    /* allocate a new buffer length */
                    iter->buffer = UMS_SV_realloc(iter->buffer,
                                                  (size_t)iter->buffer_size + 1u);
                }
            }

            if (iter->buffer != NULL)
            {
                k = iter->in_pos;
                tmp_str = iter->input;

                if (token_len == 0u)
                {
                    iter->buffer[0] = 0u;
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

                status = UMS_STATUS_OK;
            }
        }

        iter->in_pos = start_pos;

        UMS_LOG_INFO(("Found token %s, token_len : %d\
                       input_len : %d, start_pos : %d",
                       *output, token_len, input_len, start_pos));

    }
    else
    {
        if (iter->empty_last_token == true)
        {
            iter->buffer[0] = 0u;
            *output = iter->buffer;
            iter->empty_last_token = false;
            status = UMS_STATUS_OK;
        }
        else
        {
            *output = 0u;
            iter->buffer_size = 0u;
            UMS_LOG_INFO(("No more tokens to be extracted"));
        }
    }

    return status;
}

SYSTEM_STATUS UMS_CSVIteratorDestroy(struct ums_csv_iterator *iter)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    SYSTEM_STATUS status1 = UMS_STATUS_OK;
    SYSTEM_STATUS status2 = UMS_STATUS_OK;

    if (iter->buffer != NULL)
    {
        status1 = UMS_SV_free(iter->buffer);
    }

    status2 = UMS_SV_free(iter);

    if (SYSTEM_STATUS_IS_OK(status1) &&
        SYSTEM_STATUS_IS_OK(status2))
    {
        status = UMS_STATUS_OK;
    }

    return status;
}

uint32_t UMS_parseUint32(const UMS_String value)
{
    unsigned long result = 0u;

    UMS_DECLARE_FN();

    if (value != NULL)
    {
        /* Check for negative sign. For now we are not concerned about any other
         * formatting issues in the UMS_String passed for conversion.
         */
        if (*value != (uint8_t)'-')
        {
            result = strtoul((char *)value, NULL, 10);

            if (result >= UINT32_MAX)
            {
                result = UINT32_MAX;
            }
        }
    }
    return (uint32_t)result;
}

SYSTEM_STATUS UMS_parseLocator(const UMS_String ext_rep, SYSTEMLOCATOR_Handle *handle)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;

    UMS_DECLARE_FN();

    if (ext_rep != NULL)
    {
        if (SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Create((uint8_t *)ext_rep, handle)))
        {
            status = UMS_STATUS_OK;
        }
    }
    else
    {
        UMS_LOG_ERROR(("Invalid parameter: NULL external representation of \
                        locator"));
    }

    return status;
}

uint32_t UMS_parseDuration(const UMS_String value)
{
    uint32_t duration = 0u;

    UMS_DECLARE_FN();

    if (value != NULL)
    {
        if (ucstrcmp("INFINITY", value) == 0)
        {
            duration = UMS_DURATION_INF;
        }
        else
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
                UMS_LOG_WARN(("Negative duration detected %s",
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
                    UMS_LOG_WARN(("Invalid duration format %s", value));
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
                    UMS_LOG_WARN(("Invalid duration format %s", value));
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
                        UMS_LOG_WARN(("Duration longer than supported %s",
                                     value));

                        duration = UINT32_MAX;
                    }
                    else if ((minutes >= 60u) ||
                             (seconds >= 60u))
                    {
                        duration = 0u;
                        UMS_LOG_WARN(("Invalid duration field value %s", value));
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
    }

    return duration;
}

SYSTEM_STATUS UMS_parseUtcTime(const UMS_String value,
                               bool must_be_valid,
                               SYSTEMTIME_TIMEDATE *timedate)
{
    SYSTEMTIME_CLOCK_CALENDAR t;
    SYSTEM_STATUS status;
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    bool reset_time = false;

    UMS_DECLARE_FN();

    if (value != NULL)
    {
        uint32_t year = 1980u;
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
                UMS_LOG_WARN(("Invalid time format %s", value));
            }
            ret_status = UMS_STATUS_FAILED;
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
                UMS_LOG_WARN(("Invalid date/time range %s (0x%x)",
                              value, status));
            }
            ret_status = UMS_STATUS_FAILED;
            reset_time = true;
        }
        else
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
                        UMS_LOG_WARN(("Invalid TZ offset %s. Assuming UTC",
                                      &value[20]));
                    }
                    ret_status = UMS_STATUS_FAILED;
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
                            UMS_LOG_WARN(("Can't convert time to UTC %s (0x%x)",
                                          value, status));
                        }
                        ret_status = UMS_STATUS_FAILED;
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
                        UMS_LOG_WARN((
                                   "Can't convert local time to UTC %s (0x%x)",
                                   value, status));
                    }
                    ret_status = UMS_STATUS_FAILED;
                }
            }
            else
            {
                if (must_be_valid)
                {
                    UMS_LOG_WARN(("Incomplete time or invalid TZ %s. Assuming UTC",
                                  value));
                }
                ret_status = UMS_STATUS_FAILED;
            }
        }
    }
    else
    {
        reset_time = true;
        ret_status = UMS_STATUS_FAILED;
    }

    if (reset_time)
    {
        /* Output a default time */
        t.year   = 1980u;
        t.month  = 1u;
        t.day    = 1u;
        t.hour   = 0u;
        t.minute = 0u;
        t.second = 0u;

        status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&t, timedate);
        if (status != SYSTEMTIME_STATUS_OK)
        {
            UMS_LOG_WARN(("Error setting default time",
                          value, status));
        }
    }

    return ret_status;
}

SYSTEM_STATUS UMS_parseHexString(const DOMString hex_string,
                                 uint8_t **data,
                                 uint32_t *data_len)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    if ((hex_string == NULL) || (data == NULL) || (data_len == NULL))
    {
        UMS_LOG_ERROR(("Invalid parameter: NULL input data"));
        status = UMS_STATUS_FAILED;
    }
    else
    {
        uint32_t i, j = 0u;
        uint32_t hex_string_len = (uint32_t)ustrlen(hex_string);

        if (hex_string_len == 0u)
        {
            UMS_LOG_WARN(("Invalid parameter: empty input string"));
            status = UMS_STATUS_FAILED;
        }
        else if ((hex_string_len % 2u) != 0u)
        {
            UMS_LOG_WARN(("Invalid parameter: incorrect length "
                           "of input string"));
            status = UMS_STATUS_FAILED;
        }
        else
        {
            uint8_t *buffer = NULL;
            uint32_t buffer_length = hex_string_len / 2u;

            buffer = UMS_SV_alloc((size_t)buffer_length);
            if (buffer == NULL)
            {
                UMS_LOG_ERROR(("Failed to allocate memory for result buffer"));
                buffer_length = 0u;
                status = UMS_STATUS_FAILED;
            }
            else
            {
                for (i = 0u; i < buffer_length; i++)
                {
                    if (asciiHexCharsToByte(hex_string[j], hex_string[j+1u],
                            &(buffer[i])) != UMS_STATUS_OK)
                    {
                        UMS_LOG_WARN(("Failed to assemble a byte"));
                        (void)UMS_SV_free(buffer);
                        status = UMS_STATUS_FAILED;
                        break;
                    }
                    j += 2u;
                }
            }

            if (status == UMS_STATUS_OK)
            {
                *data = buffer;
                *data_len = buffer_length;
            }
        }
    }

    return status;
}

UMS_String UMS_FormatInternalURI(SYSTEMLOCATOR_Handle handle)
{
    UMS_String ext_rep = NULL;
    uint32_t size;
    SYSTEM_STATUS status;

    UMS_DECLARE_FN();

    if (handle != SYSTEMLOCATOR_NULL_HANDLE)
    {
        status = SYSTEMLOCATOR_GetSize(handle, &size);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            ext_rep = UMS_SV_alloc((size_t)size);

            if (ext_rep != NULL)
            {
                status = SYSTEMLOCATOR_GetURI(handle, size, ext_rep);

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to get external representation of "
                                    "locator of size %u [0x%08x]", size, status));
                    (void)UMS_SV_free(ext_rep);
                    ext_rep = NULL;
                }
                else
                {
                    UMS_LOG_INFO(("Retrieved sys locator representation of "
                                    "size %u : %s", size, ext_rep));
                }
            }
            else
            {
                UMS_LOG_ERROR(("Failed to allocate memory for external "
                               "representation buffer"));
            }
        }
        else
        {
            UMS_LOG_ERROR(("Failed to get size of locator[0x%08x]", status));
        }
    }
    else
    {
        UMS_LOG_ERROR(("Invalid parameter: NULL sys locator handle"));
    }

    return ext_rep;
}

#ifdef UMS_PRJ_USE_PUBLIC_URI_LOCATORS
UMS_String UMS_FormatPublicURI(SYSTEMLOCATOR_Handle handle)
{
    UMS_String ext_rep = NULL;
    uint32_t size;
    SYSTEM_STATUS status;

    UMS_DECLARE_FN();

    if (handle != SYSTEMLOCATOR_NULL_HANDLE)
    {
        status = SYSTEMLOCATOR_GetPublicURISize(handle, &size);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            ext_rep = UMS_SV_alloc((size_t)size);

            if (ext_rep != NULL)
            {
                status = SYSTEMLOCATOR_GetPublicURI(handle, size, ext_rep);

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to get external representation of "
                                    "locator of size %u [0x%08x]", size, status));
                    (void)UMS_SV_free(ext_rep);
                    ext_rep = NULL;
                }
                else
                {
                    UMS_LOG_INFO(("Retrieved sys locator representation of size %u : %s",
                                   size, ext_rep));
                }
            }
            else
            {
                UMS_LOG_ERROR(("Failed to allocate memory for external "
                               "representation buffer"));
            }
        }
        else
        {
            UMS_LOG_ERROR(("Failed to get size of locator[0x%08x]", status));
        }
    }
    else
    {
        UMS_LOG_ERROR(("Invalid parameter: NULL sys locator handle"));
    }

    return ext_rep;
}
#endif

void UMS_SetLocatorFormat(bool public_uri)
{
    f_locator_use_public_uri = public_uri;
}

UMS_String UMS_FormatLocator(SYSTEMLOCATOR_Handle handle)
{
    UMS_String result;

#ifdef UMS_PRJ_USE_PUBLIC_URI_LOCATORS
    if (f_locator_use_public_uri)
    {
        result = UMS_FormatPublicURI(handle);
    }
    else
#endif
    {
        result = UMS_FormatInternalURI(handle);
    }

    return result;
}

