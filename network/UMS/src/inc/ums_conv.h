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

#ifndef UMS_CONV_H
#define UMS_CONV_H

#include <stdbool.h>
#include <stdint.h>

#include "nds/xstd.h"

#include "system_common.h"
#include "systemstring.h"
#include "systemtime.h"
#include "systemlocator.h"
#include "systemutil_xml.h"
#include "ums_common.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_CONV Conversion routines
 * @ingroup UMS_COMMON
 *
 */

/** @addtogroup UMS_CONV
 * @{
 */

struct ums_csv_iterator;

/** Length of a string for a time formatted as %04u-%02u-%02uT%02u:%02u:%02uZ */
#define STR_FORMATTED_DATE_TIME_STORAGE (20 + 1)

/** Max length of a string for a duration formatted as P%01uD%02u:%02u:%02u */
#define STR_FORMATTED_DURATION_STORAGE  (20 + 1)

/** Infinite duration returned by UMS_parseDuration() */
#define UMS_DURATION_INF (0xFFFFFFFFu)

/** Allocates and initialises a ums_csv_iterator structure
 *
 *  @param[in] input Input CSV string. The input string has to exist for the
 *                   lifetime of the iterator.
 *  @param[out] iter The initialised iterator structure
 *
 * @retval #UMS_STATUS_OK if iterator structure initialised successfully
 * @retval #UMS_STATUS_FAILED if iterator structure not initialised successfully
 */
SYSTEM_STATUS UMS_CSVIteratorCreate(const UMS_String input,
                                    struct ums_csv_iterator **iter);

/** Returns the next token in the input string or an error when no more tokens
 *  are available.
 *
 * @note Because this is managed internally, only one \p output value
 * is available at a time. i.e you cannot call this function twice,
 * and expect to have access to two distinct values.
 *
 * @param[in] iter The iterator structure which holds the CSV list
 *                 to be parsed
 *
 * @param[out] output The next token in the CSV list. The caller is not
 *                    responsible for freeing the pointer - it will be
 *                    managed internally.
 *
 * @retval #UMS_STATUS_OK if next token retrieved successfully
 * @retval #UMS_STATUS_FAILED if next token not retrieved successfully
 */
SYSTEM_STATUS UMS_CSVIteratorNext(struct ums_csv_iterator *iter,
                                  UMS_String *output);

/** Free any allocated buffers and the ums_csv_iterator structure
 *
 * @param[in] iter - the iterator structure to be freed
 *
 * @retval #UMS_STATUS_OK if iterator structure freed successfully
 * @retval #UMS_STATUS_FAILED if iterator structure not freed successfully
 */
SYSTEM_STATUS UMS_CSVIteratorDestroy(struct ums_csv_iterator *iter);

/** Convert a text string to an integer.
 *
 * The function will recognize standard decimal, octal and hexadecimal
 * representations of numbers.
 *
 * If the string represents an integer that cannot be represented in a
 * uint32_t, then the closest value shall be returned.
 *
 * If the string does not represent a number, then 0 (zero) shall be
 * returned.
 *
 * @param[in] value - NULL terminated string
 *
 * @return integer value
 */
uint32_t UMS_parseUint32(const UMS_String value);

/** Deserialise the external representation of a locator.
 *
 * @param[in] ext_rep - The external representation of a locator.
 *
 * @param[out] handle - Handle of the corresponding system locator object.
 *
 * @retval #UMS_STATUS_FAILED indicates failure of deserialisation.
 *
 * @retval #UMS_STATUS_OK indicates successful deserialisation.
 */
SYSTEM_STATUS UMS_parseLocator(const UMS_String ext_rep,
                               SYSTEMLOCATOR_Handle *handle);

/** Convert a text string to a duration in seconds
 *
 * Any of the following formats are parsed:
 *
 * [ '+' | '-' ] H+ ':' MM ':' SS [ '.' F+ ]
 *
 * [ '+' | '-' ] H+ ':' MM ':' SS [ '.' F0 '/' F1 ]
 *
 * 'P' [ n 'D' ] HH ':' MM ':' SS
 *
 * HH - 2 digits representing number of hours (00-23)
 *
 * H+ - 1 or more digits representing number of hours
 *
 * MM - 2 digits representing minutes (00-59)
 *
 * SS - 2 digits representing seconds (00-59)
 *
 * F+ - 1 or more digits representing fractions of a second
 *
 * F0 - Numerator of fractional part of second
 *
 * F1 - Denominator of fractional part of second. Must be greater than F0.
 *
 * n - single digit representing number of days.
 *
 * These formats are defined in CDSv3 Appendix B.2.1.4 and Appendix
 * D.1 In CDSv1, the duration format is specified in the table
 * Appendix B for res@@duration.
 *
 * @param[in] value - NULL terminated string
 *
 * @return Number of seconds. If the time cannot be represented in a
 * uint32_t, the closest duration (0s or UINT32_MAX s will be
 * returned). If we cannot parse the string, 0 will be returned.
 * if \p value is INFINITY then #UMS_DURATION_INF will be returned.
 */
