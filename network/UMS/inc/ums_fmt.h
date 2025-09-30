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

#ifndef UMS_FMT_H_
#define UMS_FMT_H_


#include <stdint.h>

#include "nds/xstd.h"

#include "system_common.h"
#include "systemtime.h"

#include "ums_common.h"



/** @defgroup UMS_FMT CDS Formatting Interface
 *  @ingroup UMS_CDS
 *
 * When constructing the property value string to return to UMS, the UMS client
 * can use the methods in this interface to format the string in a compliant manner.
 */

#ifdef __cplusplus
extern "C" {
#endif


/** @addtogroup UMS_FMT
 * @{
 */

/** @brief Macro for constructing return status. */
#define UMS_FMT_STATUS(status, severity)                     \
    SYSTEM_MAKE_COMPONENT_STATUS(UMS_COMP_ID, UMS_MAKE_IF_ID(UMS_FMT_IF_ID), \
                                 (severity), (status))

/** @brief Generic success */
#define UMS_FMT_STATUS_OK UMS_FMT_STATUS(0u, SEVERITY_NONE)

/** @brief Generic failure, unknown reason. */
#define UMS_FMT_STATUS_FAILED UMS_FMT_STATUS(1u, SEVERITY_SEVERE)

/** @brief Invalid input parameter passed into API (e.g. null pointer) */
#define UMS_FMT_STATUS_INVALID_PARAMETER UMS_FMT_STATUS(2u, SEVERITY_SEVERE)

/** @brief Maximum length of a string for a time formatted as %04u-%02u-%02uT%02u:%02u:%02uZ */
#define UMS_FMT_STR_FORMATTED_DATE_TIME_STORAGE (20 + 1)

/** @brief Maximum length of a string for a duration formatted as P%01uD%02u:%02u:%02u */
#define UMS_FMT_STR_FORMATTED_DURATION_STORAGE  (20 + 1)

/** @brief Maximum length of a string for a uint32_t formatted as %u */
#define UMS_FMT_STR_FORMATTED_UINT_STORAGE      (10 + 1)

/** @brief Maximum length of a string for a xuint64_t formatted with %lu */
#define UMS_FMT_STR_FORMATTED_UINT64_STORAGE    (20 + 1)

/** @brief Maximum length of a string for res\@duration formatted as %u:%02u:%02u.%03u
 *  and assuming a maximum of 4 digits for the hours */
#define UMS_FMT_STR_FORMATTED_RES_DUR_STORAGE (14 + 1)

/** @brief Initialises the Formatting interface.
 *  @retval #UMS_FMT_STATUS_OK
 *  @retval #UMS_FMT_STATUS_FAILED
 */
SYSTEM_STATUS UMS_FMT_Init(void);

/** @brief Terminates the Formatting interface.
 *  @retval #UMS_FMT_STATUS_OK
 *  @retval #UMS_FMT_STATUS_FAILED
 */
SYSTEM_STATUS UMS_FMT_Term(void);

/** @brief Formats a 32bit unsigned integer in decimal format into a buffer.
 *  @param[in] value - 32 bit value to be formatted.
 *  @param[in] str_buf - buffer to hold a string formatted uint.
 *             Must be at least #UMS_FMT_STR_FORMATTED_UINT_STORAGE bytes.
 *  @retval #UMS_FMT_STATUS_OK - successfully formatted value.
 *  @retval #UMS_FMT_STATUS_INVALID_PARAMETER - invalid parameter.
 */
SYSTEM_STATUS UMS_FMT_FormatUint32(uint32_t value, UMS_String str_buf);

/** @brief Formats a 64bit unsigned integer in decimal format into a buffer.
 *  @param[in] value - 64 bit value to be formatted.
 *  @param[in] str_buf - buffer to hold a string formatted uint64.
 *             Must be at least #UMS_FMT_STR_FORMATTED_UINT64_STORAGE bytes.
 *  @retval #UMS_FMT_STATUS_OK - successfully formatted value.
 *  @retval #UMS_FMT_STATUS_INVALID_PARAMETER - invalid parameter.
 */
SYSTEM_STATUS UMS_FMT_FormatXuint64(xuint64_t value, UMS_String str_buf);

/** @brief Formats a SYSTEMTIME_TIMEDATE in UTC, ISO 8601 format into a buffer.
 *  @param[in] timedate - to be formatted.
 *  @param[out] str_buf - buffer to hold a string formatted time.
 *              Must be at least #UMS_FMT_STR_FORMATTED_DATE_TIME_STORAGE bytes.
 *  @retval #UMS_FMT_STATUS_OK - successfully converted time.
 *  @retval #UMS_FMT_STATUS_INVALID_PARAMETER - invalid parameter.
 *  @retval #UMS_FMT_STATUS_FAILED - failed to convert time.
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
 * The format is:
 *
 * YYYY '-' MM '-' DD 'T' HH ':' MM ':' SS [ 'Z' |  s HH ':' MM ]
 *
 */
SYSTEM_STATUS UMS_FMT_FormatUtcTime(SYSTEMTIME_TIMEDATE timedate, UMS_String str_buf);

/** @brief Formats a duration (in seconds) as text into a buffer.
 *  @param[in] duration_s - duration in s.
 *  @param[in] str_buf - buffer to hold a string formatted duration.
 *              Must be at least #UMS_FMT_STR_FORMATTED_DURATION_STORAGE bytes.
 *  @retval #UMS_FMT_STATUS_OK - successfully formatted value.
 *  @retval #UMS_FMT_STATUS_INVALID_PARAMETER - invalid parameter.
 *
 * The formats are defined in CDSv3 Appendix B.2.1.4 and Appendix D.1.
 *
 * Format used is:
 *
 * 'P' [ n 'D' ] HH ':' MM ':' SS
 *
 * n - single digit representing number of days.
 *
 * HH - 2 digits representing number of hours (00-23)
 *
 * MM - 2 digits representing minutes (00-59)
 *
 * SS - 2 digits representing seconds (00-59)
 */
SYSTEM_STATUS UMS_FMT_FormatDuration(uint32_t duration_s, UMS_String str_buf);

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
 * @retval #UMS_FMT_STATUS_OK - successfully converted time.
 * @retval #UMS_FMT_STATUS_INVALID_PARAMETER - invalid parameter.
 * @retval #UMS_FMT_STATUS_FAILED - failed to convert time. See note above.
 */
SYSTEM_STATUS UMS_FMT_ParseUtcTime(const UMS_String value,
                                   bool must_be_valid,
                                   SYSTEMTIME_TIMEDATE *timedate);

/** @brief Formats a duration for a res\@duration property as text into a buffer.
 *  @param[in] duration_ms - duration in milliseconds.
 *  @param[in] str_buf - buffer to hold a string formatted duration.
 *              Must be at least #UMS_FMT_STR_FORMATTED_RES_DUR_STORAGE bytes.
 *  @retval #UMS_FMT_STATUS_OK - successfully formatted value.
 *  @retval #UMS_FMT_STATUS_INVALID_PARAMETER - invalid parameter.
 *
 * Format used is:
 *
 * H+ ':' MM ':' SS ['.'FFF]
 *
 * i.e. fractional part to 3 decimal places.
 *
 * H+ - 1 to 4 digits representing number of hours
 *
 * MM - 2 digits representing minutes (00-59)
 *
 * SS - 2 digits representing seconds (00-59)
 *
 * FFF - optional fractional seconds part to 3 decimal places. Will be omitted
 *       if fractional part is 0.
 */
SYSTEM_STATUS UMS_FMT_FormatResDuration(uint32_t duration_ms, UMS_String str_buf);

/** @} */

#ifdef __cplusplus
};
#endif

#endif /* UMS_FMT_H_ */
