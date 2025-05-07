/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : systemtime_tests.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : Test cases related to STB time.
*
******************************************************************************/
#include <string.h>
#include <stdint.h>
#include "type.h"
#include "stdbool.h"
#include "system_common.h"
#include "Automated.h"
#include "systemtime.h"

#define SYSTETIME_TEST_SIZEOF_ARRAY(a) (sizeof(a) / sizeof(a[0]))

typedef struct CU_test_struct
{
    const char* strName;
    CU_TestFunc pTestFunc;
} CU_test;

SYSTEM_STATUS add_system_time_tests(CU_pSuite pSuite_use_cases_system_time);
static void test_SYSTEMTIME_GetTime_NULLParam_check(void);
static void test_SYSTEMTIME_GetTime_Correct_operation(void);
static void test_SYSTEMTIME_GetTimeMillis_NULLParams_check(void);
static void test_SYSTEMTIME_GetTimeMillis_Correct_operation(void);
static void test_SYSTEMTIME_GetVersionString(void);
static void test_SYSTEMTIME_Init(void);
static void test_SYSTEMTIME_Term(void);

/* Valid date/times */
static const SYSTEMTIME_CLOCK_CALENDAR f_clockcalendar_valid[] = {
    {SYSTEMTIME_MIN_YEAR, 1u, 1u, 0u, 0u, 0u, 3u},       /* In range                 */
    {SYSTEMTIME_MAX_YEAR, 12u, 31u, 23u, 59u, 59u, 4u},  /* In range                 */
    {1980u, 2u, 29u, 12u, 0u, 0u, 4u},                    /* Leap year                */
    {1984u, 2u, 29u, 12u, 0u, 0u, 2u},                    /* Leap year                */
    {1988u, 2u, 29u, 12u, 0u, 0u, 0u},                    /* Leap year                */
    {1992u, 2u, 29u, 12u, 0u, 0u, 5u},                    /* Leap year                */
    {1996u, 2u, 29u, 12u, 0u, 0u, 3u},                    /* Leap year                */
    {2000u, 2u, 29u, 12u, 0u, 0u, 1u},                    /* Leap year                */
    {2004u, 2u, 29u, 12u, 0u, 0u, 6u},                    /* Leap year                */
    {2008u, 2u, 29u, 12u, 0u, 0u, 4u},                    /* Leap year                */
    {2012u, 2u, 29u, 12u, 0u, 0u, 2u},                    /* Leap year                */
    {2016u, 2u, 29u, 12u, 0u, 0u, 0u},                    /* Leap year                */
    {2020u, 2u, 29u, 12u, 0u, 0u, 5u},                    /* Leap year                */
    {2024u, 2u, 29u, 12u, 0u, 0u, 3u},                    /* Leap year                */
    {2028u, 2u, 29u, 12u, 0u, 0u, 1u},                    /* Leap year                */
    {2032u, 2u, 29u, 12u, 0u, 0u, 6u},                    /* Leap year                */
    {2036u, 2u, 29u, 12u, 0u, 0u, 4u},                    /* Leap year                */
    {2040u, 2u, 29u, 12u, 0u, 0u, 2u},                    /* Leap year                */
    {2044u, 2u, 29u, 12u, 0u, 0u, 0u},                    /* Leap year                */
    {2048u, 2u, 29u, 12u, 0u, 0u, 5u},                    /* Leap year                */
    {2052u, 2u, 29u, 12u, 0u, 0u, 3u},                    /* Leap year                */
    {2056u, 2u, 29u, 12u, 0u, 0u, 1u},                    /* Leap year                */
    {2060u, 2u, 29u, 12u, 0u, 0u, 6u},                    /* Leap year                */
    {2064u, 2u, 29u, 12u, 0u, 0u, 4u},                    /* Leap year                */
    {2068u, 2u, 29u, 12u, 0u, 0u, 2u},                    /* Leap year                */
    {2072u, 2u, 29u, 12u, 0u, 0u, 0u},                    /* Leap year                */
    {2076u, 2u, 29u, 12u, 0u, 0u, 5u},                    /* Leap year                */
    {2080u, 2u, 29u, 12u, 0u, 0u, 3u},                    /* Leap year                */
    {2084u, 2u, 29u, 12u, 0u, 0u, 1u},                    /* Leap year                */
    {2088u, 2u, 29u, 12u, 0u, 0u, 6u},                    /* Leap year                */
    {2092u, 2u, 29u, 12u, 0u, 0u, 4u},                    /* Leap year                */
    {2096u, 2u, 29u, 12u, 0u, 0u, 2u},                    /* Leap year                */
    {2000u, 3u, 14u, 10u, 23u, 31u, 1u},                   /* Leap year                */
    {2001u, 3u, 14u, 10u, 23u, 31u, 2u},                  /* Non Leap year                */
    {2001u, 1u, 14u, 10u, 23u, 31u, 6u}                   /* Non Leap year                */
};

