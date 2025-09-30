#include "vws_test_internal.h"
#include "type.h"
#include <fcntl.h>

#include "vws_test_util.h"
#include "vwss_api_types.h"
#include "vwss_private_api.h"


/*
  *  Unit test cases for "/private" uri patterns of the REF apis.
  *
  **********************************************************************
  * uri patterns:
  *-----------------------------
  * "/private/123/time"                                     [GET]
  **********************************************************************
 */

#if 1
    #define REF_PRIVATE_TEST_SUITE_PRINT(msg)         printf("%s:%d: ",__FUNCTION__,__LINE__);printf msg;printf("\n");
#else
    #define REF_PRIVATE_TEST_SUITE_PRINT(msg)
#endif

#define REF_PRIVATE_TIME_URI                          "/private/123/time"
#define REF_PRIVATE_TIME_URI_INVALID_1                "/private/123/timexyz"
#define REF_PRIVATE_TIME_URI_INVALID_2                "/private/123/time123"
#define REF_PRIVATE_TIME_URI_INVALID_3                "/private/time"

#define REF_PRIVATE_DIR_NAMES_URI                          "/private/123/dbdirname"
#define REF_PRIVATE_DIR_NAMES_URI_INVALID_1                "/private/123/dbdirnamexyz"
#define REF_PRIVATE_DIR_NAMES_URI_INVALID_2                "/private/123/dbdirname123"
#define REF_PRIVATE_DIR_NAMES_URI_INVALID_3                "/private/dbdirname"


CU_TestInfo ref_private_test_suites[] = {
/*entry point for all tests is "VWSS_SP_Ref_Devices_ProcessRequest"*/
    {"01 - REF PRIVATE TIME - Get Date And Time Info", Test_REF_PRIVATE_DATE_AND_TIME_INFORMATION},
    {"02 - REF PRIVATE DIR NAMES - Get Directory DB Names", Test_REF_PRIVATE_DIRECTORY_DB_NAMES},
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
    REF_PRIVATE_TEST_SUITE_PRINT(("SPCallback http sts [%d]\n respBuffer\n#####\n%s\n#####\n",httpCode,respBuffer));
    if(respBuffer)
    {
        /* Append the data received in multi-part */
        strcat(f_SPCallback_respBuffer , respBuffer);
        REF_PRIVATE_TEST_SUITE_PRINT(("SPCallback Resp Buffer : %s \n",f_SPCallback_respBuffer));
    }
}

static void resetCallbackDefaults()
{
    isCallbackCalled = false;
    user_test_data = NULL;
    http_status_code = 0;
    memset(f_SPCallback_respBuffer, 0, sizeof(f_SPCallback_respBuffer));
}

static int init_ref_private_test_suite()
{
    return 0;
}

static int clean_ref_private_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_ref_private_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[ REF Private Test Suite: ]", init_ref_private_test_suite, clean_ref_private_test_suite, ref_private_test_suites};
    return &this_suit_info;
}

void Test_REF_PRIVATE_DATE_AND_TIME_INFORMATION(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET",
        REF_PRIVATE_TIME_URI_INVALID_1,
        strlen(REF_PRIVATE_TIME_URI_INVALID_1),
        NULL, 0, NULL, 0,
        (void *)mydata,
        SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;

    /* null params */
    api_status = VWSS_SP_Ref_Private_ProcessRequest(NULL);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    api_status = VWSS_SP_Ref_Private_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    api_status = VWSS_SP_Ref_Private_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null path */
    test_param = request_params;
    test_param.path = NULL;
    test_param.path_length = 0;
    api_status = VWSS_SP_Ref_Private_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* Invalid URI 1 */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Private_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 404);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI 2 */
    test_param = request_params;
    test_param.path = REF_PRIVATE_TIME_URI_INVALID_2;
    test_param.path_length = strlen(REF_PRIVATE_TIME_URI_INVALID_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Private_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI 3 */
    test_param = request_params;
    test_param.path = REF_PRIVATE_TIME_URI_INVALID_3;
    test_param.path_length = strlen(REF_PRIVATE_TIME_URI_INVALID_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Private_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI */
    test_param = request_params;
    test_param.path = REF_PRIVATE_TIME_URI;
    test_param.path_length = strlen(REF_PRIVATE_TIME_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Private_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

}

void Test_REF_PRIVATE_DIRECTORY_DB_NAMES(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET",
        REF_PRIVATE_DIR_NAMES_URI_INVALID_1,
        strlen(REF_PRIVATE_DIR_NAMES_URI_INVALID_1),
        NULL, 0, NULL, 0,
        (void *)mydata,
        SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;

    /* null params */
    api_status = VWSS_SP_Ref_Private_ProcessRequest(NULL);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    api_status = VWSS_SP_Ref_Private_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    api_status = VWSS_SP_Ref_Private_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null path */
    test_param = request_params;
    test_param.path = NULL;
    test_param.path_length = 0;
    api_status = VWSS_SP_Ref_Private_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* Invalid URI 1 */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Private_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 404);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI 2 */
    test_param = request_params;
    test_param.path = REF_PRIVATE_DIR_NAMES_URI_INVALID_2;
    test_param.path_length = strlen(REF_PRIVATE_DIR_NAMES_URI_INVALID_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Private_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI 3 */
    test_param = request_params;
    test_param.path = REF_PRIVATE_DIR_NAMES_URI_INVALID_3;
    test_param.path_length = strlen(REF_PRIVATE_DIR_NAMES_URI_INVALID_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Private_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI */
    test_param = request_params;
    test_param.path = REF_PRIVATE_DIR_NAMES_URI;
    test_param.path_length = strlen(REF_PRIVATE_DIR_NAMES_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Private_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    REF_PRIVATE_TEST_SUITE_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

}


