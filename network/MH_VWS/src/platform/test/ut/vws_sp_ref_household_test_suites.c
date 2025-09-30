#include "vws_test_internal.h"
#include <fcntl.h>
#include "vws_test_util.h"

#define HOUSEHOLD_PATH_OTT_REGISTRATION           "/household/%s/notifications/credentials"
#define HOUSEHOLD_CREDENTIALS_QUERY_STRING_VALID    "deviceId=CISCO_STB&hostId=1670"
#define REF_HOUSEHOLD_URI_VALID                         "/household/%s/pins/parental"
#define REF_HOUSEHOLD_URI_ADULT_VALID                         "/household/%s/pins/adult"
#define REF_HOUSEHOLD_PAYLOAD_VALID                        "{\"pin\":\"0000\"}"
#define REF_HOUSEHOLD_PAYLOAD_NEW_PIN_VALID                "{\"pin\":\"FFFF\"\,\"newPin\":\"1234\"}"
#define REF_HOUSEHOLD_PAYLOAD_NEW_PIN_INVALID              "{\"pin\":\"0000\"\,\"newPin\":\"FAFA\"}"
#define REF_HOUSEHOLD_PAYLOAD_NEW_PIN_VALID1               "{\"pin\":\"0000\"\,\"newPin\":\"1234\"}"
#define REF_HOUSEHOLD_PAYLOAD_INVALID                        "{\"pinss\":\"1234\"}"
#define REF_HOUSEHOLD_URI_INVALID                 "/household/%s/pins/parentals"
#define REF_HOUSEHOLD_URI_ADULT_INVALID                 "/household/%s/pins/adults"
#define HOUSEHOLD_PATH                            "11111111111111111111111111111111111111111111111111111111111111111111111111111111111111"



CU_TestInfo ref_household_test_suites[] = {
       {"01 - Credential - Request Process retrieving credentials", Test_01_01_REF_HOUSEHOLD},
       {"02 - Parental Pin validation with Invalid parameters ", Test_01_02_REF_HOUSEHOLD},
        {"03 - Adult Pin validation with Invalid parameters ", Test_01_03_REF_HOUSEHOLD},
CU_TEST_INFO_NULL
};


static bool isCallbackCalled = false;
static int *user_test_data;
static char mydata[50] = "MyData";
static int http_status_code;
static char f_SPCallback_respBuffer[1024]={0};

#if 0
    #define TEST_PRINT(msg)         printf("%s:%d: ",__FUNCTION__,__LINE__); printf msg; printf("\n");
#else
    #define TEST_PRINT(msg)
#endif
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
    if(respBufferSize > 1024){TEST_PRINT(("SPCallback : warning : increase 'f_SPCallback_respBuffer' size.\n"));}
    if(respBuffer){sprintf(f_SPCallback_respBuffer,"%s",respBuffer);}
}


static int init_ref_household_test_suite()
{
    return 0;
}

static int clean_ref_household_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_ref_household_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Credential : Basic]", init_ref_household_test_suite, clean_ref_household_test_suite, ref_household_test_suites};
    return &this_suit_info;
}

static void resetCallbackDefaults(){
    isCallbackCalled = false;
    user_test_data = NULL;
    http_status_code = 0;
    sprintf(f_SPCallback_respBuffer,"%s","");
}

/* test case for house hold credentials */
void Test_01_01_REF_HOUSEHOLD(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", HOUSEHOLD_PATH,
                                               strlen(HOUSEHOLD_PATH),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param;
    UBYTE stb_id[CA_STB_MAX_DATA_LENGTH]={0};
    int household_id_len= 0;
    char local_path[1024]={0};
    int ret = 0;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_CHIP_ID, "12BC");
    household_id_len = strlen("12BC");
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_NUM_BYTES,&household_id_len);
    VWSS_UTIL_GetDeviceId(&stb_id);
    sprintf(local_path,HOUSEHOLD_PATH_OTT_REGISTRATION,stb_id);
    request_params.path = local_path;
    strcpy(request_params.method,"GET");
    request_params.method_code = HTTP_GET;
    request_params.path_length = strlen(request_params.path);
    /* passing with valid params */
    ret = VWSS_SP_Ref_Household_ProcessRequest(&request_params);
     if(!SYSTEM_STATUS_IS_OK(ret))
     {
         CU_FAIL("VWSS_SP_Ref_Household_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
     }

    /*Testing valid internal query params for credentials*/
    test_param = request_params;
    test_param.query = HOUSEHOLD_CREDENTIALS_QUERY_STRING_VALID;
    test_param.query_length = strlen(HOUSEHOLD_CREDENTIALS_QUERY_STRING_VALID);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_Ref_Household_ProcessRequest UT Failed !!!! Reason: Credential query with valid query param failed");
    }

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_Ref_Household_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_Ref_Household_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_Ref_Household_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_Ref_Household_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* Invalid method */
    test_param = request_params;
    strcpy(test_param.method,"POST");
    test_param.method_code = HTTP_POST;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}

