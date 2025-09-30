#include "vws_test_internal.h"

#define HTTP_METHOD_POST  "POST"
#define HTTP_METHOD_GET  "GET"
#define HTTP_METHOD_INVALID  "XXX"
#define HTTP_METHOD_PUT  "PUT"

#define UPM_PREF_LANGUAGE "/upm/households/123/preferences/uiLanguage"
#define UPM_CONFIGURATION  "/upm/configuration"
#define UI_LANG_PAYLOAD "eng"
#define INVALID_PAYLOAD "{uiLanguage\" eng\"}"
#define UPM_USER_PROF_FAV "/upm/households/123/userProfiles/0/favoriteChannels"
#define UPM_HH_BLK "/upm/households/123/preferences/lockedChannels"
#define UPM_HH_BLK_INVALID "/upm/households/123/preferences/BlockChannels"
#define UPM_HH_AUTO_STANDBY_MODE "/upm/households/0/preferences/ugwAutomaticStandbyMode"
#define UPM_HH_SYS_DEFAULT_START_CHANNEL "/upm/households/0/preferences/systemDefaultStartChannel"
#define HH_ADULTPIN "/upm/households/123/preferences/adultPin"

#define HH_PARENTALRATING_THRESHOLD "/upm/households/123/preferences/parentalRatingThreshold"


#define UPM_PATH_REQ_PROF_PREF_ONE "/upm/households/0/userProfiles/0/preferences/nickName"
#define UPM_PATH_REQ_PROF_PREF_ALL "/upm/households/0/userProfiles/0/preferences"
#define PROF_PREF_NICKNAME_PAYLOAD "USER2"
#define PROF_PREF_INVALID_NICKNAME_PAYLOAD ""
#define PROF_PREF_SET_ALL_PAYLOAD      "{\"nickName\" : \"USER1\", \"hardOfHearingSubtitleFlag\": true,      \
                                    \"subtitleLanguage\" : \"hin\", \"subtitlesPresentationFlag\" : false,      \
                                    \"bannerDisplayTimeout\" : 10, \"reminderNotificationTime\" : 20, \"jumpOffsetDuration\" : 30}"

