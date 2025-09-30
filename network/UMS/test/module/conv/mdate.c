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

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "CUnit.h"

#include "systemutil_xml.h"
#include "systemtime.h"
#include "system_common.h"

#include "ums_test.h"
#include "profile_cfg.h"

#include "ustring.h"
#include "ums_common.h"
#include "ums_mem.h"
#include "ums.h"
#include "ums_mdate.h"


struct md_read_test
{
    const UMS_String time_string;
    const UMS_String exp_time_string;
    bool test_pass;
};

static const struct md_read_test f_md_read_tests[] =
{
    /********************
     * valid date tests *
     ********************/

    /* date-time */
    {U("2011-02-08T10:23:45"),       U("2011-02-08T10:23:45"),  true},
    {U("2011-12-31T01:02:03z"),      U("2011-12-31T01:02:03Z"), true},
    {U("2025-04-29T06:00:00+12:00"), U("2025-04-28T18:00:00Z"), true},

    /* day-of-yr-time */
    {U("03-23T17:45:27"),            U("03-23T17:45:27Z"),      true},
    {U("11-01T01:15:00Z"),           U("11-01T01:15:00Z"),      true},
    {U("09-17T14:45:27-02:00"),      U("09-17T16:45:27Z"),      true},

    /* named-day-time */
    {U("MONT17:45:27"),              U("MONT17:45:27Z"),        true},
    {U("FRIT01:15:00Z"),             U("FRIT01:15:00Z"),        true},
    {U("MON-FRIT14:45:27-02:00"),    U("MON-FRIT16:45:27Z"),    true},
    {U("MON-SATT03:03:03-04:00"),    U("MON-SATT07:03:03Z"),    true},

    /* T-labeled-time */
    {U("T22:00:09"),                  U("T22:00:09Z"),          true},
    {U("T05:05:05Z"),                 U("T05:05:05Z"),          true},
    {U("T02:00:00+04:00"),            U("T22:00:00Z"),          true},

    /**********************
     * invalid date tests *
     **********************/

    /* date-time */
    {U("1685-02-08T10:23:45"),        U(""),      false},
    {U("a2011-02-08T10:23:45"),       U(""),      false},
    {U("2011-02-08W10:23:45"),        U(""),      false},
    {U("2015-06-09T10:03:45=08:00"),  U(""),      false},

    /* day-of-yr-time */
    {U("13-23T17:45:27"),             U(""),      false},
    {U("11-01T01:15:00T"),            U(""),      false},
    {U("1101T01:15:00"),              U(""),      false},
    {U("09-17T14:45:27a02:00"),       U(""),      false},

    /* named-day-time */
    {U("MOJT17:45:27"),               U(""),      false},
    {U("FRT01:15:00Z"),               U(""),      false},
    {U("TUET01:15:65"),               U(""),      false},
    {U("MON-SAT03:03:03-04:00"),      U(""),      false},
    {U("MON-SUNT14:45:27-02:00"),     U(""),      false},
    {U("SUN-THUT03:03:03-04:00"),     U(""),      false},
    {U("AREALLYLONGSTRINGT00:00:00"), U(""),      false},

    /* T-labeled-time */
    {U("Z22:00:09"),                  U(""),      false},
    {U("T25:05:05Z"),                 U(""),      false},
    {U("T02:00"),                     U(""),      false},

    {U("NOWQ"),                       U(""),      false},

    /* terminate test list */
    {NULL, NULL, false}

};

