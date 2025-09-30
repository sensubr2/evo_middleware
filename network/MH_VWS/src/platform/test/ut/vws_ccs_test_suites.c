#include "vws_test_internal.h"
#include "type.h"
#include <fcntl.h>

#define CCS_PLAYOUT_MAIN            "/ccs/devices/456/control/playout/main"
#define CCS_PLAYOUT_MAIN_SPEED      "/ccs/devices/456/control/playout/main/speed"
#define CCS_PLAYOUT_MAIN_POSITION   "/ccs/devices/456/control/playout/main/position"
#define CCS_PLAYOUT_MAIN_VOLUME     "/ccs/devices/456/control/playout/main/volume"
#define CCS_PLAYOUT_MAIN_SNAPSHOT   "/ccs/devices/456/control/playout/main/snapshot"
#define CCS_CONTROL_KEY   		"/ccs/devices/456/control/key"
#define CCS_PLATFORM_FTI_SETUP      "/ccs/devices/456/platform/install"
#define CCS_UI_DIALOG      "/ccs/devices/123/control/ui/dialogue"

#define CCS_SNAPSHOT_VALID_PAYLOAD                "{\"width\":100 ,\"height\":150,\"format\":\"bmp\"}"
#define CCS_SNAPSHOT_PAYLOAD_WITHOUT_WIDTH        "{\"height\":100 ,\"format\":\"bmp\"}"
#define CCS_SNAPSHOT_PAYLOAD_WITHOUT_HEIGHT       "{\"width\":100,\"format\":\"bmp\"}"
#define CCS_SNAPSHOT_PAYLOAD_INVALID_FORMAT       "{\"width\":100 ,\"height\":150,\"format\":\"jpg\"}"
#define CCS_SNAPSHOT_PAYLOAD_WITHOUT_FORMAT       "{\"width\":100 ,\"height\":150}"

#define CCS_CONTROL_KEY_PAYLOAD                   "{\"messagetype\":4 ,\"down-flag\":0,\"key\":2345}"
#define CCS_CONTROL_KEY_INVALID_PAYLOAD_1           "{\"message_type\":4 ,\"down-flag\":1,\"key\":1234}"
#define CCS_CONTROL_KEY_INVALID_PAYLOAD_2           "{\"messagetype\":4,\"key\":1234}"
#define CCS_CONTROL_KEY_INVALID_PAYLOAD_3           "{\"messagetype\":4}"

#define CCS_PLAYOUT_MAIN_VOLUME_PAYLOAD             "{\"level\":10 ,\"mute\":1}"
#define CCS_PLAYOUT_MAIN_SPEED_PAYLOAD             "{\"playbackspeed\":2000}"
#define CCS_PLAYOUT_MAIN_POSITION_PAYLOAD             "{\"position\":10}"
#define CCS_PLAYOUT_MAIN_PAYLOAD                 "{\"instance\":{\"id\":\"dvb:00AC.0007.13F7\"},\"playerState\":{\"position\":0}}"
#define CCS_PLAYOUT_MAIN_PAYLOAD_1                "{\"instance\":{\"id\":\"\pps\123\"},\"playerState\":{\"position\":1}}"


CU_TestInfo ccs_test_suites[] = {
        {"01 - CCS - Request Process API", Test_01_01_CCS},
        {"02 - CCS - Getting main player speed info", Test_01_02_CCS},
        {"03 - CCS - Getting main player position info", Test_01_03_CCS},
        {"04 - CCS - Getting main volume info", Test_01_04_CCS},
        {"05 - CCS - Create Snapshot ",Test_01_05_CCS},
        {"06 - CCS - control key ",Test_01_06_CCS},
        {"07 - CCS - Standby service unavailable ",Test_01_07_CCS},
        {"08 - CCS - Should be able to configure fti default parameter and home Ts ",Test_01_08_CCS},
        {"09 - CCS - Should not able to configure fti default parameter and home Ts ",Test_01_09_CCS},
        {"10 - CCS - CCS_PUT_VOLUME_MUTE ",Test_01_10_CCS},
        {"11 - CCS - CCS_PUT_POSITION ",Test_01_11_CCS},
        {"12 - CCS - CCS_PUT_SPEED ",Test_01_12_CCS},
        {"13 - CCS - CCS_PUT_PLAY ",Test_01_13_CCS},
        {"14 - CCS - Getting the list of audio languages ",Test_01_14_CCS_should_getAudioTracksList},
        {"15 - CCS - Should not be able to list the audio languages ",Test_01_15_CCS_should_not_getAudioTracksList},
        {"16 - CCS - Get UI Dialog resource ",Test_01_16_CCS},
        CU_TEST_INFO_NULL
    };

