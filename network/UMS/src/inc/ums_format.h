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

#ifndef UMS_FORMAT_H_
#define UMS_FORMAT_H_


#include <stdint.h>

#include "nds/xstd.h"

#include "system_common.h"
#include "systemtime.h"

#include "ums_common.h"

/** @brief Formats a 32bit unsigned integer in decimal format into a buffer.
 *  @param[in] value - 32 bit value to be formatted.
 *  @param[in] str_buf - buffer to hold a string formatted uint.
 *             Must be at least #UMS_FMT_STR_FORMATTED_UINT_STORAGE bytes.
 */
void UMS_FormatUint32(uint32_t value, UMS_String str_buf);

/** @brief Formats a 64bit unsigned integer in decimal format into a buffer.
 *  @param[in] value - 64 bit value to be formatted.
 *  @param[in] str_buf - buffer to hold a string formatted uint64.
 *             Must be at least #UMS_FMT_STR_FORMATTED_UINT64_STORAGE bytes.
 */
void UMS_FormatXuint64(xuint64_t value, UMS_String str_buf);

/** @brief Formats a SYSTEMTIME_TIMEDATE in UTC, ISO 8601 format into a buffer.
 *  @param[in] timedate - to be formatted.
 *  @param[out] str_buf - buffer to hold a string formatted time.
 *              Must be at least #UMS_FMT_STR_FORMATTED_DATE_TIME_STORAGE bytes.
 * @retval #UMS_FMT_STATUS_OK
 * @retval #UMS_FMT_STATUS_FAILED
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
SYSTEM_STATUS UMS_FormatUtcTime(SYSTEMTIME_TIMEDATE timedate, UMS_String str_buf);

/** @brief Formats a duration (in seconds) as text into a buffer.
 *  @param[in] duration_s - duration in s.
 *  @param[in] str_buf - buffer to hold a string formatted duration.
 *              Must be at least #UMS_FMT_STR_FORMATTED_DURATION_STORAGE bytes.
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
void UMS_FormatDuration(uint32_t duration_s, UMS_String str_buf);

/** @} */

#endif /* UMS_FORMAT_H_ */