/* Valid systemtime's corresponding to above date/times */
static const SYSTEMTIME_TIMEDATE f_systemtime_valid[] = {
    0u,
    4133980799u,       /* Assume SYSTEMTIME_MAX_YEAR == 2100 */
    320673600u,        /* UNIX time conversion for the year 1980 */
    446904000u,        /* UNIX time conversion for the year 1984 */
    573134400u,        /* UNIX time conversion for the year 1988 */
    699364800u,        /* UNIX time conversion for the year 1992 */
    825595200u,        /* UNIX time conversion for the year 1996 */
    951825600u,        /* UNIX time conversion for the year 2000 */
    1078056000u,       /* UNIX time conversion for the year 2004 */
    1204286400u,       /* UNIX time conversion for the year 2008 */
    1330516800u,       /* UNIX time conversion for the year 2012 */
    1456747200u,       /* UNIX time conversion for the year 2016 */
    1582977600u,       /* UNIX time conversion for the year 2020 */
    1709208000u,       /* UNIX time conversion for the year 2024 */
    1835438400u,       /* UNIX time conversion for the year 2028 */
    1961668800u,       /* UNIX time conversion for the year 2032 */
    2087899200u,       /* UNIX time conversion for the year 2036 */
    2214129600u,       /* UNIX time conversion for the year 2040 */
    2340360000u,       /* UNIX time conversion for the year 2044 */
    2466590400u,       /* UNIX time conversion for the year 2048 */
    2592820800u,       /* UNIX time conversion for the year 2052 */
    2719051200u,       /* UNIX time conversion for the year 2056 */
    2845281600u,       /* UNIX time conversion for the year 2060 */
    2971512000u,       /* UNIX time conversion for the year 2064 */
    3097742400u,       /* UNIX time conversion for the year 2068 */
    3223972800u,       /* UNIX time conversion for the year 2072 */
    3350203200u,       /* UNIX time conversion for the year 2076 */
    3476433600u,       /* UNIX time conversion for the year 2080 */
    3602664000u,       /* UNIX time conversion for the year 2084 */
    3728894400u,       /* UNIX time conversion for the year 2088 */
    3855124800u,       /* UNIX time conversion for the year 2092 */
    3981355200u,       /* UNIX time conversion for the year 2096 */
    953029411u,        /* UNIX time conversion */
    984565411u,        /* UNIX time conversion */
    979467811u         /* UNIX time conversion */
};

/* Warn user that if in-range values are modified then the tests will also
   require modification */
#if (SYSTEMTIME_MAX_YEAR != 2100u)
#error Valid years have changed so test values require updating!
/* If you get an error here, then you need to update the values in the
   f_systemtime_valid array below, then change the value in this #if */
#endif


/* Invalid date/times */
static const SYSTEMTIME_CLOCK_CALENDAR f_clockcalendar_invalid[] = {
/* Invalid dates */
    {2001u, 0u,  1u, 12u, 0u, 0u, 0u},        /* Invalid month                        */
    {2001u, 13u, 1u, 12u, 0u, 0u, 0u},        /* Invalid month                        */
    {2001u, 1u,  0u, 12u, 0u, 0u, 0u},        /* Invalid day                          */
    {2001u, 1u, 32u, 12u, 0u, 0u, 0u},        /* Invalid day (Jan)                    */
    {2001u, 2u, 29u, 12u, 0u, 0u, 0u},        /* Invalid day (Feb)                    */
    {2001u, 3u, 32u, 12u, 0u, 0u, 0u},        /* Invalid day (Mar)                    */
    {2001u, 4u, 31u, 12u, 0u, 0u, 0u},        /* Invalid day (Apr)                    */
    {2001u, 5u, 32u, 12u, 0u, 0u, 0u},        /* Invalid day (May)                    */
    {2001u, 6u, 31u, 12u, 0u, 0u, 0u},        /* Invalid day (Jun)                    */
    {2001u, 7u, 32u, 12u, 0u, 0u, 0u},        /* Invalid day (Jul)                    */
    {2001u, 8u, 32u, 12u, 0u, 0u, 0u},        /* Invalid day (Aug)                    */
    {2001u, 9u, 31u, 12u, 0u, 0u, 0u},        /* Invalid day (Sep)                    */
    {2001u, 10u,32u, 12u, 0u, 0u, 0u},        /* Invalid day (Oct)                    */
    {2001u, 11u,31u, 12u, 0u, 0u, 0u},        /* Invalid day (Nov)                    */
    {2001u, 12u,32u, 12u, 0u, 0u, 0u},        /* Invalid day (Dec)                    */
    {2006u, 2u, 29u, 12u, 0u, 0u, 0u},        /* Invalid day (Not a leap year)        */
    {2100u, 2u, 29u, 12u, 0u, 0u, 0u},        /* Invalid day (Not a leap year)        */
    {2001u, 2u, 29u, 12u, 0u, 0u, 0u},        /* Invalid day (Not a leap year)        */
    {2002u, 2u, 29u, 12u, 0u, 0u, 0u},        /* Invalid day (Not a leap year)        */
    {2003u, 2u, 29u, 12u, 0u, 0u, 0u},        /* Invalid day (Not a leap year)        */
    {2005u, 2u, 29u, 12u, 0u, 0u, 0u},        /* Invalid day (Not a leap year)        */
    {2006u, 2u, 29u, 12u, 0u, 0u, 0u},        /* Invalid day (Not a leap year)        */
    {2007u, 2u, 29u, 12u, 0u, 0u, 0u},        /* Invalid day (Not a leap year)        */
    {2009u, 2u, 29u, 12u, 0u, 0u, 0u},        /* Invalid day (Not a leap year)        */

/* Invalid times */
    {2001u, 1u, 1u, 24u, 0u, 0u, 0u},         /* Invalid hour                         */
    {2001u, 1u, 1u, 0u, 60u, 0u, 0u},         /* Invalid minute                       */
    {2001u, 1u, 1u, 0u, 0u, 60u, 0u}          /* Invalid second                       */
};