static bool isCallbackCalled = false;
static int *user_test_data;
static int http_status_code;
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
static void Test_01_05_CCS_SPCallback( void *userData,
                                      uint32_t httpCode,
                                      int32_t respSize,
                                      const char* contentType,
                                      bool completed,
                                      const char *additionalHeader,
                                      const char *respBuffer,
                                      uint32_t respBufferSize,
                                      bool redirect)
{
   int *expected_http_code = (int*)userData;

   CU_ASSERT_EQUAL(httpCode,*expected_http_code);
}

static void Test_01_06_CCS_SPCallback( void *userData,
                                      uint32_t httpCode,
                                      int32_t respSize,
                                      const char* contentType,
                                      bool completed,
                                      const char *additionalHeader,
                                      const char *respBuffer,
                                      uint32_t respBufferSize,
                                      bool redirect)
{
    user_test_data = (int *)userData;

    isCallbackCalled = true;
}

static void Test_01_07_CCS_SPCallback( void *userData,
                                      uint32_t httpCode,
                                      int32_t respSize,
                                      const char* contentType,
                                      bool completed,
                                      const char *additionalHeader,
                                      const char *respBuffer,
                                      uint32_t respBufferSize,
                                      bool redirect)
{
    user_test_data = (int *)userData;

    isCallbackCalled = true;
}


static int init_ccs_test_suite()
{
    return 0;
}

static int clean_ccs_test_suite()
{
    return 0;
}

#if 0
CU_ErrorCode VWS_CUNIT_Suite1(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[64];
    USHORT          suite_num;

    CU_TestInfo test_info[] = {
        {"01 - CCS - Request Process API", Test_01_01_CCS},
        {"02 - CCS - Getting main player speed info", Test_01_02_CCS},
        {"03 - CCS - Getting main player position info", Test_01_03_CCS},
        {"04 - CCS - Getting main volume info", Test_01_04_CCS},
        CU_TEST_INFO_NULL
    };

    CU_SuiteInfo suite[] = {
        {"01 - Context and Control API Suite", suite_init_func_dummy, suite_cleanup_func_dummy, test_info},
        CU_SUITE_INFO_NULL
    };

    error = CU_register_suites(suite);
    suite_num = 1;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);

    return error;
}
#endif /* 0 */

CU_SuiteInfo * get_ccs_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[CCS : Basic]", init_ccs_test_suite, clean_ccs_test_suite, ccs_test_suites};
    return &this_suit_info;
}

void Test_01_01_CCS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", CCS_PLAYOUT_MAIN,
                                               strlen(CCS_PLAYOUT_MAIN),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param;

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with valid params */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

    /* its to be added for other CCS request function */
#if 0
    /* Check callback is called or not */
    sleep(2);
    if(!isCallbackCalled)
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Callback is not called ");
    }

    /* Check the user data received in callback have proper data */
    if(isCallbackCalled)
    {
        if(strcmp(user_test_data, mydata))
        {
            CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: User data value is chnaged ");
        }
    }
#endif /* 0 */
}

void Test_01_02_CCS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  {    "GET", CCS_PLAYOUT_MAIN_SPEED,
                                                  strlen(CCS_PLAYOUT_MAIN_SPEED),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest Failed !!!!");
    }
}

void Test_01_03_CCS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  {    "GET", CCS_PLAYOUT_MAIN_POSITION,
                                                  strlen(CCS_PLAYOUT_MAIN_POSITION),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback};


    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest Failed !!!!");
    }
}

