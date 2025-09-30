#include "vws_test_internal.h"
#include "type.h"
#include <fcntl.h>

#include "apicagen.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "xtv1_037.h"
#include "appbase.h"
#include "streamstate.h"
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
#include "xtvreviewbuffer.h"
#endif
#include "remoteaction.h"
#include "vws_test_util.h"
#include "dp_api.h"
#include "vws_cmn_cfg.h"
#include "dp_query.h"
#include "vwss_api_types.h"

#if 1
    #define TEST_PRINT(msg)         printf("%s:%d: ",__FUNCTION__,__LINE__);printf msg;printf("\n");
#else
    #define TEST_PRINT(msg)
#endif

/*
 * char       - "12345678"
 * %02x (hex) - 3132333435363738
*/
#define REF_PLATFORM_URI                         "/platform"
#define REF_PLATFORM_URI_INVALID_1               "/planfdkrm"
#define REF_PLATFORM_URI_INVALID_2               "/platform/xyz"
#define REF_PLATFORM_FORMAT_URI                  "/platform/storage/format"
#define REF_PLATFORM_FACTORY_RESET               "/platform/factoryDefaults"
#define REF_PLATFORM_FORMAT_URI_INVALID_1        "/platform/storage/xyz"
#define REF_PLATFORM_FORMAT_URI_INVALID_2        "/platform/storage"


#define REF_PLATFORM_FORMAT_PAYLOAD                 "{\"storageType\":\"internal\"}"
#define REF_PLATFORM_FORMAT_PAYLOAD_INVALID_1       "{\"storageType\":\"external\"}"
#define REF_PALTFORM_FORMAT_PAYLOAD_INVALID_2       "{\"storageType\":\"\"}"
#define REF_PALTFORM_FORMAT_PAYLOAD_INVALID_3       "{\"storageType\":\"xyvsfs\"}"
#define REF_PALTFORM_FORMAT_PAYLOAD_INVALID_4       "{\"storage\":\"cgdgd\"}"
#define REF_PALTFORM_FORMAT_PAYLOAD_INVALID_5       "{\"\":\"\"}"
#define REF_PLATFORM_FORMAT_PAYLOAD_INVALID_6       "{\"stoType\":\"internal\"}"

static void resetCallbackDefaults();

CU_TestInfo ref_platform_test_suites[] = {
    /*entry point for all tests is "VWSS_SP_Ref_Devices_ProcessRequest"*/
        {"01 - REF PLATFORM - COMMON - invalid HTTP methods", Test_REF_PLATFORM_COMMON_INVALID_HTTP_METHODS},
        {"02 - REF PLATFORM - COMMON - invalid params", Test_REF_PLATFORM_COMMON_INVALID_PARAMS},
        CU_TEST_INFO_NULL
    };
static bool isCallbackCalled = false;
static int *user_test_data;
static int http_status_code;
static char mydata[50] = "MyData";
/* Refer VWS_JSON_BUFFER_TRUNK_SIZE*/
static char f_SPCallback_respBuffer[1024]={0};

static int init_ref_platform_test_suite()
{
    return 0;
}
static int clean_ref_platform_test_suite()
{
 /*   registerOSQEasyPost_Stub_PushThrough(NULL);
    Mock_ReSet_All_Engine_Api_Return_Values();
    VWSS_Util_Reset_Cached_DeviceId();*/
    return 0;
}
CU_SuiteInfo * get_ref_platform_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[ REF Platform: Basic]", init_ref_platform_test_suite, clean_ref_platform_test_suite, ref_platform_test_suites};
    return &this_suit_info;
}

static void resetCallbackDefaults()
{
    isCallbackCalled = false;
    user_test_data = NULL;
    http_status_code = 0;
    memset(f_SPCallback_respBuffer, 0, sizeof(f_SPCallback_respBuffer));
}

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


