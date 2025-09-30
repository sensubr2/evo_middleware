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
 * File :        start_transform.c
 * Description : This file contains the Start Transform test suite.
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
#define RES(x)      RESOURCE_ROOT "start_transform/" x

#define UPNP_ACTION_SUCCESS                  0
#define UPNP_ACTION_INVALID_ARGS             402
#define UPNP_ACTION_FAILED                   501
#define UPNP_SOAP_E_CDS_NO_SUCH_RESOURCE     741

static int init_tests(void)
{
    int rc = 1;
    struct UMS_TFM_Callbacks cbs;
    struct tfm_cbs_ret_status cb_status;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (TH_PrepareUmsCDSConfig(RES("start_transform_config.xml"), NULL) == 0)
        {
            if(TH_PrepareUmsCDSDb(RES("start_transform_db.xml")) == 0)
            {
                if(UMS_TFM_Init() == UMS_TFM_STATUS_OK)
                {
                    mock_tfm_gettransform_callbacks(&cbs);
                    if(UMS_TFM_RegisterCallbacks(&cbs) == UMS_TFM_STATUS_OK)
                    {
                        if(init_tfm_mock() == 0)
                        {
                            mock_tfm_get_cbs_ret_status_ok(&cb_status);
                            mock_tfm_set_cbs_ret_status(&cb_status);
                            if (UMS_CDS_StartService() == UMS_CDS_STATUS_OK)
                            {
                                rc = 0;
                            }

                            if(rc == 1)
                            {
                                (void)term_tfm_mock();
                            }
                        }
                        if(rc == 1)
                        {
                            (void)UMS_TFM_Term();
                        }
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

static bool run_start_transform_test(const char *test_name,
                                     uint32_t exp_upnp_err,
                                     const UMS_String transform_task_id,
                                     bool set_exp_args)
{
    bool test_passed = false;
    int err = 0;
    struct testdata t_req;
    struct testdata t_resp;
    union tfm_response exp_resp;

    DBG_START_TEST();

    t_req.doc = NULL;
    t_resp.doc = NULL;


    memset(&exp_resp, 0 , sizeof(exp_resp));
    if(transform_task_id != NULL)
    {
        exp_resp.start_transform_task.transform_task_id = mock_tfm_Strdup(transform_task_id);
        if(NULL == exp_resp.start_transform_task.transform_task_id)
        {
            DBG(("Failed to duplicate transfom task id"));
            err = 1;
        }
    }

    mock_tfm_set_exp_resp(&exp_resp, exp_upnp_err);

    if(err == 0)
    {
        err = mock_tfm_set_exp_req("start_transform",
                                   test_name,
                                   set_exp_args);
    }

    if (err == 0)
    {
        err = TH_GetReqTD("start_transform",
                          test_name,
                          "StartTransformTask",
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
            err = TH_GetRespTD("start_transform",
                               test_name,
                               "StartTransformTask",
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

        status = mock_UMS_AsyncAction("StartTransformTask", t_req.node,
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
                        if (compareNodes_debug("start_transform", test_name,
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

/* Test start transform action with single object in the request */
static void test_start_transform_single_object(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_01",
                                       UPNP_ACTION_SUCCESS,
                                       U("TRANSFORM_1"),
                                       true));
}

/* Test start transform action with multiple objects in the request */
static void test_start_transform_multiple_objects(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_02",
                                       UPNP_ACTION_SUCCESS,
                                       U("TRANSFORM_2"),
                                       true));
}

/* Test start transform action with no transform parameters so default params shall be applied */
static void test_start_transform_no_tramsform_params(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_03",
                                       UPNP_ACTION_SUCCESS,
                                       U("TRANSFORM_3"),
                                       true));
}

/* Test start transform action object ID from an external container */
static void test_start_transform_external_cont_object(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_04",
                                       UPNP_ACTION_SUCCESS,
                                       U("TRANSFORM_4"),
                                       true));
}

/* Test start transform action for an invalid object ID */
static void test_start_transform_invalid_object_id(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_05",
                                       UPNP_SOAP_E_CDS_NO_SUCH_RESOURCE,
                                       NULL,
                                       false));
}

/* Test start transform action get_located_object_fails */
static void test_start_transform_get_obj_handle_fail(void)
{
    TH_Set_TestCase_id(6u);
    CU_ASSERT(run_start_transform_test("start_transform_06",
                                       UPNP_ACTION_FAILED,
                                       NULL,
                                       false));
    TH_Set_TestCase_id(0u);
}

/* Test start transform action when client callback start_transform fails */
static void test_start_transform_client_cb_fails(void)
{
    struct tfm_cbs_ret_status cb_status;
    mock_tfm_get_cbs_ret_status_ok(&cb_status);
    cb_status.start_transform_task_status = UMS_TFM_STATUS_FAILED;
    mock_tfm_set_cbs_ret_status(&cb_status);

    CU_ASSERT(run_start_transform_test("start_transform_07",
                                       UPNP_ACTION_FAILED,
                                       NULL,
                                       false));
}

/* Test start transform action for a container object */
static void test_start_transform_container_object_id(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_08",
                                       UPNP_ACTION_INVALID_ARGS,
                                       NULL,
                                       false));
}

