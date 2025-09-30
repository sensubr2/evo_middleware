/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    iris-sdk
*  Task/Module Name    :    http-client
*  File Name           :    iris-impl-testsuite-http-wrapper.c
*  Author              :
*  Originated          :
*
*  Description         :    Test code to verify Sync requests
*
******************************************************************************/

/* DAI Includes */
#include <stdint.h>
#include "iris-mpl-http-wrapper.h"
#include "iris-mpl-http-wrapper-impl.h"
#include "iris-impl-test-suite.h"

/*****************************************************************************
 *  Local Macros
 ****************************************************************************/
#define IRIS_MPL_HTTP_TEST_TOTAL_INIT_COUNT                       3U

/****************************************************************************
 *  Global variables
 ***************************************************************************/

/****************************************************************************
 *  Local function declarations
 ***************************************************************************/

/****************************************************************************
 *  Function implementation
 ***************************************************************************/

/****************************************************************************
*  Function Name : DAI_MPL_TEST_HTTP_T01_InitNdTerm
****************************************************************************//*!
*  \type        Positive Test Case
*
*  \brief       Verify Init and Term test case
*               Do Multiple Init and Term.
*               Verify Init and Term of HTTP Client is happened properly
*
*  \return      Void
*
****************************************************************************/
static void DAI_MPL_TEST_HTTP_T01_InitNdTerm(void)
{
    IRIS_IMPL_STATUS status;
    uint32_t idx;

    TEST_LOG_MIL("***DAI_MPL_TEST_HTTP_T01_InitNdTerm() START***");

    for(idx = 0U; idx < 1; idx++)
    {
        TEST_LOG_MIL("Init nd Term Iteration[%u]", idx+1);

        /*Initialize HTTP*/
        TEST_LOG_MIL("Initializing HTTP API");
        status = IRIS_MPL_HTTP_WRAPPER_Init();
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

        if(status == IRIS_IMPL_STATUS_OK)
        {
            /*Terminate HTTP*/
            TEST_LOG_INFO("Terminating HTTP API");
            status = IRIS_MPL_HTTP_WRAPPER_Term();
            CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
        }
    }

    TEST_LOG_MIL("***DAI_MPL_TEST_HTTP_T01_InitNdTerm() END***");
}

/****************************************************************************
*  Function Name : DAI_MPL_TEST_HTTP_T02_MultiInitNdTerm
****************************************************************************/
/*!
*  \type        Positive Test Case
*
*  \brief       Verify Init and Term test case
*               Do Multiple Init and Term.
*               Verify Init and Term of HTTP Client is happened properly
*               If multiple Init and Term is done from clients side - DAIAMM
*               should handle in such way that term and init should happen only one time.
*               When init is called increment the init reference count and when term is called
*               decrement the init reference count and do the Termination when count is zero
*
*  \return      Void
*
****************************************************************************/
static void DAI_MPL_TEST_HTTP_T02_MultiInitNdTerm(void)
{
    IRIS_IMPL_STATUS status;

    TEST_LOG_MIL("***DAI_MPL_TEST_HTTP_T02_MultiInitNdTerm() START***");

    /*Initialize HTTP*/
    TEST_LOG_MIL("Initializing HTTP API 1st time..");
    status = IRIS_MPL_HTTP_WRAPPER_Init();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    /*Initialize HTTP one more time*/
    TEST_LOG_INFO("Initializing HTTP API 2nd time..");
    status = IRIS_MPL_HTTP_WRAPPER_Init();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    if(status == IRIS_IMPL_STATUS_OK)
    {
        /*Terminate HTTP*/
        TEST_LOG_INFO("Terminating HTTP API 1st time");
        status = IRIS_MPL_HTTP_WRAPPER_Term();
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

        /*Terminate HTTP one more time*/
        TEST_LOG_INFO("Terminating HTTP API 2nd time");
        status = IRIS_MPL_HTTP_WRAPPER_Term();
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

        /*Terminate HTTP one more time and expect error print*/
        TEST_LOG_MIL("Terminating HTTP API 3rd time");
        status = IRIS_MPL_HTTP_WRAPPER_Term();
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_FAILED);
    }

    TEST_LOG_MIL("***DAI_MPL_TEST_HTTP_T02_MultiInitNdTerm() END***");
}