void Test_REF_PLATFORM_COMMON_INVALID_HTTP_METHODS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_PLATFORM_FORMAT_URI,
                                               strlen(REF_PLATFORM_FORMAT_URI),
                                                NULL, 0,
                                                REF_PLATFORM_FORMAT_PAYLOAD,
                                                strlen(REF_PLATFORM_FORMAT_PAYLOAD),
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    char  tmp_payload[255] = {0};
    /* post*/
    test_param = request_params;
    sprintf(test_param.method,"%s","POST");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Platform_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* delete*/
    test_param = request_params;
    sprintf(test_param.method,"%s","DELETE");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Platform_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* GET */
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Platform_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    /* for factory reset */
        /* post*/
    test_param = request_params;
    test_param.path = REF_PLATFORM_FACTORY_RESET;
    test_param.path_length = strlen(REF_PLATFORM_FACTORY_RESET);
    test_param.payload = NULL;
    test_param.payload_length= 0;
    sprintf(test_param.method,"%s","POST");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Platform_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* delete*/
    test_param = request_params;
    test_param.path = REF_PLATFORM_FACTORY_RESET;
    test_param.path_length = strlen(REF_PLATFORM_FACTORY_RESET);
    test_param.payload = NULL;
    test_param.payload_length= 0;
    sprintf(test_param.method,"%s","DELETE");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Platform_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* GET */
    test_param = request_params;
    test_param.path = REF_PLATFORM_FACTORY_RESET;
    test_param.path_length = strlen(REF_PLATFORM_FACTORY_RESET);
    test_param.payload = NULL;
    test_param.payload_length= 0;
    sprintf(test_param.method,"%s","GET");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Platform_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_PLATFORM_COMMON_INVALID_PARAMS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_PLATFORM_FORMAT_URI,
                                               strlen(REF_PLATFORM_FORMAT_URI),
                                                NULL, 0,
                                                REF_PLATFORM_FORMAT_PAYLOAD,
                                                strlen(REF_PLATFORM_FORMAT_PAYLOAD),
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;

    /*invalid path playout - 1*/
    test_param = request_params;
    test_param.path = REF_PLATFORM_FORMAT_URI_INVALID_1;
    test_param.path_length = strlen(REF_PLATFORM_FORMAT_URI_INVALID_1);
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();


    /*invalid path playout - 2*/
    test_param = request_params;
    test_param.path = REF_PLATFORM_FORMAT_URI_INVALID_2;
    test_param.path_length = strlen(REF_PLATFORM_FORMAT_URI_INVALID_2);
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();


    /*invalid path volume - 1*/
    test_param = request_params;
    test_param.path = REF_PLATFORM_URI_INVALID_1;
    test_param.path_length = strlen(REF_PLATFORM_URI_INVALID_1);
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /*invalid path voluem - 2*/
    test_param = request_params;
    test_param.path = REF_PLATFORM_URI;
    test_param.path_length = strlen(REF_PLATFORM_URI);
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /*invalid path volume - 3*/
    test_param = request_params;
    test_param.path = REF_PLATFORM_URI_INVALID_2;
    test_param.path_length = strlen(REF_PLATFORM_URI_INVALID_2);
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    test_param = request_params;
    test_param.path = NULL;
    test_param.path_length = 0;
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    test_param = request_params;
    test_param.payload = NULL;
    test_param.payload_length = 0;
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    test_param = request_params;
    test_param.payload = REF_PLATFORM_FORMAT_PAYLOAD_INVALID_1;
    test_param.payload_length = strlen(REF_PLATFORM_FORMAT_PAYLOAD_INVALID_1);
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    test_param = request_params;
    test_param.payload = REF_PALTFORM_FORMAT_PAYLOAD_INVALID_2;
    test_param.payload_length = strlen(REF_PALTFORM_FORMAT_PAYLOAD_INVALID_2);
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    test_param = request_params;
    test_param.payload = REF_PALTFORM_FORMAT_PAYLOAD_INVALID_3;
    test_param.payload_length = strlen(REF_PALTFORM_FORMAT_PAYLOAD_INVALID_3);
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    test_param = request_params;
    test_param.payload = REF_PALTFORM_FORMAT_PAYLOAD_INVALID_4;
    test_param.payload_length = strlen(REF_PALTFORM_FORMAT_PAYLOAD_INVALID_4);
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    test_param = request_params;
    test_param.payload = REF_PALTFORM_FORMAT_PAYLOAD_INVALID_5;
    test_param.payload_length = strlen(REF_PALTFORM_FORMAT_PAYLOAD_INVALID_5);
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    test_param = request_params;
    test_param.payload = REF_PLATFORM_FORMAT_PAYLOAD_INVALID_6;
    test_param.payload_length = strlen(REF_PLATFORM_FORMAT_PAYLOAD_INVALID_6);
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    test_param = request_params;
    test_param.path = REF_PLATFORM_FACTORY_RESET;
    test_param.path_length = strlen(REF_PLATFORM_FACTORY_RESET);
    test_param.payload = REF_PALTFORM_FORMAT_PAYLOAD_INVALID_2;
    test_param.payload_length = strlen(REF_PALTFORM_FORMAT_PAYLOAD_INVALID_2);
    api_status = VWSS_SP_Ref_Platform_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}
