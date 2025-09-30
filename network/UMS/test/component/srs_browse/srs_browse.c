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
 * File :        sre_browse.c
 * Description : This file contains the get/browse recordSchedule test suite.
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
#include "cds_action_support.h"

/* define location of test directory/files */
#define RES(x)      RESOURCE_ROOT "srs_browse/" x

/* define location of catalogue database */
#define CAT_DB      RESOURCE_ROOT "srs_browse/srs_browse_cat.xml"

#define UPNP_ACTION_SUCCESS       0
#define UPNP_ACTION_INVALID       401
#define UPNP_ACTION_INVALID_ARGS  402
#define UPNP_ACTION_FAILED        501
#define UPNP_ACTION_INVALID_VALUE 703
#define UPNP_ACTION_INVALID_RS    704
#define UPNP_ACTION_REQ_PROPERTY  708
#define UPNP_ACTION_INVALID_RT    713

static const char *f_esc_map[2] = { "Result", "cdsReference" };

static const char *f_get_rec_sched = "GetRecordSchedule";
static const char *f_browse_rec_sched = "BrowseRecordSchedules";
static const char *f_get_rec_task = "GetRecordTask";
static const char *f_browse_rec_task = "BrowseRecordTasks";

/* Initialises CDS, SRS and CAT mocks ready for tests. */
static int init_tests(void)
{
    int rc = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (TH_PrepareUmsCDSConfig(RES("srs_browse_cds_config.xml"), NULL) == 0)
        {
            if (TH_PrepareUmsCDSDb(RES("srs_browse_cds_db.xml")) == 0)
            {
                if (UMS_CDS_StartService() == UMS_CDS_STATUS_OK)
                {
                    if (UMS_SRS_Init() == UMS_SRS_STATUS_OK)
                    {
                        if (mock_cat_init(CAT_DB) == 0)
                        {
                            struct cat_cbs_ret_status cat_cbs_status;
                            uint32_t epg_container_id;
                            uint32_t services_container_id;
                            uint32_t bookings_container_id;
                            uint32_t rev_buff_container_id;
                            bool st = true;

                            mock_cat_get_cbs_ret_status_ok(&cat_cbs_status);
                            mock_cat_set_cbs_ret_status(&cat_cbs_status);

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
                            (void)UMS_SRS_Term();
                        }
                    }

                    if (rc == 1)
                    {
                        (void)UMS_CDS_StopService();
                    }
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

/* Terminates CDS, SRS and CAT mocks. */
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

/* Runs a browse record schedule test.
 * is_get_req is true for GetRecordSchedule else false for BrowseRecordSchedule.
 * exp_upnp_err is the overall expected upnp error.
 */
static bool run_browse_test(const char *test_name,
                            const char *action_name,
                            uint32_t exp_upnp_err)
{
    bool test_passed = false;
    int err = 0;
    struct testdata t_req;
    struct testdata t_resp;
    struct cat_cbs_ret_status cbs_status;
    DBG_START_TEST();

    t_req.doc = NULL;
    t_resp.doc = NULL;

    err = TH_GetReqTD("srs_browse",
                      test_name,
                      action_name,
                      &t_req);

    if (err == 0)
    {
        if (exp_upnp_err == UPNP_ACTION_SUCCESS)
        {
            err = TH_GetRespTD("srs_browse",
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
                        if (compareNodes_debug("srs_browse", test_name,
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

    /* restore to all OK for next test */
    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    mock_cat_set_cbs_ret_status(&cbs_status);

    return test_passed;
}

/************************/
/* RecordSchedule tests */
/************************/

/* GetRecordSchedule with empty filter - only required properties should be returned */
static void test_get_rec_sch_empty_filter(void)
{
    CU_ASSERT(run_browse_test("get_rec_sch_e_01",
                              f_get_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* GetRecordSchedule with all filter - all properties should be returned */
static void test_get_rec_sch_all_filter(void)
{
    CU_ASSERT(run_browse_test("get_rec_sch_e_02",
                              f_get_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* GetRecordSchedule with filter = "srs:*" - only all srs properties should be returned */
static void test_get_rec_sch_ns_filter(void)
{
    CU_ASSERT(run_browse_test("get_rec_sch_e_03",
                              f_get_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* GetRecordSchedule with property filter = "srs:desiredRecordQuality,upnp:channelNr" */
static void test_get_rec_sch_prop_filter(void)
{
    CU_ASSERT(run_browse_test("get_rec_sch_e_04",
                              f_get_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* GetRecordSchedule with invalid filter = "*:*:*" */
static void test_get_rec_sch_invalid_filter(void)
{
    CU_ASSERT(run_browse_test("get_rec_sch_e_05",
                              f_get_rec_sched,
                              UPNP_ACTION_INVALID_ARGS));
}

/* GetRecordSchedule v1 */
static void test_get_rec_sch_v1(void)
{
    CU_ASSERT(run_browse_test("get_rec_sch_e_v1",
                              f_get_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* GetRecordSchedule v3 */
static void test_get_rec_sch_v3(void)
{
    CU_ASSERT(run_browse_test("get_rec_sch_e_v3",
                              f_get_rec_sched,
                              UPNP_ACTION_INVALID));
}

/* GetRecordSchedule with invalid recordSchedule id i.e. booking does not exist */
static void test_get_rec_sch_invalid_id(void)
{
    CU_ASSERT(run_browse_test("get_rec_sch_e_06",
                              f_get_rec_sched,
                              UPNP_ACTION_INVALID_RS));
}

/* GetRecordSchedule with invalid recordSchedule id format */
static void test_get_rec_sch_invalid_fmt(void)
{
    CU_ASSERT(run_browse_test("get_rec_sch_e_07",
                              f_get_rec_sched,
                              UPNP_ACTION_INVALID_RS));
}

/* GetRecordSchedule when CDS event no longer exists - checks that response is
*  still generated but without cdsReference */
static void test_get_rec_sch_event_no_longer_exists(void)
{
    TH_Set_TestCase_id(1u);

    CU_ASSERT(run_browse_test("get_rec_sch_e_08",
                              f_get_rec_sched,
                              UPNP_ACTION_SUCCESS));

    /* clear test case ready for next test */
    TH_Set_TestCase_id(0u);
}

/* GetRecordSchedule for a signup with empty filter - only required properties
 * should be returned  */
static void test_get_rec_sch_signup_empty_filter(void)
{
    CU_ASSERT(run_browse_test("get_rec_sch_s_01",
                              f_get_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* GetRecordSchedule for a signup with all filter - all properties should be returned */
static void test_get_rec_sch_signup_all_filter(void)
{
    CU_ASSERT(run_browse_test("get_rec_sch_s_02",
                              f_get_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* BrowseRecordSchedules returning everything with empty filter */
static void test_browse_rec_sch_all(void)
{
    CU_ASSERT(run_browse_test("browse_rec_sch_01",
                              f_browse_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* BrowseRecordSchedules with an offset into signups (RSS) */
static void test_browse_rec_sch_subset_1(void)
{
    CU_ASSERT(run_browse_test("browse_rec_sch_02",
                              f_browse_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* BrowseRecordSchedules with an offset into bookings (RSE) i.e. skipping signups */
static void test_browse_rec_sch_subset_2(void)
{
    CU_ASSERT(run_browse_test("browse_rec_sch_03",
                              f_browse_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* BrowseRecordSchedules getting a subset by using RequestedCount */
static void test_browse_rec_sch_subset_3(void)
{
    CU_ASSERT(run_browse_test("browse_rec_sch_04",
                              f_browse_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* BrowseRecordSchedules with an offset past the end of the list */
static void test_browse_rec_sch_past_end(void)
{
    CU_ASSERT(run_browse_test("browse_rec_sch_05",
                              f_browse_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* BrowseRecordSchedules with all filter *:* so results should contain cdsReference */
static void test_browse_rec_sch_all_filter(void)
{
    CU_ASSERT(run_browse_test("browse_rec_sch_06",
                              f_browse_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* BrowseRecordSchedules with negative StartingIndex */
static void test_browse_rec_sch_negative_start_index(void)
{
    CU_ASSERT(run_browse_test("browse_rec_sch_07",
                              f_browse_rec_sched,
                              UPNP_ACTION_INVALID_ARGS));
}

/* BrowseRecordSchedules with negative RequestedCount */
static void test_browse_rec_sch_negative_req_count(void)
{
    CU_ASSERT(run_browse_test("browse_rec_sch_08",
                              f_browse_rec_sched,
                              UPNP_ACTION_INVALID_ARGS));
}

/* BrowseRecordSchedules - get booking info cb fails */
static void test_get_rec_sch_cb_fail_1(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_booking_info_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("get_rec_sch_e_01",
                              f_get_rec_sched,
                              UPNP_ACTION_FAILED));
}

/* BrowseRecordSchedules - get booking info cb fails with booking not found */
static void test_get_rec_sch_cb_fail_2(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_booking_info_status = UMS_CAT_STATUS_BOOKING_NOT_FOUND;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("get_rec_sch_e_01",
                              f_get_rec_sched,
                              UPNP_ACTION_INVALID_RS));
}

/* BrowseRecordSchedules - get signup info cb fails */
static void test_get_rec_sch_cb_fail_3(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_signup_info_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("get_rec_sch_s_01",
                              f_get_rec_sched,
                              UPNP_ACTION_FAILED));
}

/* BrowseRecordSchedules - get signup info cb fails with signup not found */
static void test_get_rec_sch_cb_fail_4(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_signup_info_status = UMS_CAT_STATUS_SIGNUP_NOT_FOUND;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("get_rec_sch_s_01",
                              f_get_rec_sched,
                              UPNP_ACTION_INVALID_RS));
}

/* BrowseRecordSchedules - get bookings list cb fails */
static void test_get_rec_sch_cb_fail_5(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_bookings_list_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("browse_rec_sch_01",
                              f_browse_rec_sched,
                              UPNP_ACTION_FAILED));
}

/* BrowseRecordSchedules - get signups list cb fails */
static void test_get_rec_sch_cb_fail_6(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_signups_list_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("browse_rec_sch_01",
                              f_browse_rec_sched,
                              UPNP_ACTION_FAILED));
}

/* BrowseRecordSchedules - get booking id from list cb fails */
static void test_get_rec_sch_cb_fail_7(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_booking_id_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("browse_rec_sch_01",
                              f_browse_rec_sched,
                              UPNP_ACTION_FAILED));
}

/* BrowseRecordSchedules - get signup id from list cb fails */
static void test_get_rec_sch_cb_fail_8(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_signup_id_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("browse_rec_sch_01",
                              f_browse_rec_sched,
                              UPNP_ACTION_FAILED));
}

/* BrowseRecordSchedules - free booking cb fails - should still pass */
static void test_get_rec_sch_cb_fail_9(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.free_booking_info_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("browse_rec_sch_01",
                              f_browse_rec_sched,
                              UPNP_ACTION_SUCCESS));
}

/* BrowseRecordSchedules - free signup info cb fails - should still pass */
static void test_get_rec_sch_cb_fail_10(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.free_signup_info_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("browse_rec_sch_01",
                              f_browse_rec_sched,
                              UPNP_ACTION_SUCCESS));
}


/********************/
/* RecordTask tests */
/********************/

/* GetRecordTask with empty filter - only required properties should be returned */
static void test_get_record_task_empty_filter(void)
{
    CU_ASSERT(run_browse_test("get_rec_task_01",
                              f_get_rec_task,
                              UPNP_ACTION_SUCCESS));
}

/* GetRecordTask with all filter - all properties should be returned */
static void test_get_record_task_all_filter(void)
{
    CU_ASSERT(run_browse_test("get_rec_task_02",
                              f_get_rec_task,
                              UPNP_ACTION_SUCCESS));
}

/* GetRecordTask with filter = "srs:*" - only all srs properties should be returned */
static void test_get_record_task_ns_filter(void)
{
    CU_ASSERT(run_browse_test("get_rec_task_03",
                              f_get_rec_task,
                              UPNP_ACTION_SUCCESS));
}

/* GetRecordTask with filter = "srs:taskDurationLimit@effect,dc:*" */
static void test_get_record_task_prop_filter(void)
{
    CU_ASSERT(run_browse_test("get_rec_task_04",
                              f_get_rec_task,
                              UPNP_ACTION_SUCCESS));
}

/* Tests GetRecordTask with invalid booking id i.e. booking does not exist */
static void test_get_record_task_invalid_booking_id(void)
{
    CU_ASSERT(run_browse_test("get_rec_task_05",
                              f_get_rec_task,
                              UPNP_ACTION_INVALID_RT));
}

/* Tests GetRecordTask with booking id with invalid format */
static void test_get_record_task_inv_fmt_booking_id(void)
{
    CU_ASSERT(run_browse_test("get_rec_task_06",
                              f_get_rec_task,
                              UPNP_ACTION_INVALID_RT));
}

/* Tests valid GetRecordTask with invalid filter = "*:*:*" */
static void test_get_record_task_invalid_filter(void)
{
    CU_ASSERT(run_browse_test("get_rec_task_07",
                              f_get_rec_task,
                              UPNP_ACTION_INVALID_ARGS));
}

/* Tests valid GetRecordTask v1 */
static void test_get_record_task_v1(void)
{
    CU_ASSERT(run_browse_test("get_rec_task_v1",
                              f_get_rec_task,
                              UPNP_ACTION_SUCCESS));
}

/* Tests invalid GetRecordTask v3 */
static void test_get_record_task_v3(void)
{
    CU_ASSERT(run_browse_test("get_rec_task_v3",
                              f_get_rec_task,
                              UPNP_ACTION_INVALID));
}

/* Tests browse on single booking i.e. RSE:xxx */
static void test_browse_record_tasks_single_booking(void)
{
    CU_ASSERT(run_browse_test("browse_rec_tasks_01",
                              f_browse_rec_task,
                              UPNP_ACTION_SUCCESS));
}

/* Tests browse on a signup i.e. RSS:xxx */
static void test_browse_record_tasks_signup(void)
{
    CU_ASSERT(run_browse_test("browse_rec_tasks_02",
                              f_browse_rec_task,
                              UPNP_ACTION_SUCCESS));
}

/* Tests browse with no RS ID specified i.e. get all bookings */
static void test_browse_record_tasks_all_bookings(void)
{
    CU_ASSERT(run_browse_test("browse_rec_tasks_03",
                              f_browse_rec_task,
                              UPNP_ACTION_SUCCESS));
}

/* Tests browse of a subset i.e. StartingIndex & RequestedCount of bookings */
static void test_browse_record_tasks_subset_of_bookings(void)
{
    CU_ASSERT(run_browse_test("browse_rec_tasks_04",
                              f_browse_rec_task,
                              UPNP_ACTION_SUCCESS));
}

/* Tests browse of a signup that has no bookings */
static void test_browse_record_tasks_signup_no_bookings(void)
{
    CU_ASSERT(run_browse_test("browse_rec_tasks_05",
                              f_browse_rec_task,
                              UPNP_ACTION_SUCCESS));
}

/* Tests browse of an invalid RSE:xxx */
static void test_browse_record_tasks_invalid_booking_id(void)
{
    CU_ASSERT(run_browse_test("browse_rec_tasks_06",
                              f_browse_rec_task,
                              UPNP_ACTION_INVALID_RS));
}

/* Tests browse of an invalid RSS:xxx */
static void test_browse_record_tasks_invalid_booking_id_2(void)
{
    CU_ASSERT(run_browse_test("browse_rec_tasks_07",
                              f_browse_rec_task,
                              UPNP_ACTION_INVALID_RS));
}

/* Tests browse with an invalid RecSched id format */
static void test_browse_record_tasks_invalid_signup_id(void)
{
    CU_ASSERT(run_browse_test("browse_rec_tasks_08",
                              f_browse_rec_task,
                              UPNP_ACTION_INVALID_RS));
}

/* Tests browse with negative StartingIndex */
static void test_browse_record_tasks_negative_start_index(void)
{
    CU_ASSERT(run_browse_test("browse_rec_tasks_09",
                              f_browse_rec_task,
                              UPNP_ACTION_INVALID_ARGS));
}

/* Tests browse with negative RequestedCount */
static void test_browse_record_tasks_negative_req_count(void)
{
    CU_ASSERT(run_browse_test("browse_rec_tasks_10",
                              f_browse_rec_task,
                              UPNP_ACTION_INVALID_ARGS));
}

/* BrowseRecordTaks - get bookings list cb fails */
static void test_browse_rec_task_cb_fail_1(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_bookings_list_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("browse_rec_tasks_03",
                              f_browse_rec_task,
                              UPNP_ACTION_FAILED));
}

/* BrowseRecordTaks - free list fails */
static void test_browse_rec_task_cb_fail_2(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.free_list_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    /* Still succeeds - just freeing of list failed */
    CU_ASSERT(run_browse_test("browse_rec_tasks_03",
                              f_browse_rec_task,
                              UPNP_ACTION_SUCCESS));
}

/* BrowseRecordTaks - get booking id from list fails */
static void test_browse_rec_task_cb_fail_3(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_booking_id_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("browse_rec_tasks_03",
                              f_browse_rec_task,
                              UPNP_ACTION_FAILED));
}

/* BrowseRecordTaks - get bookings in signup fails */
static void test_browse_rec_task_cb_fail_4(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_bookings_in_signup_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("browse_rec_tasks_02",
                              f_browse_rec_task,
                              UPNP_ACTION_FAILED));
}

/* BrowseRecordTaks - free bookings in signup fails */
static void test_browse_rec_task_cb_fail_5(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.free_bookings_in_signup_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    /* Still succeeds - just freeing of bookings failed */
    CU_ASSERT(run_browse_test("browse_rec_tasks_02",
                              f_browse_rec_task,
                              UPNP_ACTION_SUCCESS));
}

/* BrowseRecordTaks - get booking info fails */
static void test_browse_rec_task_cb_fail_6(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.get_booking_info_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    CU_ASSERT(run_browse_test("browse_rec_tasks_02",
                              f_browse_rec_task,
                              UPNP_ACTION_FAILED));
}

/* BrowseRecordTaks - free booking info fails */
static void test_browse_rec_task_cb_fail_7(void)
{
    struct cat_cbs_ret_status cbs_status;

    mock_cat_get_cbs_ret_status_ok(&cbs_status);
    cbs_status.free_booking_info_status = UMS_CAT_STATUS_FAILED;
    mock_cat_set_cbs_ret_status(&cbs_status);

    /* Still succeeds - just freeing of booking info failed */
    CU_ASSERT(run_browse_test("browse_rec_tasks_02",
                              f_browse_rec_task,
                              UPNP_ACTION_SUCCESS));
}


/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_srs_browse_tests[] =
{
    /* RecordSchedule tests */
    { "GetRecordSchedule filter=\"\"", test_get_rec_sch_empty_filter},
    { "GetRecordSchedule filter=\"*:*\"", test_get_rec_sch_all_filter},
    { "GetRecordSchedule filter=\"srs:*\"", test_get_rec_sch_ns_filter},
    { "GetRecordSchedule filter=\"srs:desiredRecordQuality,upnp:channelNr\"",
      test_get_rec_sch_prop_filter},
    { "GetRecordSchedule with invalid filter=\"*:*:*\"", test_get_rec_sch_invalid_filter},
    { "GetRecordSchedule v1", test_get_rec_sch_v1},
    { "GetRecordSchedule v3", test_get_rec_sch_v3},
    { "GetRecordSchedule invalid RS id - invalid booking", test_get_rec_sch_invalid_id},
    { "GetRecordSchedule invalid RS id - invalid format", test_get_rec_sch_invalid_fmt},
    { "GetRecordSchedule event no longer exists", test_get_rec_sch_event_no_longer_exists},
    { "GetRecordSchedule signup filter=\"\"", test_get_rec_sch_signup_empty_filter},
    { "GetRecordSchedule signup filter=\"*:*\"", test_get_rec_sch_signup_all_filter},
    { "BrowseRecordSchedules all", test_browse_rec_sch_all},
    { "BrowseRecordSchedules subset 1", test_browse_rec_sch_subset_1},
    { "BrowseRecordSchedules subset 2", test_browse_rec_sch_subset_2},
    { "BrowseRecordSchedules subset 3", test_browse_rec_sch_subset_3},
    { "BrowseRecordSchedules past end", test_browse_rec_sch_past_end},
    { "BrowseRecordSchedules filter=\"*:*\"", test_browse_rec_sch_all_filter},
    { "BrowseRecordSchedules negative StartingIndex", test_browse_rec_sch_negative_start_index},
    { "BrowseRecordSchedules negative RequestedCount", test_browse_rec_sch_negative_req_count},

    /* The following test what happens when UMS client callbacks return failure*/
    { "BrowseRecordSchedules callback failure 1", test_get_rec_sch_cb_fail_1},
    { "BrowseRecordSchedules callback failure 2", test_get_rec_sch_cb_fail_2},
    { "BrowseRecordSchedules callback failure 3", test_get_rec_sch_cb_fail_3},
    { "BrowseRecordSchedules callback failure 4", test_get_rec_sch_cb_fail_4},
    { "BrowseRecordSchedules callback failure 5", test_get_rec_sch_cb_fail_5},
    { "BrowseRecordSchedules callback failure 6", test_get_rec_sch_cb_fail_6},
    { "BrowseRecordSchedules callback failure 7", test_get_rec_sch_cb_fail_7},
    { "BrowseRecordSchedules callback failure 8", test_get_rec_sch_cb_fail_8},
    { "BrowseRecordSchedules callback failure 9", test_get_rec_sch_cb_fail_9},
    { "BrowseRecordSchedules callback failure 10", test_get_rec_sch_cb_fail_10},

    /* RecordTask tests */
    { "GetRecordTask filter=\"\"", test_get_record_task_empty_filter},
    { "GetRecordTask filter=\"*:*\"", test_get_record_task_all_filter},
    { "GetRecordTask filter=\"srs:*\"", test_get_record_task_ns_filter},
    { "GetRecordTask filter=\"srs:taskDurationLimit@effect,dc:*\"",
      test_get_record_task_prop_filter},
    { "GetRecordTask invalid booking id", test_get_record_task_invalid_booking_id},
    { "GetRecordTask booking id with invalid format", test_get_record_task_inv_fmt_booking_id},
    { "GetRecordTask invalid filter=\"*:*:*\"", test_get_record_task_invalid_filter},
    { "GetRecordTask v1", test_get_record_task_v1},
    { "GetRecordTask v3", test_get_record_task_v3},
    { "BrowseRecordTasks single booking", test_browse_record_tasks_single_booking},
    { "BrowseRecordTasks signup", test_browse_record_tasks_signup},
    { "BrowseRecordTasks all bookings", test_browse_record_tasks_all_bookings},
    { "BrowseRecordTasks subset of bookings", test_browse_record_tasks_subset_of_bookings},
    { "BrowseRecordTasks signup with no bookings", test_browse_record_tasks_signup_no_bookings},
    { "BrowseRecordTasks invalid booking id", test_browse_record_tasks_invalid_booking_id},
    { "BrowseRecordTasks invalid booking id 2", test_browse_record_tasks_invalid_booking_id_2},
    { "BrowseRecordTasks invalid signup id", test_browse_record_tasks_invalid_signup_id},
    { "BrowseRecordTasks negative StartingIndex", test_browse_record_tasks_negative_start_index},
    { "BrowseRecordTasks negative RequestedCount", test_browse_record_tasks_negative_req_count},

    /* The following test what happens when UMS client callbacks return failure*/
    { "BrowseRecordTasks callback failure 1", test_browse_rec_task_cb_fail_1},
    { "BrowseRecordTasks callback failure 2", test_browse_rec_task_cb_fail_2},
    { "BrowseRecordTasks callback failure 3", test_browse_rec_task_cb_fail_3},
    { "BrowseRecordTasks callback failure 4", test_browse_rec_task_cb_fail_4},
    { "BrowseRecordTasks callback failure 5", test_browse_rec_task_cb_fail_5},
    { "BrowseRecordTasks callback failure 6", test_browse_rec_task_cb_fail_6},
    { "BrowseRecordTasks callback failure 7", test_browse_rec_task_cb_fail_7},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo srs_browse_rec_sched =
{
    "Browse/Get RecordSchedule tests",
    init_tests,
    term_tests,
    f_srs_browse_tests
};

