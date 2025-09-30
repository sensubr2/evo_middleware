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
 * File :        convert_utils.h
 * Description :
 */

#ifndef CONVERT_UTILS_H_
#define CONVERT_UTILS_H_

#include <stddef.h>
#include <stdint.h>
#include "systemtime.h"

#include "nds/xstd.h"

/** Convert SYSTEMTIME to formatted clock calendar string
 *
 * @param[in] timedate - SYSTEMTIME
 *
 * @param[out] string - formatted string result
 *
 * @param[in] string_len - string length for result
 *
 */
void UMSTest_formatUtcTime(SYSTEMTIME_TIMEDATE timedate,
                           char *string, size_t string_len);

/** Convert formatted clock calendar string to SYSTEMTIME
 *
 * @param[in] value - formatted clock calendar string
 *
 * @param[out] timedate - result container for SYSTEMTIME
 *
 */
void UMSTest_parseUtcTime(const char *value,
                          SYSTEMTIME_TIMEDATE *timedate);

/** Convert formatted event duration string to seconds
 *
 * @param[in] value - formatted event duration string
 *
 * @return seconds
 *
 */
uint32_t UMSTest_parseDuration(const char *value);

/** Convert formatted event duration string to seconds
 *
 * @param[in] value - formatted event duration string
 *
 * @return milliseconds
 *
 */
uint32_t UMSTest_parseDuration_ms(const char *value);

/** Formats a 64bit unsigned integer in decimal format
 *
 * @param[in] value - 64 bit value to be formatted.
 *
 * @return allocated, formatted string or NULL.
 */
const char *UMSTest_formatXuint64(xuint64_t value);

/** Convert formatted xuint64_t string to xuint64_t
 *
 * @param[in] value - formatted xuint64_t string
 * @param[out] out - address to store output value
 *
 */
void UMSTest_parseXuint64(const char *value, xuint64_t *out);

#endif /* CONVERT_UTILS_H_ */
