#include "vws_test_internal.h"
#include <fcntl.h>

#define CMAF_1_0_PATH_LIST_ALL             "/cmaf/applications/"
#define CMAF_1_0_PATH_LIST_1               "/cmaf/applications/com.cisco.vss.packagelauncher~Browser,com.cisco.vss.epgpackagelauncher~epg"
#define CMAF_1_0_PATH_LIST_2               "/cmaf/applications/com.cisco.vss.epgpackagelauncher~epg"
#define CMAF_1_0_PATH_LIST_3               "/cmaf/applications/com.cisco.vss.packagelauncher~Browser"
#define CMAF_1_0_PATH_LIST_4               "/cmaf/applications/com.cisco.vss.packagelauncher,Browser"

#define CMAF_1_0_PATH_CONFIGURE_KEYS             "/cmaf/configurekeys"
#define CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_1   "{\"packageId\" : \"package1\", \"applicationId\" : \"BrowserPDL1\", \"keylist\" : [ 34, 22, 21, 6]}"
#define CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_2   "{\"applicationId\" : \"BrowserPDL1\", \"keylist\" : [ 34, 22, 21, 6]}"
#define CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_3   "{\"packageId\" : \"package1\", \"keylist\" : [ 34, 22, 21, 6]}"
#define CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_4   "{\"packageId\" : \"package1\", \"applicationId\" : \"BrowserPDL1\"}"
#define CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_5   "{\"packageId\" : \"package1\", \"applicationId\" : \"BrowserPDL1\", \"keylist\" : []}"
#define CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_6   "{\"packageId\" : \"package1\", \"applicationId\" : \"BrowserPDL1\", \"keylist\" : [0]}"

void Test_01_01_CMAF_1_0(void);
void Test_01_02_CMAF_1_0(void);
void Test_01_03_CMAF_1_0(void);


CU_TestInfo cmaf_1_0_test_suites[] = {
        {"01 - CMAF 1_0 - LIST API with invalid params", Test_01_01_CMAF_1_0},
        {"02 - CMAF 1_0 - LIST API with valid params",   Test_01_02_CMAF_1_0},
        {"03 - CMAF 1_0 - Configure Keys API",           Test_01_03_CMAF_1_0},
        CU_TEST_INFO_NULL
    };


static bool isCallbackCalled = false;
static int *user_test_data;
static char mydata[50] = "MyData";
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
}


static int init_cmaf_1_0_test_suite()
{
    return 0;
}

static int clean_cmaf_1_0_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_cmaf_1_0_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[CMAF_1_0 : Basic]", init_cmaf_1_0_test_suite, clean_cmaf_1_0_test_suite, cmaf_1_0_test_suites};
    return &this_suit_info;
}

void Test_01_01_CMAF_1_0(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", CMAF_1_0_PATH_LIST_ALL,
                                               strlen(CMAF_1_0_PATH_LIST_ALL),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param;

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }
}

void Test_01_02_CMAF_1_0(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", CMAF_1_0_PATH_LIST_ALL,
                                               strlen(CMAF_1_0_PATH_LIST_ALL),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param;

    /* passing with valid params */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: valid params with LIST_ALL function gets failed !!! BLOCKER ");
    }

    /* passing with valid params */
    test_param = request_params;
    test_param.path = CMAF_1_0_PATH_LIST_1;
    test_param.path_length = strlen(CMAF_1_0_PATH_LIST_1);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: valid params with LIST_1 function gets failed !!! BLOCKER ");
    }

    /* passing with valid params */
    test_param = request_params;
    test_param.path = CMAF_1_0_PATH_LIST_2;
    test_param.path_length = strlen(CMAF_1_0_PATH_LIST_2);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: valid params with LIST_2 function gets failed !!! BLOCKER ");
    }

    /* passing with valid params */
    test_param = request_params;
    test_param.path = CMAF_1_0_PATH_LIST_3;
    test_param.path_length = strlen(CMAF_1_0_PATH_LIST_3);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: valid params with LIST_3 function gets failed !!! BLOCKER ");
    }

    /* passing with valid params */
    test_param = request_params;
    test_param.path = CMAF_1_0_PATH_LIST_4;
    test_param.path_length = strlen(CMAF_1_0_PATH_LIST_4);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: valid params with LIST_4 function gets failed !!! BLOCKER ");
    }
}
void Test_01_03_CMAF_1_0(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", CMAF_1_0_PATH_CONFIGURE_KEYS,
                                               strlen(CMAF_1_0_PATH_CONFIGURE_KEYS),
                                                NULL, 0, CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_1,
                                                strlen(CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_1),
                                                (void *)mydata,
                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param;
    /* passing with valid params */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: valid params with configure keys gets failed !!! BLOCKER ");
    }
    /*Request without packageId in payload */
    test_param = request_params;
    test_param.payload = CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_2;
    test_param.payload_length = strlen(CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_2);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: missing packageId in payload is not taken care");
    }
    /*Request without applicationId in payload */
    test_param = request_params;
    test_param.payload = CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_3;
    test_param.payload_length = strlen(CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_3);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: missing applicationId in payload is not taken care");
    }
    /*Request without keylist in payload */
    test_param = request_params;
    test_param.payload = CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_4;
    test_param.payload_length = strlen(CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_4);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: missing keylist in payload is not taken care");
    }
    /*Request with empty keylist in payload */
    test_param = request_params;
    test_param.payload = CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_5;
    test_param.payload_length = strlen(CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_5);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: empty keylist in payload failed");
    }
    /*Request with default key in payload */
    test_param = request_params;
    test_param.payload = CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_6;
    test_param.payload_length = strlen(CMAF_1_0_PATH_CONFIGURE_KEYS_PAYLOAD_6);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CMAF_1_0_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CMAF_1_0_ProcessRequest UT Failed !!!! Reason: empty keylist in payload failed");
    }
}