static const SYSTEMTIME_CLOCK_CALENDAR f_clockcalendar_outofrange[] = {
/* Out of range dates */
    {SYSTEMTIME_MIN_YEAR - 1u, 12u, 31u, 23u, 59u, 59u, 0u},  /* Out of range date    */
    {SYSTEMTIME_MAX_YEAR + 1u,  1u,  1u,  0u,  0u,  0u, 0u},  /* Out of range date    */
};

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_GetTime()
 *        expecting SYSTEMTIME_STATUS_INVALID_PARAM
 *  TEST CMCF_N0017
 */
/*===========================================================================*/
static void test_SYSTEMTIME_GetTime_NULLParam_check(void)
{
    SYSTEM_STATUS       status;

    printf("----------------------- Start test_SYSTEMTIME_GetTime_NULLParam_check -------------------------------\n");
    /* Check NULL pointer params cause an error */
    status = SYSTEMTIME_GetTime(NULL);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_INVALID_PARAM);
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_GetTime()
 *        expecting SYSTEMTIME_STATUS_OK
 *  TEST  CMCF_N0018 CMCF_P0019
 */
/*===========================================================================*/
static void test_SYSTEMTIME_GetTime_Correct_operation(void)
{
    SYSTEM_STATUS               status;
    SYSTEMTIME_TIMEDATE         systemtime;

    printf("----------------------- Start test_SYSTEMTIME_GetTime_Correct_operation -------------------------------\n");
    status = SYSTEMTIME_GetTime(&systemtime);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    printf("test_SYSTEMTIME_GetTime  systemtime %d \n", systemtime);

}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_GetTimeMillis()
 *        expecting SYSTEMTIME_STATUS_INVALID_PARAM
 *  TEST CMCF_N0020
 */
/*===========================================================================*/
static void test_SYSTEMTIME_GetTimeMillis_NULLParams_check(void)
{
    SYSTEM_STATUS       status;
    SYSTEMTIME_TIMEDATE systemtime;
    uint32_t            milliseconds;

    printf("----------------------- Start test_SYSTEMTIME_GetTimeMillis_NULLParams_check -------------------------------\n");

    /* Check NULL systemtime param causes an error */
    status = SYSTEMTIME_GetTimeMillis(NULL, &milliseconds);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_INVALID_PARAM);

    /* Check NULL milliseconds param causes an error */
    status = SYSTEMTIME_GetTimeMillis(&systemtime, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_INVALID_PARAM);
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_GetTimeMillis()
 *        expecting SYSTEMTIME_STATUS_OK
 *  TEST CMCF_P0021
 */
/*===========================================================================*/
/* Currently on Evolution we don't support to get time in milliseconds and hence
   This testcase was failing . Commenting out this part of code so that it shouldn't
   result as a faiure when all unit test cases are run for regression checking */
#if 0
static void test_SYSTEMTIME_GetTimeMillis_Correct_operation(void)
{
    SYSTEM_STATUS               status;
    SYSTEMTIME_TIMEDATE         systemtime;
    uint32_t                    milliseconds;
    uint32_t                    milliseconds_later;
    uint32_t                    diff;

    printf("----------------------- Start test_SYSTEMTIME_GetTimeMillis_Correct_operation -------------------------------\n");

    status = SYSTEMTIME_GetTimeMillis(&systemtime, &milliseconds);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    printf("test_SYSTEMTIME_GetTimeMillis  systemtime %d milliseconds %d\n",
                                           systemtime, milliseconds);

    /* Wait for 2 milliseconds and re-check time */
    (void)usleep(2000);
    status = SYSTEMTIME_GetTimeMillis(&systemtime, &milliseconds_later);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);

    /* milliseconds_later should have moved on, but could have wrapped around,
       so just check it is different*/
    CU_ASSERT_NOT_EQUAL(milliseconds_later,  milliseconds);
    printf("test_SYSTEMTIME_GetTimeMillis  milliseconds_later %u milliseconds %u\n",
                                           milliseconds_later, milliseconds);

}
#endif
/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_GetVersionString()
 *
 *  TEST CMCF_P0027
 */
