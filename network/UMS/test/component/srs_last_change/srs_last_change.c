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
 * File :        srs_last_change.c
 * Description : This file contains the SRS LastChange test suite.
 *
 *
 */

#include <semaphore.h>

#include "ums_srs.h"

#include "system_common.h"
#include "ums.h"

#include "CUnit.h"

#include "profile_cfg.h"
#include "compare_utils.h"
#include "timeutils.h"
#include "ums_test.h"
#include "ssm_upnp_mock.h"
#include "mock_cat.h"

#include "ums.h"
#include "ums_cat.h"



/* define location of test directory/files */
#define RES(x)      RESOURCE_ROOT "srs_last_change/" x

/* Timeout tests at 390ms */
#define LC_TIMEOUT_NS 390000000


static IXML_Document *f_exp_lastchange;
static sem_t f_sem;

static void lastchange_cb(const char *value, void *priv)
{
    UNUSED(priv);

    if (f_exp_lastchange != NULL)
    {
        IXML_Document *lc;
        int result;

        lc = ixmlParseBuffer(value);

        result = compareNodes((IXML_Node *)lc,
                              (IXML_Node *)f_exp_lastchange);
        CU_ASSERT(result == 0);
        if (result != 0)
        {
            DBG(("LastChange did not match expected. Got %s.\n",
                 value));
        }

        ixmlDocument_free(lc);

        (void)sem_post(&f_sem);
    }
}

/* Initialises SRS ready for tests. */
static int init_tests(void)
{
    int rc = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        mock_ssm_upnp_init();

        f_exp_lastchange = NULL;

        if (sem_init(&f_sem, 0, 0u) == 0)
        {
            if (mock_SSM_registerStateVarListener("LastChange",
                                                  lastchange_cb,
                                                  NULL) == 0)
            {
                mock_ssm_upnp_start_stop(true);

                if (mock_cat_init(NULL) == 0)
                {
                    if (UMS_Init(NULL) == UMS_STATUS_OK)
                    {
                        if (UMS_SRS_Init() == UMS_SRS_STATUS_OK)
                        {
                            if (UMS_SRS_StartService() == UMS_SRS_STATUS_OK)
                            {
                                rc = 0;
                            }
                            else
                            {
                                (void)UMS_SRS_Term();
                            }
                        }

                        if (rc == 1)
                        {
                            (void)UMS_Term();
                        }
                    }

                    if (rc == 1)
                    {
                        (void)mock_cat_term();
                    }
                }
            }
        }

        if (rc == 1)
        {
            mock_ssm_upnp_start_stop(false);

            mock_ssm_upnp_term();
        }
    }

    return rc;
}

/* Terminates CDS, SRS and CAT mocks. */
static int term_tests(void)
{
    int rc = 0;

    if (UMS_SRS_StopService() != UMS_SRS_STATUS_OK)
    {
        rc = 1;
    }

    if (UMS_SRS_Term() != UMS_SRS_STATUS_OK)
    {
        rc = 1;
    }

    if (UMS_Term() != UMS_STATUS_OK)
    {
        rc = 1;
    }

    if (mock_cat_term() != 0)
    {
        rc = 1;
    }

    mock_ssm_upnp_start_stop(false);

    mock_ssm_upnp_term();

    return rc;
}

/* Tests UMS CAT interfaces for invalid parameters */
static void test_valid_params(void)
{
    SYSTEM_STATUS status;

    status = UMS_CAT_BookingsInserted(UMS_CAT_NULL_LIST_HANDLE, 3u);
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_INVALID_PARAMETER);

    status = UMS_CAT_BookingsModified(UMS_CAT_NULL_LIST_HANDLE, 3u);
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_INVALID_PARAMETER);

    status = UMS_CAT_BookingsDeleted(UMS_CAT_NULL_LIST_HANDLE, 3u);
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_INVALID_PARAMETER);

    status = UMS_CAT_SignupsInserted(UMS_CAT_NULL_LIST_HANDLE, 3u);
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_INVALID_PARAMETER);

    status = UMS_CAT_SignupsModified(UMS_CAT_NULL_LIST_HANDLE, 3u);
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_INVALID_PARAMETER);

    status = UMS_CAT_SignupsDeleted(UMS_CAT_NULL_LIST_HANDLE, 3u);
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_INVALID_PARAMETER);

    status = UMS_CAT_BookingsInserted(10u, 0u);
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_INVALID_PARAMETER);

    status = UMS_CAT_BookingsModified(10u, 0u);
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_INVALID_PARAMETER);

    status = UMS_CAT_BookingsDeleted(10u, 0u);
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_INVALID_PARAMETER);

    status = UMS_CAT_SignupsInserted(10u, 0u);
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_INVALID_PARAMETER);

    status = UMS_CAT_SignupsModified(10u, 0u);
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_INVALID_PARAMETER);

    status = UMS_CAT_SignupsDeleted(10u, 0u);
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_INVALID_PARAMETER);
}

