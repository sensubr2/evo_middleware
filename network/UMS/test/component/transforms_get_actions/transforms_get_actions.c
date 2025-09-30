/*

 * Copyright (c) Cisco Limited 2013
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
 * File :        transform_get_actions.c
 * Description : This file contains the test suite for all the Transforms Get Actions.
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
#include "cds_action_support.h"
#include "ums_transforms_mock.h"

#include "ums_cds.h"
#include "ums_tfm.h"

/* define location of test directory/files */
#define RES(x)      RESOURCE_ROOT "transforms_get_actions/" x

#define UPNP_ACTION_SUCCESS                 0
#define UPNP_ACTION_FAILED                  501
#define UPNP_ACTION_INVALID_ARG_VALUE       600
#define UPNP_ACTION_INVALID_ARGS            402

static int init_tests(void)
{
    int rc = 1;
    struct UMS_TFM_Callbacks cbs;
    struct tfm_cbs_ret_status cb_status;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (TH_PrepareUmsCDSConfig(RES("transforms_get_actions_config.xml"), NULL) == 0)
        {
            if(TH_PrepareUmsCDSDb(RES("transforms_get_actions_db.xml")) == 0)
            {
                if(UMS_TFM_Init() == UMS_TFM_STATUS_OK)
                {
                    mock_tfm_gettransform_callbacks(&cbs);
                    if (UMS_TFM_RegisterCallbacks(&cbs) == UMS_TFM_STATUS_OK)
                    {
                        if (init_tfm_mock() == 0)
                        {
                            mock_tfm_get_cbs_ret_status_ok(&cb_status);
                            mock_tfm_set_cbs_ret_status(&cb_status);
                            if (UMS_CDS_StartService() == UMS_CDS_STATUS_OK)
                            {
                                rc = 0;
                            }
                        }
                        if (rc == 1)
                        {
                            (void)term_tfm_mock();
                        }
                    }
                    if(rc == 1)
                    {
                        (void)UMS_TFM_Term();
                    }
                }
                if(rc == 1)
                {
                    TH_CleanupUmsCDSDb();
                }
            }
            if(rc == 1)
            {
                TH_CleanupUmsCDSConfig();
            }
        }
    }

    return rc;
}

static int term_tests(void)
{
    int rc = 0;

    if (UMS_CDS_StopService() != UMS_CDS_STATUS_OK)
    {
        rc = 1;
    }

    if (term_tfm_mock() == 1)
    {
        rc = 1;
    }

    if (UMS_TFM_Term() != UMS_TFM_STATUS_OK)
    {
        rc = 1;
    }

    TH_CleanupUmsCDSDb();

    TH_CleanupUmsCDSConfig();

    return rc;
}

static bool run_transforms_get_actions_test(const char *test_name,
                                            uint32_t exp_upnp_err,
                                            const char *action_name,
                                            bool set_exp_args)
{
    bool test_passed = false;
    int err = 0;
    struct testdata t_req;
    struct testdata t_resp;

    DBG_START_TEST();

    t_req.doc = NULL;
    t_resp.doc = NULL;


    err = mock_tfm_set_exp_req("transforms_get_actions",
                               test_name,
                               set_exp_args);

    if (err == 0)
    {
        err = TH_GetReqTD("transforms_get_actions",
                          test_name,
                          action_name,
                          &t_req);
    }
    else
    {
        DBG(("TFM_set_exp_result failed\n"));
    }

    if (err == 0)
    {
        if (exp_upnp_err == UPNP_ACTION_SUCCESS)
        {
            err = TH_GetRespTD("transforms_get_actions",
                               test_name,
                               action_name,
                               &t_resp,
                               NULL,
                               0);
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
                        if (compareNodes_debug("transforms_get_actions", test_name,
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


/* Test GetCurrentTransformStatusList action success */
static void test_get_curr_tfm_status_list_success(void)
{

    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_01.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_cur_tfm_status_list_01",
                                              UPNP_ACTION_SUCCESS,
                                              "GetCurrentTransformStatusList",
                                              false));


    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);

}

/* Test GetCurrentTransformStatusList action zero results */
static void test_get_curr_tfm_status_list_zero_results(void)
{

    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_02.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_cur_tfm_status_list_02",
                                              UPNP_ACTION_SUCCESS,
                                              "GetCurrentTransformStatusList",
                                              false));


    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);

}


