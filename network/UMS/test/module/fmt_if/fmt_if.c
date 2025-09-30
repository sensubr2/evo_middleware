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

#include "CUnit.h"
#include "TestDB.h"

#include "nds/xstd.h"

#include "system_common.h"
#include "systemtime.h"

#include "ums_common.h"
#include "ums_fmt.h"
#include "ustring.h"

static void test_fmt_init(void)
{
    CU_ASSERT_EQUAL(UMS_FMT_Init(), UMS_FMT_STATUS_OK);
}

static void test_fmt_term(void)
{
    CU_ASSERT_EQUAL(UMS_FMT_Term(), UMS_FMT_STATUS_OK);
}

static void test_fmt_Uint32(void)
{
    SYSTEM_STATUS ret_status;
    uint32_t value = 268435456u; /* Random 32bit integer */
    uint8_t string[UMS_FMT_STR_FORMATTED_UINT_STORAGE] = {0u};
    const UMS_String exp_string = U("268435456");
    const UMS_String exp_string_max = U("4294967295");

    ret_status = UMS_FMT_FormatUint32(value, string);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_OK);
    CU_ASSERT_EQUAL(strcmp((char *)string, (char *)exp_string), 0);

    value = 4294967295u; /* Max 32bit unsigned integer */

    memset(string, 0, (size_t)UMS_FMT_STR_FORMATTED_UINT_STORAGE);

    ret_status = UMS_FMT_FormatUint32(value, string);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_OK);
    CU_ASSERT_EQUAL(strcmp((char *)string, (char *)exp_string_max), 0);

    ret_status = UMS_FMT_FormatUint32(value, NULL);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_INVALID_PARAMETER);
}

static void test_fmt_xuint64(void)
{
    SYSTEM_STATUS ret_status;
    uint8_t string[UMS_FMT_STR_FORMATTED_UINT64_STORAGE] = {0u};
    const UMS_String exp_string = U("4294967296");
    const UMS_String exp_string_max = U("18446744073709551615");
    const UMS_String exp_string_zero = U("0");

    /* Form 64 bit unsigned integer 4294967296 */
    uint32_t high = 1u;
    uint32_t low  = 0u;

    xuint64_t value = u32_to_xuint64_t(high, low);

    ret_status = UMS_FMT_FormatXuint64(value, string);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_OK);
    CU_ASSERT_EQUAL(strcmp((char *)string, (char *)exp_string), 0);

    /* Form the Max 64bit unsigned integer */
    high = 4294967295u;
    low = 4294967295u;
    value = u32_to_xuint64_t(high, low);

    memset(string, 0, (size_t)UMS_FMT_STR_FORMATTED_UINT64_STORAGE);
    ret_status = UMS_FMT_FormatXuint64(value, string);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_OK);
    CU_ASSERT_EQUAL(strcmp((char *)string, (char *)exp_string_max), 0);

    memset(string, 0, (size_t)UMS_FMT_STR_FORMATTED_UINT64_STORAGE);
    ret_status = UMS_FMT_FormatXuint64(0, string);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_OK);
    CU_ASSERT_EQUAL(strcmp((char *)string, (char *)exp_string_zero), 0);

    ret_status = UMS_FMT_FormatXuint64(0, NULL);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_INVALID_PARAMETER);
}

static void test_format_utc_time(void)
{
    /* UTC time for Fri, 23 Dec 2011 13:43:59 */
    SYSTEMTIME_TIMEDATE timedate = (SYSTEMTIME_TIMEDATE)1324647839u;
    uint8_t string[UMS_FMT_STR_FORMATTED_DATE_TIME_STORAGE] = {0u};
    SYSTEM_STATUS ret_status;
    const UMS_String exp_string = U("2011-12-23T13:43:59Z");

    ret_status = UMS_FMT_FormatUtcTime(timedate, string);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_OK);
    CU_ASSERT_EQUAL(strcmp((char *)string, (char *)exp_string), 0);

    /* UTC Time for Sat, 01 Jan 2101 00:00:00 which will make
       SYSTEMTIME_ConvertTimeDateToClockCalendar to fail */
    timedate = (SYSTEMTIME_TIMEDATE)4133980800u;

    ret_status = UMS_FMT_FormatUtcTime(timedate, string);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_FAILED);

    ret_status = UMS_FMT_FormatUtcTime(timedate, NULL);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_INVALID_PARAMETER);
}

