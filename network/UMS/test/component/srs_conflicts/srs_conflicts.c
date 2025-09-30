/*
 * Copyright (c) NDS Limited 2013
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
 * File :        srs_conflicts.c
 * Description : This file contains the SRS conflict resolution test suite.
 *
 *
 */

#include <semaphore.h>

#include "ums_srs.h"

#include "system_common.h"
#include "ums.h"

#include "CUnit.h"

#include "profile_cfg.h"
#include "timeutils.h"
#include "ums_test.h"
#include "ssm_upnp_mock.h"
#include "mock_bm.h"
#include "cds_action_support.h"
#include "compare_utils.h"

#include "ums.h"
#include "ums_cds.h"

/* UPnP error codes */
#define UPNP_ACTION_SUCCESS        0
#define UPNP_ACTION_INVALID_ARGS   402
#define UPNP_ACTION_INVALID_RT     713
#define UPNP_ACTION_FAILED         501
#define UPNP_ACTION_ARG_VALUE_INVALID 600
#define UPNP_ACTION_OUT_OF_MEMORY  603



/* Initialise test suite */
static int init_tests(void)
{
    int rc = 1;

    DBG_START_SUITE();

    mock_ssm_upnp_init();

    mock_ssm_upnp_start_stop(true);

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (UMS_Init(NULL) == UMS_STATUS_OK)
        {
            if (UMS_SRS_Init() == UMS_SRS_STATUS_OK)
            {
                if (mock_bm_init(false,
                                 false,
                                 false,
                                 false,
                                 false) == 0)
                {
                    struct bm_cbs_ret_status bm_cbs_status;

                    mock_bm_get_cbs_ret_status_ok(&bm_cbs_status);
                    mock_bm_set_cbs_ret_status(&bm_cbs_status);

                    UMS_SRS_ConfigureCDS(UMS_CDS_INVALID_CONTAINER_ID,
                                         UMS_CDS_INVALID_CONTAINER_ID,
                                         UMS_CDS_INVALID_CONTAINER_ID,
                                         UMS_CDS_INVALID_CONTAINER_ID);

                    if (UMS_SRS_StartService() == UMS_SRS_STATUS_OK)
                    {
                        rc = 0;
                    }
                    else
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
                (void)UMS_Term();
            }
        }
    }

    return rc;
}

/* Terminates test suite */
static int term_tests(void)
{
    int rc = 0;

    if (UMS_SRS_StopService() != UMS_SRS_STATUS_OK)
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

    if (UMS_Term() != UMS_STATUS_OK)
    {
        rc = 1;
    }

    mock_ssm_upnp_start_stop(false);
    mock_ssm_upnp_term();

    return rc;
}

