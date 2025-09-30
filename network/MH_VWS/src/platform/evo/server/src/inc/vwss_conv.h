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

#ifndef VWSS_CONV_H
#define VWSS_CONV_H

#include <stdbool.h>
#include <stdint.h>

#include "nds/xstd.h"

#include "system_common.h"
#include "systemstring.h"
#include "systemtime.h"
#include "systemlocator.h"
#include "systemutil_xml.h"

/** @cond PRIVATE_API */

/** @defgroup VWSS_CONV String conversion routines
 * @ingroup VWSS_COMMON
 *
 * This module takes care of parsing strings (as character arrays)
 * received from the XML library into the various type used by Fusion.
 */

/** @addtogroup VWSS_CONV
 * @{
 */

struct vwss_csv_iterator;

/** Length of a string for a time formatted as
 * %04u-%02u-%02uT%02u:%02u:%02u%c%02u:%02u */
#define STR_FORMATTED_DATE_TIME_STORAGE (26) /* 25 + 1 */

/** Max length of a string for a duration formatted as P%01uD%02u:%02u:%02u */
#define STR_FORMATTED_DURATION_STORAGE  (21) /* 20 + 1 */

/** Max length of a string for a price. */
#define STR_FORMATTED_PRICE_STORAGE     (16) /* 15 + 1 */

/** Convert a Boolean style text string to a simple Boolean.
 *
 * The following strings convert to false:
 *
 *  "0", "off", "false"
 *
 * The following strings convert to true:
 *
 * "on", "true"
 *
 * In addition, any non-0 decimal integer representation shall return
 * true.
 *
 * The comparison will ignore case.
 *
 * @param value - NULL terminated string
 *
 * @return \p true or \p false
 */
bool VWSS_parseBool(const DOMString value);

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
uint32_t VWSS_parseUint32(const DOMString value);

/** Converts a DOMString to an unsigned 64-bit integer.
 *
 * The function will recognize standard decimal, octal and hexadecimal
 * representations of numbers. It just operates on the value and does not take
 * care of any prefixes with the value, like 0x,0, +,- etc.
 *
 * If the string represents an integer that cannot be represented in a
 * xuint64_t, then the closest value shall be returned.
 *
 * If the string does not represent a number, then 0 (zero) shall be
 * returned.
 *
 * @param[in] value - NULL terminated string
 *
 * @param[out] out - Pointer to
 *
 * @return integer value xuint64_t variable to store the value.
 */
void VWSS_parseXuint64(const DOMString value, xuint64_t *out);

/** Convert a text string to a SYSTEMSTRING
 *
 * The SYSTEMSTRING will be created, and the caller is responsible for
 * destroying it at an appropriate time.
 *
 * @param[in] value - NULL terminated string
 *
 * @param[out] str_handle - pointer to memory where the
 * SYSTEMSTRING_Handle will be put. Allocated by caller.
 */
void VWSS_parseString(const DOMString value, SYSTEMSTRING_Handle *str_handle);

/** Convert a SYSTEMSTRING to a text string
 *
 * This allocates the appropriate amount of memory to store the string using
 * VWS_alloc(). The caller is responsible for freeing this memory by
 * calling VWS_free().
 *
 * @param[in] str_handle - SYSTEMSTRING_Handle from which to retrieve the text string
 *
 * @param[out] value - NULL terminated string
 *
 * @retval #VWS_STATUS_OK if success in converting SYSTEMSTRING to string
 *
 * @retval #VWS_STATUS_FAILED if failure to convert SYSTEMSTRING
 */
SYSTEM_STATUS VWSS_convSysStrToString(SYSTEMSTRING_Handle str_handle, uint8_t **value);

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
 * will be removed to retrieve UTC. Note that this will lead to errors
 * close to DST changeovers.
 *
 * YYYY '-' MM '-' DD 'T' HH ':' MM ':' SS [ 'Z' |  s HH ':' MM ]
 *
 *
 * @note - if the supplied time does not conform to the syntax above then
 * #VWS_STATUS_FAILED will be returned, however, the routine will still return
 * a time as follows.
 * - if the time is invalid or the time conversion fails then the output time
 * will be set to midnight on January 1st of the SYSTEMTIME_MIN_YEAR.
 * e.g. 00:00:00 01-01-1970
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
 * @retval #VWS_STATUS_OK - successfully converted time.
 * @retval #VWS_STATUS_FAILED - failed to convert time. See note above.
 */
