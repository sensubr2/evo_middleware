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
 * File :        srs_aux_actions.c
 * Description : This file contains the SRS auxiliary actions test suite.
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
#include "mock_cat.h"

#include "ums_cds.h"
#include "ums_srs.h"
#include "ums_ixml.h"
#include "cds_action_support.h"

/* define location of test directory/files */
#define RES(x)      RESOURCE_ROOT "srs_aux_actions/" x

#define UPNP_ACTION_SUCCESS       0
#define UPNP_ACTION_FAILED        501

/* Private data - needed to register callbacks */
static int f_private_data = 0;

/* Registered action handlers */
static int32_t test_srs_VendorAction_STUB(SYSTEMUTIL_XML_Node_t action_request,
                                       SYSTEMUTIL_XML_Node_t action_result,
                                       void *priv,
                                       void *request_handle);

static int32_t test_srs_VendorAction_1(SYSTEMUTIL_XML_Node_t action_request,
                                       SYSTEMUTIL_XML_Node_t action_result,
                                       void *priv,
                                       void *request_handle);

static int32_t test_srs_VendorAction_2(SYSTEMUTIL_XML_Node_t action_request,
                                       SYSTEMUTIL_XML_Node_t action_result,
                                       void *priv,
                                       void *request_handle);

/* Structure to keep data for single test scenario */
struct register_action_test
{
    const char *action_name;        /* Name of action to register. */
    void *priv;                     /* Private data - will be passed
                                       to event handler. */
    UMS_SRS_VendorAction action_cb; /* Function to handle action event. */
    int32_t expected_api_response;  /* Expected API response. */
};

#define REG_TEST_NUM_OF_SCENARIOS 12

/* Register action - different test scenarios */
struct register_action_test f_reg_tests[] = {

    /* NULL parameters */
    {NULL, NULL, NULL, UMS_SRS_STATUS_INVALID_PARAMETER},

    /* Missing action name */
    {NULL, &f_private_data, test_srs_VendorAction_STUB,
            UMS_SRS_STATUS_INVALID_PARAMETER},

    /* Invalid action name */
    {NULL,     &f_private_data, test_srs_VendorAction_STUB,
            UMS_SRS_STATUS_INVALID_PARAMETER},
    {"",       &f_private_data, test_srs_VendorAction_STUB,
            UMS_SRS_STATUS_INVALID_PARAMETER},
    {"X",      &f_private_data, test_srs_VendorAction_STUB,
            UMS_SRS_STATUS_INVALID_PARAMETER},
    {"X_NDS",  &f_private_data, test_srs_VendorAction_STUB,
            UMS_SRS_STATUS_INVALID_PARAMETER},
    {"X_BBB_", &f_private_data, test_srs_VendorAction_STUB,
            UMS_SRS_STATUS_INVALID_PARAMETER},

    /* Missing callback */
    {"X_NDS_SomeNewAction", &f_private_data, NULL,
            UMS_SRS_STATUS_INVALID_PARAMETER},

    /* All params correct */
    {"X_NDS_VendorAction1", NULL, test_srs_VendorAction_1,
            UMS_SRS_STATUS_OK},
    {"X_NDS_VendorAction2", &f_private_data, test_srs_VendorAction_2,
            UMS_SRS_STATUS_OK},

    /* Register once again */
    {"X_NDS_VendorAction2", &f_private_data, test_srs_VendorAction_2,
            UMS_SRS_STATUS_FAILED},

    /* Register predefined action */
    {"X_NDS_UnlinkRecordTask", &f_private_data, test_srs_VendorAction_STUB,
            UMS_SRS_STATUS_FAILED}
};

/*
 *  Utilities required by event handlers
 */
static bool test_srs_ValidateActionRequest(const char *file,
                                           SYSTEMUTIL_XML_Node_t request)
{
    SYSTEMUTIL_XML_Document_t expected_request;
    bool result = false;

    if (SYSTEM_STATUS_IS_OK(UMS_IXML_LoadDocument(file, &expected_request)))
    {
        SYSTEMUTIL_XML_Element_t xml_first_node =
                UMS_IXML_DocGetFirstElement(expected_request);

        if(0 == compareNodes_debug("test_srs","vendor_action",
                                   (IXML_Node *)request,
                                   (IXML_Node *)xml_first_node))
        {
            result = true;
        }

        SYSTEMUTIL_XML_Document_free(expected_request);
    }

    return result;
}

static SYSTEM_STATUS test_srs_CreateActionResponse(
                                    const char *file,
                                    SYSTEMUTIL_XML_Node_t action_response)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    SYSTEMUTIL_XML_Document_t xml_doc;

    if (SYSTEM_STATUS_IS_OK(UMS_IXML_LoadDocument(file, &xml_doc)))
    {
        SYSTEMUTIL_XML_Element_t xml_first_node =
                UMS_IXML_DocGetFirstElement(xml_doc);

        if (NULL != xml_first_node)
        {
            SYSTEMUTIL_XML_Node_t xml_copied_nodes = UMS_IXML_CloneNode(
                    (SYSTEMUTIL_XML_Node_t)xml_first_node, true);

            if (NULL != xml_copied_nodes)
            {
                status = SYSTEMUTIL_XML_Node_appendChild(
                                    (SYSTEMUTIL_XML_Node_t)action_response,
                                    xml_copied_nodes);
            }
        }

        SYSTEMUTIL_XML_Document_free(xml_doc);
    }

    return status;
}

