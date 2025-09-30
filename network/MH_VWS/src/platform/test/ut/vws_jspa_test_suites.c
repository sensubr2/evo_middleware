#include "vws_test_internal.h"
#include "vwss_api_types.h"

#undef THREAD_POOL_ENABLE

#define HTTP_METHOD_POST  "POST"
#define HTTP_METHOD_GET  "GET"
#define HTTP_METHOD_PUT  "PUT"

#define JSPA_VGC_PATH ""

#define JSPA_VERIFY_PIN_PATH "/jspa/query/vgc/verifyPin"
#define JSPA_VERIFY_PIN_QUERY "pinvalue=1111"

#define JSPA_CHANGE_PIN_PATH "/jspa/query/vgc/changePin"
#define JSPA_CHANGE_PIN_QUERY "pinvalue=1234"


#define JSPA_STBINFO_PATH "/jspa/query/stbInfo"
#define JSPA_STBINFO_ATTRIBUTES_1 "attributes=manufactureName"
#define JSPA_STBINFO_ATTRIBUTES_2 "attributes=manufactureName,modelName"

#define JSPA_HDMIINFO_PATH "/jspa/query/hdmiInfo"
#define JSPA_HDMIINFO_SINGLE_ATTRIBUTE "attributes=manufacturerName"
#define JSPA_HDMIINFO_MULTPL_ATTRIBUTE "attributes=hdmiConnectionState,serialNo"
#define JSPA_HDMIINFO_SINGLE_ERROR_ATTRIB "attributes=abc"
#define JSPA_HDMIINFO_MULTPL_ERROR_ATTRIB "attributes=hdmiConnectionState,abc"
#define JSPA_HDMIINFO_SET_SINGLE_PAYLOAD "{ \"manufacturerName\" : \"qwer\" }"
#define JSPA_HDMIINFO_SET_MULTPL_PAYLOAD "{ \"manufacturerName\" : \"qwer\", \
                                           \"preferredHDResolution\" : 1 }"

#define JSPA_AUDIO_PATH "/jspa/query/audioControl"
#define JSPA_AUDIO_GET_ATTRIBUTES_1 "attributes=hdmiAudioDelay"
#define JSPA_AUDIO_GET_ATTRIBUTES_2 "attributes=spdifAudioDelay,hdmiAudioOutput"
#define JSPA_AUDIO_GET_INVALID_ATTRIBUTES_1 "attributes=xxx"
#define JSPA_AUDIO_GET_INVALID_ATTRIBUTES_2 "attributes=xxx,hdmiAudioOutput"
#define JSPA_AUDIO_SET_PAYLOAD_1     "{\"hdmiAudioDelay\" : 100}"
#define JSPA_AUDIO_SET_PAYLOAD_2     "{\"hdmiAudioDelay\" : 50,\"spdifAudioDelay\" : 150}"
#define JSPA_AUDIO_SET_INVALID_PAYLOAD_1     "{\"xxx\" : 10}"
#define JSPA_AUDIO_SET_INVALID_PAYLOAD_2     "{\"hdmiAudioDelay\" : 50,\"xxx\" : 15}"

#define JSPA_POWER_MANAGER_GET_PATH                   "/jspa/query/powerMode"
#define JSPA_POWER_MANAGER_GOTO_STANDBY_PATH         "/jspa/query/powerMode/gotostandby"
#define JSPA_POWER_MANAGER_REBOOT_PATH                "/jspa/query/powerMode/reboot"
#define JSPA_POWER_MANAGER_WAKEUP_PATH                "/jspa/query/powerMode/wakeup"

#define JSPA_POWER_MANAGER_GOTO_ACTIVE_STANDBY_QUERY       "mode=0"
#define JSPA_POWER_MANAGER_SHUTDOWN_QUERY                    "mode=1"
#define JSPA_POWER_MANAGER_GOTO_PASSIVE_STANDBY_QUERY      "mode=2"