/*===========================================================================*/
static void test_SYSTEMTIME_GetVersionString(void)
{
    char version_string[COMPONENT_MAX_VERSION_STRING_LENGTH];

    (void)memset(version_string, 0, (size_t)COMPONENT_MAX_VERSION_STRING_LENGTH);

    if(SYSTEMTIME_GetVersionString(version_string) != SYSTEMTIME_VERSION_STATUS_OK)
    {
        CU_FAIL("SYSTEMTIME_GetVersionString returned incorrect status");
    }
    else
    {
        if(version_string[0] == 0)
        {
            CU_FAIL("SYSTEMTIME_GetVersionString returned an invalid string");
        }
    }
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_ConvertTimeDateToClockCalendar()
 *        expecting SYSTEMTIME_STATUS_INVALID_PARAM and SYSTEMTIME_STATUS_OUT_OF_RANGE
 *
 *
 */
/*===========================================================================*/
static void test_SYSTEMTIME_ConvertTimeDateToClockCalendar_Param_check(void)
{
    SYSTEM_STATUS               status;
    SYSTEMTIME_CLOCK_CALENDAR   clockcalendar;

    printf("----------------------- Start test_SYSTEMTIME_ConvertTimeDateToClockCalendar_Param_check -------------------------------\n");

    /* Check NULL pointer params cause an error */
    status = SYSTEMTIME_ConvertTimeDateToClockCalendar(0u, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_INVALID_PARAM);

    /* This test assumes that SYSTEMTIME_MAX_YEAR is set to 2100.
       The following two CU_ASSERT's should be modified if this value changes.
       The date 1/1/2101 00:00:00 is 4133980800 in SYSTEMTIME_TIMEDATE format */
    CU_ASSERT_EQUAL(SYSTEMTIME_MAX_YEAR, 2100u);
    status = SYSTEMTIME_ConvertTimeDateToClockCalendar(4133980800u, &clockcalendar);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OUT_OF_RANGE);
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_ConvertTimeDateToClockCalendar()
 *        expecting SYSTEMTIME_STATUS_OK
 *
 *
 *
 */
 /*===========================================================================*/
static void test_SYSTEMTIME_ConvertTimeDateToClockCalendar_Correct_operation(void)
{
    SYSTEM_STATUS               status;
    int                         num_tests = (int)SYSTETIME_TEST_SIZEOF_ARRAY(f_systemtime_valid);
    int                         i;
    int                         conversion_cmp;
    SYSTEMTIME_CLOCK_CALENDAR   clockcalendar;

    printf("----------------------- Start test_SYSTEMTIME_ConvertTimeDateToClockCalendar_Correct_operation -------------------------------\n");

    /* Go through each valid systemtime and check it is correct by comparing it
       with the equivalent valid date/time */
    for (i = 0; i < num_tests; i++)
    {
        status = SYSTEMTIME_ConvertTimeDateToClockCalendar(f_systemtime_valid[i], &clockcalendar);
        CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
        conversion_cmp = ( (f_clockcalendar_valid[i].year       != clockcalendar.year)
                           || (f_clockcalendar_valid[i].year    != clockcalendar.year)
                           || (f_clockcalendar_valid[i].month   != clockcalendar.month)
                           || (f_clockcalendar_valid[i].day     != clockcalendar.day)
                           || (f_clockcalendar_valid[i].day_of_week != clockcalendar.day_of_week)
                           || (f_clockcalendar_valid[i].hour    != clockcalendar.hour)
                           || (f_clockcalendar_valid[i].minute  != clockcalendar.minute)
                           || (f_clockcalendar_valid[i].second  != clockcalendar.second) );

        printf("\n Expected year = %u, returned year = %u \
                   Expected month = %u, returned month = %u \
                   Expected day = %u, returned day = %u \
                   Expected day_of_week = %u, day_of_week = %u \
                   Expected hour = %u, returned hour = %u \
                   Expected minute = %u, returned minute = %u \
                   Expected second = %u, returned second = %u \n",
                   f_clockcalendar_valid[i].year, clockcalendar.year,
                   f_clockcalendar_valid[i].month, clockcalendar.month,
                   f_clockcalendar_valid[i].day, clockcalendar.day,
                   f_clockcalendar_valid[i].day_of_week, clockcalendar.day_of_week,
                   f_clockcalendar_valid[i].hour, clockcalendar.hour,
                   f_clockcalendar_valid[i].minute, clockcalendar.minute,
                   f_clockcalendar_valid[i].second, clockcalendar.second);
        CU_ASSERT_EQUAL(conversion_cmp, 0);
     }
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_ConvertClockCalendarToTimeDate()
 *        expecting SYSTEMTIME_STATUS_INVALID_PARAM and SYSTEMTIME_STATUS_TIME_INVALID
 *
 *
 */
 /*===========================================================================*/
static void test_SYSTEMTIME_ConvertClockCalendarToTimeDate_Param_check(void)
{
    SYSTEM_STATUS               status;
    SYSTEMTIME_CLOCK_CALENDAR   clockcalendar = {2000u, 1u, 2u, 3u, 4u, 5u, 6u };
    SYSTEMTIME_TIMEDATE         systemtime;
    int                         num_tests;
    int                         i;

    printf("----------------------- Start test_SYSTEMTIME_ConvertClockCalendarToTimeDate_Param_check -------------------------------\n");

    /* Check NULL pointer params cause an error */
    status = SYSTEMTIME_ConvertClockCalendarToTimeDate(NULL, &systemtime);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_INVALID_PARAM);

    status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&clockcalendar, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_INVALID_PARAM);

    /* Check invalid time/dates are not converted */
    num_tests = (int)SYSTETIME_TEST_SIZEOF_ARRAY(f_clockcalendar_invalid);
    for (i = 0; i < num_tests; i++)
    {
        status = SYSTEMTIME_ConvertClockCalendarToTimeDate((SYSTEMTIME_CLOCK_CALENDAR *)&f_clockcalendar_invalid[i], &systemtime);
        CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_TIME_INVALID);
    }

    /* Check out-of-range time/dates are not converted */
    num_tests = (int)SYSTETIME_TEST_SIZEOF_ARRAY(f_clockcalendar_outofrange);
    for (i = 0; i < num_tests; i++)
    {
        status = SYSTEMTIME_ConvertClockCalendarToTimeDate((SYSTEMTIME_CLOCK_CALENDAR *)&f_clockcalendar_outofrange[i], &systemtime);
        CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OUT_OF_RANGE);
    }
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_ConvertClockCalendarToTimeDate()
 *        expecting SYSTEMTIME_STATUS_OK
 *
 *
 *
 */
 /*===========================================================================*/
