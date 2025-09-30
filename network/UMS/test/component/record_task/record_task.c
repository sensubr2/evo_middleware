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
 * File :        record_task.c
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
#define RES(x)      RESOURCE_ROOT "record_task/" x

/* define location of catalogue database */
#define CAT_DB      RESOURCE_ROOT "record_task/record_task_cat.xml"

/* UPnP error codes */
#define UPNP_ACTION_SUCCESS      0
#define UPNP_ACTION_INVALID      401
#define UPNP_ACTION_FAILED       501
#define UPNP_ACTION_INVALID_RS   704
#define UPNP_ACTION_ACTIVE_RT    705
#define UPNP_ACTION_INVALID_RT   713
#define UPNP_ACTION_RT_DONE      741


/* Initialises CDS, SRS and BM mocks ready for tests. */
static int init_tests(void)
{
    int rc = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (TH_PrepareUmsCDSConfig(RES("record_task_cds_config.xml"), NULL) == 0)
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

/* Runs a record task test.
 * action_name is the action to be performed.
 * bm_req_expected is true if we expect to receive a BM request.
 * exp_upnp_err is the expected UPnP error response code. */
static bool run_record_task_test(const char *test_name,
                                 const char *action_name,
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
        err = mock_bm_set_exp_result("record_task",
                                     test_name,
                                     exp_upnp_err);
    }

    if (err == 0)
    {
        err = TH_GetReqTD("record_task",
                           test_name,
                           action_name,
                           &t_req);
    }

    if ((err == 0) && (exp_upnp_err == UPNP_ACTION_SUCCESS))
    {
        err = TH_GetRespTD("record_task",
                            test_name,
                            action_name,
                            &t_resp,
                            NULL,
                            0u);
    }

    if (err == 0)
    {
        SYSTEM_STATUS status;
        IXML_Document *xml_out = NULL;
        int32_t upnp_err;

        status = mock_UMS_AsyncAction(action_name, t_req.node,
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
                        if (compareNodes_debug("record_task", test_name,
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

/* test disabling a record task */
static void test_disable_record_task(void)
{
    CU_ASSERT(run_record_task_test("disable_rec_task_01",
                                   "DisableRecordTask",
                                   true,
                                   UPNP_ACTION_SUCCESS));
}

/* test disabling a non existent record task */
static void test_disable_record_task_invalid_booking(void)
{
    CU_ASSERT(run_record_task_test("disable_rec_task_02",
                                   "DisableRecordTask",
                                   false,
                                   UPNP_ACTION_INVALID_RT));
}

/* test disabling a recording that has completed */
static void test_disable_record_task_compl(void)
{
    CU_ASSERT(run_record_task_test("disable_rec_task_03",
                                   "DisableRecordTask",
                                   true,
                                   UPNP_ACTION_RT_DONE));
}

/* test disabling a recording that hasn't started yet */
static void test_disable_record_task_before(void)
{
    CU_ASSERT(run_record_task_test("disable_rec_task_04",
                                   "DisableRecordTask",
                                   true,
                                   UPNP_ACTION_SUCCESS));
}

/* test disabling a recording with SRS v1 accepted */
static void test_disable_record_task_v1(void)
{
    CU_ASSERT(run_record_task_test("disable_rec_task_v1",
                                   "DisableRecordTask",
                                   true,
                                   UPNP_ACTION_SUCCESS));
}

/* test disabling a recording with SRS v3 is rejected */
static void test_disable_record_task_v3(void)
{
    CU_ASSERT(run_record_task_test("disable_rec_task_v3",
                                   "DisableRecordTask",
                                   false,
                                   UPNP_ACTION_INVALID));
}

/* test enabling a recording */
static void test_enable_record_task(void)
{
    CU_ASSERT(run_record_task_test("enable_rec_task_01",
                                   "EnableRecordTask",
                                   true,
                                   UPNP_ACTION_SUCCESS));
}

/* test enabling a non existent record task */
static void test_enable_record_task_invalid_booking(void)
{
    CU_ASSERT(run_record_task_test("enable_rec_task_02",
                                   "EnableRecordTask",
                                   false,
                                   UPNP_ACTION_INVALID_RT));
}

/* test enabling a recording that has completed */
static void test_enable_record_task_compl(void)
{
    CU_ASSERT(run_record_task_test("enable_rec_task_03",
                                   "EnableRecordTask",
                                   false,
                                   UPNP_ACTION_RT_DONE));
}

/* test enabling a recording before it has started */
static void test_enable_record_task_before(void)
{
    CU_ASSERT(run_record_task_test("enable_rec_task_04",
                                   "EnableRecordTask",
                                   true,
                                   UPNP_ACTION_SUCCESS));
}

/* test enabling a recording with SRS v1 accepted */
static void test_enable_record_task_v1(void)
{
    CU_ASSERT(run_record_task_test("enable_rec_task_v1",
                                   "EnableRecordTask",
                                   true,
                                   UPNP_ACTION_SUCCESS));
}

/* test enabling a recording with SRS v3 is rejected */
static void test_enable_record_task_v3(void)
{
    CU_ASSERT(run_record_task_test("enable_rec_task_v3",
                                   "EnableRecordTask",
                                   false,
                                   UPNP_ACTION_INVALID));
}

/* test valid X_NDS_UnlinkRecordTask */
static void test_unlink_record_task(void)
{
    CU_ASSERT(run_record_task_test("unlink_rec_task_01",
                                   "X_NDS_UnlinkRecordTask",
                                   true,
                                   UPNP_ACTION_SUCCESS));
}

/* test X_NDS_UnlinkRecordTask with a non existent booking */
static void test_unlink_record_task_invalid_booking(void)
{
    CU_ASSERT(run_record_task_test("unlink_rec_task_02",
                                   "X_NDS_UnlinkRecordTask",
                                   true,
                                   UPNP_ACTION_INVALID_RT));
}

/* test X_NDS_UnlinkRecordTask with SRS v1 is rejected */
static void test_unlink_record_task_v1(void)
{
    CU_ASSERT(run_record_task_test("unlink_rec_task_v1",
                                   "X_NDS_UnlinkRecordTask",
                                   false,
                                   UPNP_ACTION_INVALID));
}

/* test X_NDS_UnlinkRecordTask with SRS v3 is rejected */
static void test_unlink_record_task_v3(void)
{
    CU_ASSERT(run_record_task_test("unlink_rec_task_v3",
                                   "X_NDS_UnlinkRecordTask",
                                   false,
                                   UPNP_ACTION_INVALID));
}

/* test disabling a record task where stop and save cb fails */
static void test_disable_record_task_cb_fail(void)
{
    struct bm_cbs_ret_status cbs_status;

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.stop_and_save_status = UMS_BM_STATUS_FAILED;
    mock_bm_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_record_task_test("disable_rec_task_01",
                                   "DisableRecordTask",
                                   false,
                                   UPNP_ACTION_FAILED));

    /* restore to all OK for next test */
    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    mock_bm_set_cbs_ret_status(&cbs_status);
}

/* test disabling a record task where stop and save action fails */
static void test_disable_record_task_action_fail(void)
{
    CU_ASSERT(run_record_task_test("disable_rec_task_01",
                                   "DisableRecordTask",
                                   true,
                                   UPNP_ACTION_FAILED));
}

/* test enabling a record task where resume cb fails */
static void test_enable_record_task_cb_fail(void)
{
    struct bm_cbs_ret_status cbs_status;

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.resume_recording_status = UMS_BM_STATUS_FAILED;
    mock_bm_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_record_task_test("enable_rec_task_01",
                                   "EnableRecordTask",
                                   false,
                                   UPNP_ACTION_FAILED));

    /* restore to all OK for next test */
    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    mock_bm_set_cbs_ret_status(&cbs_status);
}

/* test X_NDS_UnlinkRecordTask where unlink cb fails */
static void test_unlink_record_task_fail(void)
{
    struct bm_cbs_ret_status cbs_status;

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.unlink_booking_status = UMS_BM_STATUS_FAILED;
    mock_bm_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_record_task_test("unlink_rec_task_01",
                                   "X_NDS_UnlinkRecordTask",
                                   false,
                                   UPNP_ACTION_FAILED));

    /* restore to all OK for next test */
    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    mock_bm_set_cbs_ret_status(&cbs_status);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_record_task_tests[] =
{
    { "DisableRecordTask", test_disable_record_task},
    { "DisableRecordTask - invalid booking", test_disable_record_task_invalid_booking},
    { "DisableRecordTask - completed", test_disable_record_task_compl},
    { "DisableRecordTask - before start", test_disable_record_task_before},
    { "DisableRecordTask v1 accepted", test_disable_record_task_v1},
    { "DisableRecordTask v3 rejected", test_disable_record_task_v3},
    { "EnableRecordTask", test_enable_record_task},
    { "EnableRecordTask - invalid booking", test_enable_record_task_invalid_booking},
    { "EnableRecordTask - completed", test_enable_record_task_compl},
    { "EnableRecordTask - before start", test_enable_record_task_before},
    { "EnableRecordTask v1 accepted", test_enable_record_task_v1},
    { "EnableRecordTask v3 rejected", test_enable_record_task_v3},
    { "X_NDS_UnlinkRecordTask", test_unlink_record_task},
    { "X_NDS_UnlinkRecordTask - invalid booking", test_unlink_record_task_invalid_booking},
    { "X_NDS_UnlinkRecordTask v1 rejected", test_unlink_record_task_v1},
    { "X_NDS_UnlinkRecordTask v3 rejected", test_unlink_record_task_v3},

    /* The following test what happens when UMS client callbacks return failure,
     * or when UMS client responds to a request with a failure. */
    { "DisableRecordTask - cb fail", test_disable_record_task_cb_fail},
    { "DisableRecordTask - action fail", test_disable_record_task_action_fail},
    { "EnableRecordTask - cb fail", test_enable_record_task_cb_fail},
    { "X_NDS_UnlinkRecordTask - cb fail", test_unlink_record_task_fail},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo record_task =
{
    "RecordTask tests",
    init_tests,
    term_tests,
    f_record_task_tests
};