#define JSPA_VIDEO_PATH "/jspa/query/videoControl"
#define JSPA_VIDEO_GET_ATTRIBUTES_1 "attributes=videoFormat"
#define JSPA_VIDEO_GET_ATTRIBUTES_2 "attributes=videoResolution,videoAspectRatio"
#define JSPA_VIDEO_GET_INVALID_ATTRIBUTES_1 "attributes=yyy"
#define JSPA_VIDEO_GET_INVALID_ATTRIBUTES_2 "attributes=xxx,videoOutputPrimary"
#define JSPA_VIDEO_SET_PAYLOAD_1     "{\"videoOutputPrimary\" : 1}"
#define JSPA_VIDEO_SET_PAYLOAD_2     "{\"videoFormat\" : 3,\"videoResolution\" : 3}"
#define JSPA_VIDEO_SET_INVALID_PAYLOAD_1     "{\"xxx\" : 1}"
#define JSPA_VIDEO_SET_INVALID_PAYLOAD_2     "{\"videoOutputPrimary\" : 1,\"yyy\" : 1}"

#define JSPA_CMAF_INSTALL_PATH "/jspa/query/cmaf/install"
#define JSPA_CMAF_INSTALL_QUERY "requestId=1&appBundleURL=http://10.197.37.5/crxfiles/Pincode.crx"
#define JSPA_CMAF_INSTALL_QUERY_2 "requestId=2&appBundleURL=http://10.197.37.5/crxfiles/Pincode.crx"
#define JSPA_CMAF_INSTALL_INVALID_QUERY_1 "requestId=2"
#define JSPA_CMAF_INSTALL_INVALID_QUERY_2 "appBundleURL=http://10.197.37.5/crxfiles/Pincode.crx"

#define JSPA_CMAF_LIST_PATH "/jspa/query/cmaf/list"
#define JSPA_CMAF_LIST_QUERY_VALID "requestId=1"
#define JSPA_CMAF_LIST_QUERY_INVALID_1 "requestId=a"
#define JSPA_CMAF_LIST_QUERY_INVALID_2 "rquestId=1"
#define JSPA_CMAF_LIST_QUERY_INVALID_3 ""

#define JSPA_CMAF_LAUNCH_PATH "/jspa/query/cmaf/launch"
#define JSPA_CMAF_LAUNCH_QUERY "requestId=1&appHandle=3"
#define JSPA_CMAF_LAUNCH_QUERY_2 "requestId=2&appHandle=4"
#define JSPA_CMAF_LAUNCH_INVALID_QUERY_1 "requestId=2"
#define JSPA_CMAF_LAUNCH_INVALID_QUERY_2 "appHandle=3"

#define JSPA_CMAF_START_ACTIVITY_PATH "/jspa/query/cmaf/startActivity"
#define JSPA_CMAF_START_ACTIVITY_QUERY "action=http://webintents.org/share&type=text/uri-list"
#define JSPA_CMAF_START_ACTIVITY_INVALID_QUERY_1 "action=&type=text/uri-list"
#define JSPA_CMAF_START_ACTIVITY_INVALID_QUERY_2 "action=http://webintents.org/view&type="
#define JSPA_CMAF_START_ACTIVITY_PAYLOAD "{\"data\":\"http://news.bbc.co.uk\"}"

#define JSPA_CMAF_INTENT_RESPONSE_PATH "/jspa/query/cmaf/intentResponse"
#define JSPA_CMAF_INTENT_RESPONSE_QUERY "intentHandle=2&intentStatus=0"
#define JSPA_CMAF_INTENT_RESPONSE_INVALID_QUERY_1 "intentHandle=&intentStatus=0"
#define JSPA_CMAF_INTENT_RESPONSE_INVALID_QUERY_2 "intentHandle=3&intentStatus="
#define JSPA_CMAF_INTENT_RESPONSE_PAYLOAD "{\"data\":\"Intent Processed successfully\"}"

static bool isCallbackCalled = false;
static int *user_test_data;
static int http_status_code;
static char mydata[50] = "MyData";

