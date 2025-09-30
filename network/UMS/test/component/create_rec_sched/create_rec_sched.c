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
 * File :        create_rec_sched.c
 * Description : This file contains the create record schedule test suite.
 *
 *
 */

#include "system_common.h"
#include "ums.h"

#include "CUnit.h"

#include "profile_cfg.h"
#include "ums_c_mock.h"
#include "ums_c_test_callbacks.h"
#include "compare_utils.h"
#include "ums_test.h"
#include "ssm_upnp_mock.h"
#include "mock_bm.h"
#include "mock_cat.h"

#include "ums_cds.h"
#include "ums_srs.h"
#include "ums_cat.h"
#include "ums_bm.h"
#include "cds_action_support.h"

/* define location of test directory/files */
#define RES(x)      RESOURCE_ROOT "create_rec_sched/" x

/* define location of catalogue database */
#define CAT_DB      RESOURCE_ROOT "create_rec_sched/createrecsched_cat.xml"

#define UPNP_ACTION_SUCCESS       0
#define UPNP_ACTION_INVALID_ARGS  402
#define UPNP_ACTION_FAILED        501
#define UPNP_ACTION_INVALID_VALUE 703
#define UPNP_ACTION_REQ_PROPERTY  708

static const char *f_esc_map[1] = { "Result" };

/* Initialises CDS, SRS and BM and CAT mocks ready for tests. */
static int initialise_mocks(bool support_book_by_sched,
                            bool support_book_by_time,
                            bool support_book_review_buffer,
                            bool support_book_by_prog,
                            bool support_book_series)
{
    int rc = 1;

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (TH_PrepareUmsCDSConfig(RES("createrecsched_cds_config.xml"), NULL) == 0)
        {
            if (UMS_CDS_StartService() == UMS_CDS_STATUS_OK)
            {
                if (UMS_SRS_Init() == UMS_SRS_STATUS_OK)
                {
                    if (mock_bm_init(support_book_by_sched,
                                     support_book_by_time,
                                     support_book_review_buffer,
                                     support_book_by_prog,
                                     support_book_series) == 0)
                    {
                        struct bm_cbs_ret_status bm_cbs_status;

                        mock_bm_get_cbs_ret_status_ok(&bm_cbs_status);
                        mock_bm_set_cbs_ret_status(&bm_cbs_status);

                        if (mock_cat_init(CAT_DB) == 0)
                        {
                            struct cat_cbs_ret_status cat_cbs_status;
                            uint32_t epg_container_id;
                            uint32_t services_container_id;
                            uint32_t bookings_container_id;
                            uint32_t review_buff_container_id;
                            bool st = true;

                            mock_cat_get_cbs_ret_status_ok(&cat_cbs_status);
                            mock_cat_set_cbs_ret_status(&cat_cbs_status);

                            st = st && TH_GetContainerid("EPG", &epg_container_id);
                            st = st && TH_GetContainerid("TUNER", &services_container_id);
                            st = st && TH_GetContainerid("PVR", &bookings_container_id);
                            st = st && TH_GetContainerid("RBUF", &review_buff_container_id);

                            if (st == true)
                            {
                                UMS_SRS_ConfigureCDS(epg_container_id,
                                                     services_container_id,
                                                     bookings_container_id,
                                                     review_buff_container_id);

                                if (UMS_SRS_StartService() == UMS_SRS_STATUS_OK)
                                {
                                    rc = 0;
                                }
                            }

                            if (rc == 1)
                            {
                                (void)mock_cat_term();
                            }
                        }

                        if (rc == 1)
                        {
                            (void)mock_bm_term();
                        }
                    }

                    if (rc == 1)
                    {
                        (void)UMS_SRS_Term();
                    }
                }

                if (rc == 1)
                {
                    (void)UMS_CDS_StopService();
                }
            }

            if (rc == 1)
            {
                TH_CleanupUmsCDSConfig();
            }
        }
    }

    return rc;
}

