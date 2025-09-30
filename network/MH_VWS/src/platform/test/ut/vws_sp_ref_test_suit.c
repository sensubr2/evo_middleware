#include "vws_test_internal.h"
#include "type.h"
#include <fcntl.h>

#include "vws_test_util.h"
#include "vwss_api_types.h"
#include "vwss_sp_ref_test.h"

/**
 *  Unit test cases for "/test" uri patterns of the REF apis.
 *
 **********************************************************************
 * uri patterns:
 *-----------------------------
 * "/test/memoryProfile"                                     [GET]
  **********************************************************************
*/

#if 1
    #define TEST_PRINT(msg)         printf("%s:%d: ",__FUNCTION__,__LINE__);printf msg;printf("\n");
#else
    #define TEST_PRINT(msg)
#endif

#define REF_TEST_URI                         "/test/memoryProfile"
#define REF_TEST_URI_INVALID_1               "/testxyz"
#define REF_TEST_URI_INVALID_2               "/test/memoryProfile123"
#define REF_TEST_URI_INVALID_3               "/test"

#define REF_TEST_QUERY_PARAM_VALID_1            "comp=vws"
#define REF_TEST_QUERY_PARAM_VALID_2            "comp=dp"
#define REF_TEST_QUERY_PARAM_INVALID_1            "Comp=VWS"
#define REF_TEST_QUERY_PARAM_INVALID_2            "comp=xyz"

CU_TestInfo ref_test_suites[] = {
/*entry point for all tests is "VWSS_SP_Ref_Devices_ProcessRequest"*/
    {"01 - REF TEST - Get Memory Usage", Test_REF_TEST_MEMORY_USAGE},
    CU_TEST_INFO_NULL
};

static bool isCallbackCalled = false;
static int *user_test_data;
static int http_status_code;
static char mydata[50] = "MyData";
/* Refer VWS_JSON_BUFFER_TRUNK_SIZE*/
static char f_SPCallback_respBuffer[16384u*2]={0};

static void SPCallback( void *userData,
                        uint32_t httpCode,
                        int32_t respSize,
                        const char* contentType,
                        bool completed,
                        const char *additionalHeader,
                        const char *respBuffer,
                        uint32_t respBufferSize,
                        bool redirect);
static void resetCallbackDefaults();

static void SPCallback( void *userData,
                        uint32_t httpCode,
                        int32_t respSize,
                        const char* contentType,
                        bool completed,
                        const char *additionalHeader,
                        const char *respBuffer,
                        uint32_t respBufferSize,
                        bool redirect)
{
    isCallbackCalled = true;
    user_test_data = (int *)userData;
    http_status_code = httpCode;
    TEST_PRINT(("SPCallback http sts [%d]\n respBuffer\n#####\n%s\n#####\n",httpCode,respBuffer));
    if(respBuffer)
    {
        /* Append the data received in multi-part */
        strcat(f_SPCallback_respBuffer , respBuffer);
        TEST_PRINT(("SPCallback Resp Buffer : %s \n",f_SPCallback_respBuffer));
    }
}

static void resetCallbackDefaults()
{
    isCallbackCalled = false;
    user_test_data = NULL;
    http_status_code = 0;
    memset(f_SPCallback_respBuffer, 0, sizeof(f_SPCallback_respBuffer));
}

static int init_ref_test_suite()
{
    return 0;
}

static int clean_ref_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_ref_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[ REF Test Suite: ]", init_ref_test_suite, clean_ref_test_suite, ref_test_suites};
    return &this_suit_info;
}

void Test_REF_TEST_MEMORY_USAGE(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET",
        REF_TEST_URI_INVALID_1,
        strlen(REF_TEST_URI_INVALID_1),
        NULL, 0, NULL, 0,
        (void *)mydata,
        SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;

    /* null params */
    api_status = VWSS_SP_Ref_Test_ProcessRequest(NULL);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    api_status = VWSS_SP_Ref_Test_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    api_status = VWSS_SP_Ref_Test_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null path */
    test_param = request_params;
    test_param.path = NULL;
    test_param.path_length = 0;
    api_status = VWSS_SP_Ref_Test_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* Invalid URI 1 */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Test_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI 2 */
    test_param = request_params;
    test_param.path = REF_TEST_URI_INVALID_2;
    test_param.path_length = strlen(REF_TEST_URI_INVALID_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Test_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI 3 */
    test_param = request_params;
    test_param.path = REF_TEST_URI_INVALID_3;
    test_param.path_length = strlen(REF_TEST_URI_INVALID_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Test_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI */
    test_param = request_params;
    test_param.path = REF_TEST_URI;
    test_param.path_length = strlen(REF_TEST_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Test_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Invalid Query 1 */
    test_param = request_params;
    test_param.path = REF_TEST_URI;
    test_param.path_length = strlen(REF_TEST_URI);
    test_param.query = REF_TEST_QUERY_PARAM_INVALID_1;
    test_param.query_length = strlen(REF_TEST_QUERY_PARAM_INVALID_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Test_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Invalid Query 2 */
    test_param = request_params;
    test_param.path = REF_TEST_URI;
    test_param.path_length = strlen(REF_TEST_URI);
    test_param.query = REF_TEST_QUERY_PARAM_INVALID_2;
    test_param.query_length = strlen(REF_TEST_QUERY_PARAM_INVALID_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Test_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Valid Query 1 */
    test_param = request_params;
    test_param.path = REF_TEST_URI;
    test_param.path_length = strlen(REF_TEST_URI);
    test_param.query = REF_TEST_QUERY_PARAM_VALID_1;
    test_param.query_length = strlen(REF_TEST_QUERY_PARAM_VALID_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Test_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Valid Query 2 */
    test_param = request_params;
    test_param.path = REF_TEST_URI;
    test_param.path_length = strlen(REF_TEST_URI);
    test_param.query = REF_TEST_QUERY_PARAM_VALID_2;
    test_param.query_length = strlen(REF_TEST_QUERY_PARAM_VALID_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Test_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}