CU_TestInfo jspa_test_suite[] = {

    {"01 - JSPA - Verify pin", Test_01_01_JSPA},
    {"02 - JSPA - Change pin", Test_01_02_JSPA},
    {"03 - JSPA - STB info", Test_01_03_JSPA},
    {"04 - JSPA - STB info with single attribute", Test_01_04_JSPA},
    {"05 - JSPA - STB info with single multiple attribute", Test_01_05_JSPA},

    {"06 - JSPA - HDMI info Get", Test_01_06_JSPA},
    {"07 - JSPA - HDMI info Get with Single attribute", Test_01_07_JSPA},
    {"08 - JSPA - HDMI info Get with multiple attributes", Test_01_08_JSPA},
    {"09 - JSPA - HDMI info Get with error arribute", Test_01_09_JSPA},
    {"10 - JSPA - HDMI info Get with error attributes", Test_01_10_JSPA},
    {"11 - JSPA - HDMI info Set with empty payload", Test_01_11_JSPA},
    {"12 - JSPA - HDMI info Set with single payload", Test_01_12_JSPA},
    {"13 - JSPA - HDMI info Set with multiple payload", Test_01_13_JSPA},

    {"14 - JSPA - GET Audio Control for all attributes", Test_01_14_JSPA},
    {"15 - JSPA - GET Audio Control single attribute", Test_01_15_JSPA},
    {"16 - JSPA - GET Audio Control multiple attributes", Test_01_16_JSPA},
    {"17 - JSPA - GET Audio Control with single invalid attribute", Test_01_17_JSPA},
    {"18 - JSPA - GET Audio Control with valid and invalid attributes", Test_01_18_JSPA},
    {"19 - JSPA - SET Audio Control single payload", Test_01_19_JSPA},
    {"20 - JSPA - SET Audio Control multiple payload", Test_01_20_JSPA},
    {"21 - JSPA - SET Audio Control with invalid payload", Test_01_21_JSPA},
    {"22 - JSPA - SET Audio Control with valid and invalid payload", Test_01_22_JSPA},

    {"23 - JSPA - GET Video Control for all attributes", Test_01_23_JSPA},
    {"24 - JSPA - GET Video Control single attribute", Test_01_24_JSPA},
    {"25 - JSPA - GET Video Control multiple attributes", Test_01_25_JSPA},
    {"26 - JSPA - GET Video Control with single invalid attribute", Test_01_26_JSPA},
    {"27 - JSPA - GET Video Control with valid and invalid attributes", Test_01_27_JSPA},
    {"28 - JSPA - SET Video Control single payload", Test_01_28_JSPA},
    {"29 - JSPA - SET Video Control multiple payload", Test_01_29_JSPA},
    {"30 - JSPA - SET Video Control with invalid payload", Test_01_30_JSPA},
    {"31 - JSPA - SET Video Control with valid and invalid payload", Test_01_31_JSPA},

    {"32 - JSPA - POWER MNGR GET Power Mode", Test_01_32_JSPA},
    {"33 - JSPA - POWER MNGR GO TO ACTIVE Standby ", Test_01_33_JSPA},
    {"34 - JSPA - POWER MNGR GO TO PASSIVE Standby ", Test_01_34_JSPA},
    {"35 - JSPA - POWER MNGR Shut Down The BOX", Test_01_35_JSPA},
    {"36 - JSPA - POWER MNGR Wake Up [Come Out Of Standby]", Test_01_36_JSPA},
    {"37 - JSPA - POWER MNGR Reboot the BOX", Test_01_37_JSPA},
    {"38 - JSPA - POWER MNGR Invalid GET Power Mode Query", Test_01_38_JSPA},
    {"39 - JSPA - POWER MNGR Invalid Go To StandBy Query", Test_01_39_JSPA},
    {"40 - JSPA - POWER MNGR Set Invalid Standby Mode", Test_01_40_JSPA},
    {"41 - JSPA - POWER MNGR Invalid Shut Down Query", Test_01_41_JSPA},
    {"42 - JSPA - POWER MNGR Invalid Wake Up Query", Test_01_42_JSPA},
    {"43 - JSPA - CMAF Install App with valid CRX url and requestId", Test_01_43_JSPA},
    {"44 - JSPA - CMAF List with Valid and Invalid Payload", Test_01_44_JSPA},
    {"45 - JSPA - CMAF Launch App with valid appHandle and requestId", Test_01_45_JSPA},
    {"46 - JSPA - CMAF StartActivity for webintents", Test_01_46_JSPA},
    {"47 - JSPA - CMAF IntentResponse for webintents", Test_01_47_JSPA},


    CU_TEST_INFO_NULL
};