static void test_fmt_duration(void)
{
    SYSTEM_STATUS ret_status;
    /* Duration in secs for 2days 1hour 12 mins 30 secs */
    uint32_t duration_s = 177150u;
    uint8_t string[UMS_FMT_STR_FORMATTED_DURATION_STORAGE] = {0u};
    const UMS_String exp_string = U("P2D01:12:30");

    ret_status = UMS_FMT_FormatDuration(duration_s, string);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_OK);
    CU_ASSERT_EQUAL(strcmp((char *)string, (char *)exp_string), 0);

    ret_status = UMS_FMT_FormatDuration(duration_s, NULL);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_INVALID_PARAMETER);
}

static void test_fmt_res_duration(void)
{
    SYSTEM_STATUS ret_status;

    /* Duration in millisecs for 123 hours 45 mins 01 secs */
    uint32_t duration_ms_1 = 445501000u;

    /* Duration in millisecs for 5 hours 23 mins 37 secs 3 millisecs */
    uint32_t duration_ms_2 = 19417003u;

    uint8_t string[UMS_FMT_STR_FORMATTED_RES_DUR_STORAGE] = {0u};

    ret_status = UMS_FMT_FormatResDuration(duration_ms_1, string);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_OK);
    CU_ASSERT_STRING_EQUAL((char *)string, "123:45:01");

    ret_status = UMS_FMT_FormatResDuration(duration_ms_2, string);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_OK);
    CU_ASSERT_STRING_EQUAL((char *)string, "5:23:37.003");

    ret_status = UMS_FMT_FormatResDuration(0u, string);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_OK);
    CU_ASSERT_STRING_EQUAL((char *)string, "0:00:00");

    ret_status = UMS_FMT_FormatResDuration(UINT32_MAX, string);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_OK);
    CU_ASSERT_STRING_EQUAL((char *)string, "1193:02:47.295");

    ret_status = UMS_FMT_FormatResDuration(duration_ms_2, NULL);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_INVALID_PARAMETER);
}

static void test_fmt_parse_utc_time(void)
{
    /* UTC time for Fri, 23 Dec 2011 13:43:59 */
    SYSTEMTIME_TIMEDATE exp_timedate = (SYSTEMTIME_TIMEDATE)1324647839u;
    SYSTEMTIME_TIMEDATE timedate;
    const UMS_String time_str1 = U("2011-12-23T13:43:59Z");
    const UMS_String time_str2 = U("2011");
    SYSTEM_STATUS ret_status;
    int32_t result = 1u;

    ret_status = UMS_FMT_ParseUtcTime(time_str1, true, &timedate);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_OK);
    SYSTEMTIME_Compare(timedate, exp_timedate, &result);
    CU_ASSERT_EQUAL(result, 0);

    ret_status = UMS_FMT_ParseUtcTime(time_str2, true, &timedate);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_FAILED);

    ret_status = UMS_FMT_ParseUtcTime(time_str2, true, &timedate);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_FAILED);

    ret_status = UMS_FMT_ParseUtcTime(time_str2, true, NULL);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_INVALID_PARAMETER);

    ret_status = UMS_FMT_ParseUtcTime(NULL, true, &timedate);
    CU_ASSERT_EQUAL(ret_status, UMS_FMT_STATUS_INVALID_PARAMETER);
}

struct CU_TestInfo format_if_tests[] =
{
    {"Test Format If Init", test_fmt_init},
    {"Test Format If Term", test_fmt_term},
    {"Test Format Uint32", test_fmt_Uint32},
    {"Test Format Uint64", test_fmt_xuint64},
    {"Test Format UTC time", test_format_utc_time},
    {"Test Format Duration", test_fmt_duration},
    {"Test Format res@duration", test_fmt_res_duration},
    {"Test Parse UTC Time string", test_fmt_parse_utc_time},
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo format_if =
{
    "UMS Format Interface module",
    NULL,
    NULL,
    format_if_tests
};

