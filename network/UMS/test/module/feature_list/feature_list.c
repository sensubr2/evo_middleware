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

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "system_common.h"
#include "cds_feature_list.h"

#include "CUnit.h"
#include "compare_utils.h"
#include "ums_test.h"
#include "profile_cfg.h"
#include "ixml.h"
#include "xmldiff.h"
#include "ssm_upnp_mock.h"

#include "ums.h"
#include "ums_common.h"
#include "ums_cds.h"

#include "ssm_upnp.h"

#define SET_TYPE(a,b)   ((a)(void *)(b))

static const char *f_esc_map[] = { "FeatureList" };

static IXML_Document *createRequest(void)
{
    IXML_Document *req = NULL;
    const char *base =
            "<u:GetFeatureList xmlns:u=\"urn:schemas-upnp-org:service:ContentDirectory:2\""
            "</u:GetFeatureList>";

    req = ixmlParseBuffer(base);

    CU_ASSERT_NOT_EQUAL(req, NULL);

    if (req == NULL)
    {
        DBG(("ixmlParseBuffer() failed.\n"));
    }

    return req;
}

static void get_feature_list(const char *exp_list, const char *comparison_name)
{
    IXML_Document *doc = NULL;
    IXML_Document *action_result = NULL;
    IXML_Document *fl_response = NULL;
    int32_t error_code = -1;
    int node_compare;

    doc = createRequest();
    if (doc != NULL)
    {
        IXML_Node *action_request = ixmlNode_getFirstChild((IXML_Node *)doc);
        CU_ASSERT_NOT_EQUAL_FATAL(action_request, NULL);

        action_result = ixmlDocument_createDocument();
        CU_ASSERT_NOT_EQUAL_FATAL(action_result, NULL);

        UMS_CDSS_FL_GetFeatureList(SET_TYPE(SYSTEMUTIL_XML_Node_t, action_request),
                                   SET_TYPE(SYSTEMUTIL_XML_Node_t, action_result),
                                   &error_code,
                                   NULL);

        CU_ASSERT(error_code == 0);

        fl_response = ixmlParseBuffer(exp_list);

        CU_ASSERT_NOT_EQUAL(fl_response, NULL);

        if (fl_response == NULL)
        {
            DBG(("ixmlParseBuffer() failed.\n"));
        }
        else
        {
            setEscapedElements(f_esc_map, ARRAY_SIZE(f_esc_map));

            node_compare = compareNodes_debug("suite_feature_list",
                                              comparison_name,
                                              (IXML_Node *)action_result,
                                              (IXML_Node *)fl_response);

            CU_ASSERT(node_compare == 0);

            ixmlDocument_free(fl_response);
        }

        ixmlDocument_free(doc);
        ixmlDocument_free(action_result);
    }
}

static int feature_list_init(void)
{
    int rc = 1;

    if (set_profile(DEFAULT_CFG) == 0)
    {
        mock_ssm_upnp_init();

        if(SYSTEM_STATUS_IS_OK(UMS_Init(NULL)))
        {
            if(SYSTEM_STATUS_IS_OK(UMS_CDS_Init(NULL)))
            {
                /* just testing initialisation, so terminate the module before
                 * continuing */
                UMS_CDSS_FL_Term();

                rc = 0;
            }
            else
            {
                (void)UMS_Term();
            }
        }

        if (rc == 1)
        {
            mock_ssm_upnp_term();
        }
    }

    return rc;
}

static int feature_list_term(void)
{
    int rc = 0;

    if(!SYSTEM_STATUS_IS_OK(UMS_CDS_Term()))
    {
        rc = 1;
    }

    if(!SYSTEM_STATUS_IS_OK(UMS_Term()))
    {
        rc = 1;
    }

    mock_ssm_upnp_term();

    return rc;
}

static void test_feature_list_init(void)
{
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_FL_Init()));

    UMS_CDSS_FL_Term();
}