#define USER_PROF_FAVOURITES_PAYLOAD "[{\"channelId\": \"500\",\"sequenceNumber\": 0,\"logicalChannelNumber\": 1},     \
                                      {\"channelId\": \"502\",\"sequenceNumber\": 1,\"logicalChannelNumber\": 3}]"

#define HH_BLOCKED_PAYLOAD "[{\"channelId\": \"dvb://ac.2.4\",\"timeLocked\": false},     \
                            {\"channelId\": \"dvb://ac.2.3\",\"timeLocked\": false}]"

#define HH_BLOCKED_PAYLOAD_INVALID "[{\"serviceId\": \"dvb://ac.2.4\",\"timeLocked\": false}]"

#define HH_AUTO_STANDBY_MODE_PAYLOAD "true"

#define HH_SYS_DEFAULT_START_CHANNEL_PAYLOAD "dvb://d05.1.1"

#define HH_ADULTPIN_PAYLOAD "2222"

#define HH_PARENTALRATING_THRESHOLD_PAYLOAD "3333"

#define HH_PARENTALRATING_PIN "/upm/households/123/preferences/parentalRatingPin"
#define HH_PARENTALRATING_PIN_PAYLOAD "4444"

#define HH_PURCHASE_PIN "/upm/households/123/preferences/purchasePin"
#define HH_PURCHASE_PIN_PAYLOAD "5555"

#define HH_DEVID_LAST_VIEWED_CH "upm/households/123/devices/456/preferences/lastChannel"
#define HH_DEVID_LAST_VIEWED_CH_PAYLOAD "1"

#define HH_DEVID_FTI_SETUP_DONE "upm/households/123/devices/456/preferences/ftiSetupDone"
#define HH_DEVID_FTI_SETUP_DONE_PAYLOAD "true"

#define UPM_DEVICE_PREF_WITHOUT_HH_ID "/upm/devices/0/preferences/lastChannel"

#define HH_XTV_PREF_START_GUARD_TIME "upm/households/0/preferences/startGuardTime"
#define HH_XTV_PREF_START_GUARD_TIME_PAYLOAD "1500"
#define HH_XTV_PREF_INVALID_START_GUARD_TIME_PAYLOAD NULL
#define HH_XTV_PREF_INVALID_START_GUARD_TIME "upm/households/0/preferences/startGuard"

#define HH_XTV_PREF_END_GUARD_TIME "upm/households/0/preferences/endGuardTime"
#define HH_XTV_PREF_END_GUARD_TIME_PAYLOAD "1800"
#define HH_XTV_PREF_INVALID_END_GUARD_TIME_PAYLOAD NULL
#define HH_XTV_PREF_INVALID_END_GUARD_TIME "upm/households/0/preferences/eGT"

#define HH_XTV_PREF_DISK_MODE "upm/households/0/preferences/diskSpaceManagementMode"
#define HH_XTV_PREF_DISK_MODE_PAYLOAD "AUTOMATIC"
#define HH_XTV_PREF_INVALID_DISK_MODE_PAYLOAD "{\"dSMM\": \"AUTOMATIC\"}"
#define HH_XTV_PREF_INVALID_DISK_MODE "upm/households/0/preferences/diskMode"
#define EMPTY_PAYLOD "{ }"
#define UPM_HOUSEHOLDS_LOCALE  "/upm/households/123/locale"

static char upmdata[50] = "UPMData";
static int *user_test_data;
static int http_status_code;


static bool isCallbackCalled = false;

static void VWSSSPUPMCallback( void *userData,
                        uint32_t httpCode, int32_t respSize, const char* contentType,
                        bool completed, const char *additionalHeader, const char *respBuffer,
                        uint32_t respBufferSize, bool redirect)
{
    isCallbackCalled = true;
    user_test_data = (int *)userData;
    //do nothing
}

static int init_upm_test_suite()
{
    return 0;
}

static int clean_upm_test_suite()
{
    return 0;
}

CU_TestInfo upm_test_suites[] = {
        {"01 - UPM - Request Process API", Test_01_01_UPM},
        {"02 - UPM- HOUSE HOLD- Getting ui language info", Test_01_02_UPM},
        {"03 - UPM- HOUSE HOLD- Getting one preference for a particular userprofile", Test_01_03_UPM},
        {"04 - UPM- USER PROFILE ID- Setting all preference for a particular userprofile with valid and invalid params", Test_01_04_UPM},
        {"05 - UPM- USER PROFILE ID- Getting all preference for a particular userprofile", Test_01_05_UPM},
        {"06 - UPM- USER PROFILE ID- Setting all preference for a particular userprofile", Test_01_06_UPM},
        {"07 - UPM- USER PROFILE ID- Setting user profile favorite channel list", Test_01_07_UPM},
        {"08 - UPM- HOUSE HOLD- Setting user profile blocked channel list", Test_01_08_UPM},
        {"09 - UPM- HOUSE HOLD- Setting household sqw automatic standby mode",Test_01_09_UPM},
        {"10 - UPM- HOUSE HOLD- Setting household default start channel",Test_01_10_UPM},
        {"11 - UPM- HOUSE HOLD- Getting household sqw automatic standby mode",Test_01_11_UPM},
        {"12 - UPM- HOUSE HOLD- Getting household default start channel",Test_01_12_UPM},
        {"13 - UPM- HOUSE HOLD- Setting household adult pin",Test_01_13_UPM},
        {"14 - UPM- HOUSE HOLD- Getting household adult pin",Test_01_14_UPM},
        {"15 - UPM- HOUSE HOLD- Getting Parental thresholding",Test_01_15_UPM},
        {"16 - UPM- HOUSE HOLD- Setting Parental thresholding",Test_01_16_UPM},
        {"17 - UPM- HOUSE HOLD- Getting Parental Rating Pin",Test_01_17_UPM},
        {"18 - UPM- HOUSE HOLD- Setting Parental Rating Pin",Test_01_18_UPM},
        {"19 - UPM- HOUSE HOLD- Getting Purchase Pin",Test_01_19_UPM},
        {"20 - UPM- HOUSE HOLD- Setting Purchase Pin",Test_01_20_UPM},
        {"21 - UPM- DEVICE ID- Getting Last Viewec Channel",Test_01_21_UPM},
        {"22 - UPM- DEVICE ID- Setting Last Viewec Channel",Test_01_22_UPM},
        {"23 - UPM- CONFIGURATION- Getting UPM Configuration",Test_01_23_UPM},
        {"24 - UPM- HOUSEHOLD - Setting XTV Preference - startGuardTime",Test_01_24_UPM},
        {"25 - UPM- HOUSEHOLD - Getting XTV Preference - startGuardTime",Test_01_25_UPM},
        {"26 - UPM- HOUSEHOLD - Setting XTV Preference invalid path - startGuardTime",Test_01_26_UPM},
        {"27 - UPM- HOUSEHOLD - Setting XTV Preference invalid NULL Payload - startGuardTime",Test_01_27_UPM},
        {"28 - UPM- HOUSEHOLD - Setting XTV Preference invalid Payload - startGuardTime",Test_01_28_UPM},
        {"29 - UPM- HOUSEHOLD - Setting XTV Preference - endGuardTime",Test_01_29_UPM},
        {"30 - UPM- HOUSEHOLD - Getting XTV Preference - endGuardTime",Test_01_30_UPM},
        {"31 - UPM- HOUSEHOLD - Setting XTV Preference invalid path - endGuardTime",Test_01_31_UPM},
        {"32 - UPM- HOUSEHOLD - Setting XTV Preference invalid NULL Payload - endGuardTime",Test_01_32_UPM},
        {"33 - UPM- HOUSEHOLD - Setting XTV Preference invalid Payload - endGuardTime",Test_01_33_UPM},
        {"34 - UPM- HOUSEHOLD - Setting XTV Preference - diskSpaceManagementMode",Test_01_34_UPM},
        {"35 - UPM- HOUSEHOLD - Getting XTV Preference - diskSpaceManagementMode",Test_01_35_UPM},
        {"36 - UPM- HOUSEHOLD - Setting XTV Preference invalid path - diskSpaceManagementMode",Test_01_36_UPM},
        {"37 - UPM- HOUSEHOLD - Setting XTV Preference invalid NULL Payload - diskSpaceManagementMode",Test_01_37_UPM},
        {"38 - UPM- HOUSEHOLD - Setting XTV Preference invalid Payload - diskSpaceManagementMode",Test_01_38_UPM},
        {"39 - UPM- DEVICE ID - Get Device preferences without Household ID",Test_01_39_UPM},
        {"40 - UPM- DEVICE ID - Set Device preferences without Household ID",Test_01_40_UPM},
        {"41 - UPM- HOUSEHOLD LOCALE - Getting locale information",Test_01_39_UPM},
        {"42 - UPM- DEVICE ID - Getting FTI Setup done information",Test_01_42_UPM},
        {"43 - UPM- DEVICE ID - Setting FTI Setup done information",Test_01_43_UPM},
        CU_TEST_INFO_NULL
    };

CU_SuiteInfo * get_upm_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[UPM : Basic]", init_upm_test_suite, clean_upm_test_suite, upm_test_suites};
    return &this_suit_info;
}


void Test_01_01_UPM(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, UPM_PREF_LANGUAGE,
                                               strlen(UPM_PREF_LANGUAGE),
                                                NULL, 0, UI_LANG_PAYLOAD, strlen(UI_LANG_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    VWSS_SP_REQUEST_PARAMS test_param = {0};


    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = "//upm/householdsxxx/123/preferences/uiLanguage";
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing with invalid method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with invalid payload syntax */
    test_param = request_params;
    test_param.payload = INVALID_PAYLOAD;
    test_param.payload_length = strlen(INVALID_PAYLOAD);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: payload with wrong event id ");
    }

    /* passing NULL payload */
    test_param = request_params;
    test_param.payload = NULL;
    test_param.payload_length = 0;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: payload with wrong event id ");
    }

    /* passing with valid params */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

    /* Check callback is called or not */
    sleep(2);
    if(!isCallbackCalled)
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Callback is not called ");
    }

    /* Check the user data received in callback have proper data */
    if(isCallbackCalled)
    {
        if(strcmp(user_test_data, upmdata))
        {
            CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: User data value is changed ");
        }
    }
}

