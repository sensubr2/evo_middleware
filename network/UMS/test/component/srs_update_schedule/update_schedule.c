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
 * File :        update_schedule.c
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
#include "action_utils.h"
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
#define RES(x)      RESOURCE_ROOT "srs_update_schedule/" x

 /* define location of catalogue database */
#define CAT_DB      RESOURCE_ROOT "srs_update_schedule/update_schedule_cat.xml"

#define UPNP_ACTION_SUCCESS       0
#define UPNP_ACTION_INVALID_ARGS  402
#define UPNP_ACTION_FAILED        501
#define UPNP_ACTION_INVALID_VALUE 703
#define UPNP_ACTION_REQ_PROPERTY  708
#define UPNP_ACTION_INVALID_NEW_TAG 810
#define UPNP_ACTION_BAD_METADATA 812
#define UPNP_ACTION_PARAM_MISMATCH 813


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
        if (TH_PrepareUmsCDSConfig(RES("update_schedule_cds_config.xml"), NULL) == 0)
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

/* Carries out an update_schedule test and compares response with expected result file */
static bool execute_update_schedule_test(const char *test_name,
                                         const char *schedule_id,
                                         const char *curr_value,
                                         const char *new_value,
                                         int32_t exp_upnp_err)

{
    IXML_Document *request_doc;
    IXML_Document *response;
    int32_t upnp_err;
    SYSTEM_STATUS status;
    bool test_passed = false;

    DBG_START_TEST();

    request_doc = TH_ConstructUpdateSchedule(schedule_id, curr_value, new_value);

    if (request_doc == NULL)
    {
        CU_FAIL("TH_ConstructUpdateSchedule failed");
        DBG(("TH_ConstructUpdateSchedule failed for test %s\n", test_name));
    }
    else
    {
        IXML_Node *request;

        mock_cat_set_exp_result((uint32_t)exp_upnp_err);

        request = ixmlNode_getFirstChild((IXML_Node *)request_doc);

        status = mock_UMS_AsyncAction("X_NDS_UpdateSchedule", (IXML_Node *)request, &response, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
            DBG(("X_NDS_UpdateSchedule FAILED (status 0x%08x) for test %s\n", status, test_name));
        }
        else
        {
            if (upnp_err != exp_upnp_err)
            {
                CU_FAIL("Didn't get expected UPnP error");
                DBG(("UPnP error %u, expected %u for X_NDS_UpdateSchedule in test %s\n",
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
static void test_update_sch_del_prop(void)
{
    bool test_pass;
    struct UMS_CAT_RecSchID sch_id = {.is_signup = true,
                                      .sch_id = 24u};
    uint32_t upd_list_size = 1;
    uint8_t cur_prop_val[] = "Base Profile";
    struct UMS_CAT_Sch_Update upd_list;

    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    mock_cat_set_cbs_ret_status(&cbs_status);

    upd_list.curr_tv.ums_srs_prop_id = UMS_PROP_SRS_DES_QUALITY;
    upd_list.curr_tv.val  = cur_prop_val;

    upd_list.new_tv.ums_srs_prop_id = UMS_PROP_SRS_UNDEF;
    upd_list.new_tv.val  = NULL;

    mock_cat_set_update_sch_exp_params(&sch_id, &upd_list, upd_list_size);

    test_pass = execute_update_schedule_test("updatescheduleDelProp",
                                             "RSS:00000018",
                                             "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>",
                                             NULL,
                                             UPNP_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);

    mock_cat_free_update_sch_exp_params();

}

/* Test successful addition of a property */
static void test_update_sch_add_prop(void)
{
    bool test_pass;
    struct UMS_CAT_RecSchID sch_id = {.is_signup = false,
                                      .sch_id = 24u};
    uint32_t upd_list_size = 1;
    uint8_t new_prop_val[] = "Base Profile";
    struct UMS_CAT_Sch_Update upd_list;

    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    mock_cat_set_cbs_ret_status(&cbs_status);

    upd_list.curr_tv.ums_srs_prop_id = UMS_PROP_SRS_UNDEF;
    upd_list.curr_tv.val  = NULL;

    upd_list.new_tv.ums_srs_prop_id = UMS_PROP_SRS_DES_QUALITY;
    upd_list.new_tv.val  = new_prop_val;

    mock_cat_set_update_sch_exp_params(&sch_id, &upd_list, upd_list_size);

    test_pass = execute_update_schedule_test("updatescheduleAddProp",
                                             "RSE:00000018",
                                             NULL,
                                             "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>",
                                             UPNP_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);

    mock_cat_free_update_sch_exp_params();
}

/* Test successful update of a property */
static void test_update_sch_update_prop(void)
{
    bool test_pass;
    struct UMS_CAT_RecSchID sch_id = {.is_signup = false,
                                      .sch_id = 24u};
    uint32_t upd_list_size = 1;
    uint8_t cur_prop_val[] = "Base Profile";
    uint8_t new_prop_val[] = "Profile Level 1";
    struct UMS_CAT_Sch_Update upd_list;

    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    mock_cat_set_cbs_ret_status(&cbs_status);

    upd_list.curr_tv.ums_srs_prop_id = UMS_PROP_SRS_DES_QUALITY;
    upd_list.curr_tv.val  = cur_prop_val;

    upd_list.new_tv.ums_srs_prop_id = UMS_PROP_SRS_DES_QUALITY;
    upd_list.new_tv.val  = new_prop_val;

    mock_cat_set_update_sch_exp_params(&sch_id, &upd_list, upd_list_size);

    test_pass = execute_update_schedule_test("updateObjUpdProp",
                                             "RSE:00000018",
                                             "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>",
                                             "<srs:desiredRecordQuality>Profile Level 1</srs:desiredRecordQuality>",
                                             UPNP_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);

    mock_cat_free_update_sch_exp_params();
}


/* Test parameter mismatch where number of tag/value pairs are not equal */
static void test_update_sch_param_mismatch(void)
{
    bool test_pass;
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    mock_cat_set_cbs_ret_status(&cbs_status);

    test_pass = execute_update_schedule_test("updatescheduleParamMismatch",
                                             "RSE:00000018",
                                             "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>,",
                                             "<srs:desiredRecordQuality>Profile Level 1</srs:desiredRecordQuality>",
                                             UPNP_ACTION_PARAM_MISMATCH);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test where CurrentTagValue contains invalid property  */
static void test_update_sch_inv_cur_prop(void)
{
    bool test_pass;

    test_pass = execute_update_schedule_test("updatescheduleInvalidCurrProp",
                                             "RSE:00000018",
                                             "<dc:language>en-US</dc:language>",
                                             "<dc:language>he</dc:language>",
                                             UPNP_ACTION_BAD_METADATA);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test where NewTagValue contains invalid property  */
static void test_update_sch_inv_new_prop(void)
{
    bool test_pass;

    test_pass = execute_update_schedule_test("updatescheduleInvalidNewProp",
                                             "RSE:00000018",
                                             "",
                                             "<dc:language>he</dc:language>",
                                             UPNP_ACTION_BAD_METADATA);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test where CurrentTagValue contains invalid XML */
static void test_update_sch_inv_xml(void)
{
    bool test_pass;
    test_pass = execute_update_schedule_test("updatescheduleInvalidXml",
                                             "RSE:00000018",
                                             "<srs:desiredRecordQuality>Base Profile</srs:desiredR",
                                             "<srs:desiredRecordQuality>Profile Level 1</srs:desiredRecordQuality>",
                                             UPNP_ACTION_BAD_METADATA);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test where Zero properties are updatabale */
static void test_update_sch_zero_props(void)
{
    bool test_pass;

    mock_cat_set_zero_updatable_props(true);

    test_pass = execute_update_schedule_test("updatescheduleZeroProps",
                                             "RSE:00000018",
                                             "<srs:desiredRecordQuality>Base Profile</srs:desiredR",
                                             "<srs:desiredRecordQuality>Profile Level 1</srs:desiredRecordQuality>",
                                             UPNP_ACTION_INVALID_ARGS);
    CU_ASSERT_EQUAL(test_pass, true);

    mock_cat_set_zero_updatable_props(false);
}

/* Test updating a property where the client callback has failed */
static void test_update_sch_client_cb_failed(void)
{
    bool test_pass;
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.update_schedule_status  = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    test_pass = execute_update_schedule_test("updateschedulecallbackfail",
                                             "RSE:00000018",
                                             "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>",
                                             "<srs:desiredRecordQuality>Profile Level 1</srs:desiredRecordQuality>",
                                             UPNP_ACTION_FAILED);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating a property where the client notifies failed */
static void test_update_sch_client_notify_failed(void)
{
    bool test_pass;
    struct UMS_CAT_RecSchID sch_id = {.is_signup = false,
                                      .sch_id = 24u};
    uint32_t upd_list_size = 1;
    uint8_t cur_prop_val[] = "Base Profile";
    uint8_t new_prop_val[] = "Profile Level 1";
    struct UMS_CAT_Sch_Update upd_list;

    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    mock_cat_set_cbs_ret_status(&cbs_status);

    upd_list.curr_tv.ums_srs_prop_id = UMS_PROP_SRS_DES_QUALITY;
    upd_list.curr_tv.val  = cur_prop_val;

    upd_list.new_tv.ums_srs_prop_id = UMS_PROP_SRS_DES_QUALITY;
    upd_list.new_tv.val  = new_prop_val;

    mock_cat_set_update_sch_exp_params(&sch_id, &upd_list, upd_list_size);

    test_pass = execute_update_schedule_test("updatescheduleClientnotifyfail",
                                             "RSE:00000018",
                                             "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>",
                                             "<srs:desiredRecordQuality>Profile Level 1</srs:desiredRecordQuality>",
                                             UPNP_ACTION_FAILED);
    mock_cat_free_update_sch_exp_params();

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating where the tag list is too long */
static void test_update_sch_list_too_long(void)
{
    bool test_pass;
    test_pass = execute_update_schedule_test("updateSchListTooLong",
                                        "RSE:00000018",
                                        "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>,"
                                        "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>,"
                                        "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>,"
                                        "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>,"
                                        "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>,"
                                        "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>",
                                        ",,,,,",
                                        UPNP_ACTION_INVALID_ARGS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating where both lists are empty */
static void test_update_sch_empty_new_curr(void)
{
    bool test_pass;


    test_pass = execute_update_schedule_test("updateSchListEmptyNewCurr",
                                             "RSE:00000018",
                                             "",
                                             "",
                                             UPNP_ACTION_BAD_METADATA);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating where current and new tag names do not match */
static void test_update_sch_curr_new_not_equal(void)
{
    bool test_pass;

    test_pass = execute_update_schedule_test("updateSchCurrNewNotEqual",
                                             "RSE:00000018",
                                             "<srs:desiredRecordQuality>Base Profile</srs:desiredRecordQuality>",
                                             "<srs:priority>1</srs:priority>",
                                             UPNP_ACTION_INVALID_NEW_TAG);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating where tag values contain escaped commas */
static void test_update_sch_tags_with_commas(void)
{
    bool test_pass;
    struct UMS_CAT_RecSchID sch_id = {.is_signup = false,
                                      .sch_id = 24u};
    uint32_t upd_list_size = 1;
    uint8_t cur_prop_val[] = "Base Profile, Profile 5";
    uint8_t new_prop_val[] = "Base Profile, Profile 6";
    struct UMS_CAT_Sch_Update upd_list;

    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    mock_cat_set_cbs_ret_status(&cbs_status);

    upd_list.curr_tv.ums_srs_prop_id = UMS_PROP_SRS_DES_QUALITY;
    upd_list.curr_tv.val  = cur_prop_val;

    upd_list.new_tv.ums_srs_prop_id = UMS_PROP_SRS_DES_QUALITY;
    upd_list.new_tv.val  = new_prop_val;

    mock_cat_set_update_sch_exp_params(&sch_id, &upd_list, upd_list_size);

    test_pass = execute_update_schedule_test("updateObjTagsWithCommas",
                                             "RSE:00000018",
                                             "<srs:desiredRecordQuality>Base Profile\\, Profile 5</srs:desiredRecordQuality>",
                                             "<srs:desiredRecordQuality>Base Profile\\, Profile 6</srs:desiredRecordQuality>",
                                             UPNP_ACTION_SUCCESS);

    mock_cat_free_update_sch_exp_params();

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test updating where there are multiple updates i.e. add, delete and update
 * performed simultaneously */
static void test_update_sch_multiple_updates(void)
{
    bool test_pass;
    struct UMS_CAT_Sch_Update upd_list[3];

    struct UMS_CAT_RecSchID sch_id = {.is_signup = false,
                                      .sch_id = 24u};
    uint32_t upd_list_size = 3;
    uint8_t cur_prop_val1[] = "Profile 5";
    uint8_t *new_prop_val1 = NULL;

    uint8_t cur_prop_val2[] = "SHOW";
    uint8_t new_prop_val2[] = "SERIES";

    uint8_t *cur_prop_val3 = NULL;
    uint8_t new_prop_val3[] = "DELETE";

    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    mock_cat_set_cbs_ret_status(&cbs_status);

    upd_list[0].curr_tv.ums_srs_prop_id = UMS_PROP_SRS_DES_QUALITY;
    upd_list[0].curr_tv.val  = cur_prop_val1;

    upd_list[0].new_tv.ums_srs_prop_id = UMS_PROP_SRS_UNDEF;
    upd_list[0].new_tv.val  = new_prop_val1;

    upd_list[1].curr_tv.ums_srs_prop_id = UMS_PROP_SRS_RECURRENCE;
    upd_list[1].curr_tv.val  = cur_prop_val2;

    upd_list[1].new_tv.ums_srs_prop_id = UMS_PROP_SRS_RECURRENCE;
    upd_list[1].new_tv.val  = new_prop_val2;

    upd_list[2].curr_tv.ums_srs_prop_id = UMS_PROP_SRS_UNDEF;
    upd_list[2].curr_tv.val  = cur_prop_val3;

    upd_list[2].new_tv.ums_srs_prop_id = UMS_PROP_SRS_BOOKING_SAVE_OPTION;
    upd_list[2].new_tv.val  = new_prop_val3;

    mock_cat_set_update_sch_exp_params(&sch_id, upd_list, upd_list_size);

    test_pass = execute_update_schedule_test("updateObjMultipleUpdates",
                                             "RSE:00000018",
                                             "<srs:desiredRecordQuality>Profile 5</srs:desiredRecordQuality>,<vx:X_recurrance>SHOW</vx:X_recurrance>,",
                                             ",<vx:X_recurrance>SERIES</vx:X_recurrance>,<vx:X_bookingSaveOption>DELETE</vx:X_bookingSaveOption>",
                                             UPNP_ACTION_SUCCESS);
    mock_cat_free_update_sch_exp_params();

    CU_ASSERT_EQUAL(test_pass, true);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_update_sch_tests[] =
{
    { "X_NDS_UpdateSchedule delete prop", test_update_sch_del_prop},
    { "X_NDS_UpdateSchedule add prop", test_update_sch_add_prop},
    { "X_NDS_UpdateSchedule update prop", test_update_sch_update_prop},
    { "X_NDS_UpdateSchedule param mismatch", test_update_sch_param_mismatch},
    { "X_NDS_UpdateSchedule invalid curr prop", test_update_sch_inv_cur_prop},
    { "X_NDS_UpdateSchedule invalid new prop", test_update_sch_inv_new_prop},
    { "X_NDS_UpdateSchedule invalid xml", test_update_sch_inv_xml},
    { "X_NDS_UpdateSchedule no properties supported", test_update_sch_zero_props},
    { "X_NDS_UpdateSchedule client callback fail", test_update_sch_client_cb_failed},
    { "X_NDS_UpdateSchedule client notifies failure", test_update_sch_client_notify_failed},
    { "X_NDS_UpdateSchedule tag list too long", test_update_sch_list_too_long},
    { "X_NDS_UpdateSchedule empty curr and new", test_update_sch_empty_new_curr},
    { "X_NDS_UpdateSchedule curr tag not equal to new tag", test_update_sch_curr_new_not_equal},
    { "X_NDS_UpdateSchedule tags containing commas", test_update_sch_tags_with_commas},
    { "X_NDS_UpdateSchedule multiple updates", test_update_sch_multiple_updates},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo srs_update_schedule =
{
    "SRS X_NDS_UpdateSchedule tests",
    init_tests,
    term_tests,
    f_update_sch_tests
};