/* Tests informing UMS of the addition of bookings to the catalogue */
static void test_add_bookings(void)
{
    struct booking_entry bookings[] = {{1u, UMS_CAT_BT_SINGLE_BOOKING, UMS_CAT_UNDEFINED_SIGNUP_ID},
                                       {58u, UMS_CAT_BT_PART_OF_SIGNUP, 50u},
                                       {1067u, UMS_CAT_BT_SINGLE_BOOKING, UMS_CAT_UNDEFINED_SIGNUP_ID}};
    SYSTEM_STATUS status;
    UMS_CAT_LIST_HANDLE list;
    struct timespec t;
    IXML_Document *exp_lc;
    int err;
    DBG_START_TEST();

    list = mock_cat_create_lc_bookings_list(bookings, ARRAY_SIZE(bookings));

    exp_lc = ixmlLoadDocument(RES("lastchange_rt_add.xml"));
    CU_ASSERT_FATAL(exp_lc != NULL);

    f_exp_lastchange = exp_lc;

    (void) timespec_getrel(&t, 0, LC_TIMEOUT_NS);

    status = UMS_CAT_BookingsInserted(list,  ARRAY_SIZE(bookings));
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_OK);

    err = sem_timedwait(&f_sem, &t);
    CU_ASSERT(err == 0);

    ixmlDocument_free(exp_lc);
}

/* Tests failure case of informing UMS of the addition of bookings with an unknown type */
static void test_add_bookings_unknown_type(void)
{
    struct booking_entry bookings[] = {{1u, UMS_CAT_BT_UNDEF, UMS_CAT_UNDEFINED_SIGNUP_ID},
                                       {58u, UMS_CAT_BT_UNDEF, UMS_CAT_UNDEFINED_SIGNUP_ID},
                                       {1067u, UMS_CAT_BT_UNDEF, UMS_CAT_UNDEFINED_SIGNUP_ID}};
    SYSTEM_STATUS status;
    UMS_CAT_LIST_HANDLE list;
    struct timespec t;
    int err;
    DBG_START_TEST();

    list = mock_cat_create_lc_bookings_list(bookings, ARRAY_SIZE(bookings));

    f_exp_lastchange = NULL;

    (void) timespec_getrel(&t, 0, LC_TIMEOUT_NS);

    status = UMS_CAT_BookingsInserted(list,  ARRAY_SIZE(bookings));
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_OK);

    err = sem_timedwait(&f_sem, &t);
    CU_ASSERT(err != 0);
}

/* Tests informing UMS of the modification of bookings in the catalogue */
static void test_mod_bookings(void)
{
    struct booking_entry bookings[] = {{5u, UMS_CAT_BT_SINGLE_BOOKING, UMS_CAT_UNDEFINED_SIGNUP_ID},
                                       {100u, UMS_CAT_BT_PART_OF_SIGNUP, 5u},
                                       {157u, UMS_CAT_BT_SINGLE_BOOKING, UMS_CAT_UNDEFINED_SIGNUP_ID},
                                       {64u, UMS_CAT_BT_PART_OF_SIGNUP, 90}};
    SYSTEM_STATUS status;
    UMS_CAT_LIST_HANDLE list;
    struct timespec t;
    IXML_Document *exp_lc;
    int err;
    DBG_START_TEST();

    list = mock_cat_create_lc_bookings_list(bookings, ARRAY_SIZE(bookings));

    exp_lc = ixmlLoadDocument(RES("lastchange_rt_mod.xml"));
    CU_ASSERT_FATAL(exp_lc != NULL);

    f_exp_lastchange = exp_lc;

    (void) timespec_getrel(&t, 0, LC_TIMEOUT_NS);

    status = UMS_CAT_BookingsModified(list,  ARRAY_SIZE(bookings));
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_OK);

    err = sem_timedwait(&f_sem, &t);
    CU_ASSERT(err == 0);

    ixmlDocument_free(exp_lc);
}