/*
 * Implementation of event handlers (for registered actions)
 */
static int32_t test_srs_VendorAction_STUB(SYSTEMUTIL_XML_Node_t action_request,
                                       SYSTEMUTIL_XML_Node_t action_result,
                                       void *priv,
                                       void *request_handle)
{

    /*
     * This function should't be invoked.
     */

    return 0u;
}

static int32_t test_srs_VendorAction_1(SYSTEMUTIL_XML_Node_t action_request,
                                       SYSTEMUTIL_XML_Node_t action_result,
                                       void *priv,
                                       void *request_handle)
{
    const char *files[2] = {
            RES("vendor_defined_action1_in.xml"),
            RES("vendor_defined_action1_exp.xml"),
    };

    if (priv != NULL)
    {
        /* Test must fail! */
    }
    else if (test_srs_ValidateActionRequest(files[0],
                                             action_request))
    {
        if (SYSTEM_STATUS_IS_OK(
                test_srs_CreateActionResponse(files[1], action_result)))
        {
            UMS_SRS_SendVendorActionResp(request_handle, action_result, 0);
        }
    }

    return 0u;
}


static int32_t test_srs_VendorAction_2(SYSTEMUTIL_XML_Node_t action_request,
                                       SYSTEMUTIL_XML_Node_t action_result,
                                       void *priv,
                                       void *request_handle)
{
    const char *files[2] = {
            RES("vendor_defined_action2_in.xml"),
            RES("vendor_defined_action2_exp.xml"),
    };


    if (priv == NULL)
    {
        /* Test must fail! */
    }
    else if (test_srs_ValidateActionRequest(files[0],
                                             action_request))
    {
        if (SYSTEM_STATUS_IS_OK(
                test_srs_CreateActionResponse(files[1], action_result)))
        {
            UMS_SRS_SendVendorActionResp(request_handle, action_result, 0);
        }
    }

    return 0u;
}