/* Initialises mocks for majority of tests */
static int init_tests(void)
{
    DBG_START_SUITE();

    return initialise_mocks(true, true, true, true, true);
}

/* Terminates CDS, SRS and BM and CAT mocks. */
static int term_tests(void)
{
    int rc = 0;

    if (UMS_SRS_StopService() != UMS_SRS_STATUS_OK)
    {
        rc = 1;
    }

    if (mock_cat_term() == 1)
    {
        rc = 1;
    }

    if (mock_bm_term() == 1)
    {
        rc = 1;
    }

    if (UMS_SRS_Term() != UMS_SRS_STATUS_OK)
    {
        rc = 1;
    }

    if (UMS_CDS_StopService() != UMS_CDS_STATUS_OK)
    {
        rc = 1;
    }

    TH_CleanupUmsCDSConfig();

    return rc;
}

/* Runs a create record schedule test.
 * test_name is the name of the test currently neing run.
 * x_nds_action is true for X_NDS_CreateRecordSchedule.
 * bm_req_expected is true if we expect to receive a BM callback.
 * bm_upnp_err is the upnp error to be passed into UMS_BM_BookingComplete etc.
 * exp_upnp_err is the overall expected upnp error.
 * booking_id is the value to be returned in UMS_BM_BookingComplete.
 * signup_id is the value to be returned in UMS_BM_SeriesLinkComplete.
 */
static bool run_create_rec_sched_test(const char *test_name,
                                      bool x_nds_action,
                                      bool bm_req_expected,
                                      uint32_t bm_upnp_err,
                                      uint32_t exp_upnp_err,
                                      uint32_t booking_id,
                                      uint32_t signup_id)
{
    bool test_passed = false;
    int err = 0;
    struct testdata t_req;
    struct testdata t_resp;
    const char *action_name;
    DBG_START_TEST();

    action_name = x_nds_action ? "X_NDS_CreateRecordSchedule" : "CreateRecordSchedule";
    t_req.doc = NULL;
    t_resp.doc = NULL;

    if (bm_req_expected)
    {
        mock_bm_set_create_result(booking_id,
                                  signup_id);

        err = mock_bm_set_exp_result("create_rec_sched",
                                     test_name,
                                     bm_upnp_err);
    }

    if (err == 0)
    {
        err = TH_GetReqTD("create_rec_sched",
                          test_name,
                          action_name,
                          &t_req);
    }
    else
    {
        DBG(("mock_bm_set_exp_result failed\n"));
    }

    if (err == 0)
    {
        if (exp_upnp_err == UPNP_ACTION_SUCCESS)
        {
            err = TH_GetRespTD("create_rec_sched",
                               test_name,
                               action_name,
                               &t_resp,
                               f_esc_map,
                               ARRAY_SIZE(f_esc_map));
        }
    }
    else
    {
        DBG(("TH_GetReqTD failed\n"));
    }

    if (err != 0)
    {
        DBG(("TH_GetRespTD failed\n"));
    }
    else
    {
        SYSTEM_STATUS status;
        IXML_Document *xml_out = NULL;
        int32_t upnp_err;

        status = mock_UMS_AsyncAction(action_name, t_req.node,
                                      &xml_out, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
            DBG(("mock_UMS_AsyncAction()() FAILED (input %s_in.xml, status 0x%08x)\n",
                 test_name, status));
        }
        else
        {
            CU_ASSERT(upnp_err == exp_upnp_err);
            if (upnp_err != exp_upnp_err)
            {
                DBG(("Unexpected UPnP error %d (input %s_in.xml)\n",
                     upnp_err, test_name));
            }
            else
            {
                /* we got the expected result. If it wasn't success then there's
                 * no response to check and so test passed. */
                if (upnp_err != UPNP_ACTION_SUCCESS)
                {
                    test_passed = true;
                }
                else
                {
                    IXML_Node *result_node = ixmlNode_getFirstChild(
                        (IXML_Node *)xml_out);

                    if (result_node == NULL)
                    {
                        CU_FAIL("result_node == NULL");
                        DBG(("result_node == NULL"));
                    }
                    else
                    {
                        if (compareNodes_debug("create_rec_sched", test_name,
                                               result_node, t_resp.node) != 0)
                        {
                            CU_FAIL("compareNodes(result_node, expected) != 0");
                            DBG(("compareNodes(result_node, expected) != 0\n"));
                        }
                        else
                        {
                            test_passed = true;
                        }
                    }
                }
            }

            if (xml_out != NULL)
            {
                ixmlDocument_free(xml_out);
            }
        }

        TH_FreeTD(&t_req);
        TH_FreeTD(&t_resp);
    }

    return test_passed;
}

