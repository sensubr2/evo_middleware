#include "vws_test_internal.h"
#include <fcntl.h>

#define TMS_PATH_OTT_REGISTRATION           "/tms/ott/registration"
#define TMS_QUERY_OTT_REGISTRATION          "hostId=4185"



void Test_01_01_TMS(void);


CU_TestInfo tms_test_suites[] = {
        {"01 - TMS - Request Process OTT Registration API", Test_01_01_TMS},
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


static int init_tms_test_suite()
{
    return 0;
}

static int clean_tms_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_tms_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[TMS : Basic]", init_tms_test_suite, clean_tms_test_suite, tms_test_suites};
    return &this_suit_info;
}

void Test_01_01_TMS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", TMS_PATH_OTT_REGISTRATION,
                                               strlen(TMS_PATH_OTT_REGISTRATION),
                                                TMS_QUERY_OTT_REGISTRATION, strlen(TMS_QUERY_OTT_REGISTRATION), NULL, 0,
                                                (void *)mydata,
                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param;

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_TMS_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_TMS_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_TMS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_TMS_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_TMS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_TMS_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_TMS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_TMS_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with valid params */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_TMS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_TMS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }
}
    