static void VWSSSPCallback( void *userData,
                        uint32_t httpCode, int32_t respSize, const char* contentType,
                        bool completed, const char *additionalHeader, const char *respBuffer,
                        uint32_t respBufferSize, bool redirect)
{
    isCallbackCalled = true;
    user_test_data = (int *)userData;
    /* do nothing */
}

static int init_jspa_test_suite()
{
    VWSS_SP_JSPA_Init();

    return 0;
}

static int clean_jspa_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_jspa_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[JSPA : Basic]",
        init_jspa_test_suite, init_jspa_test_suite, jspa_test_suite};

    return &this_suit_info;
}

void Test_01_01_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_VERIFY_PIN_PATH, strlen(JSPA_VERIFY_PIN_PATH),
                    JSPA_VERIFY_PIN_QUERY, strlen(JSPA_VERIFY_PIN_QUERY),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with valid params */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_02_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_CHANGE_PIN_PATH, strlen(JSPA_CHANGE_PIN_PATH),
                    JSPA_CHANGE_PIN_QUERY, strlen(JSPA_CHANGE_PIN_QUERY),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_03_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_STBINFO_PATH, strlen(JSPA_STBINFO_PATH),
                    NULL, 0, NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_04_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_STBINFO_PATH, strlen(JSPA_STBINFO_PATH),
                    JSPA_STBINFO_ATTRIBUTES_1, strlen(JSPA_STBINFO_ATTRIBUTES_1),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_05_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_STBINFO_PATH, strlen(JSPA_STBINFO_PATH),
                    JSPA_STBINFO_ATTRIBUTES_2, strlen(JSPA_STBINFO_ATTRIBUTES_2),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_06_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_HDMIINFO_PATH, strlen(JSPA_HDMIINFO_PATH),
                    NULL, 0, NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_07_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_HDMIINFO_PATH, strlen(JSPA_HDMIINFO_PATH),
                    JSPA_HDMIINFO_SINGLE_ATTRIBUTE,
                    strlen(JSPA_HDMIINFO_SINGLE_ATTRIBUTE),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_08_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_HDMIINFO_PATH, strlen(JSPA_HDMIINFO_PATH),
                    JSPA_HDMIINFO_MULTPL_ATTRIBUTE,
                    strlen(JSPA_HDMIINFO_MULTPL_ATTRIBUTE),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_09_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_HDMIINFO_PATH, strlen(JSPA_HDMIINFO_PATH),
                    JSPA_HDMIINFO_SINGLE_ERROR_ATTRIB,
                    strlen(JSPA_HDMIINFO_SINGLE_ERROR_ATTRIB),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_10_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_HDMIINFO_PATH, strlen(JSPA_HDMIINFO_PATH),
                    JSPA_HDMIINFO_MULTPL_ERROR_ATTRIB,
                    strlen(JSPA_HDMIINFO_MULTPL_ERROR_ATTRIB),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_11_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_HDMIINFO_PATH, strlen(JSPA_HDMIINFO_PATH),
                    NULL,0, NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_12_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_HDMIINFO_PATH, strlen(JSPA_HDMIINFO_PATH),
                    NULL,0, JSPA_HDMIINFO_SET_SINGLE_PAYLOAD,
                    strlen(JSPA_HDMIINFO_SET_SINGLE_PAYLOAD),
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_13_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_HDMIINFO_PATH, strlen(JSPA_HDMIINFO_PATH),
                    NULL,0, JSPA_HDMIINFO_SET_MULTPL_PAYLOAD,
                    strlen(JSPA_HDMIINFO_SET_MULTPL_PAYLOAD),
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_14_JSPA(void)
    {
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_AUDIO_PATH, strlen(JSPA_AUDIO_PATH),
                    NULL, 0, NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_15_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_AUDIO_PATH, strlen(JSPA_AUDIO_PATH),
                    JSPA_AUDIO_GET_ATTRIBUTES_1, strlen(JSPA_AUDIO_GET_ATTRIBUTES_1),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_16_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_AUDIO_PATH, strlen(JSPA_AUDIO_PATH),
                    JSPA_AUDIO_GET_ATTRIBUTES_2, strlen(JSPA_AUDIO_GET_ATTRIBUTES_2),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_17_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_AUDIO_PATH, strlen(JSPA_AUDIO_PATH),
                    JSPA_AUDIO_GET_INVALID_ATTRIBUTES_1, strlen(JSPA_AUDIO_GET_INVALID_ATTRIBUTES_1),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_18_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_AUDIO_PATH, strlen(JSPA_AUDIO_PATH),
                    JSPA_AUDIO_GET_INVALID_ATTRIBUTES_2, strlen(JSPA_AUDIO_GET_INVALID_ATTRIBUTES_2),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_19_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT,
                    JSPA_AUDIO_PATH, strlen(JSPA_AUDIO_PATH),
                    NULL, 0,
                    JSPA_AUDIO_SET_PAYLOAD_1, strlen(JSPA_AUDIO_SET_PAYLOAD_1),
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_20_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT,
                    JSPA_AUDIO_PATH, strlen(JSPA_AUDIO_PATH),
                    NULL, 0,
                    JSPA_AUDIO_SET_PAYLOAD_2, strlen(JSPA_AUDIO_SET_PAYLOAD_2),
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_21_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT,
                    JSPA_AUDIO_PATH, strlen(JSPA_AUDIO_PATH),
                    NULL, 0,
                    JSPA_AUDIO_SET_INVALID_PAYLOAD_1, strlen(JSPA_AUDIO_SET_INVALID_PAYLOAD_1),
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_22_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT,
                    JSPA_AUDIO_PATH, strlen(JSPA_AUDIO_PATH),
                    NULL, 0,
                    JSPA_AUDIO_SET_INVALID_PAYLOAD_2, strlen(JSPA_AUDIO_SET_INVALID_PAYLOAD_2),
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

/* GET Video Control for all attributes */
void Test_01_23_JSPA(void)
    {
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_VIDEO_PATH, strlen(JSPA_VIDEO_PATH),
                    NULL, 0, NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

/* GET Video Control single attribute */
void Test_01_24_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_VIDEO_PATH, strlen(JSPA_VIDEO_PATH),
                    JSPA_VIDEO_GET_ATTRIBUTES_1, strlen(JSPA_VIDEO_GET_ATTRIBUTES_1),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

/* GET Video Control multiple attributes */
void Test_01_25_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_VIDEO_PATH, strlen(JSPA_VIDEO_PATH),
                    JSPA_VIDEO_GET_ATTRIBUTES_2, strlen(JSPA_VIDEO_GET_ATTRIBUTES_2),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

/* GET Video Control with single invalid attribute */
void Test_01_26_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_VIDEO_PATH, strlen(JSPA_VIDEO_PATH),
                    JSPA_VIDEO_GET_INVALID_ATTRIBUTES_1, strlen(JSPA_VIDEO_GET_INVALID_ATTRIBUTES_1),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

/* GET Video Control with valid and invalid attributes */
void Test_01_27_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_VIDEO_PATH, strlen(JSPA_VIDEO_PATH),
                    JSPA_VIDEO_GET_INVALID_ATTRIBUTES_2, strlen(JSPA_VIDEO_GET_INVALID_ATTRIBUTES_2),
                    NULL, 0, (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

/* SET Video Control single payload */
void Test_01_28_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT,
                    JSPA_VIDEO_PATH, strlen(JSPA_VIDEO_PATH),
                    NULL, 0,
                    JSPA_VIDEO_SET_PAYLOAD_1, strlen(JSPA_VIDEO_SET_PAYLOAD_1),
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

/* SET Video Control multiple payload */
void Test_01_29_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT,
                    JSPA_VIDEO_PATH, strlen(JSPA_VIDEO_PATH),
                    NULL, 0,
                    JSPA_VIDEO_SET_PAYLOAD_2, strlen(JSPA_VIDEO_SET_PAYLOAD_2),
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

/* SET Video Control with invalid payload */
void Test_01_30_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT,
                    JSPA_VIDEO_PATH, strlen(JSPA_VIDEO_PATH),
                    NULL, 0,
                    JSPA_VIDEO_SET_INVALID_PAYLOAD_1, strlen(JSPA_VIDEO_SET_INVALID_PAYLOAD_1),
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

/* SET Video Control with valid and invalid payload */
void Test_01_31_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT,
                    JSPA_VIDEO_PATH, strlen(JSPA_VIDEO_PATH),
                    NULL, 0,
                    JSPA_VIDEO_SET_INVALID_PAYLOAD_2, strlen(JSPA_VIDEO_SET_INVALID_PAYLOAD_2),
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_32_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_POWER_MANAGER_GET_PATH, strlen(JSPA_POWER_MANAGER_GET_PATH),
                    NULL, 0,NULL, 0,
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_33_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_POWER_MANAGER_GOTO_STANDBY_PATH, strlen(JSPA_POWER_MANAGER_GOTO_STANDBY_PATH),
                    JSPA_POWER_MANAGER_GOTO_ACTIVE_STANDBY_QUERY, strlen(JSPA_POWER_MANAGER_GOTO_ACTIVE_STANDBY_QUERY),
                    NULL, 0,(void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_34_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_POWER_MANAGER_GOTO_STANDBY_PATH, strlen(JSPA_POWER_MANAGER_GOTO_STANDBY_PATH),
                    JSPA_POWER_MANAGER_GOTO_PASSIVE_STANDBY_QUERY, strlen(JSPA_POWER_MANAGER_GOTO_PASSIVE_STANDBY_QUERY),
                    NULL, 0,(void *)mydata, VWSSSPCallback};


    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_35_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_POWER_MANAGER_GOTO_STANDBY_PATH, strlen(JSPA_POWER_MANAGER_GOTO_STANDBY_PATH),
                    JSPA_POWER_MANAGER_SHUTDOWN_QUERY, strlen(JSPA_POWER_MANAGER_SHUTDOWN_QUERY),
                    NULL, 0,(void *)mydata, VWSSSPCallback};


    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_36_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_POWER_MANAGER_WAKEUP_PATH, strlen(JSPA_POWER_MANAGER_WAKEUP_PATH),
                    NULL, 0,NULL, 0,
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_37_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_POWER_MANAGER_REBOOT_PATH, strlen(JSPA_POWER_MANAGER_REBOOT_PATH),
                    NULL, 0,NULL, 0,
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_38_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    "jspa/query/Power_Manager", strlen(JSPA_POWER_MANAGER_GET_PATH),
                    NULL, 0,NULL, 0,
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_39_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_POWER_MANAGER_GET_PATH"/GoTo_StandBy", strlen(JSPA_POWER_MANAGER_GET_PATH"/GoTo_StandBy"),
                    JSPA_POWER_MANAGER_SHUTDOWN_QUERY, strlen(JSPA_POWER_MANAGER_SHUTDOWN_QUERY),
                    NULL, 0,(void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_40_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_POWER_MANAGER_GOTO_STANDBY_PATH, strlen(JSPA_POWER_MANAGER_GOTO_STANDBY_PATH),
                    "mode=5", strlen("mode=5"),
                    NULL, 0,(void *)mydata, VWSSSPCallback};


    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_41_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_POWER_MANAGER_GET_PATH"/Re-Boot", strlen(JSPA_POWER_MANAGER_GET_PATH"/Re-Boot"),
                    NULL, 0,NULL, 0,
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}

void Test_01_42_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_POST,
                    JSPA_POWER_MANAGER_GET_PATH"/Wake-UP", strlen(JSPA_POWER_MANAGER_GET_PATH"/Wake-UP"),
                    NULL, 0,NULL, 0,
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
}
void Test_01_43_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_CMAF_INSTALL_PATH, strlen(JSPA_CMAF_INSTALL_PATH),
                    JSPA_CMAF_INSTALL_QUERY, strlen(JSPA_CMAF_INSTALL_QUERY),
                    NULL, 0,
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};


    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /*Passing with invalid query */
    test_param = request_params;
    test_param.query= NULL;
    test_param.query_length = 0;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Query param validation is not taken care");
    }

    /*Passing with partial query which is invalid missing bundleURL */
    test_param = request_params;
    test_param.query= JSPA_CMAF_INSTALL_INVALID_QUERY_1;
    test_param.query_length = strlen(JSPA_CMAF_INSTALL_INVALID_QUERY_1);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Partial Query missing bundle URL validation is not taken care");
    }

    /*Passing with partial query which is invalid missing requestId*/
    test_param = request_params;
    test_param.query= JSPA_CMAF_INSTALL_INVALID_QUERY_2;
    test_param.query_length = strlen(JSPA_CMAF_INSTALL_INVALID_QUERY_2);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Partial Query missing requestId validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }


    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with valid params */
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
    sleep(4);

    /* passing with valid params */
    test_param = request_params;
    test_param.query = JSPA_CMAF_INSTALL_QUERY_2;
    test_param.query_length = strlen(JSPA_CMAF_INSTALL_QUERY_2);

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
    sleep(4);

}

