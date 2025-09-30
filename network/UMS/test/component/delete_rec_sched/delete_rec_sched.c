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
 * File :        delete_rec_sched.c
 * Description : This file contains the delete record schedule test suite.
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
#define RES(x)      RESOURCE_ROOT "delete_rec_sched/" x

/* define location of catalogue database */
#define CAT_DB      RESOURCE_ROOT "delete_rec_sched/deleterecsched_cat.xml"

/* UPnP error codes */
#define UPNP_ACTION_SUCCESS      0
#define UPNP_ACTION_FAILED       501
#define UPNP_ACTION_INVALID_RS   704
#define UPNP_ACTION_ACTIVE_RT    705


/* Initialises CDS, SRS and BM mocks ready for tests. */
static int init_tests(void)
{
    int rc = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (TH_PrepareUmsCDSConfig(RES("deleterecsched_cds_config.xml"), NULL) == 0)
        {
            if (UMS_CDS_StartService() == UMS_CDS_STATUS_OK)
            {
                if (UMS_SRS_Init() == UMS_SRS_STATUS_OK)
                {
                    if (mock_bm_init(true, true, true, true, true) == 0)
                    {
                        struct bm_cbs_ret_status bm_cbs_status;

                        mock_bm_get_cbs_ret_status_ok(&bm_cbs_status);
                        mock_bm_set_cbs_ret_status(&bm_cbs_status);

                        if (mock_cat_init(CAT_DB) == 0)
                        {
                            struct cat_cbs_ret_status cat_cbs_status;

                            mock_cat_get_cbs_ret_status_ok(&cat_cbs_status);
                            mock_cat_set_cbs_ret_status(&cat_cbs_status);

                            if (UMS_SRS_StartService() == UMS_SRS_STATUS_OK)
                            {
                                rc = 0;
                            }
                            else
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

/* Runs a delete record schedule test.
 * bm_req_expected is true if we expect to receive a BM request.
 * exp_upnp_err is the expected UPnP error response code. */
static bool run_delete_rec_sched_test(const char *test_name,
                                      bool bm_req_expected,
                                      uint32_t exp_upnp_err)
{
    bool test_passed = false;
    int err = 0;
    struct cat_cbs_ret_status cat_cbs_status;
    struct testdata t_req;
    struct testdata t_resp;

    DBG_START_TEST();

    t_req.doc = NULL;
    t_resp.doc = NULL;

    if (bm_req_expected)
    {
        err = mock_bm_set_exp_result("delete_rec_sched",
                                     test_name,
                                     exp_upnp_err);
    }

    if (err == 0)
    {
        err = TH_GetReqTD("delete_rec_sched",
                           test_name,
                           "DeleteRecordSchedule",
                           &t_req);
    }

    if ((err == 0) && (exp_upnp_err == UPNP_ACTION_SUCCESS))
    {
        err = TH_GetRespTD("delete_rec_sched",
                            test_name,
                            "DeleteRecordSchedule",
                            &t_resp,
                            NULL,
                            0u);
    }

    if (err == 0)
    {
        SYSTEM_STATUS status;
        IXML_Document *xml_out = NULL;
        int32_t upnp_err;

        status = mock_UMS_AsyncAction("DeleteRecordSchedule", t_req.node,
                                      &xml_out, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
            DBG(("mock_UMS_AsyncAction() FAILED (input %s_in.xml, status 0x%08x)\n",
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
                        if (compareNodes_debug("delete_rec_sched", test_name,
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

                if (xml_out != NULL)
                {
                    ixmlDocument_free(xml_out);
                }
            }
        }

        TH_FreeTD(&t_req);
        TH_FreeTD(&t_resp);
    }

    /* reset return statuses ready for next test */
    mock_cat_get_cbs_ret_status_ok(&cat_cbs_status);
    mock_cat_set_cbs_ret_status(&cat_cbs_status);

    return test_passed;
}

/* test successful deletion of booking */
static void test_delete_rec_sched_booking(void)
{
    CU_ASSERT(run_delete_rec_sched_test("delete_rec_sch_e_01",
                                        true,
                                        UPNP_ACTION_SUCCESS));
}

/* test deletion of booking where CAT says not found */
static void test_delete_rec_sched_inv_booking(void)
{
    struct cat_cbs_ret_status cat_cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cat_cbs_status);
    cat_cbs_status.get_booking_info_status = UMS_CAT_STATUS_BOOKING_NOT_FOUND;
    mock_cat_set_cbs_ret_status(&cat_cbs_status);

    /* we don't expect a BM request as the booking does not exist */
    CU_ASSERT(run_delete_rec_sched_test("delete_rec_sch_e_01",
                                        false,
                                        UPNP_ACTION_INVALID_RS));
}

/* test deletion of booking where CAT fails to get booking info */
static void test_delete_rec_sched_inv_booking_2(void)
{
    struct cat_cbs_ret_status cat_cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cat_cbs_status);
    cat_cbs_status.get_booking_info_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cat_cbs_status);

    /* we don't expect a BM request as the booking does not exist */
    CU_ASSERT(run_delete_rec_sched_test("delete_rec_sch_e_01",
                                        false,
                                        UPNP_ACTION_FAILED));
}

/* test deletion of booking that is still recording */
static void test_delete_rec_sched_active_rec(void)
{
    /* we don't expect a BM request as the booking is recording */
    CU_ASSERT(run_delete_rec_sched_test("delete_rec_sch_e_02",
                                        false,
                                        UPNP_ACTION_ACTIVE_RT));
}

/* test successful deletion of signup */
static void test_delete_rec_sched_signup(void)
{
    CU_ASSERT(run_delete_rec_sched_test("delete_rec_sch_s_01",
                                        true,
                                        UPNP_ACTION_SUCCESS));
}

/* test successful deletion of signup */
static void test_delete_rec_invalid_signup(void)
{
    CU_ASSERT(run_delete_rec_sched_test("delete_rec_sch_s_01",
                                        true,
                                        UPNP_ACTION_INVALID_RS));
}

/* test successful deletion of booking with SRS v1 */
static void test_delete_rec_sched_v1(void)
{
    CU_ASSERT(run_delete_rec_sched_test("delete_rec_sch_v1",
                                        true,
                                        UPNP_ACTION_SUCCESS));
}

/* test delete booking callback failed */
static void test_delete_rec_sched_del_booking_cb_fail(void)
{
    struct bm_cbs_ret_status cbs_status;

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.remove_booking_status = UMS_BM_STATUS_FAILED;
    mock_bm_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_delete_rec_sched_test("delete_rec_sch_e_01",
                                        true,
                                        UPNP_ACTION_FAILED));

    /* restore to all OK for next test */
    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    mock_bm_set_cbs_ret_status(&cbs_status);
}

/* test deletion of booking failure */
static void test_delete_rec_sched_booking_failed(void)
{
    CU_ASSERT(run_delete_rec_sched_test("delete_rec_sch_e_01",
                                        true,
                                        UPNP_ACTION_FAILED));
}

/* test delete signup cb failed */
static void test_delete_rec_sched_del_signup_cb_fail(void)
{
    struct bm_cbs_ret_status cbs_status;

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.unsubscribe_series_status = UMS_BM_STATUS_FAILED;
    mock_bm_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_delete_rec_sched_test("delete_rec_sch_s_01",
                                        true,
                                        UPNP_ACTION_FAILED));

    /* restore to all OK for next test */
    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    mock_bm_set_cbs_ret_status(&cbs_status);
}

/* test delete signup failed */
static void test_delete_rec_sched_del_signup_failed(void)
{
    CU_ASSERT(run_delete_rec_sched_test("delete_rec_sch_s_01",
                                        true,
                                        UPNP_ACTION_FAILED));
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_delete_rec_sched_tests[] =
{
    { "DeleteRecordSchedule - booking", test_delete_rec_sched_booking},
    { "DeleteRecordSchedule - invalid booking", test_delete_rec_sched_inv_booking},
    { "DeleteRecordSchedule - invalid booking 2", test_delete_rec_sched_inv_booking_2},
    { "DeleteRecordSchedule - active recording", test_delete_rec_sched_active_rec},
    { "DeleteRecordSchedule - signup", test_delete_rec_sched_signup},
    { "DeleteRecordSchedule - invalid signup", test_delete_rec_invalid_signup},
    { "DeleteRecordSchedule - v1 accepted", test_delete_rec_sched_v1 },

    /* The following test what happens when UMS client callbacks return failure,
     * or when UMS client responds to a request with a failure. */
    { "DeleteRecordSchedule - delete booking cb fail",
      test_delete_rec_sched_del_booking_cb_fail},
    { "DeleteRecordSchedule - delete booking failed",
      test_delete_rec_sched_booking_failed},
    { "DeleteRecordSchedule - delete signup cb fail",
      test_delete_rec_sched_del_signup_cb_fail},
    { "DeleteRecordSchedule - delete signup failed",
      test_delete_rec_sched_del_signup_failed},
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo delete_rec_sched =
{
    "DeleteRecordSchedule tests",
    init_tests,
    term_tests,
    f_delete_rec_sched_tests
};

