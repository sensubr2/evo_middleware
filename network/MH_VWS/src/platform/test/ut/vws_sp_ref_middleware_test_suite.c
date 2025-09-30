#include "vws_test_internal.h"
#include "type.h"
#include <fcntl.h>

#include "apicagen.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "vws_test_internal.h"
#include "type.h"
#include <fcntl.h>

#include "apicagen.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "xtv1_037.h"
#include "vwss_api_types.h"
#include "vws_test_util.h"

/*
*************************************************************************
* uri patterns supported:
*-----------------------------
* "/middleware/diagnostics/pingHost"                             [POST]
*
*
*************************************************************************
*/

#if 1
    #define TEST_PRINT(msg)         printf("%s:%d: ",__FUNCTION__,__LINE__);printf msg;printf("\n");
#else
    #define TEST_PRINT(msg)
#endif

#define REF_MIDDLEWARE_PING_API_VALID_URI                       "/middleware/diagnostics/pingHost"
#define REF_MIDDLEWARE_PING_API_INVALID_URI                     "/middleware/diagnostics/pingHostXYZ"
#define REF_MIDDLEWARE_BOTSTRAP_API_VALID_URI                   "/middleware/client/bootstrap"
#define REF_MIDDLEWARE_BOOTSTRAP_API_INVALID_URI                "/middleware/client/bootstrapABC"
#define REF_MIDDLEWARE_DBINFO_API_VALID_URI                     "/middleware/client/dbinfo"
#define REF_MIDDLEWARE_DBINFO_API_INVALID_URI                   "/middleware/client/dbinfoXYZ"

#define REF_MIDDLEWARE_TIME_VALID_URI                           "/middleware/client/time"
#define REF_MIDDLEWARE_TIME_URI_INVALID_1                       "/middleware/client/timexyz"
#define REF_MIDDLEWARE_TIME_URI_INVALID_2                       "/middleware/client/time123"
#define REF_MIDDLEWARE_TIME_URI_INVALID_3                       "/middleware/time"

#define REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_VALID_1              "manufacturerId=5&modelId=5&hardwareId=5"
#define REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_INVALID_1            "manufacturerId=4&modelId=5&hardwareId=5"
#define REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_INVALID_2            "manufacturerIdABC=4&modelId=5&hardwareId=5"
#define REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_INVALID_3            "manufacturerId=4&modelIdABC=5&hardwareId=5"
#define REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_INVALID_4            "manufacturerId=4&modelId=5&hardwareIdABC=5"
#define REF_MIDDLEWARE_DBINFO_API_PARAM_VALID_1                 "language=eng"
#define REF_MIDDLEWARE_DBINFO_API_PARAM_INVALID_1               "languageABC=eng"

#define REF_MIDDLEWARE_SERVICE_LIST_STATUS_API_VALID_URI        "/middleware/platform/serviceListUpdateStatus"
#define REF_MIDDLEWARE_SERVICE_LIST_STATUS_API_INVALID_URI      "/middleware/platform/serviceListUpdateStatusXYZ"

#define REF_MIDDLEWARE_CONNECTION_STATE_API_VALID_URI                       "/middleware/test/connectionState"
#define REF_MIDDLEWARE_CONNECTION_STATE_API_INVALID_URI_1                     "/middleware/connectionState"
#define REF_MIDDLEWARE_CONNECTION_STATE_API_INVALID_URI_2                       "/middleware/test/connectionStateXYZ"

#define REF_MIDDLWARE_DISABLE_IR_REMOTE_VALID_URI               "/middleware/config/irRemote"
#define REF_MIDDLWARE_DISABLE_IR_REMOTE_INVALID_URI             "/middleware/config/irRemoteInvalid"
#define REF_MIDDLWARE_DISABLE_IR_REMOTE_PAYLOAD                 "{ \
                                                                    \"disableAllIrKey\"  : true\
                                                                }"

#define REF_MIDDLWARE_ENABLE_IR_REMOTE_PAYLOAD                 "{ \
                                                                    \"disableAllIrKey\"  : false\
                                                                }"