/* Test GetCurrentTransformStatusList action failure where client callback returns failure */
static void test_get_curr_tfm_status_list_client_cb_failed(void)
{
    struct tfm_cbs_ret_status cb_status;

    mock_tfm_get_cbs_ret_status_ok(&cb_status);
    cb_status.get_curr_transformstatus_list_status = UMS_TFM_STATUS_FAILED;
    mock_tfm_set_cbs_ret_status(&cb_status);

    CU_ASSERT(run_transforms_get_actions_test("get_cur_tfm_status_list_03",
                                              UPNP_ACTION_FAILED,
                                              "GetCurrentTransformStatusList",
                                              false));
}

/* Test GetCurrentTransformStatusList action failure */
static void test_get_curr_tfm_status_list_error(void)
{
    mock_tfm_set_exp_cb_err_code(UPNP_ACTION_FAILED);

    CU_ASSERT(run_transforms_get_actions_test("get_cur_tfm_status_list_04",
                                              UPNP_ACTION_FAILED,
                                              "GetCurrentTransformStatusList",
                                              false));
    mock_tfm_set_exp_cb_err_code(0);
}

/* Test GetAllAvailableTransforms action success */
static void test_get_all_available_tfms_success(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_03.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_all_available_tfms_01",
                                              UPNP_ACTION_SUCCESS,
                                              "GetAllAvailableTransforms",
                                              false));


    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test GetAllAvailableTransforms action success with zero results */
static void test_get_all_available_tfms_zero_results(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_04.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_all_available_tfms_02",
                                              UPNP_ACTION_SUCCESS,
                                              "GetAllAvailableTransforms",
                                              false));


    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test GetAllAvailableTransforms action failure where client callback returns failure */
static void test_get_all_available_tfms_client_cb_failed(void)
{

    struct tfm_cbs_ret_status cb_status;

    mock_tfm_get_cbs_ret_status_ok(&cb_status);
    cb_status.get_all_available_status = UMS_TFM_STATUS_FAILED;
    mock_tfm_set_cbs_ret_status(&cb_status);

    CU_ASSERT(run_transforms_get_actions_test("get_all_available_tfms_03",
                                              UPNP_ACTION_FAILED,
                                              "GetAllAvailableTransforms",
                                              false));


}

/* Test GetAllAvailableTransforms action failure */
static void test_get_all_available_tfms_error(void)
{
    mock_tfm_set_exp_cb_err_code(UPNP_ACTION_FAILED);

    CU_ASSERT(run_transforms_get_actions_test("get_all_available_tfms_04",
                                              UPNP_ACTION_FAILED,
                                              "GetAllAvailableTransforms",
                                              false));
    mock_tfm_set_exp_cb_err_code(0);
}

/* Test GetAllowedTransforms action success */
static void test_get_allowed_tfms_success(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_05.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_allowed_tfms_01",
                                              UPNP_ACTION_SUCCESS,
                                              "GetAllowedTransforms",
                                              true));


    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test GetAllowedTransforms action success with zero results */
static void test_get_allowed_tfms_zero_results(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_06.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_allowed_tfms_02",
                                              UPNP_ACTION_SUCCESS,
                                              "GetAllowedTransforms",
                                              false));


    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test GetAllowedTransforms action failure where client callback returns failure */
static void test_get_allowed_tfms_client_cb_failed(void)
{

    struct tfm_cbs_ret_status cb_status;

    mock_tfm_get_cbs_ret_status_ok(&cb_status);
    cb_status.get_all_available_status = UMS_TFM_STATUS_FAILED;
    mock_tfm_set_cbs_ret_status(&cb_status);

    CU_ASSERT(run_transforms_get_actions_test("get_allowed_tfms_03",
                                              UPNP_ACTION_FAILED,
                                              "GetAllowedTransforms",
                                              false));
    mock_tfm_get_cbs_ret_status_ok(&cb_status);
    mock_tfm_set_cbs_ret_status(&cb_status);
}