uint32_t UMS_parseDuration(const UMS_String value);

/** Convert a text string to a UTC time
 *
 * This function is intended to handle dates and times, as used in the
 * following XML elements:
 *
 * - <upnp:scheduledStartTime>, <upnp:scheduledEndTime>
 * - <upnp:recordedStartDateTime>
 * - <dc:date>
 *
 * The format used by scheduledStartTime and recordedStartDateTime is
 * defined in CDSv3 Appendix D.1, and apart from the timezone offset
 * being optional, is compatible with ISO8601:2004 and RFC3339. CDSv1
 * defines the format for scheduledStartTime and scheduledEndTime in
 * the table in Appendix B without the timezone information.
 *
 * The format used by dc:date is defined by Dublin Core. It recommends
 * using the W3CDTF profile of ISO8601. This means that any of the
 * trailing elements can be omitted.
 *  - http://dublincore.org/documents/dces/
 *  - http://www.w3.org/TR/NOTE-datetime
 *
 * If the string defines a local time, the current local time offset
 * will be removed to retrieve UTC.
 *
 * YYYY '-' MM '-' DD 'T' HH ':' MM ':' SS [ 'Z' |  s HH ':' MM ]
 *
 *
 * @note - if the supplied time does not conform to the syntax above then
 * #UMS_STATUS_FAILED will be returned, however, the routine will still return
 * a time as follows.
 * - if the time is invalid or the time conversion fails then the output time
 * will be set to 00:00:00 01-01-1980.
 * - if the timezone offset is invalid then no adjustment will be made for it.
 * - if a local time is supplied but cannot be adjusted to UTC time then the
 * local time will be returned.
 *
 * @param[in] value - NULL terminated string
 *
 * @param[in] must_be_valid - set to true if \p value should be a
 * valid time. This will cause warnings to be output if an invalid
 * format is detected. Set to false to silence warnings.
 *
 * @param[out] timedate - pointer to storage for the
 * TIMEDATE. Allocated by caller.
 *
 * @retval #UMS_STATUS_OK - successfully converted time.
 * @retval #UMS_STATUS_FAILED - failed to convert time. See note above.
 */
SYSTEM_STATUS UMS_parseUtcTime(const UMS_String value,
                               bool must_be_valid,
                               SYSTEMTIME_TIMEDATE *timedate);

/** Set whether the #UMS_FormatLocator function returns locators in the
 * Public URI form or the internal URI form.
 *
 * @param[in] public_uri True to use the Public URI form or false for the
 * internal form.
 */
void UMS_SetLocatorFormat(bool public_uri);

/** Formats a locator in streamed form, in a buffer allocated in the UMS system
 * memory pool.
 *
 * @param[in] handle - locator handle.
 *
 * @return allocated, formatted string or NULL.
 */
UMS_String UMS_FormatLocator(SYSTEMLOCATOR_Handle handle);

/** Formats a locator in the form returned by GetURI.
 *  #UMS_SV_free must be called when the string is no longer required.
 *
 * @param[in] handle - locator handle.
 *
 * @return allocated, formatted string or NULL.
 */
UMS_String UMS_FormatInternalURI(SYSTEMLOCATOR_Handle handle);

/** Formats a locator in public URI form.
 *  #UMS_SV_free must be called when the string is no longer required.
 *
 * @param[in] handle - locator handle.
 *
 * @return allocated, formatted string or NULL.
 */
UMS_String UMS_FormatPublicURI(SYSTEMLOCATOR_Handle handle);

/** Converts a hex string to equivalent binary data.
 *
 * This function reads ASCII hex characters from an input string and converts them
 * into binary data.
 *
 * The input string must be a hex string, with an even number of characters,
 * otherwise the function will fail.
 *
 * @param[in] hex_string - NULL terminated hex string.
 *
 * @param[out] data - pointer to store the address of a buffer which will contain
 * the converted data. Must be freed with UMS_SV_free() after use.
 *
 * @param[out] data_len - pointer to storage for the buffer length.
 *
 * @retval #UMS_STATUS_OK indicates successful completion of operation.
 * @retval #UMS_STATUS_FAILED indicates failure of operation.
 */
SYSTEM_STATUS UMS_parseHexString(const UMS_String hex_string,
                                 uint8_t **data,
                                 uint32_t *data_len);

/** @} */

/** @endcond */

#endif /* UMS_CONV_H */