/****************************************************************************
*  Function Name : DAI_MPL_TEST_HTTP_T03_Sync_Request_GET
****************************************************************************/
/*!
*  \type        Positive Test Case
*
*  \brief       Verify Init and Term test case
*               Do Multiple Init and Term.
*               Verify Init and Term of HTTP Client is happened properly
*
*  \return      Void
*
****************************************************************************/
static void DAI_MPL_TEST_HTTP_T03_Sync_Request_GET(void)
{
    IRIS_IMPL_STATUS   status;
    bool              is_http_initialized = false;
    int response_code;
    IRIS_MPL_HTTP_Handle_t* http_session_hdl = NULL;
    IRIS_MPL_HTTP_REQ_INFO http_req_info = {0};
    IRIS_MPL_HTTP_STATUS iris_http_status;

    TEST_LOG_MIL("***DAI_MPL_TEST_HTTP_T03_Sync_Request_GET() START***");

    /*Initialze HTTP*/
    TEST_LOG_MIL("Initializing HTTP..");
    status = IRIS_MPL_HTTP_WRAPPER_Init();
    CU_ASSERT_EQUAL_FATAL (status,IRIS_IMPL_STATUS_OK);

    is_http_initialized = true;

    /*Create HTTP Session to perform the request*/
    TEST_LOG_INFO("Creating HTTP Session..");
    http_session_hdl = IRIS_MPL_HTTP_SessionCreate();
    CU_ASSERT_NOT_EQUAL_FATAL (NULL,http_session_hdl);
    TEST_LOG_INFO("HTTP Session created, handle[0x%x]", http_session_hdl);

    /*Perform HTTP Request*/
    TEST_LOG_INFO("Performing HTTP Request..");
    /*Fill the required parameters*/
    http_req_info.req_method = IRIS_MPL_HTTP_OPT_HTTPGET;
    http_req_info.url = "http://www.google.com";
    iris_http_status = IRIS_MPL_HTTP_PerformSyncRequest(&http_session_hdl, &http_req_info, &response_code);
    CU_ASSERT_EQUAL_FATAL (iris_http_status,IRIS_MPL_HTTP_E_OK);

    /*Destroy HTTP Session*/
    if(http_session_hdl != NULL)
    {
        TEST_LOG_INFO("Destroying HTTP session, handle[0x%x]..", http_session_hdl);
        IRIS_MPL_HTTP_SessionDestroy(http_session_hdl);
    }

    /*Terminate HTTP*/
    if(is_http_initialized == true)
    {
        TEST_LOG_INFO("Terminating HTTP Session..");
        if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_HTTP_WRAPPER_Term()))
        {
            TEST_LOG_ERROR("IRIS_MPL_HTTP_WRAPPER_Term Failed..!!");
            TEST_LOG_MIL("ERROR:IRIS_MPL_HTTP_WRAPPER_Term Failed..!!");
        }
    }

    /*Check for status and add assert to add test failure*/
    if(!IRIS_SYSTEM_STATUS_IS_OK(status))
    {
        CU_FAIL("DAI_TEST_HTTP_S10_T03_Sync_Request_GET Test Failed..!!");
    }

    TEST_LOG_MIL("***DAI_TEST_HTTP_S10_T03_Sync_Request_GET() END***");
}

/****************************************************************************
*  Function Name : DAI_MPL_TEST_HTTP_T04_Sync_Request_HEAD
****************************************************************************/
/*!
*  \type        Positive Test Case
*
*  \brief       Verify Init and Term test case
*               Do Multiple Init and Term.
*               Verify Init and Term of HTTP Client is happened properly
*
*  \return      Void
*
****************************************************************************/
static void DAI_MPL_TEST_HTTP_T04_Sync_Request_HEAD(void)
{
    IRIS_IMPL_STATUS   status;
    bool              is_http_initialized = false;
    int response_code;
    IRIS_MPL_HTTP_REQ_INFO http_req_info = {0};
    IRIS_MPL_HTTP_Handle_t* http_session_hdl = NULL;
    IRIS_MPL_HTTP_STATUS iris_http_status;

    TEST_LOG_MIL("***DAI_MPL_TEST_HTTP_T04_Sync_Request_HEAD() START***");


    /*Initialze HTTP*/
    TEST_LOG_MIL("Initializing HTTP..");
    status = IRIS_MPL_HTTP_WRAPPER_Init();
    CU_ASSERT_EQUAL_FATAL (status,IRIS_IMPL_STATUS_OK);
    is_http_initialized = true;

    /*Create HTTP Session to perform the request*/
    TEST_LOG_INFO("Creating HTTP Session..");
    http_session_hdl = IRIS_MPL_HTTP_SessionCreate();
    CU_ASSERT_NOT_EQUAL_FATAL (NULL,http_session_hdl);
    TEST_LOG_INFO("HTTP Session created, handle[0x%x]", http_session_hdl);

    /*Perform HTTP Request*/
    TEST_LOG_INFO("Performing HTTP Request..");
    /*Fill the required parameters*/
    http_req_info.req_method = IRIS_MPL_HTTP_OPT_NOBODY;
    http_req_info.url = "http://www.google.com";
    iris_http_status = IRIS_MPL_HTTP_PerformSyncRequest(&http_session_hdl, &http_req_info, &response_code);
    CU_ASSERT_EQUAL_FATAL (iris_http_status,IRIS_MPL_HTTP_E_OK);

    /*Destroy HTTP Session*/
    if(http_session_hdl != NULL)
    {
        TEST_LOG_INFO("Destroying HTTP session, handle[0x%x]..", http_session_hdl);
        IRIS_MPL_HTTP_SessionDestroy(http_session_hdl);
    }

    /*Terminate HTTP*/
    if(is_http_initialized == true)
    {
        TEST_LOG_INFO("Terminating HTTP Session..");
        if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_HTTP_WRAPPER_Term()))
        {
            TEST_LOG_ERROR("IRIS_MPL_HTTP_WRAPPER_Term Failed..!!");
            TEST_LOG_MIL("ERROR:IRIS_MPL_HTTP_WRAPPER_Term Failed..!!");
        }
    }

    /*Check for status and add assert to add test failure*/
    if(!IRIS_SYSTEM_STATUS_IS_OK(status))
    {
        CU_FAIL("DAI_TEST_HTTP_S10_T04_Sync_Request_HEAD Test Failed..!!");
    }

    TEST_LOG_MIL("***DAI_TEST_HTTP_S10_T04_Sync_Request_HEAD() END***");
}