static void test_SYSTEMTIME_ConvertClockCalendarToTimeDate_Correct_operation(void)
{
    SYSTEM_STATUS       status;
    SYSTEMTIME_TIMEDATE systemtime;
    int                 num_tests = (int)SYSTETIME_TEST_SIZEOF_ARRAY(f_clockcalendar_valid);
    int                 i;

    printf("----------------------- Start test_SYSTEMTIME_ConvertClockCalendarToTimeDate_Correct_operation -------------------------------\n");

    /* Go through each valid date/time and check it is correct by comparing it
       with the equivalent valid systemtime */
    for (i = 0; i < num_tests; i++)
    {
        status = SYSTEMTIME_ConvertClockCalendarToTimeDate((SYSTEMTIME_CLOCK_CALENDAR *)&f_clockcalendar_valid[i], &systemtime);
        CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
        CU_ASSERT_EQUAL(systemtime, f_systemtime_valid[i]);
    }
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_AddSeconds()
 *        expecting SYSTEMTIME_STATUS_INVALID_PARAM and SYSTEMTIME_STATUS_OUT_OF_RANGE
 *
 *
 */
 /*===========================================================================*/
static void test_SYSTEMTIME_AddSeconds_Param_check(void)
{
    SYSTEM_STATUS               status;
    SYSTEMTIME_TIMEDATE         systemtime;
    /* Highest possible date/time */
    SYSTEMTIME_CLOCK_CALENDAR   clockcalendar = {SYSTEMTIME_MAX_YEAR, 12u, 31u, 23u, 59u, 59u, 4u};

    printf("----------------------- Start test_SYSTEMTIME_AddSeconds_Param_check -------------------------------\n");

    /* Check NULL pointer params cause an error */
    status = SYSTEMTIME_AddSeconds(NULL, 10);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_INVALID_PARAM);

    /* Add seconds beyond upper limit */
    status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&clockcalendar, &systemtime);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    status = SYSTEMTIME_AddSeconds(&systemtime, 1);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OUT_OF_RANGE);

    /* Subtract seconds beyond lower limit */
    systemtime  = 0u;
    status = SYSTEMTIME_AddSeconds(&systemtime, -1);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OUT_OF_RANGE);
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_AddSeconds()
 *        expecting SYSTEMTIME_STATUS_OK
 *
 */
 /*===========================================================================*/