void Test_01_02_UPM(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", UPM_PREF_LANGUAGE,
                                               strlen(UPM_PREF_LANGUAGE),
                                                NULL, 0, NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    VWSS_SP_REQUEST_PARAMS test_param;


    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing empty method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing invalid method */
    test_param = request_params;
    strcpy(test_param.method, HTTP_METHOD_INVALID);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with valid params */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }
}

void Test_01_03_UPM(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, UPM_PATH_REQ_PROF_PREF_ONE,
                                               strlen(UPM_PATH_REQ_PROF_PREF_ONE),
                                                NULL, 0, NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }
}

void Test_01_04_UPM(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, UPM_PATH_REQ_PROF_PREF_ONE,
                                               strlen(UPM_PATH_REQ_PROF_PREF_ONE),
                                                NULL, 0, PROF_PREF_NICKNAME_PAYLOAD, strlen(PROF_PREF_NICKNAME_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

    request_params.payload = NULL;
    request_params.payload_length = 0;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: invalid params function gets passed !!! BLOCKER ");
    }
}

void Test_01_05_UPM(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, UPM_PATH_REQ_PROF_PREF_ALL,
                                               strlen(UPM_PATH_REQ_PROF_PREF_ALL),
                                                NULL, 0, NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }
}

void Test_01_06_UPM(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, UPM_PATH_REQ_PROF_PREF_ALL,
                                               strlen(UPM_PATH_REQ_PROF_PREF_ALL),
                                                NULL, 0, PROF_PREF_SET_ALL_PAYLOAD, strlen(PROF_PREF_SET_ALL_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Path name is incorrect !!! BLOCKER ");
    }

    request_params.payload = NULL;
    request_params.payload_length = 0;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: invalid params function gets passed !!! BLOCKER ");
    }

}