/****************************************************************************
*  Function Name : DAI_MPL_TEST_HTTP_T05_Sync_Request_PUT
****************************************************************************/
/*!
*  \type        Positive Test Case
*
*  \brief       Verify Init and Term test case
*               Do Multiple Init and Term.
*               Verify Init and Term of HTTP Client is happened properly
*
*  \return      Void
*
****************************************************************************/
static void DAI_MPL_TEST_HTTP_T05_Sync_Request_PUT(void)
{
    IRIS_IMPL_STATUS   status;
    bool is_http_initialized = false;
    int response_code;
    IRIS_MPL_HTTP_REQ_INFO http_req_info = {0};
    IRIS_MPL_HTTP_Handle_t* http_session_hdl = NULL;
    IRIS_MPL_HTTP_STATUS iris_http_status;
    TEST_LOG_MIL("***DAI_MPL_TEST_HTTP_T05_Sync_Request_PUT() START***");

    /*Initialze HTTP*/
    TEST_LOG_MIL("Initializing HTTP..");
    status = IRIS_MPL_HTTP_WRAPPER_Init();
    CU_ASSERT_EQUAL_FATAL (status,IRIS_IMPL_STATUS_OK);
    is_http_initialized = true;

    /*Create HTTP Session to perform the request*/
    TEST_LOG_INFO("Creating HTTP Session..");
    http_session_hdl = IRIS_MPL_HTTP_SessionCreate();
    CU_ASSERT_NOT_EQUAL_FATAL (NULL,http_session_hdl);
    TEST_LOG_INFO("HTTP Session created, handle[0x%x]", http_session_hdl);

    /*Perform HTTP Request*/
    /*Fill the required parameters*/
    http_req_info.req_method = IRIS_MPL_HTTP_OPT_UPLOAD;
    http_req_info.url = "http://www.google.com";
    TEST_LOG_INFO("Performing HTTP Request..");
    iris_http_status = IRIS_MPL_HTTP_PerformSyncRequest(&http_session_hdl, &http_req_info, &response_code);
    CU_ASSERT_EQUAL_FATAL (iris_http_status,IRIS_MPL_HTTP_E_OK);

    /*Destroy HTTP Session*/
    if(http_session_hdl != NULL)
    {
        TEST_LOG_INFO("Destroying HTTP session, handle[0x%x]..", http_session_hdl);
        IRIS_MPL_HTTP_SessionDestroy(http_session_hdl);
    }

    /*Terminate HTTP*/
    if(is_http_initialized == true)
    {
        TEST_LOG_INFO("Terminating HTTP Session..");
        if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_HTTP_WRAPPER_Term()))
        {
            TEST_LOG_ERROR("IRIS_MPL_HTTP_WRAPPER_Term Failed..!!");
            TEST_LOG_MIL("ERROR:IRIS_MPL_HTTP_WRAPPER_Term Failed..!!");
        }
    }

    TEST_LOG_MIL("***DAI_TEST_HTTP_S10_T05_Sync_Request_PUT() END***");
}

