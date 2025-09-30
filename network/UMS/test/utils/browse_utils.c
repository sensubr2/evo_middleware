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




/* UPnP error codes */
#define UPNP_SOAP_E_ACTION_SUCCESS          0

static const char *f_esc_map[] = { "Result" };

/* Initialises the test suite */
int TH_init_browse_test(const char *test_config,
                        const char *test_db)
{
    int rc;

    rc = set_profile(DEFAULT_CFG);

    if (rc == 0)
    {
        rc = TH_PrepareUmsCDSConfig(test_config, NULL);

        if (rc == 0)
        {
            rc = TH_PrepareUmsCDSDb(test_db);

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
    }

    return rc;
}

/* Terminates the test suite */
int TH_term_browse_test(void)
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

    return rc;
}

/* Carries out a browse test and compares response with expected result file */
bool TH_execute_browse_test(const char *test_suite,
                            const char *test_name,
                            bool browsedc,
                            const char *object_id,
                            const char *filter,
                            const char *sort_crit,
                            uint32_t starting_index,
                            uint32_t requested_count,
                            int32_t exp_upnp_err)

{
    IXML_Document *request_doc;
    IXML_Document *response;
    int32_t upnp_err;
    SYSTEM_STATUS status;
    bool test_passed = false;

    DBG_START_TEST();

    request_doc = TH_ConstructBrowse(browsedc,
                                     object_id,
                                     filter,
                                     sort_crit,
                                     starting_index,
                                     requested_count);

    if (request_doc == NULL)
    {
        CU_FAIL("TH_ConstructBrowse failed");
        DBG(("TH_ConstructBrowse failed for test %s\n", test_name));
    }
    else
    {
        IXML_Node *request;

        request = ixmlNode_getFirstChild((IXML_Node *)request_doc);

        status = mock_UMS_AsyncAction("Browse", (IXML_Node *)request, &response, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
            DBG(("Browse FAILED (status 0x%08x) for test %s\n", status, test_name));
        }
        else
        {
            if (upnp_err != exp_upnp_err)
            {
                CU_FAIL("Didn't get expected UPnP error");
                DBG(("UPnP error %u, expected %u for Browse in test %s\n",
                      upnp_err, exp_upnp_err, test_name));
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
                        DBG(("result_node == NULL for Browse in test %s\n", test_name));
                    }
                    else
                    {
                        struct testdata t;

                        if (TH_GetRespTD(test_suite,
                                         test_name,
                                         "Browse",
                                         &t,
                                         f_esc_map,
                                         ARRAY_SIZE(f_esc_map)) == 0)
                        {
                            if(compareNodes_debug(test_suite, test_name,
                                                  result_node, t.node) == 0)
                            {
                                test_passed = true;
                            }
                            else
                            {
                                CU_FAIL("compareNodes(result_node, expected) != 0");
                                DBG(("compareNodes(result_node, expected) != 0"
                                     "for Browse in test %s\\%s\n", test_suite, test_name));
                            }

                            TH_FreeTD(&t);
                        }
                    }
                }

                ixmlDocument_free(response);
            }
        }
    }

    ixmlDocument_free(request_doc);

    /* clear test case ready for next test */
    TH_Set_TestCase_id(0u);

    return test_passed;
}