/* Test GetAllowedTransforms action failure */
static void test_get_allowed_tfms_error(void)
{
    mock_tfm_set_exp_cb_err_code(UPNP_ACTION_FAILED);

    CU_ASSERT(run_transforms_get_actions_test("get_allowed_tfms_04",
                                              UPNP_ACTION_FAILED,
                                              "GetAllowedTransforms",
                                              false));
    mock_tfm_set_exp_cb_err_code(0);
}

/* Test GetTransformTaskResult success */
static void test_get_tfm_task_result_success(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_07.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_01",
                                              UPNP_ACTION_SUCCESS,
                                              "GetTransformTaskResult",
                                              true));


    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test GetTransformTaskResult where result filter is "*" */
static void test_get_tfm_task_result_filter_all(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_08.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_02",
                                              UPNP_ACTION_SUCCESS,
                                              "GetTransformTaskResult",
                                              true));


    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test GetTransformTaskResult filter active tasks */
static void test_get_tfm_task_result_filter_active(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_09.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_03",
                                              UPNP_ACTION_SUCCESS,
                                              "GetTransformTaskResult",
                                              true));


    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test GetTransformTaskResult filter pending tasks */
static void test_get_tfm_task_result_filter_pending(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_10.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_04",
                                              UPNP_ACTION_SUCCESS,
                                              "GetTransformTaskResult",
                                              true));


    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test GetTransformTaskResult filter completed tasks */
static void test_get_tfm_task_result_filter_complete(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_11.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_05",
                                              UPNP_ACTION_SUCCESS,
                                              "GetTransformTaskResult",
                                              true));


    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test GetTransformTaskResult filter error tasks */
static void test_get_tfm_task_result_filter_error(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_12.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_06",
                                              UPNP_ACTION_SUCCESS,
                                              "GetTransformTaskResult",
                                              true));


    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test GetTransformTaskResult where client callback fails */
static void test_get_tfm_task_result_client_cb_failed(void)
{

    struct tfm_cbs_ret_status cb_status;

    mock_tfm_get_cbs_ret_status_ok(&cb_status);
    cb_status.get_transform_task_result_status = UMS_TFM_STATUS_FAILED;
    mock_tfm_set_cbs_ret_status(&cb_status);

    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_07",
                                              UPNP_ACTION_FAILED,
                                              "GetTransformTaskResult",
                                              false));
    mock_tfm_get_cbs_ret_status_ok(&cb_status);
    mock_tfm_set_cbs_ret_status(&cb_status);
}

/* Test GetTransformTaskResult action failure */
static void test_get_tfm_task_result_error(void)
{
    mock_tfm_set_exp_cb_err_code(UPNP_ACTION_FAILED);

    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_08",
                                              UPNP_ACTION_FAILED,
                                              "GetTransformTaskResult",
                                              false));
    mock_tfm_set_exp_cb_err_code(0);
}

/* Test GetTransformTaskResult action invalid filter string */
static void test_get_tfm_task_result_invalid_filter(void)
{
    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_09",
                                              UPNP_ACTION_INVALID_ARG_VALUE,
                                              "GetTransformTaskResult",
                                              false));
}

/* Test GetTransformTaskResult action transform task id arg missing */
static void test_get_tfm_task_result_tfm_task_id_missing(void)
{
    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_10",
                                              UPNP_ACTION_INVALID_ARGS,
                                              "GetTransformTaskResult",
                                              false));
}

/* Test GetTransformTaskResult action filter arg missing */
static void test_get_tfm_task_result_tfm_filter_missing(void)
{
    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_11",
                                              UPNP_ACTION_INVALID_ARGS,
                                              "GetTransformTaskResult",
                                              false));
}