/****************************************************************************
*  Function Name : DAI_MPL_TEST_HTTP_T06_Sync_Request_POST
****************************************************************************/
/*!
*  \type        Positive Test Case
*
*  \brief       Verify Init and Term test case
*               Do Multiple Init and Term.
*               Verify Init and Term of HTTP Client is happened properly
*
*  \return      Void
*
****************************************************************************/
static void DAI_MPL_TEST_HTTP_T06_Sync_Request_POST(void)
{
    IRIS_IMPL_STATUS   status;
    bool is_http_initialized = false;
    int response_code;
    IRIS_MPL_HTTP_REQ_INFO http_req_info = {0};
    IRIS_MPL_HTTP_Handle_t* http_session_hdl = NULL;
    IRIS_MPL_HTTP_STATUS iris_http_status;

    TEST_LOG_MIL("***DAI_MPL_TEST_HTTP_T06_Sync_Request_POST() START***");

    /*Initialze HTTP*/
    TEST_LOG_MIL("Initializing HTTP..");
    status = IRIS_MPL_HTTP_WRAPPER_Init();
    CU_ASSERT_EQUAL_FATAL (status,IRIS_IMPL_STATUS_OK);
    is_http_initialized = true;

    /*Create HTTP Session to perform the request*/
    TEST_LOG_INFO("Creating HTTP Session..");
    http_session_hdl = IRIS_MPL_HTTP_SessionCreate();
    CU_ASSERT_NOT_EQUAL_FATAL (NULL,http_session_hdl);
    TEST_LOG_INFO("HTTP Session created, handle[0x%x]", http_session_hdl);

    /*Perform HTTP Request*/
    /*Fill the required parameters*/
    http_req_info.req_method = IRIS_MPL_HTTP_OPT_POST;
    http_req_info.url = "http://www.google.com";
    TEST_LOG_INFO("Performing HTTP Request..");
    iris_http_status = IRIS_MPL_HTTP_PerformSyncRequest(&http_session_hdl, &http_req_info, &response_code);
    CU_ASSERT_EQUAL_FATAL (iris_http_status,IRIS_MPL_HTTP_E_OK);

    /*Destroy HTTP Session*/
    if(http_session_hdl != NULL)
    {
        TEST_LOG_INFO("Destroying HTTP session, handle[0x%x]..", http_session_hdl);
        IRIS_MPL_HTTP_SessionDestroy(http_session_hdl);
    }

    /*Terminate HTTP*/
    if(is_http_initialized == true)
    {
        TEST_LOG_INFO("Terminating HTTP Session..");
        if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_HTTP_WRAPPER_Term()))
        {
            TEST_LOG_ERROR("IRIS_MPL_HTTP_WRAPPER_Term Failed..!!");
            TEST_LOG_MIL("ERROR:IRIS_MPL_HTTP_WRAPPER_Term Failed..!!");
        }
    }

    TEST_LOG_MIL("***DAI_TEST_HTTP_S10_T06_Sync_Request_POST() END***");
}


/****************************************************************************
*  Function Name : IRIS_IMPL_testsuite_http
****************************************************************************/
/*!
*  \brief          Verify sync request test cases in Suite-02
*
*  \return         pSuite
*
****************************************************************************/
/* Function to add all Tests */
CU_ErrorCode IRIS_IMPL_testsuite_http(CU_SuiteInfo *p_suite_info, const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        {
            STRINGIZER(DAI_MPL_TEST_HTTP_T01_InitNdTerm),
            DAI_MPL_TEST_HTTP_T01_InitNdTerm
        },

        {
            STRINGIZER(DAI_MPL_TEST_HTTP_T02_MultiInitNdTerm),
            DAI_MPL_TEST_HTTP_T02_MultiInitNdTerm
        },

        {
            STRINGIZER(DAI_MPL_TEST_HTTP_T03_Sync_Request_GET),
            DAI_MPL_TEST_HTTP_T03_Sync_Request_GET
        },

        {
            STRINGIZER(DAI_MPL_TEST_HTTP_T04_Sync_Request_HEAD),
            DAI_MPL_TEST_HTTP_T04_Sync_Request_HEAD
        },

        {
            STRINGIZER(DAI_MPL_TEST_HTTP_T05_Sync_Request_PUT),
            DAI_MPL_TEST_HTTP_T05_Sync_Request_PUT
        },

        {
            STRINGIZER(DAI_MPL_TEST_HTTP_T06_Sync_Request_POST),
            DAI_MPL_TEST_HTTP_T06_Sync_Request_POST
        },

    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                            pTestNameFilter,
                                            suite_tests, ARRAY_SIZE(suite_tests));
}