/* Generic routine for running a conflict test */
static bool run_conflicts_test(const char *test_name,
                               const char *action_name,
                               bool bm_req_expected,
                               uint32_t bm_upnp_err,
                               uint32_t exp_upnp_err)
{
    bool test_passed = false;
    int err = 0;
    struct testdata t_req;
    struct testdata t_resp;
    DBG_START_TEST();

    t_req.doc = NULL;
    t_resp.doc = NULL;

    if (bm_req_expected)
    {
        err = mock_bm_set_exp_result("srs_conflicts",
                                     test_name,
                                     bm_upnp_err);
    }

    if (err == 0)
    {
        err = TH_GetReqTD("srs_conflicts",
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
            err = TH_GetRespTD("srs_conflicts",
                               test_name,
                               action_name,
                               &t_resp,
                               NULL,
                               0u);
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
                        if (compareNodes_debug("srs_conflicts", test_name,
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


/* Test successful GetRecordTaskConflicts */
static void test_get_rt_conflicts(void)
{
    uint32_t bookings_list[3] = {0x1122u, 0x4567u, 0x2468u};

    mock_bm_set_get_cnf_result(3u, bookings_list);

    CU_ASSERT(run_conflicts_test("get_rt_cnf_01",
                                 "GetRecordTaskConflicts",
                                 true,
                                 UPNP_ACTION_SUCCESS,
                                 UPNP_ACTION_SUCCESS));
}

/* Test successful X_NDS_GetRecordTaskConflicts */
static void test_xnds_get_rt_conflicts(void)
{
    uint32_t bookings_list[2] = {0x3333u, 0x4444u};

    mock_bm_set_get_cnf_result(2u, bookings_list);

    CU_ASSERT(run_conflicts_test("get_rt_cnf_02",
                                 "X_NDS_GetRecordTaskConflicts",
                                 true,
                                 UPNP_ACTION_SUCCESS,
                                 UPNP_ACTION_SUCCESS));
}

/* Test successful X_NDS_GetRecordTaskConflicts where conflict has already been
 * resolved */
static void test_xnds_get_rt_conflicts_resolved(void)
{
    mock_bm_set_get_cnf_result(0u, NULL);

    CU_ASSERT(run_conflicts_test("get_rt_cnf_03",
                                 "X_NDS_GetRecordTaskConflicts",
                                 true,
                                 UPNP_ACTION_SUCCESS,
                                 UPNP_ACTION_SUCCESS));
}

/* Test missing QueryType argument */
static void test_xnds_get_rt_missing_query_type(void)
{
    CU_ASSERT(run_conflicts_test("get_rt_cnf_04",
                                 "X_NDS_GetRecordTaskConflicts",
                                 false,
                                 UPNP_ACTION_INVALID_ARGS,
                                 UPNP_ACTION_INVALID_ARGS));
}

/* Test invalid QueryType argument */
static void test_xnds_get_rt_invalid_query_type(void)
{
    CU_ASSERT(run_conflicts_test("get_rt_cnf_05",
                                 "X_NDS_GetRecordTaskConflicts",
                                 false,
                                 UPNP_ACTION_INVALID_ARGS,
                                 UPNP_ACTION_INVALID_ARGS));
}

/* Test invalid RT ID argument */
static void test_xnds_get_rt_invalid_rt_id(void)
{
    CU_ASSERT(run_conflicts_test("get_rt_cnf_06",
                                 "X_NDS_GetRecordTaskConflicts",
                                 false,
                                 UPNP_ACTION_ARG_VALUE_INVALID,
                                 UPNP_ACTION_ARG_VALUE_INVALID));
}

/* Test missing RT ID argument */
static void test_xnds_get_rt_missing_rt_id(void)
{
    CU_ASSERT(run_conflicts_test("get_rt_cnf_07",
                                 "X_NDS_GetRecordTaskConflicts",
                                 false,
                                 UPNP_ACTION_INVALID_ARGS,
                                 UPNP_ACTION_INVALID_ARGS));
}

/* Test UMS_BM_GetConflicts callback failure */
static void test_xnds_get_rt_bm_cb_fail(void)
{
    struct bm_cbs_ret_status cbs_status;

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_conflicts_status = UMS_BM_STATUS_FAILED;
    mock_bm_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_conflicts_test("get_rt_cnf_02",
                                 "X_NDS_GetRecordTaskConflicts",
                                 true,
                                 UPNP_ACTION_FAILED,
                                 UPNP_ACTION_FAILED));

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    mock_bm_set_cbs_ret_status(&cbs_status);
}

/* Test UMS_BM_GetConflictsResponse() called with UPnP failure error code */
static void test_xnds_get_rt_resp_fail(void)
{
    CU_ASSERT(run_conflicts_test("get_rt_cnf_02",
                                 "X_NDS_GetRecordTaskConflicts",
                                 true,
                                 UPNP_ACTION_OUT_OF_MEMORY,
                                 UPNP_ACTION_OUT_OF_MEMORY));
}

/* Test UMS_BM_GetConflictsResponse() called with invalid arguments */
static void test_xnds_get_rt_bm_resp_fail(void)
{
    /* two bookings but no bookings list supplied */
    mock_bm_set_get_cnf_result(2u, NULL);

    CU_ASSERT(run_conflicts_test("get_rt_cnf_02",
                                 "X_NDS_GetRecordTaskConflicts",
                                 true,
                                 UPNP_ACTION_SUCCESS,
                                 UPNP_ACTION_FAILED));
}

/* Test X_NDS_GetBookingConflictSessionHandle for booking */
static void test_xnds_get_sess_hdl_booking(void)
{
    mock_bm_set_get_sess_hdl_result(2468);

    CU_ASSERT(run_conflicts_test("get_sess_hdl_01",
                                 "X_NDS_GetBookingConflictSessionHandle",
                                 true,
                                 UPNP_ACTION_SUCCESS,
                                 UPNP_ACTION_SUCCESS));
}

/* Test X_NDS_GetBookingConflictSessionHandle for signup */
static void test_xnds_get_sess_hdl_signup(void)
{
    mock_bm_set_get_sess_hdl_result(1357);

    CU_ASSERT(run_conflicts_test("get_sess_hdl_02",
                                 "X_NDS_GetBookingConflictSessionHandle",
                                 true,
                                 UPNP_ACTION_SUCCESS,
                                 UPNP_ACTION_SUCCESS));
}

/* Test X_NDS_GetBookingConflictSessionHandle invalid signup id */
static void test_xnds_get_sess_hdl_invalid_signup(void)
{
    CU_ASSERT(run_conflicts_test("get_sess_hdl_03",
                                 "X_NDS_GetBookingConflictSessionHandle",
                                 false,
                                 UPNP_ACTION_ARG_VALUE_INVALID,
                                 UPNP_ACTION_ARG_VALUE_INVALID));
}

/* Test X_NDS_GetBookingConflictSessionHandle invalid booking id */
static void test_xnds_get_sess_hdl_invalid_booking(void)
{
    CU_ASSERT(run_conflicts_test("get_sess_hdl_04",
                                 "X_NDS_GetBookingConflictSessionHandle",
                                 false,
                                 UPNP_ACTION_ARG_VALUE_INVALID,
                                 UPNP_ACTION_ARG_VALUE_INVALID));
}

/* Test X_NDS_GetBookingConflictSessionHandle RSE/RT mismatch */
static void test_xnds_get_sess_hdl_rse_rt_mismatch(void)
{
    CU_ASSERT(run_conflicts_test("get_sess_hdl_05",
                                 "X_NDS_GetBookingConflictSessionHandle",
                                 false,
                                 UPNP_ACTION_ARG_VALUE_INVALID,
                                 UPNP_ACTION_ARG_VALUE_INVALID));
}

/* Test UMS_BM_GetConflictSessionHandle callback failure */
static void test_xnds_get_sess_hdl_bm_cb_fail(void)
{
    struct bm_cbs_ret_status cbs_status;

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_conflict_sess_hdl = UMS_BM_STATUS_FAILED;
    mock_bm_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_conflicts_test("get_sess_hdl_01",
                                 "X_NDS_GetBookingConflictSessionHandle",
                                 true,
                                 UPNP_ACTION_FAILED,
                                 UPNP_ACTION_FAILED));

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    mock_bm_set_cbs_ret_status(&cbs_status);
}

/* Test UMS_BM_GetSessionHdlResponse() called with UPnP failure error code */
static void test_xnds_get_sess_resp_fail(void)
{
    CU_ASSERT(run_conflicts_test("get_sess_hdl_01",
                                 "X_NDS_GetBookingConflictSessionHandle",
                                 true,
                                 UPNP_ACTION_OUT_OF_MEMORY,
                                 UPNP_ACTION_OUT_OF_MEMORY));
}

/* Test conflict resolved */
static void test_xnds_test_cnf_res(void)
{
    mock_bm_set_cnf_resol_result(UMS_BM_STATUS_OK);

    CU_ASSERT(run_conflicts_test("test_cnf_res_01",
                                 "X_NDS_TestConflictResolution",
                                 true,
                                 UPNP_ACTION_SUCCESS,
                                 UPNP_ACTION_SUCCESS));
}

/* Test conflict already resolved */
static void test_xnds_test_cnf_res_done(void)
{
    mock_bm_set_cnf_resol_result(UMS_BM_STATUS_CONFLICT_DNE);

    CU_ASSERT(run_conflicts_test("test_cnf_res_02",
                                 "X_NDS_TestConflictResolution",
                                 true,
                                 UPNP_ACTION_SUCCESS,
                                 UPNP_ACTION_SUCCESS));
}

/* Test conflict not resolved */
static void test_xnds_test_cnf_res_not_res(void)
{
    mock_bm_set_cnf_resol_result(UMS_BM_STATUS_CONFLICT_UNRES);

    CU_ASSERT(run_conflicts_test("test_cnf_res_03",
                                 "X_NDS_TestConflictResolution",
                                 true,
                                 UPNP_ACTION_SUCCESS,
                                 UPNP_ACTION_SUCCESS));
}

/* Test empty RTActionList */
static void test_xnds_test_cnf_res_empty_list(void)
{
    CU_ASSERT(run_conflicts_test("test_cnf_res_04",
                                 "X_NDS_TestConflictResolution",
                                 false,
                                 UPNP_ACTION_ARG_VALUE_INVALID,
                                 UPNP_ACTION_ARG_VALUE_INVALID));
}

/* Test when RTActionList has comma at the end */
static void test_xnds_test_cnf_res_invalid_list_1(void)
{
    CU_ASSERT(run_conflicts_test("test_cnf_res_05",
                                 "X_NDS_TestConflictResolution",
                                 false,
                                 UPNP_ACTION_ARG_VALUE_INVALID,
                                 UPNP_ACTION_ARG_VALUE_INVALID));
}

/* Test when RTActionList contains invalid RT id*/
static void test_xnds_test_cnf_res_invalid_list_2(void)
{
    CU_ASSERT(run_conflicts_test("test_cnf_res_06",
                                 "X_NDS_TestConflictResolution",
                                 false,
                                 UPNP_ACTION_ARG_VALUE_INVALID,
                                 UPNP_ACTION_ARG_VALUE_INVALID));
}

/* Test UMS_BM_TestConflictRes callback failure */
static void test_xnds_test_cnf_res_bm_cb_fail(void)
{
    struct bm_cbs_ret_status cbs_status;

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.test_conflict_res_status = UMS_BM_STATUS_FAILED;
    mock_bm_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_conflicts_test("test_cnf_res_01",
                                 "X_NDS_TestConflictResolution",
                                 true,
                                 UPNP_ACTION_FAILED,
                                 UPNP_ACTION_FAILED));

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    mock_bm_set_cbs_ret_status(&cbs_status);
}

/* Test UMS_BM_TestConflictRes() called with UPnP failure error code */
static void test_xnds_test_cnf_res_resp_fail(void)
{
    mock_bm_set_cnf_resol_result(UMS_BM_STATUS_FAILED);

    CU_ASSERT(run_conflicts_test("test_cnf_res_01",
                                 "X_NDS_TestConflictResolution",
                                 true,
                                 UPNP_ACTION_OUT_OF_MEMORY,
                                 UPNP_ACTION_OUT_OF_MEMORY));
}

/* Test UMS_BM_TestConflictRes() called with invalid conflict session handle */
static void test_xnds_test_cnf_res_inv_sess(void)
{
    mock_bm_set_cnf_resol_result(UMS_BM_STATUS_NO_SUCH_SESSION);

    CU_ASSERT(run_conflicts_test("test_cnf_res_07",
                                 "X_NDS_TestConflictResolution",
                                 true,
                                 UPNP_ACTION_SUCCESS,
                                 UPNP_ACTION_SUCCESS));
}

/* Test commit conflict resolved */
static void test_xnds_commit_cnf_res(void)
{
    mock_bm_set_cnf_resol_result(UMS_BM_STATUS_OK);

    CU_ASSERT(run_conflicts_test("commit_cnf_res_01",
                                 "X_NDS_CommitConflictResolution",
                                 true,
                                 UPNP_ACTION_SUCCESS,
                                 UPNP_ACTION_SUCCESS));
}

/* Test commit with empty RTActionList */
static void test_xnds_commit_cnf_res_empty_list(void)
{
    CU_ASSERT(run_conflicts_test("commit_cnf_res_02",
                                 "X_NDS_CommitConflictResolution",
                                 false,
                                 UPNP_ACTION_ARG_VALUE_INVALID,
                                 UPNP_ACTION_ARG_VALUE_INVALID));
}

/* Test commit with invalid AutoResolve */
static void test_xnds_commit_cnf_res_inv_autoresolve(void)
{
    CU_ASSERT(run_conflicts_test("commit_cnf_res_03",
                                 "X_NDS_CommitConflictResolution",
                                 false,
                                 UPNP_ACTION_ARG_VALUE_INVALID,
                                 UPNP_ACTION_ARG_VALUE_INVALID));
}

/* Test commit with invalid MustResolve */
static void test_xnds_commit_cnf_res_inv_mustresolve(void)
{
    CU_ASSERT(run_conflicts_test("commit_cnf_res_04",
                                 "X_NDS_CommitConflictResolution",
                                 false,
                                 UPNP_ACTION_ARG_VALUE_INVALID,
                                 UPNP_ACTION_ARG_VALUE_INVALID));
}

/* Test UMS_BM_CommitConflictRes callback failure */
static void test_xnds_commit_cnf_res_bm_cb_fail(void)
{
    struct bm_cbs_ret_status cbs_status;

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.commit_conflict_res_status = UMS_BM_STATUS_FAILED;
    mock_bm_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_conflicts_test("commit_cnf_res_01",
                                 "X_NDS_CommitConflictResolution",
                                 true,
                                 UPNP_ACTION_FAILED,
                                 UPNP_ACTION_FAILED));

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    mock_bm_set_cbs_ret_status(&cbs_status);
}

/* Test UMS_BM_CommitConflictRes() called with UPnP failure error code */
static void test_xnds_commit_cnf_res_resp_fail(void)
{
    mock_bm_set_cnf_resol_result(UMS_BM_STATUS_FAILED);

    CU_ASSERT(run_conflicts_test("commit_cnf_res_01",
                                 "X_NDS_CommitConflictResolution",
                                 true,
                                 UPNP_ACTION_OUT_OF_MEMORY,
                                 UPNP_ACTION_OUT_OF_MEMORY));
}

/* Test ignore conflict */
static void test_xnds_ignore_cnf(void)
{
    CU_ASSERT(run_conflicts_test("ignore_cnfl_01",
                                 "X_NDS_IgnoreConflict",
                                 true,
                                 UPNP_ACTION_SUCCESS,
                                 UPNP_ACTION_SUCCESS));
}

/* Test ignore conflict invalid session */
static void test_xnds_ignore_cnf_inv_session(void)
{
    CU_ASSERT(run_conflicts_test("ignore_cnfl_02",
                                 "X_NDS_IgnoreConflict",
                                 false,
                                 UPNP_ACTION_INVALID_ARGS,
                                 UPNP_ACTION_INVALID_ARGS));
}

/* Test UMS_BM_IgnoreConflict callback failure */
static void test_xnds_ignore_cnf_bm_cb_fail(void)
{
    struct bm_cbs_ret_status cbs_status;

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.ignore_conflict_status = UMS_BM_STATUS_FAILED;
    mock_bm_set_cbs_ret_status(&cbs_status);


    CU_ASSERT(run_conflicts_test("ignore_cnfl_01",
                                 "X_NDS_IgnoreConflict",
                                 true,
                                 UPNP_ACTION_FAILED,
                                 UPNP_ACTION_FAILED));

    mock_bm_get_cbs_ret_status_ok(&cbs_status);
    mock_bm_set_cbs_ret_status(&cbs_status);
}

/* Test UMS_BM_IgnoreConflictResponse() called with UPnP error code */
static void test_xnds_ignore_cnf_resp_fail(void)
{
    CU_ASSERT(run_conflicts_test("ignore_cnfl_01",
                                 "X_NDS_IgnoreConflict",
                                 true,
                                 UPNP_ACTION_FAILED,
                                 UPNP_ACTION_FAILED));
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_srs_conflicts_tests[] =
{
    { "Test SRS GetRecordTaskConflicts", test_get_rt_conflicts},
    { "Test SRS X_NDS_GetRecordTaskConflicts", test_xnds_get_rt_conflicts},
    { "Test SRS X_NDS_GetRecordTaskConflicts conflicts resolved", test_xnds_get_rt_conflicts_resolved},
    { "Test SRS X_NDS_GetRecordTaskConflicts missing query type", test_xnds_get_rt_missing_query_type},
    { "Test SRS X_NDS_GetRecordTaskConflicts invalid query type", test_xnds_get_rt_invalid_query_type},
    { "Test SRS X_NDS_GetRecordTaskConflicts invalid RT id", test_xnds_get_rt_invalid_rt_id},
    { "Test SRS X_NDS_GetRecordTaskConflicts missing RT id", test_xnds_get_rt_missing_rt_id},
    { "Test SRS X_NDS_GetRecordTaskConflicts BM cb failure", test_xnds_get_rt_bm_cb_fail},
    { "Test SRS X_NDS_GetRecordTaskConflicts response failure", test_xnds_get_rt_resp_fail},
    { "Test SRS X_NDS_GetRecordTaskConflicts BM response invalid args", test_xnds_get_rt_bm_resp_fail},

    { "Test SRS X_NDS_GetBookingConflictSessionHandle - booking", test_xnds_get_sess_hdl_booking},
    { "Test SRS X_NDS_GetBookingConflictSessionHandle - signup", test_xnds_get_sess_hdl_signup},
    { "Test SRS X_NDS_GetBookingConflictSessionHandle invalid RS id", test_xnds_get_sess_hdl_invalid_signup},
    { "Test SRS X_NDS_GetBookingConflictSessionHandle invalid RT id", test_xnds_get_sess_hdl_invalid_booking},
    { "Test SRS X_NDS_GetBookingConflictSessionHandle RSE/RT mismatch", test_xnds_get_sess_hdl_rse_rt_mismatch},
    { "Test SRS X_NDS_GetBookingConflictSessionHandle BM cb failure", test_xnds_get_sess_hdl_bm_cb_fail},
    { "Test SRS X_NDS_GetBookingConflictSessionHandle BM response failure", test_xnds_get_sess_resp_fail},

    { "Test SRS X_NDS_TestConflictResolution resolved", test_xnds_test_cnf_res},
    { "Test SRS X_NDS_TestConflictResolution already resolved", test_xnds_test_cnf_res_done},
    { "Test SRS X_NDS_TestConflictResolution not resolved", test_xnds_test_cnf_res_not_res},
    { "Test SRS X_NDS_TestConflictResolution invalid session", test_xnds_test_cnf_res_inv_sess},
    { "Test SRS X_NDS_TestConflictResolution empty RTActionList", test_xnds_test_cnf_res_empty_list},
    { "Test SRS X_NDS_TestConflictResolution invalid RTActionList 1", test_xnds_test_cnf_res_invalid_list_1},
    { "Test SRS X_NDS_TestConflictResolution invalid RTActionList 2", test_xnds_test_cnf_res_invalid_list_2},
    { "Test SRS X_NDS_TestConflictResolution BM cb failure", test_xnds_test_cnf_res_bm_cb_fail},
    { "Test SRS X_NDS_TestConflictResolution response failure", test_xnds_test_cnf_res_resp_fail},


    { "Test SRS X_NDS_CommitConflictResolution resolved", test_xnds_commit_cnf_res},
    { "Test SRS X_NDS_CommitConflictResolution empty RTActionList", test_xnds_commit_cnf_res_empty_list},
    { "Test SRS X_NDS_CommitConflictResolution invalid AutoResolve", test_xnds_commit_cnf_res_inv_autoresolve},
    { "Test SRS X_NDS_CommitConflictResolution invalid MustResolve", test_xnds_commit_cnf_res_inv_mustresolve},
    { "Test SRS X_NDS_CommitConflictResolution BM cb failure", test_xnds_commit_cnf_res_bm_cb_fail},
    { "Test SRS X_NDS_CommitConflictResolution response failure", test_xnds_commit_cnf_res_resp_fail},

    { "Test SRS X_NDS_IgnoreConflict", test_xnds_ignore_cnf},
    { "Test SRS X_NDS_IgnoreConflict invalid session handle", test_xnds_ignore_cnf_inv_session},
    { "Test SRS X_NDS_IgnoreConflict BM cb failure", test_xnds_ignore_cnf_bm_cb_fail},
    { "Test SRS X_NDS_IgnoreConflict response failure", test_xnds_ignore_cnf_resp_fail},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo srs_conflicts =
{
    "SRS conflicts tests",
    init_tests,
    term_tests,
    f_srs_conflicts_tests
};