/* Tests informing UMS of the deletion of bookings from the catalogue */
static void test_del_bookings(void)
{
    struct booking_entry bookings[] = {{6u, UMS_CAT_BT_SINGLE_BOOKING, UMS_CAT_UNDEFINED_SIGNUP_ID},
                                       {94u, UMS_CAT_BT_PART_OF_SIGNUP, 7u},
                                       {123u, UMS_CAT_BT_SINGLE_BOOKING, UMS_CAT_UNDEFINED_SIGNUP_ID},
                                       {80u, UMS_CAT_BT_PART_OF_SIGNUP, 64u}};
    SYSTEM_STATUS status;
    UMS_CAT_LIST_HANDLE list;
    struct timespec t;
    IXML_Document *exp_lc;
    int err;
    DBG_START_TEST();

    list = mock_cat_create_lc_bookings_list(bookings, ARRAY_SIZE(bookings));

    exp_lc = ixmlLoadDocument(RES("lastchange_rt_del.xml"));
    CU_ASSERT_FATAL(exp_lc != NULL);

    f_exp_lastchange = exp_lc;

    (void) timespec_getrel(&t, 0, LC_TIMEOUT_NS);

    status = UMS_CAT_BookingsDeleted(list,  ARRAY_SIZE(bookings));
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_OK);

    err = sem_timedwait(&f_sem, &t);
    CU_ASSERT(err == 0);

    ixmlDocument_free(exp_lc);
}

/* Tests informing UMS of the deletion of bookings from the catalogue where the
 * booking type is unknown. */
static void test_del_bookings_unknown_type(void)
{
    struct booking_entry bookings[] = {{6u, UMS_CAT_BT_UNDEF, UMS_CAT_UNDEFINED_SIGNUP_ID},
                                       {94u, UMS_CAT_BT_UNDEF, UMS_CAT_UNDEFINED_SIGNUP_ID},
                                       {123u, UMS_CAT_BT_UNDEF, UMS_CAT_UNDEFINED_SIGNUP_ID},
                                       {80u, UMS_CAT_BT_UNDEF, UMS_CAT_UNDEFINED_SIGNUP_ID}};
    SYSTEM_STATUS status;
    UMS_CAT_LIST_HANDLE list;
    struct timespec t;
    IXML_Document *exp_lc;
    int err;
    DBG_START_TEST();

    list = mock_cat_create_lc_bookings_list(bookings, ARRAY_SIZE(bookings));

    exp_lc = ixmlLoadDocument(RES("lastchange_rt_del_unknown_type.xml"));
    CU_ASSERT_FATAL(exp_lc != NULL);

    f_exp_lastchange = exp_lc;

    (void) timespec_getrel(&t, 0, LC_TIMEOUT_NS);

    status = UMS_CAT_BookingsDeleted(list,  ARRAY_SIZE(bookings));
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_OK);

    err = sem_timedwait(&f_sem, &t);
    CU_ASSERT(err == 0);

    ixmlDocument_free(exp_lc);
}

/* Tests informing UMS of the addition of signups to the catalogue */
static void test_add_signups(void)
{
    uint32_t signups[] = {1u, 23u, 128u};
    SYSTEM_STATUS status;
    UMS_CAT_LIST_HANDLE list;
    struct timespec t;
    IXML_Document *exp_lc;
    int err;
    DBG_START_TEST();

    list = mock_cat_create_lc_signups_list(signups, ARRAY_SIZE(signups));

    exp_lc = ixmlLoadDocument(RES("lastchange_rs_add.xml"));
    CU_ASSERT_FATAL(exp_lc != NULL);

    f_exp_lastchange = exp_lc;

    (void) timespec_getrel(&t, 0, LC_TIMEOUT_NS);

    status = UMS_CAT_SignupsInserted(list,  ARRAY_SIZE(signups));
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_OK);

    err = sem_timedwait(&f_sem, &t);
    CU_ASSERT(err == 0);

    ixmlDocument_free(exp_lc);
}

/* Tests informing UMS of the modification of signups in the catalogue */
static void test_mod_signups(void)
{
    uint32_t signups[] = {4u, 12u, 20u, 24u};
    SYSTEM_STATUS status;
    UMS_CAT_LIST_HANDLE list;
    struct timespec t;
    IXML_Document *exp_lc;
    int err;
    DBG_START_TEST();

    list = mock_cat_create_lc_signups_list(signups, ARRAY_SIZE(signups));

    exp_lc = ixmlLoadDocument(RES("lastchange_rs_mod.xml"));
    CU_ASSERT_FATAL(exp_lc != NULL);

    f_exp_lastchange = exp_lc;

    (void) timespec_getrel(&t, 0, LC_TIMEOUT_NS);

    status = UMS_CAT_SignupsModified(list,  ARRAY_SIZE(signups));
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_OK);

    err = sem_timedwait(&f_sem, &t);
    CU_ASSERT(err == 0);

    ixmlDocument_free(exp_lc);
}