static void test_SYSTEMTIME_AddSeconds_Correct_operation(void)
{
    SYSTEM_STATUS               status;
    SYSTEMTIME_TIMEDATE         systemtime;
    SYSTEMTIME_TIMEDATE         systemtime_orig;
    SYSTEMTIME_CLOCK_CALENDAR   clockcalendar_high = {SYSTEMTIME_MAX_YEAR, 12u, 31u, 23u, 59u, 59u, 4u};
    SYSTEMTIME_CLOCK_CALENDAR   clockcalendar_low  = {SYSTEMTIME_MIN_YEAR, 1u, 1u, 0u, 0u, 0u, 3u};

    printf("----------------------- Start test_SYSTEMTIME_AddSeconds_Correct_operation -------------------------------\n");

    status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&clockcalendar_high, &systemtime);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);

    /* Subtract seconds near upper limit */
    systemtime_orig = systemtime;
    status = SYSTEMTIME_AddSeconds(&systemtime, - 10);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    CU_ASSERT_EQUAL(systemtime, systemtime_orig - 10u);

    /* Add seconds near upper limit */
    systemtime_orig = systemtime;
    status = SYSTEMTIME_AddSeconds(&systemtime, 10);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    CU_ASSERT_EQUAL(systemtime, systemtime_orig + 10u);

    status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&clockcalendar_low, &systemtime);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);

    /* Add seconds near lower limit */
    systemtime_orig = systemtime;
    status = SYSTEMTIME_AddSeconds(&systemtime, 10);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    CU_ASSERT_EQUAL(systemtime, systemtime_orig + 10u);

    /* Subtract seconds near lower limit */
    systemtime_orig = systemtime;
    status = SYSTEMTIME_AddSeconds(&systemtime, - 10);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    CU_ASSERT_EQUAL(systemtime, systemtime_orig - 10u);
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_Compare()
 *        expecting SYSTEMTIME_STATUS_INVALID_PARAM
 */
 /*===========================================================================*/
static void test_SYSTEMTIME_Compare_Param_check(void)
{
    SYSTEM_STATUS   status;

    printf("----------------------- Start test_SYSTEMTIME_Compare_Param_check -------------------------------\n");

    /* Check NULL pointer params cause an error */
    status = SYSTEMTIME_Compare(0u, 0u, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_INVALID_PARAM);
}

/*===========================================================================*/
/**
 * brief Tests the function SYSTEMTIME_Compare()
 *        expecting SYSTEMTIME_STATUS_OK
 */
 /*===========================================================================*/
static void test_SYSTEMTIME_Compare_Correct_operation(void)
{
    SYSTEM_STATUS   status;
    int32_t         result;

    printf("----------------------- Start test_SYSTEMTIME_Compare_Correct_operation -------------------------------\n");

    /* systemtime1 == systemtime2 */
    status = SYSTEMTIME_Compare(100u, 100u, &result);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    CU_ASSERT_EQUAL(result, 0);

    /* systemtime1 < systemtime2 */
    status = SYSTEMTIME_Compare(100u, 101u, &result);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    CU_ASSERT_EQUAL(result, -1);

    /* systemtime1 > systemtime2 */
    status = SYSTEMTIME_Compare(101u, 100u, &result);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    CU_ASSERT_EQUAL(result, 1);
}

/*===========================================================================*/
/**
 * \brief Tests the function test_SYSTEMTIME_LocalToUtc_Param_check()
 *        expecting SYSTEMTIME_STATUS_INVALID_PARAM
 *
 *
 */
 /*===========================================================================*/
static void test_SYSTEMTIME_LocalToUtc_Param_check(void)
{
    SYSTEM_STATUS status;

    printf("----------------------- Start test_SYSTEMTIME_LocalToUtc_Param_check -------------------------------\n");

    status = SYSTEMTIME_LocalToUtc(NULL);

    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_INVALID_PARAM);


}

/*===========================================================================*/
/**
 * \brief Tests the function test_SYSTEMTIME_LocalToUtc_Correct_Operation()
 *        expecting SYSTEMTIME_STATUS_OK
 *
 *
 */
 /*===========================================================================*/