/* Test start transform action for an invalid boolean param */
static void test_start_transform_invalid_boolean_param(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_09",
                                       UPNP_ACTION_INVALID_ARGS,
                                       NULL,
                                       false));
}

/* Test start transform action without transform resource description */
static void test_start_transform_missing_tfm_res_desc(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_10",
                                       UPNP_ACTION_INVALID_ARGS,
                                       NULL,
                                       false));
}

/* Test start transform action without transform settings element */
static void test_start_transform_missing_tfm_settings(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_11",
                                       UPNP_ACTION_INVALID_ARGS,
                                       NULL,
                                       false));
}

/* Test start transform action without transform name element */
static void test_start_transform_missing_tfm_name(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_12",
                                       UPNP_ACTION_INVALID_ARGS,
                                       NULL,
                                       false));
}

/* Test start transform action without RES ID element */
static void test_start_transform_missing_res_id_arg(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_13",
                                       UPNP_ACTION_INVALID_ARGS,
                                       NULL,
                                       false));
}

/* Test start transform action without OBJECTID element */
static void test_start_transform_missing_object_id_arg(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_14",
                                       UPNP_ACTION_INVALID_ARGS,
                                       NULL,
                                       false));
}

/* Test start transform action without parameterValueList element */
static void test_start_transform_missing_paramvaluelist(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_15",
                                       UPNP_ACTION_INVALID_ARGS,
                                       NULL,
                                       false));
}

/* Test start transform action without TransformResourcesDesc argument */
static void test_start_transform_missing_tfm_res_arg(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_16",
                                       UPNP_ACTION_INVALID_ARGS,
                                       NULL,
                                       false));
}

/* Test start transform action without TransformSettings argument */
static void test_start_transform_missing_tfm_settings_arg(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_17",
                                       UPNP_ACTION_INVALID_ARGS,
                                       NULL,
                                       false));
}

/* Test start transform action without objectIDList argument */
static void test_start_transform_missing_obj_id_list_arg(void)
{
    CU_ASSERT(run_start_transform_test("start_transform_18",
                                       UPNP_ACTION_INVALID_ARGS,
                                       NULL,
                                       false));
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_start_transform_tests[] =
{
    { "Start Transform Single Object", test_start_transform_single_object},
    { "Start Transform Multiple Objects", test_start_transform_multiple_objects},
    { "Start Transform No Transform parameters",test_start_transform_no_tramsform_params},
    { "Start Transform Ext Cont Object", test_start_transform_external_cont_object},

    { "Start Transform Invalid Object ID ", test_start_transform_invalid_object_id},
    { "Start Transform Get Object Handle Fails", test_start_transform_get_obj_handle_fail},
    { "Start Transform client callback fails", test_start_transform_client_cb_fails},
    { "Start Transform on a container object ", test_start_transform_container_object_id},
    { "Start Transform invalid boolean param ", test_start_transform_invalid_boolean_param},
    { "Start Transform missing tfm resource desc ", test_start_transform_missing_tfm_res_desc},
    { "Start Transform missing tfm settings ", test_start_transform_missing_tfm_settings},
    { "Start Transform missing tfm name ", test_start_transform_missing_tfm_name},
    { "Start Transform missing res_id arg ", test_start_transform_missing_res_id_arg},
    { "Start Transform missing object_id arg  ", test_start_transform_missing_object_id_arg},
    { "Start Transform missing paramvaluelist arg ", test_start_transform_missing_paramvaluelist},
    { "Start Transform missing TransformRescDesc arg ", test_start_transform_missing_tfm_res_arg},
    { "Start Transform missing TransformSettings arg", test_start_transform_missing_tfm_settings_arg},
    { "Start Transform missing objectIDList  arg ", test_start_transform_missing_obj_id_list_arg},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo start_transform =
{
    "StartTransform tests",
    init_tests,
    term_tests,
    f_start_transform_tests
};