#define REF_MIDDLWARE_REBOOT_STB_VALID_URI                      "/middleware/reboot"
#define REF_MIDDLWARE_REBOOT_STB_INVALID_URI                    "/middleware/rebootInvalid"

#define REF_MIDDLEWARE_PING_API_PAYLOAD          "{ \
                                                    \"hostName\"  : \"www.google.com\", \
                                                    \"maxRetries\": 3, \
                                                    \"timeout\"   : 10 \
                                                 }"

#define REF_MIDDLEWARE_CONNECTION_STATE_API_PAYLOAD          "{ \
                                                    \"connectionState\"  : \"connected\" \
                                                 }"

CU_TestInfo ref_middleware_api_test_suites[] = {
/*entry point for all tests is "VWSS_SP_Middleware_API_ProcessRequest"*/
#ifdef FEATURE_IP_SUPPORT
    {"01 - MIDDLEWARE API - PING REQUEST - /middleware/diagnostics/pingHost", Test_REF_MIDDLEWARE_PING_API_REQUEST},
#endif /* FEATURE_IP_SUPPORT */
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
    {"02 - MIDDLEWARE API - SWVERSION REQUEST - /middleware/client/bootstrap", Test_REF_MIDDLEWARE_BOOTSTRAP_API_REQUEST},
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */
#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
    {"03 - MIDDLEWARE API - DBINFO REQUEST - /middleware/client/dbinfo", Test_REF_MIDDLEWARE_DBINFO_API_REQUEST},
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
    {"04 - MIDDLEWARE API - TIME REQUEST - /middleware/client/time", Test_REF_MIDDLEWARE_TIME_API_REQUEST},
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */
    {"05 - MIDDLEWARE API - SERVICE LIST STATUS REQUEST - /middleware/platform/serviceListUpdateStatus", Test_REF_MIDDLEWARE_SERVICE_LIST_STATUS_API_REQUEST},
    {"06 - MIDDLEWARE API - CONNECTION STATE REQUEST - /middleware/test/connectionState", Test_REF_MIDDLEWARE_CONNECTION_STATE_API_REQUEST},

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

static int init_ref_middleware_test_suite()
{
    resetCallbackDefaults();
    return 0;
}

static int clean_ref_middleware_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_ref_middleware_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[ REF MIDDLWARE: APIs]",
        init_ref_middleware_test_suite, clean_ref_middleware_test_suite, ref_middleware_api_test_suites};
    return &this_suit_info;
}

#ifdef FEATURE_IP_SUPPORT
void Test_REF_MIDDLEWARE_PING_API_REQUEST(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", REF_MIDDLEWARE_PING_API_VALID_URI,
                                            strlen(REF_MIDDLEWARE_PING_API_VALID_URI),
                                             NULL, 0,
                                             REF_MIDDLEWARE_PING_API_PAYLOAD,
                                             strlen(REF_MIDDLEWARE_PING_API_PAYLOAD),
                                             (void *)mydata,
                                             SPCallback,
                                             HTTP_POST};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid method */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.method_code = HTTP_PUT;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param = request_params;
    test_param.path = REF_MIDDLEWARE_PING_API_INVALID_URI;
    test_param.path_length = strlen(REF_MIDDLEWARE_PING_API_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}