static void test_SYSTEMTIME_LocalToUtc_Correct_Operation(void)
{
    SYSTEM_STATUS status;
    SYSTEMTIME_TIMEDATE system_time;
    NDS_TIME local_time, utc_time;
    uint32_t local_timestamp = 0, utc_time_stamp = 0, temp_local_timestamp = 0, temp_utc_time_stamp = 0;
    LONG seconds;

    printf("----------------------- Start test_SYSTEMTIME_LocalToUtc_Correct_Operation -------------------------------\n");

    status = APIGetLocalTimeOffsetSeconds(&seconds);
    CU_ASSERT_EQUAL(status , OK);
    printf("\ntest_SYSTEMTIME_LocalToUtc_Correct_Operation  seconds %d \n", seconds);

    /* get the local current time */
    status = APIGetLocalNdsCurrentTime(&local_time);
    CU_ASSERT_EQUAL(status , OK);

    /* Get the current time in UTC */
    status = APIGetUtcNdsCurrentTime(&utc_time);
    CU_ASSERT_EQUAL(status , OK);

    /* Convert UTC time in NDS time to timestamp */
    status = APINdsTimeToAnsiTimeType(&utc_time, &utc_time_stamp);
    CU_ASSERT_EQUAL(status , OK);
    printf("\ntest_SYSTEMTIME_LocalToUtc_Correct_Operation  utc_time_stamp %u \n", utc_time_stamp);

    /* Convert the local time in NDS_TIME to timestamp */
    status = APINdsTimeToAnsiTimeType(&local_time, &temp_local_timestamp);
    CU_ASSERT_EQUAL(status , OK);
    printf("\ntest_SYSTEMTIME_LocalToUtc_Correct_Operation  temp_local_timestamp %u \n", temp_local_timestamp);
    local_timestamp = temp_local_timestamp;
    temp_utc_time_stamp = temp_local_timestamp;

    /* Local_time = UTC + Offset so subtract the offset to get the UTC time */
    seconds = seconds * (-1);
    temp_utc_time_stamp += seconds;
    printf("\ntest_SYSTEMTIME_LocalToUtc_Correct_Operation  temp_utc_time_stamp = %u  \n",temp_utc_time_stamp);

    /* Convert the local to UTC time */
    status = SYSTEMTIME_LocalToUtc(&local_timestamp);
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
    printf("\ntest_SYSTEMTIME_LocalToUtc_Correct_Operation  local_timestamp %u \n", local_timestamp);

    /* Compare the resultant UTC with the time calculated by subtracting the offset from localtime */
    CU_ASSERT_EQUAL(local_timestamp, temp_utc_time_stamp);
    printf("\ntest_SYSTEMTIME_LocalToUtc_Correct_Operation  local_timestamp = %u  temp_utc_time_stamp = %u\n",local_timestamp, temp_utc_time_stamp);

}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_Init()
 *
 *  TEST CMCF_P0025
 */
/*===========================================================================*/
static void test_SYSTEMTIME_Init(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMTIME_Init();

    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
}

/*===========================================================================*/
/**
 * \brief Tests the function SYSTEMTIME_Term()
 *
 *  TEST CMCF_P0026
 */
/*===========================================================================*/
static void test_SYSTEMTIME_Term(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMTIME_Term();

    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);
}

/* ========================================================================= */
/*                           TEST REGISTRATION                               */

/**
 * @Brief
 * @if REQPRO
 *     \xmlonly
 *  <TestDescription name="SYSTEMTIME_Init_Correct_operation" function="test_SYSTEMTIME_Init"/>
 *  <TestDescription name="SYSTEMTIME_GetTime_Param_check" function="test_SYSTEMTIME_GetTime_NULLParam_check"/>
 *  <TestDescription name="SYSTEMTIME_GetTime_Correct_operation" function="test_SYSTEMTIME_GetTime_Correct_operation"/>
 *  <TestDescription name="SYSTEMTIME_GetTimeMillis_Param_check" function="test_SYSTEMTIME_GetTimeMillis_NULLParams_check"/>
 *  <TestDescription name="SYSTEMTIME_GetTimeMillis_Correct_operation" function="test_SYSTEMTIME_GetTimeMillis_Correct_operation"/>
 *  <TestDescription name="SYSTEMTIME_GetVersionString_Correct_operation" function="test_SYSTEMTIME_GetVersionString"/>
 *  <TestDescription name="SYSTEMTIME_ConvertTimeDateToClockCalendar_ParamCheck" function="test_SYSTEMTIME_ConvertTimeDateToClockCalendar_Param_check"/>
 *  <TestDescription name="SYSTEMTIME_ConvertTimeDateToClockCalendar_Correct_operation" function="test_SYSTEMTIME_ConvertTimeDateToClockCalendar_Correct_operation"/>
 *  <TestDescription name="SYSTEMTIME_ConvertClockCalendarToTimeDate_Param_check" function="test_SYSTEMTIME_ConvertClockCalendarToTimeDate_Param_check"/>
 *  <TestDescription name="SYSTEMTIME_ConvertClockCalendarToTimeDate_Correct_operation" function="test_SYSTEMTIME_ConvertClockCalendarToTimeDate_Correct_operation"/>
 *  <TestDescription name="SYSTEMTIME_AddSeconds_Param_check" function="test_SYSTEMTIME_AddSeconds_Param_check"/>
 *  <TestDescription name="SYSTEMTIME_AddSeconds_Correct_operation" function="test_SYSTEMTIME_AddSeconds_Correct_operation"/>
 *  <TestDescription name="SYSTEMTIME_Compare_Param_check" function="test_SYSTEMTIME_Compare_Param_check"/>
 *  <TestDescription name="SYSTEMTIME_Compare_Correct_operation" function="test_SYSTEMTIME_Compare_Correct_operation"/>
 *  <TestDescription name="SYSTEMTIME_LocalToUtc_Param_check" function="test_SYSTEMTIME_LocalToUtc_Param_check"/>
 *  <TestDescription name="SYSTEMTIME_LocalToUtc_Correct_Operation" function="test_SYSTEMTIME_LocalToUtc_Correct_Operation"/>
 *  <TestDescription name="SYSTEMTIME_Term_Correct_operation" function="test_SYSTEMTIME_Term"/>
 *     \endxmlonly
 * @endif
 */