SYSTEM_STATUS VWSS_parseUtcTime(const DOMString value,
                               bool must_be_valid,
                               SYSTEMTIME_TIMEDATE *timedate);

/** Convert a text string to a local time
 *
 * This function is intended to handle dates and times in the same way as
 * #VWSS_parseUtcTime but does not apply the local offset to convert the time
 * into UTC.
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
 * @retval #VWS_STATUS_OK - successfully converted time.
 * @retval #VWS_STATUS_FAILED - failed to convert time.
 */
SYSTEM_STATUS VWSS_parseLocalTime(const DOMString value,
                                 bool must_be_valid,
                                 SYSTEMTIME_TIMEDATE *timedate);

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
 */
uint32_t VWSS_parseDuration(const DOMString value);

/** Convert a text string to a duration in ms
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
 * @return Number of ms. If the time cannot be represented in a
 * uint32_t, the closest duration (0ms or UINT32_MAX ms will be
 * returned). If we cannot parse the string, 0 will be returned.
 */
uint32_t VWSS_parseDuration_ms(const DOMString value);

/** Convert text string to a rating
 *
 * @param[in] rat_system - NULL terminated string containing the
 * rating system being used.
 *
 * @param[in] value - NULL terminated string containing the rating
 * value.
 *
 * @result Rating as a uint32_t appropriate for storage in PCAT.
 */
uint32_t VWSS_parseRating(const DOMString rat_system, const DOMString value);

/** Creates a URI locator.
 *
 * @param[in] d_str - URL for which resource locator is to be created.
 *
 * @param[out] handle - Handle of system locator object.
 *
 * @retval #VWS_STATUS_FAILED indicates failure of operation.
 *
 * @retval #VWS_STATUS_OK indicates successful completion of operation.
 */
SYSTEM_STATUS VWSS_parseURILocator(const DOMString d_str,
                                  SYSTEMLOCATOR_Handle *handle);

/** Deserialise the external representation of a locator.
 *
 * @param[in] ext_rep - The external representation of a locator.
 *
 * @param[out] handle - Handle of the corresponding system locator object.
 *
 * @retval #VWS_STATUS_FAILED indicates failure of deserialisation.
 *
 * @retval #VWS_STATUS_OK indicates successful deserialisation.
 */
SYSTEM_STATUS VWSS_parseLocator(const DOMString ext_rep,
                               SYSTEMLOCATOR_Handle *handle);

/** Extract the genre and subgenre values from the "genre,subgenre" text string
 * and convert to an integer.
 *
 * @param[in] value - NULL terminated string
 * @param[out] genre - pointer to storage for the genre
 * @param[out] subgenre - pointer to storage for the subgenre
 *
 * @retval #VWS_STATUS_FAILED indicates the string does not represent an "x,y" format.
 *
 * @retval #VWS_STATUS_OK indicates successful parsing.
 *
 * If genre or subgenre is NULL, the function will ignore this parameter.
 */
SYSTEM_STATUS VWSS_parseSubgenre(const DOMString value,
                                uint32_t *genre, uint32_t *subgenre);

/** Converts a SIM format price to a DOMString value into a static buffer.
 *
 * @param[in] price - SIM format price as a uint32_t value.
 *
 * @param[out] str_buf - static buffer to hold a string formatted price.
 *                       Must be at least #STR_FORMATTED_PRICE_STORAGE bytes.
 *
 * @retval #VWS_STATUS_FAILED indicates failure of conversion and formatting.
 *
 * @retval #VWS_STATUS_OK indicates successful conversion and formatting.
 */
SYSTEM_STATUS VWSS_formatPrice(uint32_t price, DOMString str_buf);

