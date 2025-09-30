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

/* UPnP error codes */

#define UPNP_SOAP_E_ACTION_SUCCESS          0
#define UPNP_SOAP_E_INVALID_ARGS            402
#define UPNP_SOAP_E_ACTION_FAILED           501
#define UPNP_SOAP_E_CDS_SEARCH_CRIT_INVALID 708
#define UPNP_SOAP_E_CDS_SORT_CRIT_INVALID   709
#define UPNP_SOAP_E_CDS_INVALID_CONTAINER   710

#define RES(x) RESOURCE_ROOT "search/" x


static char *f_exp_search_criteria = "";

static struct UMS_CDS_SortCriteria f_sort_criteria;

static const char *f_esc_map[] = { "Result" };

static void search_criteria_validate(const UMS_String search_criteria)
{
    if (search_criteria == NULL)
    {
        CU_FAIL("NULL search criteria");
    }
    else
    {
        CU_ASSERT_EQUAL(strcmp((const char *)search_criteria, f_exp_search_criteria), 0);
    }
}

static void sort_criteria_validate(const struct UMS_CDS_SortCriteria *sort_criteria)
{
    uint32_t indx;

    CU_ASSERT_EQUAL_FATAL(sort_criteria->num_criterion,
                          f_sort_criteria.num_criterion);

    for (indx = 0u; indx < sort_criteria->num_criterion; indx++)
    {
        CU_ASSERT_EQUAL_FATAL(sort_criteria->criterion[indx].ascending,
                              f_sort_criteria.criterion[indx].ascending);
        CU_ASSERT_EQUAL_FATAL(sort_criteria->criterion[indx].ums_prop_id,
                              f_sort_criteria.criterion[indx].ums_prop_id);
    }
}


/* Initialises the test suite */
static int init_search(void)
{
    int rc;

    DBG_START_SUITE();

    rc = set_profile(DEFAULT_CFG);

    if (rc == 0)
    {
        mock_ssm_upnp_init();

        mock_ssm_upnp_start_stop(true);

        rc = TH_PrepareUmsCDSConfig(RES("search_config.xml"), NULL);

        if (rc == 0)
        {
            rc = TH_PrepareUmsCDSDb(RES("search_db.xml"));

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
static int term_search(void)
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

/* Carries out a search test and compares response with expected result file */
static bool execute_search_test(const char *test_name,
                                const char *cont_id,
                                const char *filter,
                                const char *sort_crit,
                                const char *search_criteria,
                                uint32_t starting_index,
                                uint32_t requested_count,
                                int32_t expected_upnp_err)

{
    IXML_Document *request_doc;
    IXML_Document *response;
    int32_t upnp_err;
    SYSTEM_STATUS status;
    bool test_passed = false;

    request_doc = TH_ConstructSearch(cont_id,
                                     search_criteria,
                                     filter,
                                     sort_crit,
                                     starting_index,
                                     requested_count);

    if (request_doc == NULL)
    {
        CU_FAIL("TH_ConstructSearch failed");
        DBG(("TH_ConstructSearch failed for test %s\n", test_name));
    }
    else
    {
        IXML_Node *request;

        request = ixmlNode_getFirstChild((IXML_Node *)request_doc);

        status = mock_UMS_AsyncAction("Search", (IXML_Node *)request, &response, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
            DBG(("Search FAILED (status 0x%08x) for test %s\n", status, test_name));
        }
        else
        {
            if (upnp_err != expected_upnp_err)
            {
                DBG(("upnp ERROR 0x%08x for Search in test %s\n", upnp_err, test_name));
                CU_FAIL("Didn't get the expected upnp ERROR");
            }
            else
            {

                if (upnp_err != UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    /* we got the expected UPnP error. It's not success so
                     * nothing else to check. */
                    test_passed = true;
                }
                else
                {
                    IXML_Node *result_node = ixmlNode_getFirstChild(
                                                                (IXML_Node *)response);
                    if (result_node == NULL)
                    {
                        CU_FAIL("result_node == NULL");
                        DBG(("result_node == NULL for Search in test %s\n", test_name));
                    }
                    else
                    {
                        struct testdata t;

                        if (TH_GetRespTD("search",
                                         test_name,
                                         "Search",
                                         &t,
                                         f_esc_map,
                                         ARRAY_SIZE(f_esc_map)) == 0)
                        {
                            if(compareNodes_debug("search", test_name,
                                                  result_node, t.node) == 0)
                            {
                                test_passed = true;
                            }
                            else
                            {
                                CU_FAIL("compareNodes(result_node, expected) != 0");
                                DBG(("compareNodes(result_node, expected) != 0"
                                     " for search in test %s\n", test_name));
                            }

                            TH_FreeTD(&t);
                        }
                    }

                    ixmlDocument_free(response);
                }
            }
        }
    }

    ixmlDocument_free(request_doc);

    return test_passed;
}

/* Test search container with search criteria "*" and verify that search start/end
 * callbacks were invoked. */
static void test_search_cont_empty_search_cri(void)
{
    bool test_pass;
    const struct th_browse_search_cb_status *browse_search_cb_status;

    DBG_START_TEST();

    TH_ClearBrowseSearchCbStatus();

    test_pass = execute_search_test("searchcontainer", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    "",                /* SortCriteria */
                                    "*",               /* Search Criteria */
                                    0u,                /* StartingIndex */
                                    0u,                /* RequestedCount */
                                    UPNP_SOAP_E_ACTION_SUCCESS); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);

    browse_search_cb_status = TH_GetBrowseSearchCbStatus();
    CU_ASSERT_EQUAL(browse_search_cb_status->start_search_cb_called, true);
    CU_ASSERT_EQUAL(browse_search_cb_status->end_search_cb_called, true);
}

/* Test search container and validate search criteria passed by UMS */
static void test_search_cont_validate_search_cri(void)
{
    bool test_pass;
    char *search_string = "dc:title contains \"SKY\"";

    DBG_START_TEST();

    TH_SetSearchFilterCb(search_criteria_validate);

    f_exp_search_criteria = search_string;

    test_pass = execute_search_test("searchcontainer", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    "",                /* SortCriteria */
                                    search_string,     /* Search Criteria */
                                    0u,                /* StartingIndex */
                                    0u,                /* RequestedCount */
                                    UPNP_SOAP_E_ACTION_SUCCESS); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);

    TH_SetSearchFilterCb(NULL);
}

/* Test search container and validate sort criteria passed by UMS */
static void test_search_cont_validate_sort_cri(void)
{
    bool test_pass;
    char *sort_string = "+dc:title";

    DBG_START_TEST();

    f_sort_criteria.num_criterion = 1u;
    f_sort_criteria.criterion[0].ascending = true;
    f_sort_criteria.criterion[0].ums_prop_id =
                                TH_GetRegUmsPropIdByPropName("dc:title", "");

    TH_SetSortCriteriaCb(sort_criteria_validate);

    test_pass = execute_search_test("searchcontainer", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    sort_string,       /* SortCriteria */
                                    "*",               /* Search Criteria */
                                    0u,                /* StartingIndex */
                                    0u,                /* RequestedCount */
                                    UPNP_SOAP_E_ACTION_SUCCESS); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);

    memset(&f_sort_criteria, 0 , sizeof(f_sort_criteria));
    TH_SetSortCriteriaCb(NULL);
}

