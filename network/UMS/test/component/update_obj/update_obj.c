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


#define RES(x) RESOURCE_ROOT "update_obj/" x

/* UPnP error codes */
#define UPNP_SOAP_E_ACTION_SUCCESS        0
#define UPNP_SOAP_E_INVALID_ARGS          402
#define UPNP_SOAP_E_ACTION_FAILED         501
#define UPNP_SOAP_E_CDS_NO_SUCH_OBJECT    701
#define UPNP_SOAP_E_CDS_INVALID_CURR_TAG  702
#define UPNP_SOAP_E_CDS_INVALID_NEW_TAG   703
#define UPNP_SOAP_E_CDS_REQUIRED_TAG      704
#define UPNP_SOAP_E_CDS_READ_ONLY_TAG     705
#define UPNP_SOAP_E_CDS_PARAM_MISMATCH    706
#define UPNP_SOAP_E_CDS_OBJECT_RESTRICTED 711
#define UPNP_SOAP_E_CDS_BAD_METADATA      712
#define UPNP_SOAP_E_CDS_PARENT_RESTRICTED 713

/* Initialises the test suite */
static int init_update_obj(void)
{
    int rc;

    DBG_START_SUITE();

    rc = set_profile(DEFAULT_CFG);

    if (rc == 0)
    {
        mock_ssm_upnp_init();

        mock_ssm_upnp_start_stop(true);

        rc = TH_PrepareUmsCDSConfig(RES("update_obj_config.xml"), NULL);

        if (rc == 0)
        {
            rc = TH_PrepareUmsCDSDb(RES("update_obj_db.xml"));

            if (rc == 0)
            {
                if (UMS_CDS_StartService() != UMS_CDS_STATUS_OK)
                {
                    rc = 1;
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

/* Terminates the test suite */
static int term_update_obj(void)
{
    int rc = 0;

    if (UMS_CDS_StopService() != UMS_CDS_STATUS_OK)
    {
        rc = 1;
    }

    TH_CleanupUmsCDSConfig();

    mock_ssm_upnp_start_stop(false);

    mock_ssm_upnp_term();

    return rc;
}

/* Carries out an update object test and compares response with expected result file */
static bool execute_update_obj_test(bool x_nds,
                                    const char *test_name,
                                    const char *object_id,
                                    const char *curr_value,
                                    const char *new_value,
                                    const char *secure_key,
                                    int32_t exp_upnp_err)

{
    IXML_Document *request_doc;
    IXML_Document *response;
    int32_t upnp_err;
    SYSTEM_STATUS status;
    bool test_passed = false;

    DBG_START_TEST();

    request_doc = TH_ConstructUpdateObject(x_nds, object_id, curr_value, new_value, secure_key);

    if (request_doc == NULL)
    {
        CU_FAIL("TH_ConstructUpdateObject failed");
        DBG(("TH_ConstructUpdateObject failed for test %s\n", test_name));
    }
    else
    {
        IXML_Node *request;

        bool exp_commit_result = (exp_upnp_err == UPNP_SOAP_E_ACTION_SUCCESS)
                                 ? true : false;

        TH_SetUpdateCommitResult(exp_commit_result);

        request = ixmlNode_getFirstChild((IXML_Node *)request_doc);

        status = mock_UMS_AsyncAction("UpdateObject", (IXML_Node *)request, &response, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
            DBG(("UpdateObject FAILED (status 0x%08x) for test %s\n", status, test_name));
        }
        else
        {
            if (upnp_err != exp_upnp_err)
            {
                CU_FAIL("Didn't get expected UPnP error");
                DBG(("UPnP error %u, expected %u for UpdateObject in test %s\n",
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


/* Test successful deletion of a property */
static void test_update_obj_del_prop(void)
{
    bool test_pass;
    const char *del_prop[1] = {"upnp:payPerView"};

    TH_SetDeleteProperties(1u, del_prop);

    test_pass = execute_update_obj_test(false,
                                        "updateObjDelProp",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);

    TH_SetDeleteProperties(0u, NULL);
}

/* Test successful addition of a property */
static void test_update_obj_add_prop(void)
{
    bool test_pass;
    struct th_write_prop exp_write = {"dc:description", "test"};

    TH_SetWriteProperties(1u, &exp_write);

    test_pass = execute_update_obj_test(false,
                                        "updateObjAddProp",
                                        "BOOK:1:2:5",
                                        "",
                                        "<dc:description>test</dc:description>",
                                        NULL,
                                        UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);

    TH_SetWriteProperties(0u, NULL);
}

/* Test successful update of a property */
static void test_update_obj_update_prop(void)
{
    bool test_pass;
    struct th_write_prop exp_write = {"upnp:payPerView", "1"};

    TH_SetWriteProperties(1u, &exp_write);

    test_pass = execute_update_obj_test(false,
                                        "updateObjUpdProp",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "<upnp:payPerView>1</upnp:payPerView>",
                                        NULL,
                                        UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);

    TH_SetWriteProperties(0u, NULL);
}

/* Test parameter mismatch where number of tag/value pairs are not equal */
static void test_update_obj_param_mismatch(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjParamMismatch",
                                        "BOOK:1:2:3",
                                        "<upnp:payPerView>0</upnp:payPerView>,",
                                        "<upnp:payPerView>1</upnp:payPerView>",
                                        NULL,
                                        UPNP_SOAP_E_CDS_PARAM_MISMATCH);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test where CurrentTagValue contains invalid property  */
static void test_update_obj_inv_cur_prop(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjInvalidCurrProp",
                                        "BOOK:1:2:3",
                                        "<dc:language>en-US</dc:language>",
                                        "<dc:language>he</dc:language>",
                                        NULL,
                                        UPNP_SOAP_E_CDS_BAD_METADATA);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test where NewTagValue contains invalid property  */
static void test_update_obj_inv_new_prop(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjInvalidNewProp",
                                        "BOOK:1:2:3",
                                        "",
                                        "<dc:language>he</dc:language>",
                                        NULL,
                                        UPNP_SOAP_E_CDS_BAD_METADATA);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test where CurrentTagValue contains invalid XML */
static void test_update_obj_inv_xml(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjInvalidXml",
                                        "BOOK:1:2:3",
                                        "<upnp:payPerView>0</upnp:pay",
                                        "<upnp:payPerView>1</upnp:payPerView>",
                                        NULL,
                                        UPNP_SOAP_E_CDS_BAD_METADATA);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating a restricted object */
static void test_update_obj_upd_rest_obj(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjUpdRestrObj",
                                        "BOOK:1:2:3",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "<upnp:payPerView>1</upnp:payPerView>",
                                        NULL,
                                        UPNP_SOAP_E_CDS_OBJECT_RESTRICTED);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating an object with a restricted parent */
static void test_update_obj_upd_rest_parent_obj(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjUpdRestrParentObj",
                                        "CHAN:1:2:3",
                                        "<upnp:channelID>101</upnp:channelID>",
                                        "<upnp:channelID>102</upnp:channelID>",
                                        NULL,
                                        UPNP_SOAP_E_CDS_PARENT_RESTRICTED);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating a read only property */
static void test_update_obj_upd_read_only(void)
{
    bool test_pass;

    TH_Set_TestCase_id(1u);

    test_pass = execute_update_obj_test(false,
                                        "updateObjUpdReadOnlyProp",
                                        "BOOK:1:2:5",
                                        "<upnp:programID>13579</upnp:programID>",
                                        "<upnp:programID>13580</upnp:programID>",
                                        NULL,
                                        UPNP_SOAP_E_CDS_READ_ONLY_TAG);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test deleting a read only property */
static void test_update_obj_del_read_only(void)
{
    bool test_pass;

    TH_Set_TestCase_id(2u);

    test_pass = execute_update_obj_test(false,
                                        "updateObjDelReadOnly",
                                        "BOOK:1:2:5",
                                        "<upnp:programID>13579</upnp:programID>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_CDS_READ_ONLY_TAG);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test deleting a valid property for an object but where the object doesn't
 * currently have an instance of that property. */
static void test_update_obj_del_zero_inst_prop(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjDelZeroInstProp",
                                        "BOOK:1:2:5",
                                        "<dc:description>test</dc:description>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_CDS_INVALID_CURR_TAG);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating a non-existent object */
static void test_update_obj_non_existent_obj(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjNonExistObj",
                                        "BOOK:7:7:7",
                                        "<dc:description>test</dc:description>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test when client indicates that get located object callback fails */
static void test_update_obj_fail_to_get_obj(void)
{
    bool test_pass;

    TH_Set_TestCase_id(3u);

    test_pass = execute_update_obj_test(false,
                                        "updateObjFailGetObj",
                                        "BOOK:7:7:7",
                                        "<dc:description>test</dc:description>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_ACTION_FAILED);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test when client indicates that get item restricted callback fails */
static void test_update_obj_fail_to_get_restr(void)
{
    bool test_pass;

    TH_Set_TestCase_id(4u);

    test_pass = execute_update_obj_test(false,
                                        "updateObjFailToGetRest",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_ACTION_FAILED);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test when client indicates that update object start callback fails */
static void test_update_obj_start_obj_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(5u);

    test_pass = execute_update_obj_test(false,
                                        "updateObjStartObjFail",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_ACTION_FAILED);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test when client indicates via update object commit that object is restricted */
static void test_update_obj_commit_obj_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(10u);

    test_pass = execute_update_obj_test(false,
                                        "updateObjCommitObjFail",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_ACTION_FAILED);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test deleting a required property */
static void test_update_obj_del_req_prop(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjDelReqProp",
                                        "BOOK:1:2:5",
                                        "<dc:title>Friends</dc:title>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_CDS_REQUIRED_TAG);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test deleting a multi-valued property which has more than 1 instance */
static void test_update_obj_multi_val_prop(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjMultiValProp",
                                        "BOOK:1:2:5",
                                        "<dc:publisher>xyz</dc:publisher>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_CDS_INVALID_CURR_TAG);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test deleting a property where the current value is wrong. */
static void test_update_obj_del_curr_val_mismatch(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjDelCurValMismatch",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>5</upnp:payPerView>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_CDS_INVALID_CURR_TAG);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating a property where the current value is wrong. */
static void test_update_obj_upd_curr_val_mismatch(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjUpdCurValMismatch",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>1</upnp:payPerView>",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        NULL,
                                        UPNP_SOAP_E_CDS_INVALID_CURR_TAG);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test adding a property where the client signals value is invalid */
static void test_update_obj_add_prop_inv_val(void)
{
    bool test_pass;

    TH_Set_TestCase_id(6u);

    test_pass = execute_update_obj_test(false,
                                        "updateObjAddPropInvVal",
                                        "BOOK:1:2:5",
                                        "",
                                        "<dc:description>!!!!!</dc:description>",
                                        NULL,
                                        UPNP_SOAP_E_CDS_INVALID_NEW_TAG);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating a property where the client signals value is invalid */
static void test_update_obj_upd_prop_inv_val(void)
{
    bool test_pass;

    TH_Set_TestCase_id(6u);

    test_pass = execute_update_obj_test(false,
                                        "updateObjUpdPropInvVal",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "<upnp:payPerView>!!!</upnp:payPerView>",
                                        NULL,
                                        UPNP_SOAP_E_CDS_INVALID_NEW_TAG);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating a property where the client signals update has failed */
static void test_update_obj_upd_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(7u);

    test_pass = execute_update_obj_test(false,
                                        "updateObjUpdFail",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "<upnp:payPerView>!!!</upnp:payPerView>",
                                        NULL,
                                        UPNP_SOAP_E_ACTION_FAILED);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test deleting a property where the client signals delete has failed */
static void test_update_obj_del_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(8u);

    test_pass = execute_update_obj_test(false,
                                        "updateObjDelFail",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_ACTION_FAILED);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating where the tag list is too long */
static void test_update_obj_list_too_long(void)
{
    bool test_pass;


    test_pass = execute_update_obj_test(false,
                                        "updateObjListTooLong",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>,"
                                        "<upnp:payPerView>0</upnp:payPerView>,"
                                        "<upnp:payPerView>0</upnp:payPerView>,"
                                        "<upnp:payPerView>0</upnp:payPerView>,"
                                        "<upnp:payPerView>0</upnp:payPerView>,"
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        ",,,,,",
                                        NULL,
                                        UPNP_SOAP_E_INVALID_ARGS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating where both lists are empty */
static void test_update_obj_empty_new_curr(void)
{
    bool test_pass;


    test_pass = execute_update_obj_test(false,
                                        "updateObjEmptyNewCurr",
                                        "BOOK:1:2:5",
                                        "",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_CDS_BAD_METADATA);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating where current and new tag names do not match */
static void test_update_obj_curr_new_not_equal(void)
{
    bool test_pass;


    test_pass = execute_update_obj_test(false,
                                        "updateObjCurrNewNotEqual",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "<dc:title>Friends</dc:title>",
                                        NULL,
                                        UPNP_SOAP_E_CDS_INVALID_NEW_TAG);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating where tag values contain escaped commas */
static void test_update_obj_tags_with_commas(void)
{
    bool test_pass;
    struct th_write_prop exp_write = {"dc:description", "season 1, episode 5,"};
    const char *exp_del[1] = {"upnp:payPerView"};

    TH_SetDeleteProperties(1u, exp_del);
    TH_SetWriteProperties(1u, &exp_write);


    test_pass = execute_update_obj_test(false,
                                        "updateObjTagsWithCommas",
                                        "BOOK:1:2:5",
                                        "<dc:description>season 1\\, episode 5</dc:description>,<upnp:payPerView>0</upnp:payPerView>",
                                        "<dc:description>season 1\\, episode 5\\,</dc:description>,",
                                        NULL,
                                        UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);

    TH_SetWriteProperties(0u, NULL);
    TH_SetDeleteProperties(0u, NULL);
}

/* Test updating where there are multiple updates i.e. add, delete and update
 * performed simultaneously */
static void test_update_obj_multiple_updates(void)
{
    bool test_pass;
    struct th_write_prop exp_write[2] = {{"dc:description", "soap"},
                                         {"upnp:payPerView", "1"}};

    const char *exp_del[2] = {"upnp:programID", "dc:publisher"};

    TH_SetDeleteProperties(2u, exp_del);
    TH_SetWriteProperties(2u, exp_write);


    test_pass = execute_update_obj_test(false,
                                        "updateObjListMulipleUpdates",
                                        "BOOK:4:5:6",
                                        "<upnp:programID>55873</upnp:programID>,,<upnp:payPerView>0</upnp:payPerView>,<dc:publisher>itv</dc:publisher>",
                                        ",<dc:description>soap</dc:description>,<upnp:payPerView>1</upnp:payPerView>,",
                                        NULL,
                                        UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);

    TH_SetWriteProperties(0u, NULL);
}

/* Test updating with a valid secure key */
static void test_update_obj_valid_secure_key(void)
{
    bool test_pass;
    const char *del_prop[1] = {"upnp:payPerView"};
    const char *secure_key = "12AB71BB54825D6C";
    const uint8_t exp_secure_key_buffer[] = {0x12, 0xAB, 0x71, 0xBB, 0x54, 0x82, 0x5D, 0x6C};
    uint32_t exp_secure_key_buffer_len = ARRAY_SIZE(exp_secure_key_buffer);

    TH_SetDestroyUpdateObjExpSecureKey(exp_secure_key_buffer, exp_secure_key_buffer_len);

    TH_SetDeleteProperties(1u, del_prop);

    test_pass = execute_update_obj_test(true,
                                        "updateObjDelProp",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "",
                                        secure_key,
                                        UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);

    TH_SetDeleteProperties(0u, NULL);
}

/* Test updating when an invalid secure key is supplied  - contains invalid characters */
static void test_update_obj_invalid_secure_key_1(void)
{
    bool test_pass;
    const char *invalid_secure_key = "1234ZZ";

    TH_SetDestroyUpdateObjExpSecureKey(NULL, 0u);

    test_pass = execute_update_obj_test(true,
                                        "updateObjDelPropInvKey1",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "",
                                        invalid_secure_key,
                                        UPNP_SOAP_E_INVALID_ARGS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating when an invalid secure key is supplied  - odd length */
static void test_update_obj_invalid_secure_key_2(void)
{
    bool test_pass;
    const char *invalid_secure_key = "123456789";

    TH_SetDestroyUpdateObjExpSecureKey(NULL, 0u);

    test_pass = execute_update_obj_test(true,
                                        "updateObjDelPropInvKey2",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "",
                                        invalid_secure_key,
                                        UPNP_SOAP_E_INVALID_ARGS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating when an invalid secure key is supplied  - empty string */
static void test_update_obj_invalid_secure_key_3(void)
{
    bool test_pass;
    const char *invalid_secure_key = "";

    TH_SetDestroyUpdateObjExpSecureKey(NULL, 0u);

    test_pass = execute_update_obj_test(true,
                                        "updateObjDelPropInvKey3",
                                        "BOOK:1:2:5",
                                        "<upnp:payPerView>0</upnp:payPerView>",
                                        "",
                                        invalid_secure_key,
                                        UPNP_SOAP_E_INVALID_ARGS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test successful deletion of a property for an object that's in an external container*/
static void test_update_obj_ext_cont_del_prop(void)
{
    bool test_pass;
    const char *del_prop[1] = {"dc:description"};

    TH_SetDeleteProperties(1u, del_prop);

    test_pass = execute_update_obj_test(false,
                                        "updateObjExtContDelProp",
                                        "\\Home Network\\Albums\\Bjork@AUDIO:23:33:76",
                                        "<dc:description>song</dc:description>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);

    TH_SetDeleteProperties(0u, NULL);
}

/* Test UpdateObject when external container doesn't exist */
static void test_update_obj_ext_cont_fail_1(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjExtContFail1",
                                        "\\Home Network\\Albums\\XYZ@AUDIO:23:33:76",
                                        "<dc:description>song</dc:description>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test UpdateObject when prefix for item in external container doesn't exist */
static void test_update_obj_ext_cont_fail_2(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjExtContFail2",
                                        "\\Home Network\\Albums\\Bjork@ABCD:23:33:76",
                                        "<dc:description>song</dc:description>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test UpdateObject when locator for item in external container doesn't exist */
static void test_update_obj_ext_cont_fail_3(void)
{
    bool test_pass;

    test_pass = execute_update_obj_test(false,
                                        "updateObjExtContFail2",
                                        "\\Home Network\\Albums\\Bjork@AUDIO:999",
                                        "<dc:description>song</dc:description>",
                                        "",
                                        NULL,
                                        UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
    CU_ASSERT_EQUAL(test_pass, true);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_update_obj_tests[] =
{
    { "UpdateObject delete prop", test_update_obj_del_prop},
    { "UpdateObject add prop", test_update_obj_add_prop},
    { "UpdateObject update prop", test_update_obj_update_prop},
    { "UpdateObject param mismatch", test_update_obj_param_mismatch},
    { "UpdateObject invalid curr prop", test_update_obj_inv_cur_prop},
    { "UpdateObject invalid new prop", test_update_obj_inv_new_prop},
    { "UpdateObject invalid xml", test_update_obj_inv_xml},
    { "UpdateObject update restricted obj", test_update_obj_upd_rest_obj},
    { "UpdateObject update restricted parent obj", test_update_obj_upd_rest_parent_obj},
    { "UpdateObject update read only prop", test_update_obj_upd_read_only},
    { "UpdateObject delete read only prop", test_update_obj_del_read_only},
    { "UpdateObject delete zero inst prop", test_update_obj_del_zero_inst_prop},
    { "UpdateObject non-existent obj", test_update_obj_non_existent_obj},
    { "UpdateObject fail to get obj", test_update_obj_fail_to_get_obj},
    { "UpdateObject fail to get rest", test_update_obj_fail_to_get_restr},
    { "UpdateObject update obj start fail", test_update_obj_start_obj_fail},
    { "UpdateObject update obj commit fail", test_update_obj_commit_obj_fail},
    { "UpdateObject deleting required prop", test_update_obj_del_req_prop},
    { "UpdateObject updating multi valued prop", test_update_obj_multi_val_prop},
    { "UpdateObject deleting with curr value mismatch", test_update_obj_del_curr_val_mismatch},
    { "UpdateObject updating with curr value mismatch", test_update_obj_upd_curr_val_mismatch},
    { "UpdateObject add property with invalid value", test_update_obj_add_prop_inv_val},
    { "UpdateObject update property with invalid value", test_update_obj_upd_prop_inv_val},
    { "UpdateObject fail to update property", test_update_obj_upd_fail},
    { "UpdateObject fail to delete property", test_update_obj_del_fail},
    { "UpdateObject tag list too long", test_update_obj_list_too_long},
    { "UpdateObject empty curr and new", test_update_obj_empty_new_curr},
    { "UpdateObject curr tag not equal to new tag", test_update_obj_curr_new_not_equal},
    { "UpdateObject tags containing commas", test_update_obj_tags_with_commas},
    { "UpdateObject multiple updates", test_update_obj_multiple_updates},
    { "X_NDS_UpdateObject with valid secure key", test_update_obj_valid_secure_key},
    { "X_NDS_UpdateObject with invalid secure key 1", test_update_obj_invalid_secure_key_1},
    { "X_NDS_UpdateObject with invalid secure key 2", test_update_obj_invalid_secure_key_2},
    { "X_NDS_UpdateObject with invalid secure key 3", test_update_obj_invalid_secure_key_3},
    { "UpdateObject in external container - delete prop", test_update_obj_ext_cont_del_prop},
    { "UpdateObject in external container - invalid container", test_update_obj_ext_cont_fail_1},
    { "UpdateObject in external container - invalid prefix", test_update_obj_ext_cont_fail_2},
    { "UpdateObject in external container - invalid locator", test_update_obj_ext_cont_fail_3},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo update_obj =
{
    "UpdateObject tests",
    init_update_obj,
    term_update_obj,
    f_update_obj_tests
};