static void test_create_rec_sched_by_prog_code(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_01",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        1u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_by_sched(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_02",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        3u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_by_sched_no_cont(void)
{
    uint32_t epg_container_id;
    uint32_t services_container_id;
    uint32_t bookings_container_id;
    uint32_t review_buff_container_id;
    bool st;

    st = TH_GetContainerid("RBUF", &review_buff_container_id);
    st = st && TH_GetContainerid("TUNER", &services_container_id);
    st = st && TH_GetContainerid("PVR", &bookings_container_id);

    if (st == true)
    {
        UMS_SRS_ConfigureCDS(UMS_CDS_INVALID_CONTAINER_ID,
                             services_container_id,
                             bookings_container_id,
                             review_buff_container_id);
    }
    else
    {
        CU_FAIL("Failed to get container ids");
    }

    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_02",
                                        false,
                                        true,
                                        UPNP_ACTION_FAILED,
                                        UPNP_ACTION_FAILED,
                                        3u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));

    /* reset ready for next test */
    st = TH_GetContainerid("EPG", &epg_container_id);
    st = st && TH_GetContainerid("TUNER", &services_container_id);
    st = st && TH_GetContainerid("PVR", &bookings_container_id);
    st = st && TH_GetContainerid("RBUF", &review_buff_container_id);

    if (st == true)
    {
        UMS_SRS_ConfigureCDS(epg_container_id,
                             services_container_id,
                             bookings_container_id,
                             review_buff_container_id);
    }
    else
    {
        CU_FAIL("Failed to get container ids");
    }
}

static void test_create_rec_sched_by_time(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_03",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        4u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_by_series(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_04",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        2u,
                                        2u));
}

static void test_create_rec_sched_by_time_mon_fri(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_05",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        5u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_by_time_sun_thu(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_06",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        6u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_empty_title(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_07",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        4u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_by_time_recurring_booking_daily(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_08",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        7u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_by_time_no_cont(void)
{
    uint32_t epg_container_id;
    uint32_t services_container_id;
    uint32_t bookings_container_id;
    uint32_t review_buff_container_id;
    bool st;

    st = TH_GetContainerid("EPG", &epg_container_id);
    st = st && TH_GetContainerid("RBUF", &review_buff_container_id);
    st = st && TH_GetContainerid("PVR", &bookings_container_id);

    if (st == true)
    {
        UMS_SRS_ConfigureCDS(epg_container_id,
                             UMS_CDS_INVALID_CONTAINER_ID,
                             bookings_container_id,
                             review_buff_container_id);
    }
    else
    {
        CU_FAIL("Failed to get container ids");
    }

    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_03",
                                        false,
                                        true,
                                        UPNP_ACTION_FAILED,
                                        UPNP_ACTION_FAILED,
                                        4u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));

    /* reset ready for next test */
    st = TH_GetContainerid("EPG", &epg_container_id);
    st = st && TH_GetContainerid("TUNER", &services_container_id);
    st = st && TH_GetContainerid("PVR", &bookings_container_id);
    st = st && TH_GetContainerid("RBUF", &review_buff_container_id);

    if (st == true)
    {
        UMS_SRS_ConfigureCDS(epg_container_id,
                             services_container_id,
                             bookings_container_id,
                             review_buff_container_id);
    }
    else
    {
        CU_FAIL("Failed to get container ids");
    }
}

