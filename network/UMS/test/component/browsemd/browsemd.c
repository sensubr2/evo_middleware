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
#include "browse_utils.h"

#define RES(x) RESOURCE_ROOT "browsemd/" x

/* UPnP error codes */

#define UPNP_SOAP_E_ACTION_SUCCESS          0
#define UPNP_SOAP_E_ACTION_FAILED           501
#define UPNP_SOAP_E_ARG_VALUE_OOR           601
#define UPNP_SOAP_E_CDS_NO_SUCH_OBJECT       701
#define UPNP_SOAP_E_CDS_SORT_CRIT_INVALID   709
#define UPNP_SOAP_E_CDS_CANNOT_PROCESS      720


struct item_test_data
{
    const char *test_name;
    const char *object_id;
    const char *filter;
    const char *sort_crit;
    uint32_t starting_index;
    uint32_t requested_count;
};

static struct item_test_data f_item_test_list[] =
    {{"browseItemMD_1", "REC:1.2.3", "*", "", 0u, 0u}, /* Normal BrowseMD */
     {"browseItemMD_2", "EPG:1.2.3", "*", "", 0u, 0u}, /* Normal BrowseMD */
     {"browseItemMD_3", "REC:1.2.4", "*", "", 0u, 1u}, /* Normal BrowseMD */
     {"browseItemMD_4", "EPG:1.2.4", "*", "", 0u, 1u}, /* Normal BrowseMD */
     /* BrowseMD including both required prop in filter */
     {"browseItemMD_5", "REC:1.2.3", "dc:title,upnp:class", "", 0u, 0u},
     /* BrowseMD including only one required prop in filter */
     {"browseItemMD_6", "REC:1.2.3", "dc:title", "", 0u, 0u},
     /* BrowseMD including both required prop and one optional prop in filter */
     {"browseItemMD_7", "REC:1.2.3", "dc:title,upnp:class,vx:X_serviceType", "", 0u, 0u},
     /* BrowseMD with only one dependent optional property as filter */
     {"browseItemMD_8", "REC:1.2.3", "res@size", "", 0u, 0u},
     /* BrowseMD with a filter property which doesn't exist for the object */
     {"browseItemMD_9", "EPG:1.2.3", "dc:description", "", 0u, 0u},
     /* Browse MD when read_prop_cb fails for a optional independent property */
     {"browseItemMD_10", "REC:1.2.5", "dc:description", "", 0u, 0u},
     /* Browse MD when read_prop_cb fails for a optional dependent property */
     {"browseItemMD_11", "REC:1.2.7", "*", "", 0u, 0u}};