static void test_as_string(uint8_t days,
                           uint32_t exp_num_strings,
                           const char * const exp_time_str[])
{
    SYSTEM_STATUS status;
    uint32_t num_strings;
    UMS_String time_str;
    uint32_t idx;
    struct UMS_BM_Mdate *mdate;

    mdate = UMS_MD_Read(U("2011-02-14T15:00:00Z"));
    CU_ASSERT(mdate != NULL);

    status = UMS_MD_Weekly(mdate, days);
    CU_ASSERT(status == UMS_STATUS_OK);

    status = UMS_MD_NumStrings(mdate, &num_strings);
    CU_ASSERT(status == UMS_STATUS_OK);
    CU_ASSERT(num_strings == exp_num_strings);

    if ((status == UMS_STATUS_OK) && (num_strings == exp_num_strings))
    {
        for (idx = 0u; idx < exp_num_strings; idx++)
        {
            status = UMS_MD_AsString(mdate, idx, &time_str);
            CU_ASSERT(status == UMS_STATUS_OK);

            if (status == UMS_STATUS_OK)
            {
                char exp_str[21];

                (void)snprintf(exp_str, sizeof(exp_str),
                               "%sT15:00:00Z", exp_time_str[idx]);
                DBG(("exp_str:%s, time_str:%s\n", exp_str, time_str));
                if (ustrcmp(exp_str,
                            time_str) != 0)
                {
                    CU_FAIL("UMS_MD_AsString failed");
                }
                (void)UMS_SV_free(time_str);
            }
        }
    }

    status = UMS_MD_Destroy(mdate);
    CU_ASSERT(status == UMS_STATUS_OK);
}

static int suite_mdate_init(void)
{
    int err = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (UMS_Init(NULL) == UMS_STATUS_OK)
        {
            if (SYSTEM_STATUS_IS_OK(SYSTEMTIME_Init()))
            {
                err = 0;
            }
        }
    }

    return err;
}

static int suite_mdate_term(void)
{
    int err = 0;

    if (!SYSTEM_STATUS_IS_OK(SYSTEMTIME_Term()))
    {
        err = 1;
    }

    if (UMS_Term() != UMS_STATUS_OK)
    {
        err = 1;
    }

    return err;
}

static void test_md_create_one_off(void)
{
    struct UMS_BM_Mdate *mdate;
    SYSTEM_STATUS status;
    SYSTEMTIME_CLOCK_CALENDAR time_cal;
    SYSTEMTIME_TIMEDATE systemtime;
    uint32_t num_strings;
    UMS_String time_str;

    DBG_START_TEST();

    mdate = UMS_MD_Create(SYSTEMTIME_TIMEDATE_INVALID,
                          UMS_BM_DAY_UNDEF,
                          UMS_BM_FREQ_ONCE);
    CU_ASSERT(mdate == NULL);

    time_cal.hour = 15u;
    time_cal.minute = 45u;
    time_cal.second = 29u;
    time_cal.day = 17u;
    time_cal.month = 4u;
    time_cal.year = 2011u;

    status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&time_cal, &systemtime);
    CU_ASSERT(status == SYSTEMTIME_STATUS_OK);

    if (status == SYSTEMTIME_STATUS_OK)
    {
        mdate = UMS_MD_Create(systemtime, UMS_BM_DAY_UNDEF, UMS_BM_FREQ_ONCE);
        CU_ASSERT(mdate != NULL);

        if (mdate != NULL)
        {
            status = UMS_MD_NumStrings(mdate, &num_strings);
            CU_ASSERT(status == UMS_STATUS_OK);
            CU_ASSERT(num_strings == 1u);

            if ((status == UMS_STATUS_OK) && (num_strings == 1u))
            {
                status = UMS_MD_AsString(mdate, 0u, &time_str);
                CU_ASSERT(status == UMS_STATUS_OK);

                if (status == UMS_STATUS_OK)
                {
                    if (ustrcmp(time_str, "2011-04-17T15:45:29Z") != 0)
                    {
                        CU_FAIL("UMS_MD_Create failed");
                    }
                    (void)UMS_SV_free(time_str);
                }
            }
            status = UMS_MD_Destroy(mdate);
            CU_ASSERT(status == UMS_STATUS_OK);
        }
    }
}