#endif /* FEATURE_IP_SUPPORT */

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
void Test_REF_MIDDLEWARE_BOOTSTRAP_API_REQUEST(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_MIDDLEWARE_BOTSTRAP_API_VALID_URI,
                                            strlen(REF_MIDDLEWARE_BOTSTRAP_API_VALID_URI),
                                             NULL, 0,
                                             NULL, 0,
                                             (void *)mydata,
                                             SPCallback,
                                             HTTP_GET};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri with Param missing */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid method */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.method_code = HTTP_PUT;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param = request_params;
    test_param.path = REF_MIDDLEWARE_BOOTSTRAP_API_INVALID_URI;
    test_param.path_length = strlen(REF_MIDDLEWARE_BOOTSTRAP_API_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid method and Valid Param */
    test_param = request_params;
    test_param.query = REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_VALID_1;
    test_param.query_length = strlen(REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_VALID_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid method and Invalid Param */
    test_param = request_params;
    test_param.query = REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_INVALID_1;
    test_param.query_length = strlen(REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_INVALID_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,204);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid method and Invalid Param */
    test_param = request_params;
    test_param.query = REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_INVALID_2;
    test_param.query_length = strlen(REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_INVALID_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid method and Invalid Param */
    test_param = request_params;
    test_param.query = REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_INVALID_3;
    test_param.query_length = strlen(REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_INVALID_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid method and Invalid Param */
    test_param = request_params;
    test_param.query = REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_INVALID_4;
    test_param.query_length = strlen(REF_MIDDLEWARE_BOOTSTRAP_API_PARAM_INVALID_4);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
void Test_REF_MIDDLEWARE_DBINFO_API_REQUEST(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_MIDDLEWARE_DBINFO_API_VALID_URI,
                                            strlen(REF_MIDDLEWARE_DBINFO_API_VALID_URI),
                                             NULL, 0,
                                             NULL, 0,
                                             (void *)mydata,
                                             SPCallback,
                                             HTTP_GET};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri with Param missing */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid method */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.method_code = HTTP_PUT;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param = request_params;
    test_param.path = REF_MIDDLEWARE_DBINFO_API_INVALID_URI;
    test_param.path_length = strlen(REF_MIDDLEWARE_DBINFO_API_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid method and Valid Param */
    test_param = request_params;
    test_param.query = REF_MIDDLEWARE_DBINFO_API_PARAM_VALID_1;
    test_param.query_length = strlen(REF_MIDDLEWARE_DBINFO_API_PARAM_VALID_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid method and Invalid Param */
    test_param = request_params;
    test_param.query = REF_MIDDLEWARE_DBINFO_API_VALID_URI;
    test_param.query_length = strlen(REF_MIDDLEWARE_DBINFO_API_VALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */


#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
void Test_REF_MIDDLEWARE_TIME_API_REQUEST(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET",
        REF_MIDDLEWARE_TIME_URI_INVALID_1,
        strlen(REF_MIDDLEWARE_TIME_URI_INVALID_1),
        NULL, 0, NULL, 0,
        (void *)mydata,
        SPCallback,
        HTTP_GET};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;

    /* null params */
    api_status = VWSS_SP_Middleware_API_ProcessRequest(NULL);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    api_status = VWSS_SP_Middleware_API_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    api_status = VWSS_SP_Middleware_API_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null path */
    test_param = request_params;
    test_param.path = NULL;
    test_param.path_length = 0;
    api_status = VWSS_SP_Middleware_API_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* Invalid URI 1 */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI 2 */
    test_param = request_params;
    test_param.path = REF_MIDDLEWARE_TIME_URI_INVALID_2;
    test_param.path_length = strlen(REF_MIDDLEWARE_TIME_URI_INVALID_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI 3 */
    test_param = request_params;
    test_param.path = REF_MIDDLEWARE_TIME_URI_INVALID_3;
    test_param.path_length = strlen(REF_MIDDLEWARE_TIME_URI_INVALID_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI */
    test_param = request_params;
    test_param.path = REF_MIDDLEWARE_TIME_VALID_URI;
    test_param.path_length = strlen(REF_MIDDLEWARE_TIME_VALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    TEST_PRINT(("[%d]\n",http_status_code));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */

void Test_REF_MIDDLEWARE_SERVICE_LIST_STATUS_API_REQUEST(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_MIDDLEWARE_SERVICE_LIST_STATUS_API_VALID_URI,
                                                strlen(REF_MIDDLEWARE_SERVICE_LIST_STATUS_API_VALID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback,
                                                HTTP_GET};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Invalid method */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.method_code = HTTP_PUT;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param = request_params;
    test_param.path = REF_MIDDLEWARE_SERVICE_LIST_STATUS_API_INVALID_URI;
    test_param.path_length = strlen(REF_MIDDLEWARE_SERVICE_LIST_STATUS_API_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid method and Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}

void Test_REF_MIDDLEWARE_CONNECTION_STATE_API_REQUEST(void)
{
    VWSS_SP_REQUEST_PARAMS request_params_put =  { "PUT", REF_MIDDLEWARE_CONNECTION_STATE_API_VALID_URI,
                                            strlen(REF_MIDDLEWARE_CONNECTION_STATE_API_VALID_URI),
                                             NULL, 0,
                                             REF_MIDDLEWARE_CONNECTION_STATE_API_PAYLOAD,
                                             strlen(REF_MIDDLEWARE_CONNECTION_STATE_API_PAYLOAD),
                                             (void *)mydata,
                                             SPCallback,
                                             HTTP_PUT};

    VWSS_SP_REQUEST_PARAMS request_params_get =  { "GET", REF_MIDDLEWARE_CONNECTION_STATE_API_VALID_URI,
                                                strlen(REF_MIDDLEWARE_CONNECTION_STATE_API_VALID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback,
                                                HTTP_GET};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri  GET*/
    test_param = request_params_get;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri  PUT*/
    test_param = request_params_put;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid method */
    test_param = request_params_get;
    sprintf(test_param.method,"%s","POST");
    test_param.method_code = HTTP_POST;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param = request_params_get;
    test_param.path = REF_MIDDLEWARE_CONNECTION_STATE_API_INVALID_URI_1;
    test_param.path_length = strlen(REF_MIDDLEWARE_CONNECTION_STATE_API_INVALID_URI_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param = request_params_get;
    test_param.path = REF_MIDDLEWARE_CONNECTION_STATE_API_INVALID_URI_2;
    test_param.path_length = strlen(REF_MIDDLEWARE_CONNECTION_STATE_API_INVALID_URI_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_MIDDLEWARE_IR_REMOTE_STATE_API_REQUEST(void)
{
    VWSS_SP_REQUEST_PARAMS request_params_put =  { "PUT", REF_MIDDLWARE_DISABLE_IR_REMOTE_VALID_URI,
                                            strlen(REF_MIDDLWARE_DISABLE_IR_REMOTE_VALID_URI),
                                             NULL, 0,
                                             REF_MIDDLWARE_DISABLE_IR_REMOTE_PAYLOAD,
                                             strlen(REF_MIDDLWARE_DISABLE_IR_REMOTE_PAYLOAD),
                                             (void *)mydata,
                                             SPCallback,
                                             HTTP_PUT};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri  PUT*/
    test_param = request_params_put;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri PUT, enable IR keys*/
    test_param = request_params_put;
    test_param.payload = REF_MIDDLWARE_ENABLE_IR_REMOTE_PAYLOAD;
    test_param.payload_length = strlen(REF_MIDDLWARE_ENABLE_IR_REMOTE_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid method */
    test_param = request_params_put;
    sprintf(test_param.method,"%s","POST");
    test_param.method_code = HTTP_POST;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param = request_params_put;
    test_param.path = REF_MIDDLWARE_DISABLE_IR_REMOTE_INVALID_URI;
    test_param.path_length = strlen(REF_MIDDLWARE_DISABLE_IR_REMOTE_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_MIDDLEWARE_REBOOT_STB_API_REQUEST(void)
{
    VWSS_SP_REQUEST_PARAMS request_params_put =  { "PUT", REF_MIDDLWARE_REBOOT_STB_VALID_URI,
                                            strlen(REF_MIDDLWARE_REBOOT_STB_VALID_URI),
                                             NULL, 0,
                                             NULL, 0,
                                             (void *)mydata,
                                             SPCallback,
                                             HTTP_PUT};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri  PUT*/
    test_param = request_params_put;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid method */
    test_param = request_params_put;
    sprintf(test_param.method,"%s","POST");
    test_param.method_code = HTTP_POST;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid method */
    test_param = request_params_put;
    sprintf(test_param.method,"%s","GET");
    test_param.method_code = HTTP_GET;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param = request_params_put;
    test_param.path = REF_MIDDLWARE_REBOOT_STB_INVALID_URI;
    test_param.path_length = strlen(REF_MIDDLWARE_REBOOT_STB_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Middleware_API_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