/* Initialises the test suite */
static int init_browsemd(void)
{
    int rc;

    DBG_START_SUITE();

    rc = set_profile(DEFAULT_CFG);

    if (rc == 0)
    {
        mock_ssm_upnp_init();

        mock_ssm_upnp_start_stop(true);

        rc = TH_PrepareUmsCDSConfig(RES("browsemd_config.xml"), NULL);

        if (rc == 0)
        {
            rc = TH_PrepareUmsCDSDb(RES("browsemd_db.xml"));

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
static int term_browsemd(void)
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

/* Test browsing root container MD */
static void test_browsemd_root(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseRootMD", /* Test name */
                                      false,          /* BrowseDC */
                                      "0",            /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,            /* RequestedCount */
                                      UPNP_SOAP_E_ACTION_SUCCESS);/* Exp result */
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Basic browse test of a container MD */
static void test_browsemd_container(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseContMD", /* Test name */
                                      false,          /* BrowseDC */
                                      "1",            /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,            /* RequestedCount */
                                      UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Basic browse test of a Item MD */
static void test_browsemd_item(void)
{
    bool test_pass;
    uint32_t indx;
    uint32_t size;

    size = ARRAY_SIZE(f_item_test_list);

    for (indx = 0u; indx < size; indx++)
    {
        test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                          f_item_test_list[indx].test_name,    /* Test name */
                                          false,                               /* BrowseDC */
                                          f_item_test_list[indx].object_id,    /* ObjectID of the Item */
                                          f_item_test_list[indx].filter,       /* Filter */
                                          f_item_test_list[indx].sort_crit,    /* SortCriteria */
                                          f_item_test_list[indx].starting_index,/* StartingIndex */
                                          f_item_test_list[indx].requested_count, /* RequestedCount */
                                          UPNP_SOAP_E_ACTION_SUCCESS);
        CU_ASSERT_EQUAL(test_pass, true);
    }
}

/* Browse MD test with request count > 1 */
static void test_browsemd_req_count_gt_one(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                       "browseItemMDReqCountGtOne", /* Test name */
                                       false,          /* BrowseDC */
                                       "REC:1.2.3",    /* ObjectID */
                                       "*",            /* Filter */
                                       "",             /* SortCriteria */
                                       0u,             /* StartingIndex */
                                       5u,             /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test of a invalid container */
static void fail_test_browsemd_invalid_container(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseInvalidContMD", /* Test name */
                                      false,          /* BrowseDC */
                                      "3",            /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test of a invalid item */
static void fail_test_browsemd_invalid_item(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseInvalidItemMD", /* Test name */
                                      false,          /* BrowseDC */
                                      "REC:4.5.6",    /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test of an invalid item where the prefix is too long*/
static void fail_test_browsemd_invalid_item_2(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseInvalidItemMD", /* Test name */
                                      false,          /* BrowseDC */
                                      "RECABCDEFGH:4.5.6",    /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test with invalid sort criteria  */
static void fail_test_browsemd_invalid_sort_criteria(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseItemMDInvalidSortCriteria", /* Test name */
                                      false,          /* BrowseDC */
                                      "REC:1.2.3",    /* ObjectID */
                                      "*",            /* Filter */
                                      "+dc:title",    /* SortCriteria should not be specified for Browse MD*/
                                      0u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_CDS_SORT_CRIT_INVALID);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test with invalid start index */
static void fail_test_browsemd_invalid_start_index(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseItemMDInvalidStartIndex", /* Test name */
                                      false,          /* BrowseDC */
                                      "REC:1.2.3",    /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      2u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_ARG_VALUE_OOR);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test when DB not available */
static void fail_test_browsemd_db_not_avail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(1u);

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseMDDbNotAvailable", /* Test name */
                                      false,          /* BrowseDC */
                                      "REC:1.2.3",    /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test when get_located_object returns FAILED status */
static void fail_test_browsemd_get_located_obj_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(2u);

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseMDGetLocatedObjFail", /* Test name */
                                      false,          /* BrowseDC */
                                      "REC:1.2.3",    /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test when read_prop_value fails for a required independent property  */
static void fail_test_browsemd_read_required_independent_prop_failed(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseMDReadReqPropFail", /* Test name */
                                      false,          /* BrowseDC */
                                      "REC:1.2.6",    /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test when read_prop_value fails for a required dependent property  */
static void fail_test_browsemd_read_required_dependent_prop_failed(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseMDReadReqPropFail", /* Test name */
                                      false,          /* BrowseDC */
                                      "REC:1.2.8",    /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test when UMS client skips adding required property  */
static void fail_test_browsemd_read_required_prop_skipped(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseMDReadReqPropSkip", /* Test name */
                                      false,          /* BrowseDC */
                                      "REC:1.2.9",    /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test when get_located_object returns FAILED status */
static void fail_test_browsemd_get_item_locator_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(3u);

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseMDGetItemLocFail", /* Test name */
                                      false,          /* BrowseDC */
                                      "REC:1.2.3",    /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test when get_item_ref_id returns FAILED status */
static void fail_test_browsemd_get_item_ref_id_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(4u);

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseMDGetItemRefIdFail", /* Test name */
                                      false,          /* BrowseDC */
                                      "REC:1.2.3",    /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Browse MD test when get_item_restricted returns FAILED status */
static void fail_test_browsemd_get_item_restricted_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(5u);

    test_pass = TH_execute_browse_test("browsemd",    /* Suite name */
                                      "browseMDGetItemRestrFail", /* Test name */
                                      false,          /* BrowseDC */
                                      "REC:1.2.3",    /* ObjectID */
                                      "*",            /* Filter */
                                      "",             /* SortCriteria */
                                      0u,             /* StartingIndex */
                                      0u,             /* RequestedCount */
                                      UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_browsemd_tests[] =
{
    { "BrowseMD root container", test_browsemd_root },
    { "BrowseMD container", test_browsemd_container },
    { "BrowseMD Item", test_browsemd_item },
    { "BrowseMD Req count > 1", test_browsemd_req_count_gt_one},
    { "Fail BrowseMD invalid container ", fail_test_browsemd_invalid_container},
    { "Fail BrowseMD invalid Item ", fail_test_browsemd_invalid_item},
    { "Fail BrowseMD invalid Item  - prefix too long", fail_test_browsemd_invalid_item_2},
    { "Fail BrowseMD invalid Sort Criteria ", fail_test_browsemd_invalid_sort_criteria},
    { "Fail BrowseMD invalid Start Index ", fail_test_browsemd_invalid_start_index},
    { "Fail BrowseMD DB not available ", fail_test_browsemd_db_not_avail},
    { "Fail BrowseMD when get_located_obj() fails ", fail_test_browsemd_get_located_obj_fail},
    { "Fail BrowseMD when read_prop_cb fails for required independent property",
      fail_test_browsemd_read_required_independent_prop_failed},
    { "Fail BrowseMD when read_prop_cb fails for required dependent property",
      fail_test_browsemd_read_required_dependent_prop_failed},
    { "Fail BrowseMD when required property skipped",
      fail_test_browsemd_read_required_prop_skipped},
    { "Fail BrowseMD when get_item_locator fails",
      fail_test_browsemd_get_item_locator_fail},
    { "Fail BrowseMD when get_item_ref_id fails",
      fail_test_browsemd_get_item_ref_id_fail},
    { "Fail BrowseMD when get_item_restricted fails",
      fail_test_browsemd_get_item_restricted_fail},
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo browsemd =
{
    "BrowseMD tests",
    init_browsemd,
    term_browsemd,
    f_browsemd_tests
};