/* Tests informing UMS of the deletion of signups from the catalogue */
static void test_del_signups(void)
{
    uint32_t signups[] = {100u, 200u};
    SYSTEM_STATUS status;
    UMS_CAT_LIST_HANDLE list;
    struct timespec t;
    IXML_Document *exp_lc;
    int err;
    DBG_START_TEST();

    list = mock_cat_create_lc_signups_list(signups, ARRAY_SIZE(signups));

    exp_lc = ixmlLoadDocument(RES("lastchange_rs_del.xml"));
    CU_ASSERT_FATAL(exp_lc != NULL);

    f_exp_lastchange = exp_lc;

    (void) timespec_getrel(&t, 0, LC_TIMEOUT_NS);

    status = UMS_CAT_SignupsDeleted(list,  ARRAY_SIZE(signups));
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_OK);

    err = sem_timedwait(&f_sem, &t);
    CU_ASSERT(err == 0);

    ixmlDocument_free(exp_lc);
}

/* In this test we add bookings, but the callbacks on the list will fail for the
 * second entry, meaning that we expect to only see details of the 1st and 3rd
 * bookings in the LastChange update. */
static void test_cb_failure_1(void)
{
    struct booking_entry bookings[] = {{1u, UMS_CAT_BT_SINGLE_BOOKING, UMS_CAT_UNDEFINED_SIGNUP_ID},
                                       {58u, UMS_CAT_BT_PART_OF_SIGNUP, 50u},
                                       {1067u, UMS_CAT_BT_SINGLE_BOOKING, UMS_CAT_UNDEFINED_SIGNUP_ID}};
    SYSTEM_STATUS status;
    UMS_CAT_LIST_HANDLE list;
    struct timespec t;
    IXML_Document *exp_lc;
    int err;
    DBG_START_TEST();

    list = mock_cat_create_lc_bookings_list(bookings, ARRAY_SIZE(bookings));

    exp_lc = ixmlLoadDocument(RES("lastchange_cb_fail_1.xml"));
    CU_ASSERT_FATAL(exp_lc != NULL);

    f_exp_lastchange = exp_lc;

    (void) timespec_getrel(&t, 0, LC_TIMEOUT_NS);

    mock_cat_set_list_index_fail(1u);
    status = UMS_CAT_BookingsInserted(list,  ARRAY_SIZE(bookings));
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_OK);

    err = sem_timedwait(&f_sem, &t);
    CU_ASSERT(err == 0);

    mock_cat_set_list_index_fail(NO_LIST_INDEX_FAILURE);
    ixmlDocument_free(exp_lc);
}

/* In this test we add signups, but the callbacks on the list will fail for the
 * first entry, meaning that we expect to only see details of the 2nd and 3rd
 * signups in the LastChange update. */
static void test_cb_failure_2(void)
{
    uint32_t signups[] = {1u, 23u, 128u};
    SYSTEM_STATUS status;
    UMS_CAT_LIST_HANDLE list;
    struct timespec t;
    IXML_Document *exp_lc;
    int err;
    DBG_START_TEST();

    list = mock_cat_create_lc_signups_list(signups, ARRAY_SIZE(signups));

    exp_lc = ixmlLoadDocument(RES("lastchange_cb_fail_2.xml"));
    CU_ASSERT_FATAL(exp_lc != NULL);

    f_exp_lastchange = exp_lc;

    (void) timespec_getrel(&t, 0, LC_TIMEOUT_NS);

    mock_cat_set_list_index_fail(0u);
    status = UMS_CAT_SignupsInserted(list,  ARRAY_SIZE(signups));
    CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_OK);

    err = sem_timedwait(&f_sem, &t);
    CU_ASSERT(err == 0);

    mock_cat_set_list_index_fail(NO_LIST_INDEX_FAILURE);
    ixmlDocument_free(exp_lc);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_srs_last_change_tests[] =
{
    { "Parameter validation", test_valid_params},
    { "Add bookings", test_add_bookings},
    { "Modify bookings", test_mod_bookings},
    { "Delete bookings", test_del_bookings},
    { "Add Signups", test_add_signups},
    { "Modify Signups", test_mod_signups},
    { "Delete Signups", test_del_signups},
    { "Delete bookings - unknown type", test_del_bookings_unknown_type},
    { "Add bookings - unknown type", test_add_bookings_unknown_type},

    /* The following test what happens when UMS client callbacks return failure*/
    { "Callback failure 1", test_cb_failure_1},
    { "Callback failure 2", test_cb_failure_2},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo srs_last_change =
{
    "SRS LastChange tests",
    init_tests,
    term_tests,
    f_srs_last_change_tests
};