/* Test search container with max sort criteria supported */
static void test_search_cont_max_sort_cri(void)
{
    bool test_pass;
    char *sort_string =
        "+dc:title,-upnp:programID,+upnp:scheduledStartTime,-upnp:scheduledEndTime";

    DBG_START_TEST();

    test_pass = execute_search_test("searchcontainer", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    sort_string,       /* SortCriteria */
                                    "*",               /* Search Criteria */
                                    0u,                /* StartingIndex */
                                    0u,                /* RequestedCount */
                                    UPNP_SOAP_E_ACTION_SUCCESS); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);
}

static void test_search_cont_non_zero_start_index_req_count(void)
{
    bool test_pass;
    char *sort_string = "+dc:title";

    DBG_START_TEST();

    test_pass = execute_search_test("searchnonzeroargs", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    sort_string,       /* SortCriteria */
                                    "*",               /* Search Criteria */
                                    1u,                /* StartingIndex */
                                    1u,                /* RequestedCount */
                                    UPNP_SOAP_E_ACTION_SUCCESS); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);

}

static void test_search_cont_neg_starting_index(void)
{
    bool test_pass;
    char *sort_string = "+dc:title";

    DBG_START_TEST();

    test_pass = execute_search_test("searchnegstartingidx", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    sort_string,       /* SortCriteria */
                                    "*",               /* Search Criteria */
                                    MINUS_ONE,         /* StartingIndex */
                                    1u,                /* RequestedCount */
                                    UPNP_SOAP_E_INVALID_ARGS); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);

}

static void test_search_cont_neg_req_count(void)
{
    bool test_pass;
    char *sort_string = "+dc:title";

    DBG_START_TEST();

    test_pass = execute_search_test("searchnegreqcount", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    sort_string,       /* SortCriteria */
                                    "*",               /* Search Criteria */
                                    0u,                /* StartingIndex */
                                    MINUS_ONE,         /* RequestedCount */
                                    UPNP_SOAP_E_INVALID_ARGS); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);

}

static void test_search_req_count_exceeds_max_existing(void)
{
    bool test_pass;

    DBG_START_TEST();

    test_pass = execute_search_test("searchreqcount10",/* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    "",                /* SortCriteria */
                                    "*",               /* Search Criteria */
                                    1u,                /* StartingIndex */
                                    10u,                /* RequestedCount */
                                    UPNP_SOAP_E_ACTION_SUCCESS); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);

}

