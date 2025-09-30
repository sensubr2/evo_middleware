/*
 * Copyright (c) NDS Limited 2011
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
#include <string.h>
#include "system_common.h"
#include "ums.h"

#include "CUnit.h"

#include "ums_c_test_callbacks.h"
#include "ums_c_mock.h"

#include "ssm_upnp_mock.h"

#include "ums_test.h"
#include "profile_cfg.h"
#include "action_utils.h"
#include "cds_action_support.h"
#include "compare_utils.h"


#define RES(x) RESOURCE_ROOT "destroy_obj/" x

/* UPnP error codes */
#define UPNP_SOAP_E_ACTION_SUCCESS        0
#define UPNP_SOAP_E_INVALID_ARGS          402
#define UPNP_SOAP_E_ACTION_FAILED         501
#define UPNP_SOAP_E_CDS_NO_SUCH_OBJECT    701
#define UPNP_SOAP_E_CDS_OBJECT_RESTRICTED 711
#define UPNP_SOAP_E_CDS_PARENT_RESTRICTED 713

/* Initialises the test suite */
static int init_destroy_obj(void)
{
    int rc;

    DBG_START_SUITE();

    rc = set_profile(DEFAULT_CFG);

    if (rc == 0)
    {
        mock_ssm_upnp_init();

        mock_ssm_upnp_start_stop(true);

        rc = TH_PrepareUmsCDSConfig(RES("destroy_obj_config.xml"), NULL);

        if (rc == 0)
        {
            rc = TH_PrepareUmsCDSDb(RES("destroy_obj_db.xml"));

            if (rc == 0)
            {
                if (UMS_CDS_StartService() != UMS_CDS_STATUS_OK)
                {
                    rc = 1;
                    (void)TH_CleanupUmsCDSDb();
                    TH_CleanupUmsCDSConfig();
                }
            }
            else
            {
                TH_CleanupUmsCDSConfig();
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

/* Terminates the test suite */
static int term_destroy_obj(void)
{
    int rc = 0;

    if (UMS_CDS_StopService() != UMS_CDS_STATUS_OK)
    {
        rc = 1;
    }

    if (TH_CleanupUmsCDSDb() != 0)
    {
        rc = 1;
    }

    TH_CleanupUmsCDSConfig();

    mock_ssm_upnp_start_stop(false);

    mock_ssm_upnp_term();

    return rc;
}

/* Carries out a destroy test and compares response with expected result */
static bool execute_destroy_obj_test(bool x_nds,
                                     const char *test_name,
                                     const char *object_id,
                                     const char *secure_key,
                                     int32_t exp_upnp_err)

{
    IXML_Document *request_doc;
    IXML_Document *response;
    int32_t upnp_err;
    SYSTEM_STATUS status;
    bool test_passed = false;

    DBG_START_TEST();

    request_doc = TH_ConstructDestroyObject(x_nds, object_id, secure_key);

    if (request_doc == NULL)
    {
        CU_FAIL("TH_ConstructDestroyObject failed");
        DBG(("TH_ConstructDestroyObject failed for test %s\n", test_name));
    }
    else
    {
        IXML_Node *request;

        request = ixmlNode_getFirstChild((IXML_Node *)request_doc);

        status = mock_UMS_AsyncAction("DestroyObject", (IXML_Node *)request, &response, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
            DBG(("DestroyObject FAILED (status 0x%08x) for test %s\n", status, test_name));
        }
        else
        {
            if (upnp_err != exp_upnp_err)
            {
                CU_FAIL("Didn't get expected UPnP error");
                DBG(("UPnP error %u, expected %u for DestroyObject in test %s\n",
                      upnp_err, exp_upnp_err, test_name));
            }
            else
            {
                test_passed = true;
            }
        }
    }

    ixmlDocument_free(request_doc);

    /* clear test case ready for next test */
    TH_Set_TestCase_id(0u);

    return test_passed;
}

/* Test DestroyObject where the prefix is invalid */
static void test_destroy_obj_inv_prefix(void)
{
    bool test_pass;

    test_pass = execute_destroy_obj_test(false,
                                         "destroyObjInvPrefix",
                                         "XXXX:99999",
                                         NULL,
                                         UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test DestroyObject where the locator is invalid i.e. object does not exist */
static void test_destroy_obj_inv_loc(void)
{
    bool test_pass;

    test_pass = execute_destroy_obj_test(false,
                                         "destroyObjInvLoc",
                                         "BOOK:99999",
                                         NULL,
                                         UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test DestroyObject where the object is restricted */
static void test_destroy_obj_restr_obj(void)
{
    bool test_pass;

    test_pass = execute_destroy_obj_test(false,
                                         "destroyObjRestrObj",
                                         "BOOK:1:3:7",
                                         NULL,
                                         UPNP_SOAP_E_CDS_OBJECT_RESTRICTED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test DestroyObject where the object's parent is restricted */
static void test_destroy_obj_restr_parent(void)
{
    bool test_pass;

    test_pass = execute_destroy_obj_test(false,
                                         "destroyObjRestrParent",
                                         "CHAN:1:2:3",
                                         NULL,
                                         UPNP_SOAP_E_CDS_PARENT_RESTRICTED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test DestroyObject when object exists and is not restricted i.e. success case */
static void test_destroy_obj_success(void)
{
    bool test_pass;

    TH_SetDestroyUpdateObjExpSecureKey(NULL, 0u);

    test_pass = execute_destroy_obj_test(false,
                                         "destroyObjSuccess",
                                         "BOOK:1:2:5",
                                         NULL,
                                         UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test DestroyObject when client indicates that destroy has failed */
static void test_destroy_obj_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(1u);

    TH_SetDestroyUpdateObjExpSecureKey(NULL, 0u);

    test_pass = execute_destroy_obj_test(false,
                                         "destroyObjFail",
                                         "BOOK:1:2:5",
                                         NULL,
                                         UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test DestroyObject when client indicates that get located object callback fails */
static void test_destroy_obj_get_obj_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(2u);

    test_pass = execute_destroy_obj_test(false,
                                         "destroyObjGetobjFail",
                                         "BOOK:1:2:5",
                                         NULL,
                                         UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test DestroyObject when the UMS_CDS_GetItemRestricted callback fails */
static void test_destroy_obj_get_restr_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(3u);

    test_pass = execute_destroy_obj_test(false,
                                         "destroyObjGetRestrFail",
                                         "BOOK:1:2:5",
                                         NULL,
                                         UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test DestroyObject when the item exists in an external container */
static void test_destroy_obj_ext_cont(void)
{
    bool test_pass;

    TH_SetDestroyUpdateObjExpSecureKey(NULL, 0u);

    test_pass = execute_destroy_obj_test(false,
                                         "destroyObjExtCont",
                                         "\\Home Network\\Albums\\Bjork@AUDIO:23:33:76",
                                         NULL,
                                         UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test DestroyObject when external container doesn't exist */
static void test_destroy_obj_ext_cont_fail_1(void)
{
    bool test_pass;

    test_pass = execute_destroy_obj_test(false,
                                         "destroyObjExtContFail1",
                                         "\\Home Network\\Albums\\XYZ@AUDIO:23:33:76",
                                         NULL,
                                         UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test DestroyObject when prefix for item in external container doesn't exist */
static void test_destroy_obj_ext_cont_fail_2(void)
{
    bool test_pass;

    test_pass = execute_destroy_obj_test(false,
                                         "destroyObjExtContFail2",
                                         "\\Home Network\\Albums\\Bjork@ABCD:23:33:76",
                                         NULL,
                                         UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test DestroyObject when locator for item in external container doesn't exist */
static void test_destroy_obj_ext_cont_fail_3(void)
{
    bool test_pass;

    test_pass = execute_destroy_obj_test(false,
                                         "destroyObjExtContFail2",
                                         "\\Home Network\\Albums\\Bjork@AUDIO:999",
                                         NULL,
                                         UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test DestroyObject when a valid secure key is supplied */
static void test_destroy_obj_valid_secure_key(void)
{
    bool test_pass;
    const char *secure_key = "12AB71BB54825D6C";
    const uint8_t exp_secure_key_buffer[] = {0x12, 0xAB, 0x71, 0xBB, 0x54, 0x82, 0x5D, 0x6C};
    uint32_t exp_secure_key_buffer_len = ARRAY_SIZE(exp_secure_key_buffer);

    TH_SetDestroyUpdateObjExpSecureKey(exp_secure_key_buffer, exp_secure_key_buffer_len);

    test_pass = execute_destroy_obj_test(true,
                                         "destroyObjWithKeySuccess",
                                         "BOOK:1:2:5",
                                         secure_key,
                                         UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test X_NDS_DestroyObject when an invalid secure key is supplied  - contains invalid characters */
static void test_destroy_obj_invalid_secure_key_1(void)
{
    bool test_pass;
    const char *invalid_secure_key = "12YY";

    TH_SetDestroyUpdateObjExpSecureKey(NULL, 0u);

    test_pass = execute_destroy_obj_test(true,
                                         "destroyObjFailInvKey1",
                                         "BOOK:1:2:5",
                                         invalid_secure_key,
                                         UPNP_SOAP_E_INVALID_ARGS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test X_NDS_DestroyObject when an invalid secure key is supplied  - odd length */
static void test_destroy_obj_invalid_secure_key_2(void)
{
    bool test_pass;
    const char *invalid_secure_key = "123";

    TH_SetDestroyUpdateObjExpSecureKey(NULL, 0u);

    test_pass = execute_destroy_obj_test(true,
                                         "destroyObjFailInvKey2",
                                         "BOOK:1:2:5",
                                         invalid_secure_key,
                                         UPNP_SOAP_E_INVALID_ARGS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test X_NDS_DestroyObject when an invalid secure key is supplied - empty string */
static void test_destroy_obj_invalid_secure_key_3(void)
{
    bool test_pass;
    const char *invalid_secure_key = "";

    TH_SetDestroyUpdateObjExpSecureKey(NULL, 0u);

    test_pass = execute_destroy_obj_test(true,
                                         "destroyObjFailInvKey3",
                                         "BOOK:1:2:5",
                                         invalid_secure_key,
                                         UPNP_SOAP_E_INVALID_ARGS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test X_NDS_DestroyObject with a missing SecureKey argument */
static void test_destroy_obj_missing_secure_key_arg(void)
{
    bool test_pass;

    test_pass = execute_destroy_obj_test(true,
                                         "destroyObjFailNoKey",
                                         "BOOK:1:2:5",
                                         NULL,
                                         UPNP_SOAP_E_INVALID_ARGS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_destroy_obj_tests[] =
{
    { "DestroyObject invalid prefix", test_destroy_obj_inv_prefix},
    { "DestroyObject invalid locator", test_destroy_obj_inv_loc},
    { "DestroyObject restricted object", test_destroy_obj_restr_obj},
    { "DestroyObject restricted parent", test_destroy_obj_restr_parent},
    { "DestroyObject success", test_destroy_obj_success},
    { "DestroyObject failure", test_destroy_obj_fail},
    { "DestroyObject fail to get obj", test_destroy_obj_get_obj_fail},
    { "DestroyObject get item restr cb fails", test_destroy_obj_get_restr_fail},
    { "DestroyObject in external container", test_destroy_obj_ext_cont},
    { "DestroyObject in external container - invalid container", test_destroy_obj_ext_cont_fail_1},
    { "DestroyObject in external container - invalid prefix", test_destroy_obj_ext_cont_fail_2},
    { "DestroyObject in external container - invalid locator", test_destroy_obj_ext_cont_fail_3},
    { "X_NDS_DestroyObject with valid secure key", test_destroy_obj_valid_secure_key},
    { "X_NDS_DestroyObject with invalid secure key 1", test_destroy_obj_invalid_secure_key_1},
    { "X_NDS_DestroyObject with invalid secure key 2", test_destroy_obj_invalid_secure_key_2},
    { "X_NDS_DestroyObject with invalid secure key 3", test_destroy_obj_invalid_secure_key_3},
    { "X_NDS_DestroyObject with missing SecureKey arg", test_destroy_obj_missing_secure_key_arg},
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo destroy_obj =
{
    "DestroyObj tests",
    init_destroy_obj,
    term_destroy_obj,
    f_destroy_obj_tests
};