/** Convert a DOMString price to the SIM format.
 *
 * The fractional part may be absent e.g. 10 but if present will be truncated to
 * two decimal places e.g. 10.1 is accepted but 10.555 will be truncated to
 * 10.55. Numbers with an exponent will not be accepted e.g 42.1E-02.
 *
 * The SIM format for price is
 *     Bits 31-24 = signed exponent
 *     Bits 23-00 = unsigned price
 * e.g. 0xFE0000FF represents actual price = 0x0000FF * (10 EXP (-2)) = 2.55
 *
 * The signed exponent will therefore always be -2 which means the price range
 * is from 0.00 to 167772.15
 *
 * @param[in] value - NULL terminated string containing the price.
 *
 * @param[out] sim_price - price as a uint32_t appropriate for storage in SIM.
 *
 * @retval #VWS_STATUS_OK indicates successful completion of operation.
 *
 * @retval #VWS_STATUS_FAILED indicates failure of operation.
 */
SYSTEM_STATUS VWSS_parsePrice(const DOMString value, uint32_t *sim_price);

/** Formats a 32bit unsigned integer in decimal format into a static buffer.
 *
 * @param[in] value - 32 bit value to be formatted.
 *
 * @param[out] str_buf - static buffer to hold a string formatted uint.
 *                       Must be at least #STR_FORMATTED_UINT_STORAGE bytes.
 */
void VWSS_formatUint32(uint32_t value, DOMString str_buf);

/** Formats a 32bit integer in decimal format into a static buffer.
 *
 * @param[in] value - 32 bit signed value to be formatted.
 *
 * @param[out] str_buf - static buffer to hold a string formatted int.
 *                       Must be at least #STR_FORMATTED_INT_STORAGE bytes.
 */
void VWSS_formatInt32(int32_t value, DOMString str_buf);

/** Formats a 64bit unsigned integer in decimal format into a static buffer.
 *
 * @param[in] value - 64 bit value to be formatted.
 *
 * @param[out] str_buf - static buffer to hold a string formatted uint64.
 *                       Must be at least #STR_FORMATTED_UINT64_STORAGE bytes.
 */
void VWSS_formatXuint64(xuint64_t value, DOMString str_buf);

/** Formats a system string as UTF8.
 *
 * The string buffer is allocated in the VWSS system memory pool.
 *
 * @param[in] str_handle - handle to system string.
 *
 * @return allocated, formatted string or NULL.
 */
DOMString VWSS_formatString(SYSTEMSTRING_Handle str_handle);

/** Formats a SYSTEMTIME_TIMEDATE in UTC, ISO 8601 format into a static buffer.
 *
 * See #VWSS_parseUtcTime for further details on the format.
 *
 * @param[in] timedate - formatted.
 *
 * @param[out] str_buf - static buffer to hold a string formatted time.
 *                       Must be at least #STR_FORMATTED_DATE_TIME_STORAGE bytes.
 *
 * @retval #VWS_STATUS_FAILED indicates failure of conversion and formatting.
 *
 * @retval #VWS_STATUS_OK indicates successful conversion and formatting.
 */
SYSTEM_STATUS VWSS_formatUtcTime(SYSTEMTIME_TIMEDATE timedate, DOMString str_buf);

/** Formats a SYSTEMTIME_TIMEDATE with local and timezone information,
 *  ISO 8601 format into a static buffer.
 *
 * See #VWSS_parseUtcTime for further details on the format.
 *
 * @param[in] local_time - formatted local time.
 *
 * @param[in] utc_time - formatted UTC time.
 *
 * @param[out] str_buf - static buffer to hold a string formatted time.
 *                       Must be at least #STR_FORMATTED_DATE_TIME_STORAGE
 *                       bytes.
 *
 * @retval #VWS_STATUS_FAILED indicates failure of conversion and formatting.
 *
 * @retval #VWS_STATUS_OK indicates successful conversion and formatting.
 */
SYSTEM_STATUS VWSS_formatLocalTime(SYSTEMTIME_TIMEDATE local_time,
                                  SYSTEMTIME_TIMEDATE utc_time,
                                  DOMString str_buf);