static void test_md_create_recurring(void)
{
    struct UMS_BM_Mdate *mdate;
    SYSTEM_STATUS status;
    SYSTEMTIME_CLOCK_CALENDAR time_cal;
    SYSTEMTIME_TIMEDATE systemtime;
    uint32_t num_strings;
    UMS_String time_str;

    DBG_START_TEST();

    time_cal.hour = 15u;
    time_cal.minute = 45u;
    time_cal.second = 29u;
    time_cal.day = 17u;
    time_cal.month = 4u;
    time_cal.year = 2011u;

    status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&time_cal, &systemtime);
    CU_ASSERT(status == SYSTEMTIME_STATUS_OK);

    if (status == SYSTEMTIME_STATUS_OK)
    {
        mdate = UMS_MD_Create(systemtime, UMS_BM_DAY_MON_FRI, UMS_BM_FREQ_WEEKLY);
        CU_ASSERT(mdate != NULL);

        if (mdate != NULL)
        {
            status = UMS_MD_NumStrings(mdate, &num_strings);
            CU_ASSERT(status == UMS_STATUS_OK);
            CU_ASSERT(num_strings == 1u);

            if ((status == UMS_STATUS_OK) && (num_strings == 1u))
            {
                status = UMS_MD_AsString(mdate, 0u, &time_str);
                CU_ASSERT(status == UMS_STATUS_OK);

                if (status == UMS_STATUS_OK)
                {
                    if (ustrcmp(time_str, "MON-FRIT15:45:29Z") != 0)
                    {
                        CU_FAIL("UMS_MD_Create failed");
                    }
                    (void)UMS_SV_free(time_str);
                }
            }
            status = UMS_MD_Destroy(mdate);
            CU_ASSERT(status == UMS_STATUS_OK);
        }

        mdate = UMS_MD_Create(systemtime, UMS_BM_DAY_UNDEF, UMS_BM_FREQ_WEEKLY);
        CU_ASSERT(mdate != NULL);

        if (mdate != NULL)
        {
            status = UMS_MD_NumStrings(mdate, &num_strings);
            CU_ASSERT(status == UMS_STATUS_OK);
            CU_ASSERT(num_strings == 1u);

            if ((status == UMS_STATUS_OK) && (num_strings == 1u))
            {
                status = UMS_MD_AsString(mdate, 0u, &time_str);
                CU_ASSERT(status == UMS_STATUS_OK);

                if (status == UMS_STATUS_OK)
                {
                    if (ustrcmp(time_str, "SUNT15:45:29Z") != 0)
                    {
                        CU_FAIL("UMS_MD_Create failed");
                    }
                    (void)UMS_SV_free(time_str);
                }
            }
            status = UMS_MD_Destroy(mdate);
            CU_ASSERT(status == UMS_STATUS_OK);
        }

    }
}

static void test_md_read(void)
{
    uint32_t test_index = 0u;
    struct UMS_BM_Mdate *mdate;
    uint32_t num_strings;
    UMS_String time_str;
    SYSTEM_STATUS status;

    DBG_START_TEST();

    do
    {
        const struct md_read_test *cur_test = &f_md_read_tests[test_index];
printf("Test %u\n",test_index);
        mdate = UMS_MD_Read(cur_test->time_string);

        if (mdate != NULL)
        {
            CU_ASSERT(cur_test->test_pass);

            if (cur_test->test_pass)
            {
                status = UMS_MD_NumStrings(mdate, &num_strings);
                CU_ASSERT(status == UMS_STATUS_OK);
                CU_ASSERT(num_strings == 1u);

                if ((status == UMS_STATUS_OK) && (num_strings == 1u))
                {
                    status = UMS_MD_AsString(mdate, 0u, &time_str);
                    CU_ASSERT(status == UMS_STATUS_OK);

                    if (status == UMS_STATUS_OK)
                    {
                        if (ustrncmp(cur_test->exp_time_string,
                                     time_str,
                                     ustrlen(cur_test->exp_time_string)) != 0)
                        {
                            DBG(("Test failed for %s : got %s\n",
                                 cur_test->time_string,
                                 time_str));
                            CU_FAIL("UMS_MD_Read() failed");
                        }
                        (void)UMS_SV_free(time_str);
                    }
                }
                else
                {
                    DBG(("Test failed for %s\n", cur_test->time_string));
                }
            }

            status = UMS_MD_Destroy(mdate);
            CU_ASSERT(status == UMS_STATUS_OK);

        }
        else
        {
            CU_ASSERT(!cur_test->test_pass);

            if (cur_test->test_pass)
            {
                DBG(("Test failed for %s", cur_test->time_string));
            }
        }
    }while (f_md_read_tests[++test_index].time_string != NULL);

}