static void test_feature_list_cds_version_invalid(void)
{
    IXML_Document *doc = NULL;
    IXML_Document *action_result = NULL;
    int32_t error_code = -1;
    const char *invalid_version =
            "<u:GetFeatureList xmlns:u=\"urn:schemas-upnp-org:service:ContentDirectory:3\""
            "</u:GetFeatureList>";

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_FL_Init()));

    doc = ixmlParseBuffer(invalid_version);

    CU_ASSERT_NOT_EQUAL(doc, NULL);

    if (doc == NULL)
    {
        DBG(("ixmlParseBuffer() failed.\n"));
    }
    else
    {
        IXML_Node *action_request = ixmlNode_getFirstChild((IXML_Node *)doc);
        CU_ASSERT_NOT_EQUAL_FATAL(action_request, NULL);

        action_result = ixmlDocument_createDocument();
        CU_ASSERT_NOT_EQUAL_FATAL(action_result, NULL);

        UMS_CDSS_FL_GetFeatureList(SET_TYPE(SYSTEMUTIL_XML_Node_t, action_request),
                                   SET_TYPE(SYSTEMUTIL_XML_Node_t, action_result),
                                   &error_code,
                                   NULL);

        CU_ASSERT(error_code == SSM_UPNP_SOAP_E_INVALID_ACTION);

        ixmlDocument_free(doc);
        ixmlDocument_free(action_result);
    }

    UMS_CDSS_FL_Term();
}

static void test_feature_list_none(void)
{
    const char *exp_list =
            "<u:GetFeatureListResponse"
            " xmlns:u=\"urn:schemas-upnp-org:service:ContentDirectory:2\">"
            " <FeatureList>"
            "  &lt;Features "
            "  xmlns=\"urn:schemas-upnp-org:av:avs\""
            "  xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\""
            "  xsi:schemaLocation=\"urn:schemas-upnp-org:av:avs "
            "http://www.upnp.org/schemas/av/avs-v1-20060531.xsd\"&gt;"
            "  &lt;/Features&gt;"
            " </FeatureList>"
            "</u:GetFeatureListResponse>";

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_FL_Init()));

    get_feature_list(exp_list, "none");

    UMS_CDSS_FL_Term();
}

static void test_feature_list_single(void)
{
    const char *exp_list =
            "<u:GetFeatureListResponse"
            " xmlns:u=\"urn:schemas-upnp-org:service:ContentDirectory:2\">"
            " <FeatureList>"
            "  &lt;Features "
            "  xmlns=\"urn:schemas-upnp-org:av:avs\""
            "  xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\""
            "  xsi:schemaLocation=\"urn:schemas-upnp-org:av:avs "
            "http://www.upnp.org/schemas/av/avs-v1-20060531.xsd\"&gt;"
            "   &lt;Feature name=\"single\" version=\"1\"&gt;"
            "    &lt;objectIDs&gt;1&lt;/objectIDs&gt;"
            "   &lt;/Feature&gt;"
            "  &lt;/Features&gt;"
            " </FeatureList>"
            "</u:GetFeatureListResponse>";

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_FL_Init()));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_FL_RegisterFeature(
                                                      (UMS_String)"single",
                                                      (UMS_String)"1",
                                                      1u)));

    get_feature_list(exp_list, "single");

    UMS_CDSS_FL_Term();
}

static void test_feature_list_multi(void)
{
    const char *exp_list =
            "<u:GetFeatureListResponse"
            " xmlns:u=\"urn:schemas-upnp-org:service:ContentDirectory:2\">"
            " <FeatureList>"
            "  &lt;Features "
            "  xmlns=\"urn:schemas-upnp-org:av:avs\""
            "  xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\""
            "  xsi:schemaLocation=\"urn:schemas-upnp-org:av:avs "
            "http://www.upnp.org/schemas/av/avs-v1-20060531.xsd\"&gt;"
            "   &lt;Feature name=\"EPG\" version=\"20\"&gt;"
            "    &lt;objectIDs&gt;2,3&lt;/objectIDs&gt;"
            "   &lt;/Feature&gt;"
            "   &lt;Feature name=\"PVR\" version=\"30\"&gt;"
            "    &lt;objectIDs&gt;4,5,6&lt;/objectIDs&gt;"
            "   &lt;/Feature&gt;"
            "  &lt;/Features&gt;"
            " </FeatureList>"
            "</u:GetFeatureListResponse>";

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_FL_Init()));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_FL_RegisterFeature(
                                                      (UMS_String)"EPG",
                                                      (UMS_String)"2,3",
                                                      20u)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_FL_RegisterFeature(
                                                      (UMS_String)"PVR",
                                                      (UMS_String)"4,5,6",
                                                      30u)));

    get_feature_list(exp_list, "multi");

    UMS_CDSS_FL_Term();
}

struct CU_TestInfo feature_list_tests[] =
{
    { "Init feature list",              test_feature_list_init },
    { "Invalid CDS version",            test_feature_list_cds_version_invalid },
    { "No features",                    test_feature_list_none },
    { "Single feature",                 test_feature_list_single },
    { "Multiple features",              test_feature_list_multi },

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo feature_list =
{
    "CDS Server Feature List tests",
    feature_list_init,
    feature_list_term,
    feature_list_tests
};