void Test_01_04_CCS(void)
{

/*CCS_PLAYOUT_MAIN_VOLUME is not valid API*/
#if 0
    VWSS_SP_REQUEST_PARAMS request_params =  {    "GET", CCS_PLAYOUT_MAIN_VOLUME,
                                                  strlen(CCS_PLAYOUT_MAIN_VOLUME),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest Failed !!!!");
    }
#endif

}

void Test_01_05_CCS(void)
{

#ifdef ENABLE_RCE_SUPPORT
	http_status_code = 201;
    VWSS_SP_REQUEST_PARAMS request_params =  {  "GET",
                                                CCS_PLAYOUT_MAIN_SNAPSHOT,
                                                strlen(CCS_PLAYOUT_MAIN_SNAPSHOT),
                                                NULL,
                                                0,
                                                CCS_SNAPSHOT_VALID_PAYLOAD,
                                                strlen(CCS_SNAPSHOT_VALID_PAYLOAD),
                                                (void *)&http_status_code,
                                                Test_01_05_CCS_SPCallback};
   if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest Failed !!!!");
    }

   /* Below are negative test cases */

   /* mandatory param ,width missing */
   request_params.payload = CCS_SNAPSHOT_PAYLOAD_WITHOUT_WIDTH;
   request_params.payload_length = strlen(CCS_SNAPSHOT_PAYLOAD_WITHOUT_WIDTH);
   //request_params.user_data = 400;
    http_status_code = 400;
   if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params)))
   {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest Failed !!!!");
   }

   /* mandatory param ,height missing */
   request_params.payload = CCS_SNAPSHOT_PAYLOAD_WITHOUT_HEIGHT;
   request_params.payload_length = strlen(CCS_SNAPSHOT_PAYLOAD_WITHOUT_HEIGHT);

   if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params)))
   {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest Failed !!!!");
   }

    /* mandatory param ,format missing */
    request_params.payload = CCS_SNAPSHOT_PAYLOAD_WITHOUT_FORMAT;
    request_params.payload_length = strlen(CCS_SNAPSHOT_PAYLOAD_WITHOUT_FORMAT);

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params)))
    {
      CU_FAIL("VWSS_SP_CCS_ProcessRequest Failed !!!!");
    }

    /* format not suppoted*/
   request_params.payload = CCS_SNAPSHOT_PAYLOAD_INVALID_FORMAT;
   request_params.payload_length = strlen(CCS_SNAPSHOT_PAYLOAD_INVALID_FORMAT);

   if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params)))
   {
       CU_FAIL("VWSS_SP_CCS_ProcessRequest Failed !!!!");
   }

#endif
}
void Test_01_06_CCS(void)
{
#if 0     //FIFO test removed
    int ret=-1,fifo_ReadFD=-1,key;
#endif
    http_status_code=200;
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", CCS_CONTROL_KEY,
                                               strlen(CCS_CONTROL_KEY),
                                                NULL, 0, CCS_CONTROL_KEY_PAYLOAD, strlen(CCS_CONTROL_KEY_PAYLOAD),
                                                (void *)&http_status_code,
                                                Test_01_06_CCS_SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param = {0};
#if 0
    ret = mkfifo("/tmp/fifo/vwss_fifo",S_IRWXU);
    if (ret != 0)
    {
	CU_FAIL("Error creating fifo\n");
    }
    else
    {
		/*Open for read, else open for write will fail*/
 	fifo_ReadFD = open("/tmp/fifo/vwss_fifo",(unsigned int)O_RDONLY | (unsigned int)O_NONBLOCK);
	if (fifo_ReadFD > 0)
	{
		if(!SYSTEM_STATUS_IS_OK(VWSS_SP_ConfigureFifoDevice()))
		{
        		CU_FAIL("VWSS_SP_ConfigureFifoDevice failed");

		}
	}
	else
		CU_FAIL("FIFO open for Read failed ");
    }
#endif

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: NULL Path param validation is not taken care");
    }
    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, '\0', 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = "/ccs/devices/456/control/keyyy";
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid payload param */
    test_param = request_params;
    test_param.payload = CCS_CONTROL_KEY_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(CCS_CONTROL_KEY_INVALID_PAYLOAD_1);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: payload invalid ");
    }
    /* passing with invalid payload syntax */
    test_param = request_params;
    test_param.payload = CCS_CONTROL_KEY_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(CCS_CONTROL_KEY_INVALID_PAYLOAD_2);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: payload invalid ");
    }

    /* passing with invalid payload syntax */
    test_param = request_params;
    test_param.payload = CCS_CONTROL_KEY_INVALID_PAYLOAD_3;
    test_param.payload_length = strlen(CCS_CONTROL_KEY_INVALID_PAYLOAD_3);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: payload invalid ");
    }


    /* passing NULL payload */
    test_param = request_params;
    test_param.payload = NULL;
    test_param.payload_length = 0;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: NULL payload  ");
    }