/* Test GetTransformTaskResult action invalid transform task state in response */
static void test_get_tfm_task_result_invalid_tfm_state_resp(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_13.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_12",
                                              UPNP_ACTION_FAILED,
                                              "GetTransformTaskResult",
                                              false));
    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test GetTransformTaskResult action invalid transform object state in response */
static void test_get_tfm_task_result_invalid_tfm_obj_state_resp(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_14.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_13",
                                              UPNP_ACTION_FAILED,
                                              "GetTransformTaskResult",
                                              false));
    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test GetTransformTaskResult action unexpected error reason */
static void test_get_tfm_task_result_unexpected_err_reason_resp(void)
{
    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transforms_get_actions_mock_db_15.xml")), 0);

    CU_ASSERT(run_transforms_get_actions_test("get_tfm_task_result_14",
                                              UPNP_ACTION_FAILED,
                                              "GetTransformTaskResult",
                                              false));
    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_transforms_get_actions_tests[] =
{
    /* GetCurrentTransformStatusList tests */
    {"Test GetCurrentTransformStatusList success", test_get_curr_tfm_status_list_success},
    {"Test GetCurrentTransformStatusList zero results", test_get_curr_tfm_status_list_zero_results},
    {"Test GetCurrentTransformStatusList client cb failed", test_get_curr_tfm_status_list_client_cb_failed},
    {"Test GetCurrentTransformStatusList error", test_get_curr_tfm_status_list_error},

    /* GetAllAvailableTransforms tests */
    {"Test GetAllAvailableTransforms success ", test_get_all_available_tfms_success},
    {"Test GetAllAvailableTransforms zero results ", test_get_all_available_tfms_zero_results},
    {"Test GetAllAvailableTransforms client cb failed", test_get_all_available_tfms_client_cb_failed},
    {"Test GetAllAvailableTransforms error", test_get_all_available_tfms_error},

    /* GetAllowedTransforms tests */
    {"Test GetAllowedTransforms success ", test_get_allowed_tfms_success},
    {"Test GetAllowedTransforms zero results ", test_get_allowed_tfms_zero_results},
    {"Test GetAllowedTransforms client cb failed", test_get_allowed_tfms_client_cb_failed},
    {"Test GetAllowedTransforms error", test_get_allowed_tfms_error},

    /* GetTransformTaskResult tests */
    {"Test GetTransformTaskResult success", test_get_tfm_task_result_success},
    {"Test GetTransformTaskResult filter all", test_get_tfm_task_result_filter_all},
    {"Test GetTransformTaskResult filter active tasks", test_get_tfm_task_result_filter_active},
    {"Test GetTransformTaskResult filter pending tasks", test_get_tfm_task_result_filter_pending},
    {"Test GetTransformTaskResult filter completed tasks", test_get_tfm_task_result_filter_complete},
    {"Test GetTransformTaskResult filter error tasks", test_get_tfm_task_result_filter_error},
    {"Test GetTransformTaskResult client callback fails", test_get_tfm_task_result_client_cb_failed},
    {"Test GetTransformTaskResult error", test_get_tfm_task_result_error},
    {"Test GetTransformTaskResult Invalid filter string", test_get_tfm_task_result_invalid_filter},
    {"Test GetTransformTaskResult Transform Task ID arg missing", test_get_tfm_task_result_tfm_task_id_missing},
    {"Test GetTransformTaskResult Filter arg missing", test_get_tfm_task_result_tfm_filter_missing},
    {"Test GetTransformTaskResult Invalid tfm task state resp", test_get_tfm_task_result_invalid_tfm_state_resp},
    {"Test GetTransformTaskResult Invalid tfm object state resp", test_get_tfm_task_result_invalid_tfm_obj_state_resp},
    {"Test GetTransformTaskResult Unexpected error reason resp", test_get_tfm_task_result_unexpected_err_reason_resp},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo transform_get_actions =
{
    "Transforms Get Actions tests",
    init_tests,
    term_tests,
    f_transforms_get_actions_tests
};