static void test_md_read_now(void)
{
    SYSTEM_STATUS status;
    struct UMS_BM_Mdate *mdate;
    uint32_t num_strings;
    SYSTEMTIME_TIMEDATE now;
    SYSTEMTIME_CLOCK_CALENDAR cal_time;
    char now_str[21];
    UMS_String time_str;

    DBG_START_TEST();

    mdate = UMS_MD_Read(U("NOWZ"));
    CU_ASSERT(mdate == NULL);

    mdate = UMS_MD_Read(U("NOW"));
    CU_ASSERT(mdate != NULL);

    if (mdate != NULL)
    {
        if (SYSTEMTIME_GetTime(&now) != SYSTEMTIME_STATUS_OK)
        {
            CU_FAIL("SYSTEMTIME_GetTime() failed");
        }
        else if (SYSTEMTIME_ConvertTimeDateToClockCalendar(now, &cal_time)
            != SYSTEMTIME_STATUS_OK)
        {
            CU_FAIL("SYSTEMTIME_ConvertTimeDateToClockCalendar() failed");
        }
        else
        {
            (void)snprintf(now_str, sizeof(now_str),
                "%4u-%02u-%02uT%02u:%02u:%02uZ",
                cal_time.year, cal_time.month, cal_time.day,
                cal_time.hour, cal_time.minute, cal_time.second);

            status = UMS_MD_NumStrings(mdate, &num_strings);
            CU_ASSERT(status == UMS_STATUS_OK);
            CU_ASSERT(num_strings == 1u);

            if ((status == UMS_STATUS_OK) && (num_strings == 1u))
            {
                status = UMS_MD_AsString(mdate, 0u, &time_str);
                CU_ASSERT(status == UMS_STATUS_OK);

                if (status == UMS_STATUS_OK)
                {
                    if (ustrncmp(now_str,
                                 time_str,
                                 ustrlen(time_str)) != 0)
                    {
                        CU_FAIL("UMS_MD_Read() failed");
                    }

                    (void)UMS_SV_free(time_str);
                }
            }
        }

        status = UMS_MD_Destroy(mdate);
        CU_ASSERT(status == UMS_STATUS_OK);
    }
}

static void test_md_destroy(void)
{
    SYSTEM_STATUS status;
    struct UMS_BM_Mdate *mdate;

    DBG_START_TEST();

    status = UMS_MD_Destroy(NULL);
    CU_ASSERT(status == UMS_STATUS_FAILED);

    mdate = UMS_MD_Read(U("NOW"));
    CU_ASSERT(mdate != NULL);

    status = UMS_MD_Destroy(mdate);
    CU_ASSERT(status == UMS_STATUS_OK);
}

static void test_md_freq(void)
{
    SYSTEM_STATUS status;
    struct UMS_BM_Mdate *mdate;

    DBG_START_TEST();

    mdate = UMS_MD_Read(U("2011-02-14T15:00:00Z"));
    CU_ASSERT(mdate != NULL);

    if (mdate != NULL)
    {
        status = UMS_MD_Annually(mdate);
        CU_ASSERT(status == UMS_STATUS_OK);

        status = UMS_MD_Weekly(mdate, UMS_BM_DAY_MON_SAT);
        CU_ASSERT(status == UMS_STATUS_OK);

        status = UMS_MD_Weekly(mdate, UMS_BM_DAY_MAX_DAYS);
        CU_ASSERT(status == UMS_STATUS_OK);

        status = UMS_MD_Daily(mdate);
        CU_ASSERT(status == UMS_STATUS_OK);

        status = UMS_MD_Weekly(mdate, UMS_BM_DAY_MON);
        CU_ASSERT(status == UMS_STATUS_OK);

        /* test invalid cases */
        status = UMS_MD_Annually(NULL);
        CU_ASSERT(status == UMS_STATUS_FAILED);

        status = UMS_MD_Weekly(NULL, UMS_BM_DAY_MON_SAT);
        CU_ASSERT(status == UMS_STATUS_FAILED);

        status = UMS_MD_Daily(NULL);
        CU_ASSERT(status == UMS_STATUS_FAILED);

        /* mdate was last set to weekly so we can't make it annual */
        status = UMS_MD_Annually(mdate);
        CU_ASSERT(status == UMS_STATUS_FAILED);

        /* try going from daily to annually */
        status = UMS_MD_Daily(mdate);
        CU_ASSERT(status == UMS_STATUS_OK);
        status = UMS_MD_Annually(mdate);
        CU_ASSERT(status == UMS_STATUS_FAILED);

        /* all days set (MON-SUN) */
        status = UMS_MD_Weekly(mdate, UMS_BM_DAY_MON_SAT | UMS_BM_DAY_SUN);
        CU_ASSERT(status == UMS_STATUS_OK);

        /* Invalid number of days set */
        status = UMS_MD_Weekly(mdate, 0x8Fu);
        CU_ASSERT(status == UMS_STATUS_FAILED);

        status = UMS_MD_Destroy(mdate);
        CU_ASSERT(status == UMS_STATUS_OK);
    }
}