#if 0
        //FIFO success case is removed

    /* passing with valid params */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }


    read(fifo_ReadFD,(void*)&key,sizeof(int));
    /* Check callback is called or not */
    sleep(2);
    if(!isCallbackCalled)
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Callback is not called ");
    }

    /* Check the user data received in callback have proper data */
    if(isCallbackCalled)
    {
        if(*user_test_data!= http_status_code)
        {
            CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: User data value is changed ");
        }
    }


    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CloseFifoDevice()))
    {
       	CU_FAIL("Close fifo failed");

    }

#endif
}

/*
    CCS get request in STB standby and normal mode.
    a. Set the box to stanby
    b. Send send the CCS get playout main request, followed by CCS control key.
    c. Set the box to Normal mode
    d. Send send the CCS get playout main request, followed by CCS control key.
*/
void Test_01_07_CCS(void)
{

    OPERATING_MODES stb_mode = STANDBY_MODE;

	http_status_code=200;

    VWSS_SP_REQUEST_PARAMS request_params_playout =  { "GET", CCS_PLAYOUT_MAIN,
                                               strlen(CCS_PLAYOUT_MAIN),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS request_params_CCS_key =  { "PUT", CCS_CONTROL_KEY,
                                               strlen(CCS_CONTROL_KEY),
                                                NULL, 0, CCS_CONTROL_KEY_PAYLOAD, strlen(CCS_CONTROL_KEY_PAYLOAD),
                                                (void *)&http_status_code,
                                                Test_01_07_CCS_SPCallback};

    /* Set standby state*/
    if (OK != APISetSTBOperatingMode(stb_mode,0))
    {
		CU_FAIL("APISetSTBOperatingMode UT Failed !!!! Reason: Can't set standby");
    }

    /* Get playout main resource status */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params_playout)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Failed to process Playout resource");
    }

    /* Send CSS remote keys */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params_CCS_key)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Failed to send CCS remote keys");
    }

	stb_mode = NORMAL_MODE;

    /* Set standby state*/
    if (OK != APISetSTBOperatingMode(stb_mode,0))
    {
		CU_FAIL("APISetSTBOperatingMode UT Failed !!!! Reason: Can't set Normal mode");
    }

    /* Get playout main resource status */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params_playout)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Failed to Get playout main resource status");
    }

    /* Send CSS remote keys */
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params_CCS_key)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Failed to send CCS remote keys");
    }


}

void Test_01_08_CCS(void)
{

    VWSS_SP_REQUEST_PARAMS request_params_CCS_fti =  { "PUT", CCS_PLATFORM_FTI_SETUP,
                                               strlen(CCS_PLATFORM_FTI_SETUP),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params_CCS_fti)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Failed to setup fti default parameters ");
    }

}

/* Should run after test 8 where once fit done set as true . It represents failed senario for fti setup. */
void Test_01_09_CCS(void)
{

    VWSS_SP_REQUEST_PARAMS request_params_CCS_fti =  { "PUT", CCS_PLATFORM_FTI_SETUP,
                                               strlen(CCS_PLATFORM_FTI_SETUP),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    SP_CCS_CONTEXT ctx_CCS_fti = { &request_params_CCS_fti, NULL, CCS_REQ_TYPE_PLATFORM_FTI_SETUP, 0, 0, NULL, NULL, NULL };
    ctx_CCS_fti.ccs_req_type = CCS_REQ_TYPE_PLATFORM_FTI_SETUP;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ExecReqAndFrameJSONResp(&ctx_CCS_fti)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: able to setup fti default parameters ");
    }

}