static void test_create_rec_sched_v1(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_v1",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        1u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_review_buff(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_09",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        8u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_review_buff_no_cont(void)
{
    uint32_t epg_container_id;
    uint32_t services_container_id;
    uint32_t bookings_container_id;
    uint32_t review_buff_container_id;
    bool st;

    st = TH_GetContainerid("EPG", &epg_container_id);
    st = st && TH_GetContainerid("TUNER", &services_container_id);
    st = st && TH_GetContainerid("PVR", &bookings_container_id);

    if (st == true)
    {
        UMS_SRS_ConfigureCDS(epg_container_id,
                             services_container_id,
                             bookings_container_id,
                             UMS_CDS_INVALID_CONTAINER_ID);
    }
    else
    {
        CU_FAIL("Failed to get container ids");
    }

    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_09",
                                        false,
                                        true,
                                        UPNP_ACTION_FAILED,
                                        UPNP_ACTION_FAILED,
                                        8u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));

    /* reset ready for next test */
    st = TH_GetContainerid("EPG", &epg_container_id);
    st = st && TH_GetContainerid("TUNER", &services_container_id);
    st = st && TH_GetContainerid("PVR", &bookings_container_id);
    st = st && TH_GetContainerid("RBUF", &review_buff_container_id);

    if (st == true)
    {
        UMS_SRS_ConfigureCDS(epg_container_id,
                             services_container_id,
                             bookings_container_id,
                             review_buff_container_id);
    }
    else
    {
        CU_FAIL("Failed to get container ids");
    }
}