static void test_md_merge(void)
{
    SYSTEM_STATUS status;
    struct UMS_BM_Mdate *mdate1;
    struct UMS_BM_Mdate *mdate2;
    struct UMS_BM_Mdate *mdate3;
    uint32_t num_strings;
    UMS_String time_str;

    DBG_START_TEST();

    /* test merging two weekly times */
    mdate1 = UMS_MD_Read(U("2011-02-14T15:00:00Z"));
    CU_ASSERT(mdate1 != NULL);

    mdate2 = UMS_MD_Read(U("2011-02-14T15:00:00Z"));
    CU_ASSERT(mdate2 != NULL);

    if ((mdate1 != NULL) && (mdate2 != NULL))
    {
        status = UMS_MD_Weekly(mdate1, UMS_BM_DAY_MON_FRI);
        CU_ASSERT(status == UMS_STATUS_OK);

        status = UMS_MD_Weekly(mdate2, UMS_BM_DAY_SAT);
        CU_ASSERT(status == UMS_STATUS_OK);

        status = UMS_MD_Merge(mdate1, mdate2);
        CU_ASSERT(status == UMS_STATUS_OK);

        status = UMS_MD_NumStrings(mdate1, &num_strings);
        CU_ASSERT(status == UMS_STATUS_OK);
        CU_ASSERT(num_strings == 1u);

        if ((status == UMS_STATUS_OK) && (num_strings == 1u))
        {
            status = UMS_MD_AsString(mdate1, 0u, &time_str);
            CU_ASSERT(status == UMS_STATUS_OK);

            if (status == UMS_STATUS_OK)
            {
                if (ustrcmp(time_str, "MON-SATT15:00:00Z") != 0)
                {
                    CU_FAIL("UMS_MD_Merge failed");
                }
                (void)UMS_SV_free(time_str);
            }
        }

    }

    /* now merge with a SUN weekly time and check we've ended up with a daily
     * time.
     */
    mdate3 = UMS_MD_Read(U("2011-02-14T15:00:00Z"));
    CU_ASSERT(mdate2 != NULL);

    if (mdate3 != NULL)
    {
        status = UMS_MD_Weekly(mdate3, UMS_BM_DAY_SUN);
        CU_ASSERT(status == UMS_STATUS_OK);

        status = UMS_MD_Merge(mdate1, mdate3);
        CU_ASSERT(status == UMS_STATUS_OK);

        status = UMS_MD_NumStrings(mdate1, &num_strings);
        CU_ASSERT(status == UMS_STATUS_OK);
        CU_ASSERT(num_strings == 1u);

        if ((status == UMS_STATUS_OK) && (num_strings == 1u))
        {
            status = UMS_MD_AsString(mdate1, 0u, &time_str);
            CU_ASSERT(status == UMS_STATUS_OK);

            if (status == UMS_STATUS_OK)
            {
                if (ustrcmp(time_str, "T15:00:00Z") != 0)
                {
                    CU_FAIL("UMS_MD_Merge failed");
                }
                (void)UMS_SV_free(time_str);
            }
        }

    }

    /* test invalid cases */
    status = UMS_MD_Merge(mdate2, NULL);
    CU_ASSERT(status == UMS_STATUS_FAILED);

    status = UMS_MD_Merge(NULL, NULL);
    CU_ASSERT(status == UMS_STATUS_FAILED);

    /* trying to merge daily with a weekly */
    status = UMS_MD_Merge(mdate1, mdate3);
    CU_ASSERT(status == UMS_STATUS_FAILED);

    status = UMS_MD_Destroy(mdate1);
    CU_ASSERT(status == UMS_STATUS_OK);
    status = UMS_MD_Destroy(mdate2);
    CU_ASSERT(status == UMS_STATUS_OK);
    status = UMS_MD_Destroy(mdate3);
    CU_ASSERT(status == UMS_STATUS_OK);

}