/* Initialises CDS, SRS and CAT mocks ready for tests. */
static int init_tests(void)
{
    int rc = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (TH_PrepareUmsCDSConfig(RES("srs_aux_actions_cds_config.xml"), NULL) == 0)
        {
            if (UMS_CDS_StartService() == UMS_CDS_STATUS_OK)
            {
                if (UMS_SRS_Init() == UMS_SRS_STATUS_OK)
                {
                    uint32_t epg_container_id;
                    uint32_t services_container_id;
                    uint32_t bookings_container_id;
                    uint32_t rev_buff_container_id;
                    bool st = true;

                    st = st && TH_GetContainerid("EPG", &epg_container_id);
                    st = st && TH_GetContainerid("TUNER", &services_container_id);
                    st = st && TH_GetContainerid("PVR", &bookings_container_id);
                    st = st && TH_GetContainerid("RBUF", &rev_buff_container_id);

                    if (st == true)
                    {
                        UMS_SRS_ConfigureCDS(epg_container_id,
                                             services_container_id,
                                             bookings_container_id,
                                             rev_buff_container_id);

                        if (UMS_SRS_StartService() == UMS_SRS_STATUS_OK)
                        {
                            rc = mock_cat_init(NULL);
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
    int rc = mock_cat_term();

    if (UMS_SRS_StopService() != UMS_SRS_STATUS_OK)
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
 * bm_req_expected is true if we expect to receive a BM callback.
 * bm_upnp_err is the upnp error to be passed into UMS_BM_BookingComplete etc.
 * exp_upnp_err is the overall expected upnp error.
 * booking_id is the value to be returned in UMS_BM_BookingComplete.
 * signup_id is the value to be returned in UMS_BM_SeriesLinkComplete.
 */
static bool run_srs_aux_action_test(const char *test_name,
                                    const char *action_name,
                                    uint32_t exp_upnp_err,
                                    bool async)
{
    bool test_passed = false;
    int err = 0;
    struct testdata t_req;
    struct testdata t_resp;

    DBG_START_TEST();

    t_req.doc = NULL;
    t_resp.doc = NULL;

    err = TH_GetReqTD("srs_aux_actions",
                      test_name,
                      action_name,
                      &t_req);

    if (err == 0)
    {
        if (exp_upnp_err == UPNP_ACTION_SUCCESS)
        {
            err = TH_GetRespTD("srs_aux_actions",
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

        if (async == true)
        {
            status = mock_UMS_AsyncAction(action_name, t_req.node,
                                          &xml_out, &upnp_err);
        }
        else
        {
            status = mock_UMS_SyncAction(action_name, t_req.node,
                                         &xml_out, &upnp_err);
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_(A)SyncAction() FAILED");
            DBG(("mock_UMS_(A)SyncAction()() FAILED (input %s_in.xml, status 0x%08x)\n",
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
                        if (compareNodes_debug("srs_aux_actions", test_name,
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

static void test_srs_GetSortCapabilities_v1(void)
{
    CU_ASSERT(run_srs_aux_action_test("get_sort_capabilities_v1",
                                      "GetSortCapabilities",
                                      UPNP_ACTION_SUCCESS,
                                      false));
}

static void test_srs_GetSortCapabilities_v2(void)
{
    CU_ASSERT(run_srs_aux_action_test("get_sort_capabilities_v2",
                                      "GetSortCapabilities",
                                      UPNP_ACTION_SUCCESS,
                                      false));
}

static void test_srs_GetStateUpdateID_v1(void)
{
    CU_ASSERT(run_srs_aux_action_test("get_state_update_id_v1",
                                      "GetStateUpdateID",
                                      UPNP_ACTION_SUCCESS,
                                      true));
}

static void test_srs_GetStateUpdateID_v2(void)
{
    CU_ASSERT(run_srs_aux_action_test("get_state_update_id_v2",
                                      "GetStateUpdateID",
                                      UPNP_ACTION_SUCCESS,
                                      true));
}

static void test_srs_GetPropertyList_RSP(void)
{
    CU_ASSERT(run_srs_aux_action_test("get_property_list_RSP",
                                      "GetPropertyList",
                                      UPNP_ACTION_SUCCESS,
                                      false));
}

static void test_srs_GetPropertyList_RS(void)
{
    CU_ASSERT(run_srs_aux_action_test("get_property_list_RS",
                                      "GetPropertyList",
                                      UPNP_ACTION_SUCCESS,
                                      false));
}

static void test_srs_GetPropertyList_RT(void)
{
    CU_ASSERT(run_srs_aux_action_test("get_property_list_RT",
                                      "GetPropertyList",
                                      UPNP_ACTION_SUCCESS,
                                      false));
}

static void test_srs_RegisterVendorActions(void)
{
    int i = 0;

    for (i=0; i<REG_TEST_NUM_OF_SCENARIOS; i++)
    {
        CU_ASSERT_EQUAL(UMS_SRS_RegisterVendorAction(
                                     f_reg_tests[i].action_name,
                                     f_reg_tests[i].priv,
                                     f_reg_tests[i].action_cb),
                             f_reg_tests[i].expected_api_response);

    }

}

static void test_srs_HandleVendorAction(void)
{
    CU_ASSERT(run_srs_aux_action_test("vendor_defined_action1",
                                      "X_NDS_VendorAction1",
                                      UPNP_ACTION_SUCCESS,
                                      true));

    CU_ASSERT(run_srs_aux_action_test("vendor_defined_action2",
                                      "X_NDS_VendorAction2",
                                      UPNP_ACTION_SUCCESS,
                                      true));
}

/* X_NDS_GetUpdatablePropertyList Success */
static void test_get_updatable_prop_list_success(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_srs_aux_action_test("get_updatable_property_list",
                                      "X_NDS_GetUpdatablePropertyList",
                                      UPNP_ACTION_SUCCESS,
                                      true));
}

/* X_NDS_GetUpdatablePropertyList Failure */
static void test_get_updatable_prop_list_failure(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_updatable_props_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_srs_aux_action_test("get_updatable_property_list",
                                      "X_NDS_GetUpdatablePropertyList",
                                      UPNP_ACTION_FAILED,
                                      true));
}

/* X_NDS_GetUpdatablePropertyList Empty */
static void test_get_updatable_prop_list_empty(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    mock_cat_set_cbs_ret_status(&cbs_status);

    mock_cat_set_zero_updatable_props(true);

    CU_ASSERT(run_srs_aux_action_test("get_updatable_property_list_empty",
                                      "X_NDS_GetUpdatablePropertyList",
                                      UPNP_ACTION_SUCCESS,
                                      true));

    mock_cat_set_zero_updatable_props(false);
}


/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_srs_aux_actions_tests[] =
{
    { "SRS GetSortCapabilities v1", test_srs_GetSortCapabilities_v1 },
    { "SRS GetSortCapabilities v2", test_srs_GetSortCapabilities_v2 },
    { "SRS GetStateUpdateID v1", test_srs_GetStateUpdateID_v1 },
    { "SRS GetStateUpdateID v2", test_srs_GetStateUpdateID_v2 },
    { "SRS GetPropertyList for RecordScheduleParts", test_srs_GetPropertyList_RSP },
    { "SRS GetPropertyList for RecordSchedule", test_srs_GetPropertyList_RS },
    { "SRS GetPropertyList for RecordTask", test_srs_GetPropertyList_RT },
    { "SRS register vendor action", test_srs_RegisterVendorActions },
    { "SRS handle vendor action", test_srs_HandleVendorAction },
    { "X_NDS_GetUpdatablePropertyList success", test_get_updatable_prop_list_success},
    { "X_NDS_GetUpdatablePropertyList failure", test_get_updatable_prop_list_failure},
    { "X_NDS_GetUpdatablePropertyList empty", test_get_updatable_prop_list_empty},
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo srs_aux_actions =
{
    "SRS auxiliary actions tests",
    init_tests,
    term_tests,
    f_srs_aux_actions_tests
};