/* house hold parental pin validation with Invalid parameters */
void Test_01_02_REF_HOUSEHOLD(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", HOUSEHOLD_PATH,
                                               strlen(HOUSEHOLD_PATH),
                                                NULL,0,
                                                REF_HOUSEHOLD_PAYLOAD_VALID,
                                                strlen(REF_HOUSEHOLD_PAYLOAD_VALID),
                                                (void *)mydata,
                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    UBYTE stb_id[CA_STB_MAX_DATA_LENGTH]={0};
    int household_id_len= 0;
    char local_path[1024]={0};
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_CHIP_ID, "12BC");
    household_id_len = strlen("12BC");
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_NUM_BYTES,&household_id_len);
    VWSS_UTIL_GetDeviceId(&stb_id);
    sprintf(local_path,REF_HOUSEHOLD_URI_VALID,stb_id);
    request_params.path = local_path;
    strcpy(request_params.method,"POST");
    request_params.method_code = HTTP_POST;
    request_params.path_length = strlen(request_params.path);

    /* Invalid path */
    test_param = request_params;
    sprintf(local_path,REF_HOUSEHOLD_URI_INVALID,stb_id);
    test_param.path = local_path;
    test_param.path_length = strlen(test_param.path);
    strcpy(test_param.method,"POST");
    test_param.method_code = HTTP_POST;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid payload  */
    test_param = request_params;
    sprintf(local_path,REF_HOUSEHOLD_URI_VALID,stb_id);
    test_param.path = local_path;
    test_param.path_length = strlen(test_param.path);
    strcpy(test_param.method,"POST");
    test_param.method_code = HTTP_POST;
    test_param.payload= REF_HOUSEHOLD_PAYLOAD_INVALID;
    test_param.payload_length= strlen(REF_HOUSEHOLD_PAYLOAD_INVALID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

   /* Invalid method */
   test_param = request_params;
   strcpy(test_param.method, "DELETE");
   test_param.method_code = HTTP_DELETE;
   CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
   CU_ASSERT_EQUAL(http_status_code,405);
   TEST_PRINT(("[%d]\n",http_status_code));
   resetCallbackDefaults();

   /*new pin in payload*/
    test_param = request_params;
    sprintf(local_path,REF_HOUSEHOLD_URI_VALID,stb_id);
    test_param.path = local_path;
    test_param.path_length = strlen(test_param.path);
    strcpy(test_param.method,"POST");
    test_param.method_code = HTTP_POST;
    test_param.payload= REF_HOUSEHOLD_PAYLOAD_NEW_PIN_VALID;
    test_param.payload_length= strlen(REF_HOUSEHOLD_PAYLOAD_NEW_PIN_VALID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    test_param = request_params;
    sprintf(local_path,REF_HOUSEHOLD_URI_VALID,stb_id);
    test_param.path = local_path;
    test_param.path_length = strlen(test_param.path);
    strcpy(test_param.method,"POST");
    test_param.method_code = HTTP_POST;
    test_param.payload= REF_HOUSEHOLD_PAYLOAD_NEW_PIN_VALID1;
    test_param.payload_length= strlen(REF_HOUSEHOLD_PAYLOAD_NEW_PIN_VALID1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /*new wrong pin in payload*/
    /*newPin always has to be number else return failure*/
    test_param = request_params;
    sprintf(local_path,REF_HOUSEHOLD_URI_VALID,stb_id);
    test_param.path = local_path;
    test_param.path_length = strlen(test_param.path);
    strcpy(test_param.method,"POST");
    test_param.method_code = HTTP_POST;
    test_param.payload= REF_HOUSEHOLD_PAYLOAD_NEW_PIN_INVALID;
    test_param.payload_length= strlen(REF_HOUSEHOLD_PAYLOAD_NEW_PIN_INVALID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

       /* household id as "me" path */
    test_param = request_params;
    sprintf(local_path,REF_HOUSEHOLD_URI_VALID,"me");
    test_param.path = local_path;
    test_param.path_length = strlen(test_param.path);
    strcpy(test_param.method,"POST");
    test_param.method_code = HTTP_POST;
    test_param.payload= REF_HOUSEHOLD_PAYLOAD_VALID;
    test_param.payload_length= strlen(REF_HOUSEHOLD_PAYLOAD_VALID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

     /* Invalid household id */
    test_param = request_params;
    sprintf(local_path,REF_HOUSEHOLD_URI_VALID,"me1");
    test_param.path = local_path;
    test_param.path_length = strlen(test_param.path);
    strcpy(test_param.method,"POST");
    test_param.method_code = HTTP_POST;
    test_param.payload= REF_HOUSEHOLD_PAYLOAD_VALID;
    test_param.payload_length= strlen(REF_HOUSEHOLD_PAYLOAD_VALID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

      /* Invalid household id */
    test_param = request_params;
    sprintf(local_path,REF_HOUSEHOLD_URI_VALID,"341");
    test_param.path = local_path;
    test_param.path_length = strlen(test_param.path);
    strcpy(test_param.method,"POST");
    test_param.method_code = HTTP_POST;
    test_param.payload= REF_HOUSEHOLD_PAYLOAD_VALID;
    test_param.payload_length= strlen(REF_HOUSEHOLD_PAYLOAD_VALID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

}

/* house hold adult pin validation with Invalid parameters */
void Test_01_03_REF_HOUSEHOLD(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", HOUSEHOLD_PATH,
                                               strlen(HOUSEHOLD_PATH),
                                                NULL,0,
                                                REF_HOUSEHOLD_PAYLOAD_VALID,
                                                strlen(REF_HOUSEHOLD_PAYLOAD_VALID),
                                                (void *)mydata,
                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    UBYTE stb_id[CA_STB_MAX_DATA_LENGTH]={0};
    int household_id_len= 0;
    char local_path[1024]={0};
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_CHIP_ID, "12BC");
    household_id_len = strlen("12BC");
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_NUM_BYTES,&household_id_len);
    VWSS_UTIL_GetDeviceId(&stb_id);
    sprintf(local_path,REF_HOUSEHOLD_URI_ADULT_VALID,stb_id);
    request_params.path = local_path;
    strcpy(request_params.method,"POST");
    request_params.method_code = HTTP_POST;
    request_params.path_length = strlen(request_params.path);

    /* Invalid path */
    test_param = request_params;
    sprintf(local_path,REF_HOUSEHOLD_URI_ADULT_INVALID,stb_id);
    test_param.path = local_path;
    test_param.path_length = strlen(test_param.path);
    strcpy(test_param.method,"POST");
    test_param.method_code = HTTP_POST;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid payload  */
    test_param = request_params;
    sprintf(local_path,REF_HOUSEHOLD_URI_ADULT_VALID,stb_id);
    test_param.path = local_path;
    test_param.path_length = strlen(test_param.path);
    strcpy(test_param.method,"POST");
    test_param.method_code = HTTP_POST;
    test_param.payload= REF_HOUSEHOLD_PAYLOAD_INVALID;
    test_param.payload_length= strlen(REF_HOUSEHOLD_PAYLOAD_INVALID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

   /* Invalid method */
   test_param = request_params;
   strcpy(test_param.method, "PUT");
   test_param.method_code = HTTP_PUT;
   CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ProcessRequest(&test_param)));
   CU_ASSERT_EQUAL(http_status_code,405);
   TEST_PRINT(("[%d]\n",http_status_code));
   resetCallbackDefaults();
}