static void test_md_as_string(void)
{
    static const char *exp_day_string1[] = {"MON",
                                            "TUE",
                                            "WED",
                                            "THU",
                                            "SUN"};

    static const char *exp_day_string2[] = {"TUE",
                                             "THU",
                                             "FRI",
                                             "SAT"};

    static const char *exp_day_string3[] = {"MON-FRI", "SUN"};

    static const char *exp_day_string4[] = {"MON-SAT"};

    static const char *exp_day_string5[] = {"SAT",
                                            "SUN"};

    /* Daily, so no day of the week prefix */
    static const char *exp_day_string6[] = {""};

    uint8_t days;

    /* test_md_read tests all the different time formats but we need
     * to check the weekly times where more than one string can be
     * returned.
     */

    DBG_START_TEST();

    days = UMS_BM_DAY_MON|UMS_BM_DAY_TUE|UMS_BM_DAY_WED|UMS_BM_DAY_THU|UMS_BM_DAY_SUN;
    test_as_string(days, ARRAY_SIZE(exp_day_string1), exp_day_string1);

    days = UMS_BM_DAY_TUE|UMS_BM_DAY_THU|UMS_BM_DAY_FRI|UMS_BM_DAY_SAT;
    test_as_string(days, ARRAY_SIZE(exp_day_string2), exp_day_string2);

    /* Spec defines strings for MON-FRI and MON-SAT so check these */
    days = UMS_BM_DAY_MON|UMS_BM_DAY_TUE|UMS_BM_DAY_WED|UMS_BM_DAY_THU|
           UMS_BM_DAY_FRI|UMS_BM_DAY_SUN;
    test_as_string(days, ARRAY_SIZE(exp_day_string3), exp_day_string3);

    days = UMS_BM_DAY_MON|UMS_BM_DAY_TUE|UMS_BM_DAY_WED|UMS_BM_DAY_THU|
           UMS_BM_DAY_FRI|UMS_BM_DAY_SAT;
    test_as_string(days, ARRAY_SIZE(exp_day_string4), exp_day_string4);

    days = UMS_BM_DAY_SAT|UMS_BM_DAY_SUN;
    test_as_string(days, ARRAY_SIZE(exp_day_string5), exp_day_string5);

    days = UMS_BM_DAY_MON|UMS_BM_DAY_TUE|UMS_BM_DAY_WED|UMS_BM_DAY_THU|
           UMS_BM_DAY_FRI|UMS_BM_DAY_SAT|UMS_BM_DAY_SUN;
    test_as_string(days, ARRAY_SIZE(exp_day_string6), exp_day_string6);
}


 /***************
 * CU TEST INFO
 ***************/

struct CU_TestInfo suite_mdate_tests[] =
{
    { "Test UMS_MD_Create one off", test_md_create_one_off },
    { "Test UMS_MD_Create recurring", test_md_create_recurring },
    { "Test UMS_MD_Read", test_md_read },
    { "Test UMS_MD_Read NOW", test_md_read_now },
    { "Test UMS_MD_Destroy", test_md_destroy},
    { "Test SCM_MD frequency interfaces", test_md_freq},
    { "Test UMS_MD_Merge", test_md_merge},
    { "Test UMS_MD_AsString", test_md_as_string},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo mdate =
{
    "Multiple Date",
    suite_mdate_init,
    suite_mdate_term,
    suite_mdate_tests
};