void Test_01_10_CCS(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", CCS_PLAYOUT_MAIN_VOLUME,
                                               strlen(CCS_PLAYOUT_MAIN_VOLUME),
                                                NULL, 0, CCS_PLAYOUT_MAIN_VOLUME_PAYLOAD, strlen(CCS_PLAYOUT_MAIN_VOLUME_PAYLOAD),
                                                (void *)&http_status_code,
                                                Test_01_07_CCS_SPCallback}; /*use the same call back*/
 VWSS_SP_REQUEST_PARAMS test_param = {0};
	http_status_code=200;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: NULL Path param validation is not taken care");
    }
    test_param = request_params;
    memset(test_param.method, '\0', 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }
    test_param = request_params;
    test_param.path = "/ccs/devices/456/control/playout/main/volumee";
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}
void Test_01_11_CCS(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", CCS_PLAYOUT_MAIN_POSITION,
                                               strlen(CCS_PLAYOUT_MAIN_POSITION),
                                                NULL, 0, CCS_PLAYOUT_MAIN_POSITION_PAYLOAD, strlen(CCS_PLAYOUT_MAIN_POSITION_PAYLOAD),
                                                (void *)&http_status_code,
                                                Test_01_07_CCS_SPCallback};  /*use the same call back*/
 VWSS_SP_REQUEST_PARAMS test_param = {0};
	http_status_code=200;
 /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: NULL Path param validation is not taken care");
    }
    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, '\0', 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = "/ccs/devices/456/control/playout/main/position1";
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}
void Test_01_12_CCS(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", CCS_PLAYOUT_MAIN_SPEED,
                                               strlen(CCS_PLAYOUT_MAIN_SPEED),
                                                NULL, 0, CCS_PLAYOUT_MAIN_SPEED_PAYLOAD, strlen(CCS_PLAYOUT_MAIN_SPEED_PAYLOAD),
                                                (void *)&http_status_code,
                                                Test_01_07_CCS_SPCallback};  /*use the same call back*/
  VWSS_SP_REQUEST_PARAMS test_param = {0};
	http_status_code=200;
 /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: NULL Path param validation is not taken care");
    }
    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, '\0', 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = "/ccs/devices/456/control/playout/main/volumee";
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}
void Test_01_13_CCS(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", CCS_PLAYOUT_MAIN,
                                               strlen(CCS_PLAYOUT_MAIN),
                                                NULL, 0, CCS_PLAYOUT_MAIN_PAYLOAD, strlen(CCS_PLAYOUT_MAIN_PAYLOAD),
                                                (void *)&http_status_code,
                                               Test_01_07_CCS_SPCallback };  /*use the same call back*/
 VWSS_SP_REQUEST_PARAMS test_param = {0};
	http_status_code=200;
 /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: NULL Path param validation is not taken care");
    }
    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, '\0', 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = "/ccs/devices/456/control/playout/main/";
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }
    test_param = request_params;
    test_param.payload = CCS_PLAYOUT_MAIN_PAYLOAD_1;
    test_param.payload_length = strlen(CCS_PLAYOUT_MAIN_PAYLOAD_1);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }
}

void Test_01_14_CCS_should_getAudioTracksList(void)
{

    /*Define Params*/
    VWSS_SP_REQUEST_PARAMS request_params_CCS_Audio =  { "GET", CCS_PLAYOUT_MAIN,
                                               strlen(CCS_PLAYOUT_MAIN),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    /*Action, Assert*/
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params_CCS_Audio)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Unable to setup Audio List Params for Valid URL");
    }
}

void Test_01_15_CCS_should_not_getAudioTracksList(void)
{
    /*Define Params - No Params*/

    /*Action, Assert*/
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: Able to setup Audio List Params for Invalid URL ");
    }
}


void Test_01_16_CCS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  {    "GET", CCS_UI_DIALOG,
                                                  strlen(CCS_UI_DIALOG),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_CCS_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest Failed !!!!");
    }
}