void Test_01_44_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS test_param = {0};
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_CMAF_LIST_PATH, strlen(JSPA_CMAF_LIST_PATH),
                    JSPA_CMAF_LIST_QUERY_VALID, strlen(JSPA_CMAF_LIST_QUERY_VALID),
                    NULL, 0,
                    (void *)mydata, VWSSSPCallback};
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest for CMAF list with proper params UT Failed !!!!");
    }
    test_param = request_params;
    test_param.query = JSPA_CMAF_LIST_QUERY_INVALID_1;
    test_param.query_length = strlen(JSPA_CMAF_LIST_QUERY_INVALID_1);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest for CMAF list with improper params1 UT Failed !!!!");
        printf("VWSS_SP_JSPA_ProcessRequest for CMAF list with improper params1 UT Failed !!!!\n");
    }
    test_param = request_params;
    test_param.query = JSPA_CMAF_LIST_QUERY_INVALID_2;
    test_param.query_length = strlen(JSPA_CMAF_LIST_QUERY_INVALID_2);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest for CMAF list with improper params2 UT Failed !!!!");
    }
    test_param = request_params;
    test_param.query = JSPA_CMAF_LIST_QUERY_INVALID_3;
    test_param.query_length = strlen(JSPA_CMAF_LIST_QUERY_INVALID_3);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest for CMAF list with improper params3 UT Failed !!!!");
    }
}
void Test_01_45_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_CMAF_LAUNCH_PATH, strlen(JSPA_CMAF_LAUNCH_PATH),
                    JSPA_CMAF_LAUNCH_QUERY, strlen(JSPA_CMAF_LAUNCH_QUERY),
                    NULL, 0,
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /*Passing with invalid query */
    test_param = request_params;
    test_param.query= NULL;
    test_param.query_length = 0;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Query param validation is not taken care");
    }
    /*Passing with partial query which is invalid missing appHandle */
    test_param = request_params;
    test_param.query= JSPA_CMAF_LAUNCH_INVALID_QUERY_1;
    test_param.query_length = strlen(JSPA_CMAF_INSTALL_INVALID_QUERY_1);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Partial Query missing appHandle validation is not taken care");
    }

    /*Passing with partial query which is invalid missing requestId*/
    test_param = request_params;
    test_param.query= JSPA_CMAF_LAUNCH_INVALID_QUERY_2;
    test_param.query_length = strlen(JSPA_CMAF_INSTALL_INVALID_QUERY_2);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Partial Query missing requestId validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }


    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }
    /* passing with valid params */
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
    sleep(4);

    /* passing with valid params */
    test_param = request_params;
    test_param.query = JSPA_CMAF_LAUNCH_QUERY_2;
    test_param.query_length = strlen(JSPA_CMAF_LAUNCH_QUERY_2);

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
    sleep(4);
}
void Test_01_46_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_CMAF_START_ACTIVITY_PATH, strlen(JSPA_CMAF_START_ACTIVITY_PATH),
                    JSPA_CMAF_START_ACTIVITY_QUERY, strlen(JSPA_CMAF_START_ACTIVITY_QUERY),
                    JSPA_CMAF_START_ACTIVITY_PAYLOAD, strlen(JSPA_CMAF_START_ACTIVITY_PAYLOAD),
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /*Passing with invalid query */
    test_param = request_params;
    test_param.query= NULL;
    test_param.query_length = 0;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Query param validation is not taken care");
    }
    /*Passing with partial query which is invalid missing action */
    test_param = request_params;
    test_param.query= JSPA_CMAF_START_ACTIVITY_INVALID_QUERY_1;
    test_param.query_length = strlen(JSPA_CMAF_START_ACTIVITY_INVALID_QUERY_1);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Partial Query missing appHandle validation is not taken care");
    }

    /*Passing with partial query which is invalid missing type*/
    test_param = request_params;
    test_param.query= JSPA_CMAF_START_ACTIVITY_INVALID_QUERY_2;
    test_param.query_length = strlen(JSPA_CMAF_START_ACTIVITY_INVALID_QUERY_2);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Partial Query missing requestId validation is not taken care");
    }

    /*Passing with partial query which is missing payload */
    test_param = request_params;
    test_param.payload = NULL;
    test_param.payload_length = 0;
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Partial Query missing payload validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }
    /* passing with valid params */
    test_param = request_params;

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
    sleep(4);

}
void Test_01_47_JSPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET,
                    JSPA_CMAF_INTENT_RESPONSE_PATH, strlen(JSPA_CMAF_INTENT_RESPONSE_PATH),
                    JSPA_CMAF_INTENT_RESPONSE_QUERY, strlen(JSPA_CMAF_INTENT_RESPONSE_QUERY),
                    JSPA_CMAF_INTENT_RESPONSE_PAYLOAD, strlen(JSPA_CMAF_INTENT_RESPONSE_PAYLOAD),
                    (void *)mydata, VWSSSPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {0};
    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /*Passing with invalid query */
    test_param = request_params;
    test_param.query= NULL;
    test_param.query_length = 0;
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Query param validation is not taken care");
    }
    /*Passing with partial query which is invalid missing intentHandle */
    test_param = request_params;
    test_param.query= JSPA_CMAF_INTENT_RESPONSE_INVALID_QUERY_1;
    test_param.query_length = strlen(JSPA_CMAF_INTENT_RESPONSE_INVALID_QUERY_1);
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Partial Query missing intentHandle validation is not taken care");
    }

    /*Passing with partial query which is invalid missing intentStatus*/
    test_param = request_params;
    test_param.query= JSPA_CMAF_INTENT_RESPONSE_INVALID_QUERY_2;
    test_param.query_length = strlen(JSPA_CMAF_INTENT_RESPONSE_INVALID_QUERY_2);
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Partial Query missing intentStatus validation is not taken care");
    }
    /*Passing with partial query which is missing payload */
    test_param = request_params;
    test_param.payload = NULL;
    test_param.payload_length = 0;
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Partial Query missing payload validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }
    /* passing with valid params */
    test_param = request_params;

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_JSPA_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_JSPA_ProcessRequest UT Failed !!!!");
    }
    sleep(4);
    return;

}