void Test_01_07_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, UPM_USER_PROF_FAV,
                                               strlen(UPM_USER_PROF_FAV),
                                                NULL, 0, USER_PROF_FAVOURITES_PAYLOAD, strlen(USER_PROF_FAVOURITES_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_08_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, UPM_HH_BLK,
                                               strlen(UPM_HH_BLK),
                                                NULL, 0, HH_BLOCKED_PAYLOAD, strlen(HH_BLOCKED_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

    /* passing empty list as payload */
    request_params.payload = EMPTY_PAYLOD;
    request_params.payload_length = strlen(EMPTY_PAYLOD);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Block Channel API failed for empty list !!!");
    }

    /* passing invalid method */
    request_params.path = UPM_HH_BLK_INVALID;
    request_params.path_length = strlen(UPM_HH_BLK_INVALID);
    request_params.payload = HH_BLOCKED_PAYLOAD;
    request_params.payload_length = strlen(HH_BLOCKED_PAYLOAD);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Block Channel API passed for invalid path !!!");
    }

    /* passing invalid lock payload */
    request_params.path = UPM_HH_BLK;
    request_params.path_length = strlen(UPM_HH_BLK);
    request_params.payload = HH_BLOCKED_PAYLOAD_INVALID;
    request_params.payload_length = strlen(HH_BLOCKED_PAYLOAD_INVALID);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Block Channel API passed for invalid payload !!!");
    }

}