/* Test with invalid booking type i.e. not record or reminder */
static void test_create_rec_sched_inv_book_type(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_10",
                                        false,
                                        false,
                                        UPNP_ACTION_INVALID_VALUE,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test with missing CDS object ID */
static void test_create_rec_sched_by_sched_missing_obj(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_11",
                                        false,
                                        false,
                                        UPNP_ACTION_REQ_PROPERTY,
                                        UPNP_ACTION_REQ_PROPERTY,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test with wrong type of CDS object ID - service obj */
static void test_create_rec_sched_by_sched_wrong_obj(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_12",
                                        false,
                                        false,
                                        UPNP_ACTION_INVALID_VALUE,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test with invalid booking id */
static void test_create_rec_sched_by_series_inv_booking_id(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_13",
                                        false,
                                        false,
                                        UPNP_ACTION_INVALID_VALUE,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test with missing series id */
static void test_create_rec_sched_by_series_missing_series_id(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_14",
                                        false,
                                        false,
                                        UPNP_ACTION_REQ_PROPERTY,
                                        UPNP_ACTION_REQ_PROPERTY,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test with incorrect series id type */
static void test_create_rec_sched_by_series_wrong_series_id_type(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_15",
                                        false,
                                        false,
                                        UPNP_ACTION_INVALID_VALUE,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test with unsupported class */
static void test_create_rec_sched_by_unsupported_class(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_16",
                                        false,
                                        false,
                                        UPNP_ACTION_INVALID_VALUE,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test with missing class */
static void test_create_rec_sched_with_missing_class(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_17",
                                        false,
                                        false,
                                        UPNP_ACTION_REQ_PROPERTY,
                                        UPNP_ACTION_REQ_PROPERTY,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test create by time but with missing duration*/
static void test_create_rec_sched_by_time_missing_duration(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_18",
                                        false,
                                        false,
                                        UPNP_ACTION_REQ_PROPERTY,
                                        UPNP_ACTION_REQ_PROPERTY,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test create by time, recurring booking with both activePeriod and
 * totalDesiredRecordTasks specified. */
static void test_create_rec_sched_by_time_rec_limits_1(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_19",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        9u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test create by time, recurring booking with only activePeriod specified */
static void test_create_rec_sched_by_time_rec_limits_2(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_20",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        10u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test create by time, recurring booking with only totalDesiredRecordTasks specified. */
static void test_create_rec_sched_by_time_rec_limits_3(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_21",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        11u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test create by time, recurring booking with activePeriod and start time of NOW */
static void test_create_rec_sched_by_time_rec_limits_4(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_22",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        12u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test create by time, recurring booking with activePeriod and end time of INFINITY */
static void test_create_rec_sched_by_time_rec_limits_5(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_23",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        13u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test create by time, recurring booking with activePeriod, start time too long */
static void test_create_rec_sched_by_time_rec_limits_6(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_24",
                                        false,
                                        false,
                                        UPNP_ACTION_INVALID_VALUE,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test create by time, recurring booking with activePeriod, start time invalid */
static void test_create_rec_sched_by_time_rec_limits_7(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_25",
                                        false,
                                        false,
                                        UPNP_ACTION_INVALID_VALUE,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test create by time, recurring booking with activePeriod, end time invalid */
static void test_create_rec_sched_by_time_rec_limits_8(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_26",
                                        false,
                                        false,
                                        UPNP_ACTION_INVALID_VALUE,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test create by time, recurring booking with activePeriod, end time < start time */
static void test_create_rec_sched_by_time_rec_limits_9(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_27",
                                        false,
                                        false,
                                        UPNP_ACTION_INVALID_VALUE,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test create by series, with both activePeriod and totalDesiredRecordTasks specified. */
static void test_create_rec_sched_by_time_rec_limits_10(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_28",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        2u,
                                        11u));
}

static void test_create_rec_sched_by_time_rec_limits_11(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_29",
                                        false,
                                        false,
                                        UPNP_ACTION_INVALID_ARGS,
                                        UPNP_ACTION_INVALID_ARGS,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

/* Test booking callback failing */
static void test_create_rec_sched_by_sched_book_cb_fail(void)
{
    struct bm_cbs_ret_status cbs_status;

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.book_by_sched_status = UMS_BM_STATUS_FAILED;
    mock_bm_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_02",
                                        false,
                                        false,
                                        UPNP_ACTION_FAILED,
                                        UPNP_ACTION_FAILED,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));

    /* restore to all OK for next test */
    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    mock_bm_set_cbs_ret_status(&cbs_status);
}

/* Test booking with UMS_BM_BookingComplete indicating failure */
static void test_create_rec_sched_by_sched_booking_fail(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_02",
                                        false,
                                        true,
                                        UPNP_ACTION_FAILED,
                                        UPNP_ACTION_FAILED,
                                        3u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_by_sched_get_booking_info_cb_fail(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_booking_info_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_02",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_FAILED,
                                        3u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));

    /* restore to all OK for next test */
    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    mock_cat_set_cbs_ret_status(&cbs_status);
}

static void test_create_rec_sched_by_time_get_signup_info_cb_fail(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_signup_info_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_08",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_FAILED,
                                        7u,
                                        5u));

    /* restore to all OK for next test */
    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    mock_cat_set_cbs_ret_status(&cbs_status);
}

static void test_create_rec_sched_by_prog_code_disabled(void)
{
    term_tests();
    initialise_mocks(true, true, true, false, true);

    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_01",
                                        false,
                                        true,
                                        UPNP_ACTION_FAILED,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
    /* reset for next test */
    term_tests();
    init_tests();
}

static void test_create_rec_sched_by_sched_disabled(void)
{
    term_tests();
    initialise_mocks(false, true, true, true, true);

    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_02",
                                        false,
                                        true,
                                        UPNP_ACTION_FAILED,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
    /* reset for next test */
    term_tests();
    init_tests();
}

static void test_create_rec_sched_by_time_disabled(void)
{
    term_tests();
    initialise_mocks(true, false, true, true, true);

    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_03",
                                        false,
                                        true,
                                        UPNP_ACTION_FAILED,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
    /* reset for next test */
    term_tests();
    init_tests();
}

static void test_create_rec_sched_by_series_disabled(void)
{
    term_tests();
    initialise_mocks(true, true, true, true, false);

    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_04",
                                        false,
                                        true,
                                        UPNP_ACTION_FAILED,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
    /* reset for next test */
    term_tests();
    init_tests();
}

static void test_create_rec_sched_review_buff_disabled(void)
{
    term_tests();
    initialise_mocks(true, true, false, true, true);

    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_09",
                                        false,
                                        true,
                                        UPNP_ACTION_FAILED,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
    /* reset for next test */
    term_tests();
    init_tests();
}

static void test_create_rec_sched_conflict(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_30",
                                        true,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        14u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_ppv(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_31",
                                        true,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        15u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_by_sched_with_desired_rec_quality(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_32",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        16u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_by_prog_code_with_desired_rec_quality(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_33",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        17u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_by_time_with_desired_rec_quality(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_34",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        18u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_review_buff_with_desired_rec_quality(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_35",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        19u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}

static void test_create_rec_sched_series_with_desired_rec_quality(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_36",
                                        false,
                                        true,
                                        UPNP_ACTION_SUCCESS,
                                        UPNP_ACTION_SUCCESS,
                                        20u,
                                        12u));
}

/* Test with invalid desiredRecordQuality type  */
static void test_create_rec_sched_by_sched_inv_rec_quality_type(void)
{
    CU_ASSERT(run_create_rec_sched_test("create_rec_sch_37",
                                        false,
                                        false,
                                        UPNP_ACTION_INVALID_VALUE,
                                        UPNP_ACTION_INVALID_VALUE,
                                        0u,
                                        UMS_CAT_UNDEFINED_SIGNUP_ID));
}
/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_create_rec_sched_tests[] =
{
    { "CreateRecordSchedule by prog code", test_create_rec_sched_by_prog_code},
    { "CreateRecordSchedule by sched", test_create_rec_sched_by_sched},
    { "CreateRecordSchedule by sched, no container", test_create_rec_sched_by_sched_no_cont},
    { "CreateRecordSchedule by time", test_create_rec_sched_by_time},
    { "CreateRecordSchedule by series", test_create_rec_sched_by_series},
    { "CreateRecordSchedule by time, recurring booking Mon-Fri" ,
      test_create_rec_sched_by_time_mon_fri },
    { "CreateRecordSchedule by time, recurring booking Sun-Thu" ,
      test_create_rec_sched_by_time_sun_thu },
    { "CreateRecordSchedule by time, empty title", test_create_rec_sched_empty_title },
    { "CreateRecordSchedule by time, recurring booking daily",
      test_create_rec_sched_by_time_recurring_booking_daily},
    { "CreateRecordSchedule by time, no container", test_create_rec_sched_by_time_no_cont},
    { "CreateRecordSchedule v1 accepted", test_create_rec_sched_v1 },
    { "CreateRecordSchedule review buffer", test_create_rec_sched_review_buff },
    { "CreateRecordSchedule review buffer, no container", test_create_rec_sched_review_buff_no_cont },
    { "CreateRecordSchedule invalid book type", test_create_rec_sched_inv_book_type },
    { "CreateRecordSchedule by sched - missing CDS obj",
      test_create_rec_sched_by_sched_missing_obj},
    { "CreateRecordSchedule by sched - wrong CDS obj",
      test_create_rec_sched_by_sched_wrong_obj},
    { "CreateRecordSchedule by series - invalid booking id",
      test_create_rec_sched_by_series_inv_booking_id},
    { "CreateRecordSchedule by series - missing series id",
      test_create_rec_sched_by_series_missing_series_id},
    { "CreateRecordSchedule by series - wrong series id type",
      test_create_rec_sched_by_series_wrong_series_id_type},
    { "CreateRecordSchedule with unsupported class",
      test_create_rec_sched_by_unsupported_class},
    { "CreateRecordSchedule with missing class",
      test_create_rec_sched_with_missing_class},
    { "CreateRecordSchedule by time, missing duration",
      test_create_rec_sched_by_time_missing_duration},
    { "CreateRecordSchedule by time, recording limits 1",
      test_create_rec_sched_by_time_rec_limits_1},
    { "CreateRecordSchedule by time, recording limits 2",
      test_create_rec_sched_by_time_rec_limits_2},
    { "CreateRecordSchedule by time, recording limits 3",
      test_create_rec_sched_by_time_rec_limits_3},
    { "CreateRecordSchedule by time, recording limits 4",
      test_create_rec_sched_by_time_rec_limits_4},
    { "CreateRecordSchedule by time, recording limits 5",
      test_create_rec_sched_by_time_rec_limits_5},
    { "CreateRecordSchedule by time, recording limits 6",
      test_create_rec_sched_by_time_rec_limits_6},
    { "CreateRecordSchedule by time, recording limits 7",
      test_create_rec_sched_by_time_rec_limits_7},
    { "CreateRecordSchedule by time, recording limits 8",
      test_create_rec_sched_by_time_rec_limits_8},
    { "CreateRecordSchedule by time, recording limits 9",
      test_create_rec_sched_by_time_rec_limits_9},
    { "CreateRecordSchedule by time, recording limits 10",
      test_create_rec_sched_by_time_rec_limits_10},
    { "CreateRecordSchedule by time, recording limits 11",
      test_create_rec_sched_by_time_rec_limits_11},
    { "CreateRecordSchedule with conflict", test_create_rec_sched_conflict},
    { "CreateRecordSchedule with ppv", test_create_rec_sched_ppv},

    /* The following test what happens when UMS client callbacks return failure,
     * or when UMS client responds to a request with a failure. */
    { "CreateRecordSchedule by sched - booking callback fail",
      test_create_rec_sched_by_sched_book_cb_fail},
    { "CreateRecordSchedule by sched - booking fails",
      test_create_rec_sched_by_sched_booking_fail},
    { "CreateRecordSchedule by sched - get booking info cb fail",
      test_create_rec_sched_by_sched_get_booking_info_cb_fail},
    { "CreateRecordSchedule by time - get signup info cb fail",
      test_create_rec_sched_by_time_get_signup_info_cb_fail},

    { "CreateRecordSchedule by prog code disabled", test_create_rec_sched_by_prog_code_disabled},
    { "CreateRecordSchedule by sched disabled", test_create_rec_sched_by_sched_disabled},
    { "CreateRecordSchedule by time disabled", test_create_rec_sched_by_time_disabled},
    { "CreateRecordSchedule by series disabled", test_create_rec_sched_by_series_disabled},
    { "CreateRecordSchedule review buffer disabled", test_create_rec_sched_review_buff_disabled },

    { "CreateRecordSchedule by sched - with desiredRecordQuality",
      test_create_rec_sched_by_sched_with_desired_rec_quality},

    { "CreateRecordSchedule by prog code - with desiredRecordQuality",
      test_create_rec_sched_by_prog_code_with_desired_rec_quality},

    { "CreateRecordSchedule by time - with desiredRecordQuality",
      test_create_rec_sched_by_time_with_desired_rec_quality},

    { "CreateRecordSchedule review buff - with desiredRecordQuality",
      test_create_rec_sched_review_buff_with_desired_rec_quality},

    { "CreateRecordSchedule series - with desiredRecordQuality",
      test_create_rec_sched_series_with_desired_rec_quality},

    { "CreateRecordSchedule by sched - with invalid desiredRecordQuality",
      test_create_rec_sched_by_sched_inv_rec_quality_type},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo create_rec_sched =
{
    "CreateRecordSchedule tests",
    init_tests,
    term_tests,
    f_create_rec_sched_tests
};