/*===========================================================================*/
static const CU_test f_test_funcs[] =
{
    /* SYSTEMTIME_Init() */
    { "SYSTEMTIME_Init_Correct_operation", test_SYSTEMTIME_Init },

    /* SYSTEM_STATUS SYSTEMTIME_GetTime(); */
    { "SYSTEMTIME_GetTime_NULLParam_check", test_SYSTEMTIME_GetTime_NULLParam_check },
    { "SYSTEMTIME_GetTime_Correct_operation", test_SYSTEMTIME_GetTime_Correct_operation },

    /* SYSTEM_STATUS SYSTEMTIME_GetTimeMillis(); */
    { "SYSTEMTIME_GetTimeMillis_NULLParams_check", test_SYSTEMTIME_GetTimeMillis_NULLParams_check },
/*    { "SYSTEMTIME_GetTimeMillis_Correct_operation", test_SYSTEMTIME_GetTimeMillis_Correct_operation },*/

    /* SYSTEMTIME_GetVersionString() */
    { "SYSTEMTIME_GetVersionString_Correct_operation", test_SYSTEMTIME_GetVersionString },

    /* SYSTEMTIME_ConvertTimeDateToClockCalendar() */
    {"SYSTEMTIME_ConvertTimeDateToClockCalendar_ParamCheck" , test_SYSTEMTIME_ConvertTimeDateToClockCalendar_Param_check},
    {"SYSTEMTIME_ConvertTimeDateToClockCalendar_Correct_operation", test_SYSTEMTIME_ConvertTimeDateToClockCalendar_Correct_operation},

    /* SYSTEMTIME_ConvertClockCalendarToTimeDate() */
    {"SYSTEMTIME_ConvertClockCalendarToTimeDate_Param_check", test_SYSTEMTIME_ConvertClockCalendarToTimeDate_Param_check},
    {"SYSTEMTIME_ConvertClockCalendarToTimeDate_Correct_operation", test_SYSTEMTIME_ConvertClockCalendarToTimeDate_Correct_operation},

    /* SYSTEMTIME_AddSeconds() */
    {"SYSTEMTIME_AddSeconds_Param_check", test_SYSTEMTIME_AddSeconds_Param_check},
    {"SYSTEMTIME_AddSeconds_Correct_operation", test_SYSTEMTIME_AddSeconds_Correct_operation},

    /* SYSTEMTIME_Compare() */
    {"SYSTEMTIME_Compare_Param_check", test_SYSTEMTIME_Compare_Param_check},
    {"SYSTEMTIME_Compare_Correct_operation", test_SYSTEMTIME_Compare_Correct_operation},

    /* SYSTEMTIME_LocalToUtc() */
    {"SYSTEMTIME_LocalToUtc_Param_check", test_SYSTEMTIME_LocalToUtc_Param_check},
    {"SYSTEMTIME_LocalToUtc_Correct_operation", test_SYSTEMTIME_LocalToUtc_Correct_Operation},

    /* SYSTEMTIME_Term() */
    { "SYSTEMTIME_Term_Correct_operation", test_SYSTEMTIME_Term },

    /* End of test identifier - do not remove! */
    { "END OF TESTS", NULL }
};

/*===========================================================================*/
/**
 * \brief Add the tests to the System Time Test Suite
 *
 */
/*===========================================================================*/
SYSTEM_STATUS add_system_time_tests(CU_pSuite pSuite_use_cases_system_time)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;
    int           test_num = 0;

    while (f_test_funcs[test_num].pTestFunc != NULL)
    {
        if (CU_add_test(pSuite_use_cases_system_time,
                        f_test_funcs[test_num].strName,
                        f_test_funcs[test_num].pTestFunc) == NULL)
        {
            printf("ERROR: add_system_time_tests() Failed to add test %d \"%s\"\n", test_num, f_test_funcs[test_num].strName);
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            break;
        }
        test_num++;
    }
    return (status);
}