/* Fail search container with invalid sort criteria passed by UMS */
static void fail_test_search_cont_invalid_sort_cri(void)
{
    bool test_pass;
    /* Sort string with non sortable property */
    char *sort_string1 = "-upnp:channelID";
    /* Sort string with invalid syntax */
    char *sort_string2 = "upnp:programlID";

    DBG_START_TEST();

    test_pass = execute_search_test("searchcontainer", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    sort_string1,      /* SortCriteria */
                                    "*",               /* Search Criteria */
                                    0u,                /* StartingIndex */
                                    0u,                /* RequestedCount */
                                    UPNP_SOAP_E_CDS_SORT_CRIT_INVALID); /* Expected result */


    CU_ASSERT_EQUAL(test_pass, true);

    test_pass = execute_search_test("searchcontainer", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    sort_string2,      /* SortCriteria */
                                    "*",               /* Search Criteria */
                                    0u,                /* StartingIndex */
                                    0u,                /* RequestedCount */
                                    UPNP_SOAP_E_CDS_SORT_CRIT_INVALID); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);

}

/* Fail search container with invalid container id */
static void fail_test_search_cont_invalid_container(void)
{
    bool test_pass;

    DBG_START_TEST();

    test_pass = execute_search_test("searchcontainer", /* Test name */
                                    "4",               /* ObjectID */
                                    "*",               /* Filter */
                                    "",                /* SortCriteria */
                                    "*",    /* Search Criteria */
                                    0u,                /* StartingIndex */
                                    0u,                /* RequestedCount */
                                    UPNP_SOAP_E_CDS_INVALID_CONTAINER); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Fail search container when failed to convert sort criteria to order */
static void fail_test_search_fail_to_get_sort_order(void)
{
    bool test_pass;

    DBG_START_TEST();

    TH_Set_TestCase_id(1u);

    test_pass = execute_search_test("searchcontainer", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    "+dc:title",       /* SortCriteria */
                                    "*",    /* Search Criteria */
                                    0u,                /* StartingIndex */
                                    0u,                /* RequestedCount */
                                    UPNP_SOAP_E_ACTION_FAILED); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Fail search container when failed to get object filter */
static void fail_test_search_fail_to_get_obj_filter(void)
{
    bool test_pass;

    DBG_START_TEST();

    TH_Set_TestCase_id(2u);

    test_pass = execute_search_test("searchcontainer", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    "",                /* SortCriteria */
                                    "*",               /* Search Criteria */
                                    0u,                /* StartingIndex */
                                    0u,                /* RequestedCount */
                                    UPNP_SOAP_E_ACTION_FAILED); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Fail search container when get_obj_filter_cb returns Invalid search criteria */
static void fail_test_search_get_obj_filter_invalid_search(void)
{
    bool test_pass;

    DBG_START_TEST();

    TH_Set_TestCase_id(3u);

    test_pass = execute_search_test("searchcontainer", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    "",                /* SortCriteria */
                                    "upnp:channelID=\"1\"", /* Search Criteria */
                                    0u,                /* StartingIndex */
                                    0u,                /* RequestedCount */
                                    UPNP_SOAP_E_CDS_SEARCH_CRIT_INVALID); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Fail search container when UMS_CDS_SortCriteriaToSortOrder returns Invalid sort criteria */
static void fail_test_search_sort_cri_to_order_return_invalid_sort(void)
{
    bool test_pass;

    DBG_START_TEST();

    TH_Set_TestCase_id(4u);

    test_pass = execute_search_test("searchcontainer", /* Test name */
                                    "1",               /* ObjectID */
                                    "*",               /* Filter */
                                    "+dc:title",       /* SortCriteria */
                                    "dc:title contains \"SKY\"", /* Search Criteria */
                                    0u,                /* StartingIndex */
                                    0u,                /* RequestedCount */
                                    UPNP_SOAP_E_CDS_SORT_CRIT_INVALID); /* Expected result */

    CU_ASSERT_EQUAL(test_pass, true);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_search_tests[] =
{
    { "Search container search criteria *",
      test_search_cont_empty_search_cri },
    { "Search container and validate search criteria",
      test_search_cont_validate_search_cri },
    { "Search container and validate sort criteria",
      test_search_cont_validate_sort_cri },
    { "Search container with max sort criteria supported",
      test_search_cont_max_sort_cri },
    { "Search container with non zero req count and start index",
      test_search_cont_non_zero_start_index_req_count },
    { "Search container with with negative StartingIndex",
      test_search_cont_neg_starting_index },
    { "Search container with with negative RequestedCount",
      test_search_cont_neg_req_count },
    { "Search container with req count more than max objects existing",
      test_search_req_count_exceeds_max_existing },
    { "Fail Search container with invalid sort criteria ",
      fail_test_search_cont_invalid_sort_cri },
    { "Fail Search container with invalid container ",
      fail_test_search_cont_invalid_container },
    { "Fail Search container failed to get sort order ",
      fail_test_search_fail_to_get_sort_order },
    { "Fail Search container failed to get object filter ",
      fail_test_search_fail_to_get_obj_filter },
    { "Fail Search container get object filter returns Invalid Search ",
      fail_test_search_get_obj_filter_invalid_search },
    { "Fail Search container sort criteria to order returns Invalid Sort ",
      fail_test_search_sort_cri_to_order_return_invalid_sort },

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo search =
{
    "Search tests",
    init_search,
    term_search,
    f_search_tests
};