/** Formats a duration (in seconds) as text into a static buffer.
 *
 * See Appendix D of the UPnP Content Directory v2 Service for format details.
 *
 * @param[in] duration_s - duration in s.
 *
 * @param[out] str_buf - static buffer to hold a string formatted duration.
 *                       Must be at least #STR_FORMATTED_DURATION_STORAGE bytes.
 */
void VWSS_formatDuration(uint32_t duration_s, DOMString str_buf);

/** Formats a duration (in ms) as text into a static buffer.
 *
 * See Appendix D of the UPnP Content Directory v2 Service for format details.
 *
 * @param[in] duration_ms - duration in ms.
 *
 * @param[out] str_buf - static buffer to hold a string formatted duration.
 *                       Must be at least #STR_FORMATTED_DURATION_STORAGE bytes.
 */
void VWSS_formatDuration_ms(uint32_t duration_ms, DOMString str_buf);

/** Formats a rating into decimal format into a static buffer.
 *
 * The string buffer is allocated in the VWSS system memory pool.
 *
 * @param[in] rating - rating integer.
 * @param[in] rat_system - rating system.
 *
 * @param[out] str_buf - static buffer to hold a string formatted uint.
 *                       Must be at least #STR_FORMATTED_UINT_STORAGE bytes.
 */
void VWSS_formatRating(const DOMString rat_system,
                      uint32_t rating,
                      DOMString str_buf);

/** Formats a locator in streamed form, in a buffer allocated in the VWSS system
 * memory pool.
 *
 * @param[in] handle - locator handle.
 *
 * @return allocated, formatted string or NULL.
 */
DOMString VWSS_formatLocator(SYSTEMLOCATOR_Handle handle);

/** Formats a locator in the form returned by GetURI, in a buffer allocated in
 * the VWSS system memory pool.
 *
 * @param[in] handle - locator handle.
 *
 * @return allocated, formatted string or NULL.
 */
DOMString VWSS_formatInternalURI(SYSTEMLOCATOR_Handle handle);

/** Formats a locator in public URI form, in a buffer allocated in the VWSS system
 * memory pool.
 *
 * @param[in] handle - locator handle.
 *
 * @return allocated, formatted string or NULL.
 */
DOMString VWSS_formatPublicURI(SYSTEMLOCATOR_Handle handle);

/** Formats \p genre and \p sub_genre into "genre,subgenre" format.
 *
 * The string buffer is allocated in the VWSS system memory pool.
 *
 * @param[in] genre
 * @param[in] sub_genre
 *
 * @return allocated, formatted string or NULL.
 */
DOMString VWSS_formatSubgenre(uint32_t genre, uint32_t sub_genre);

/** Allocates and initialises a vwss_csv_iterator structure
 *
 *  @param[in] input Input CSV string. The input string has to exist for the
 *                   lifetime of the iterator.
 *  @param[out] iter The initialised iterator structure
 *
 * @retval #VWS_STATUS_OK if iterator structure initialised successfully
 * @retval #VWS_STATUS_FAILED if iterator structure not initialised successfully
 */
SYSTEM_STATUS VWSS_CSVIteratorCreate(const DOMString input,
                                    struct vwss_csv_iterator **iter);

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
 * @retval #VWS_STATUS_OK if next token retrieved successfully
 * @retval #VWS_STATUS_FAILED if next token not retrieved successfully
 */
SYSTEM_STATUS VWSS_CSVIteratorNext(struct vwss_csv_iterator *iter,
                                  DOMString *output);

/** Free any allocated buffers and the vwss_csv_iterator structure
 *
 * @param[in] iter - the iterator structure to be freed
 *
 * @retval #VWS_STATUS_OK if iterator structure freed successfully
 * @retval #VWS_STATUS_FAILED if iterator structure not freed successfully
 */
SYSTEM_STATUS VWSS_CSVIteratorDestroy(struct vwss_csv_iterator *iter);


/** @} */

/** @endcond */

#endif /* VWSS_CONV_H */