void Test_01_09_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, UPM_HH_AUTO_STANDBY_MODE,
                                               strlen(UPM_HH_AUTO_STANDBY_MODE),
                                                NULL, 0, HH_AUTO_STANDBY_MODE_PAYLOAD, strlen(HH_AUTO_STANDBY_MODE_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_10_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, UPM_HH_SYS_DEFAULT_START_CHANNEL,
                                               strlen(UPM_HH_SYS_DEFAULT_START_CHANNEL),
                                                NULL, 0, HH_SYS_DEFAULT_START_CHANNEL_PAYLOAD, strlen(HH_SYS_DEFAULT_START_CHANNEL_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_11_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, UPM_HH_AUTO_STANDBY_MODE,
                                               strlen(UPM_HH_AUTO_STANDBY_MODE),
                                                NULL, 0, NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_12_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, UPM_HH_SYS_DEFAULT_START_CHANNEL,
                                               strlen(UPM_HH_SYS_DEFAULT_START_CHANNEL),
                                                NULL, 0, NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_13_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_ADULTPIN,
                                               strlen(HH_ADULTPIN),
                                                NULL, 0,
                                                HH_ADULTPIN_PAYLOAD, strlen(HH_ADULTPIN_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_14_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, HH_ADULTPIN,
                                               strlen(HH_ADULTPIN),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_15_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, HH_PARENTALRATING_THRESHOLD,
                                               strlen(HH_PARENTALRATING_THRESHOLD),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_16_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_PARENTALRATING_THRESHOLD,
                                               strlen(HH_PARENTALRATING_THRESHOLD),
                                                NULL, 0,
                                                HH_PARENTALRATING_THRESHOLD_PAYLOAD, strlen(HH_PARENTALRATING_THRESHOLD_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_17_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, HH_PARENTALRATING_PIN,
                                               strlen(HH_PARENTALRATING_PIN),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    /* This test case should fail as Getting Parental Rating Pin is not supported */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_18_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_PARENTALRATING_PIN,
                                               strlen(HH_PARENTALRATING_PIN),
                                                NULL, 0,
                                                HH_PARENTALRATING_PIN_PAYLOAD, strlen(HH_PARENTALRATING_PIN_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_19_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, HH_PURCHASE_PIN,
                                               strlen(HH_PURCHASE_PIN),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    /* This test case should fail as Getting Purchase Pin is not supported */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_20_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_PURCHASE_PIN,
                                               strlen(HH_PURCHASE_PIN),
                                                NULL, 0,
                                                HH_PURCHASE_PIN_PAYLOAD, strlen(HH_PURCHASE_PIN_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_21_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, HH_DEVID_LAST_VIEWED_CH,
                                                strlen(HH_DEVID_LAST_VIEWED_CH),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_22_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_DEVID_LAST_VIEWED_CH,
                                                strlen(HH_DEVID_LAST_VIEWED_CH),
                                                NULL, 0,
                                                HH_DEVID_LAST_VIEWED_CH_PAYLOAD, strlen(HH_DEVID_LAST_VIEWED_CH_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}
void Test_01_23_UPM(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", UPM_CONFIGURATION,
                                               strlen(UPM_CONFIGURATION),
                                                NULL, 0, NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    VWSS_SP_REQUEST_PARAMS test_param;


    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing empty method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing invalid method */
    test_param = request_params;
    strcpy(test_param.method, HTTP_METHOD_INVALID);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing with valid params */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }
}

void Test_01_24_UPM(void)
{
    /*Set HouseHold XTV preference - startGuardTime*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_XTV_PREF_START_GUARD_TIME,
                                                strlen(HH_XTV_PREF_START_GUARD_TIME),
                                                NULL, 0,
                                                HH_XTV_PREF_START_GUARD_TIME_PAYLOAD, strlen(HH_XTV_PREF_START_GUARD_TIME_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_25_UPM(void)
{
    /*Get HouseHold XTV preference - startGuardTime*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, HH_XTV_PREF_START_GUARD_TIME,
                                                strlen(HH_XTV_PREF_START_GUARD_TIME),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_26_UPM(void)
{
    /*Set HouseHold XTV preference - invalid path - startGuardTime*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_XTV_PREF_INVALID_START_GUARD_TIME,
                                                strlen(HH_XTV_PREF_INVALID_START_GUARD_TIME),
                                                NULL, 0,
                                                HH_XTV_PREF_START_GUARD_TIME_PAYLOAD, strlen(HH_XTV_PREF_START_GUARD_TIME_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_27_UPM(void)
{
    /*Set HouseHold XTV preference - invalid NULL payload - startGuardTime*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_XTV_PREF_START_GUARD_TIME,
                                                strlen(HH_XTV_PREF_START_GUARD_TIME),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_28_UPM(void)
{
    /*Set HouseHold XTV preference - invalid payload - startGuardTime*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_XTV_PREF_START_GUARD_TIME,
                                                strlen(HH_XTV_PREF_START_GUARD_TIME),
                                                NULL, 0,
                                                HH_XTV_PREF_INVALID_START_GUARD_TIME_PAYLOAD, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_29_UPM(void)
{
    /*Set HouseHold XTV preference - endGuardTime*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_XTV_PREF_END_GUARD_TIME,
                                                strlen(HH_XTV_PREF_END_GUARD_TIME),
                                                NULL, 0,
                                                HH_XTV_PREF_END_GUARD_TIME_PAYLOAD, strlen(HH_XTV_PREF_END_GUARD_TIME_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_30_UPM(void)
{
    /*Get HouseHold XTV preference - endGuardTime*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, HH_XTV_PREF_START_GUARD_TIME,
                                                strlen(HH_XTV_PREF_START_GUARD_TIME),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_31_UPM(void)
{
    /*Set HouseHold XTV preference - invalid path - endGuardTime*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_XTV_PREF_INVALID_END_GUARD_TIME,
                                                strlen(HH_XTV_PREF_INVALID_END_GUARD_TIME),
                                                NULL, 0,
                                                HH_XTV_PREF_END_GUARD_TIME_PAYLOAD, strlen(HH_XTV_PREF_END_GUARD_TIME_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_32_UPM(void)
{
    /*Set HouseHold XTV preference - invalid NULL payload - endGuardTime*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_XTV_PREF_END_GUARD_TIME,
                                                strlen(HH_XTV_PREF_END_GUARD_TIME),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_33_UPM(void)
{
    /*Set HouseHold XTV preference - invalid payload - endGuardTime*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_XTV_PREF_END_GUARD_TIME,
                                                strlen(HH_XTV_PREF_END_GUARD_TIME),
                                                NULL, 0,
                                                HH_XTV_PREF_INVALID_END_GUARD_TIME_PAYLOAD, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_34_UPM(void)
{
    /*Set HouseHold XTV preference - diskSpaceManagementMode*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_XTV_PREF_DISK_MODE,
                                                strlen(HH_XTV_PREF_DISK_MODE),
                                                NULL, 0,
                                                HH_XTV_PREF_DISK_MODE_PAYLOAD, strlen(HH_XTV_PREF_DISK_MODE_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_35_UPM(void)
{
    /*Get HouseHold XTV preference - diskSpaceManagementMode*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, HH_XTV_PREF_DISK_MODE,
                                                strlen(HH_XTV_PREF_DISK_MODE),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_36_UPM(void)
{
    /*Set HouseHold XTV preference - invalid path - diskSpaceManagementMode*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_XTV_PREF_INVALID_DISK_MODE,
                                                strlen(HH_XTV_PREF_INVALID_DISK_MODE),
                                                NULL, 0,
                                                HH_XTV_PREF_DISK_MODE_PAYLOAD, strlen(HH_XTV_PREF_DISK_MODE_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_37_UPM(void)
{
    /*Set HouseHold XTV preference - invalid NULL payload - diskSpaceManagementMode*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_XTV_PREF_DISK_MODE,
                                                strlen(HH_XTV_PREF_DISK_MODE),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_38_UPM(void)
{
    /*Set HouseHold XTV preference - invalid payload - diskSpaceManagementMode*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_XTV_PREF_DISK_MODE,
                                                strlen(HH_XTV_PREF_DISK_MODE),
                                                NULL, 0,
                                                HH_XTV_PREF_INVALID_DISK_MODE_PAYLOAD, strlen(HH_XTV_PREF_INVALID_DISK_MODE_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_39_UPM(void)
{
    /* Get Device  preferences without Household ID*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, UPM_DEVICE_PREF_WITHOUT_HH_ID,
                                                strlen(UPM_DEVICE_PREF_WITHOUT_HH_ID),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT failed for valid UPM Device Preference Get Query without household ID params!  ");
    }

}

void Test_01_40_UPM(void)
{
    /* Set Device preferences without Household ID*/
    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, UPM_DEVICE_PREF_WITHOUT_HH_ID,
                                                strlen(UPM_DEVICE_PREF_WITHOUT_HH_ID),
                                                NULL, 0,
                                                HH_DEVID_LAST_VIEWED_CH_PAYLOAD, strlen(HH_DEVID_LAST_VIEWED_CH_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed for vlid UPM Device Preference Set Query without Household ID params! ");
    }

}
void Test_01_41_UPM(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", UPM_HOUSEHOLDS_LOCALE,
                                               strlen(UPM_HOUSEHOLDS_LOCALE),
                                                NULL, 0, NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};
    VWSS_SP_REQUEST_PARAMS test_param;

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }

    /* passing empty method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }

    /* passing invalid method */
    test_param = request_params;
    strcpy(test_param.method, HTTP_METHOD_INVALID);
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }


  /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }


 /* passing with valid params */
    test_param = request_params;
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&test_param)))
    {
        CU_FAIL("VWSS_SP_CCS_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }
}

void Test_01_42_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_GET, HH_DEVID_FTI_SETUP_DONE,
                                                strlen(HH_DEVID_FTI_SETUP_DONE),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

void Test_01_43_UPM(void)
{

    VWSS_SP_REQUEST_PARAMS request_params =  { HTTP_METHOD_PUT, HH_DEVID_FTI_SETUP_DONE,
                                                strlen(HH_DEVID_FTI_SETUP_DONE),
                                                NULL, 0,
                                                HH_DEVID_FTI_SETUP_DONE_PAYLOAD, strlen(HH_DEVID_FTI_SETUP_DONE_PAYLOAD),
                                                (void *)upmdata,
                                                VWSSSPUPMCallback};

    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_UPM_ProcessRequest(&request_params)))
    {
        CU_FAIL("VWSS_SP_UPM_ProcessRequest UT Failed !!!! Reason: valid params function gets failed !!! BLOCKER ");
    }

}

