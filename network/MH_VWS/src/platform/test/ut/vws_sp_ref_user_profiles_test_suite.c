#include "vws_test_internal.h"
#include "type.h"
#include <fcntl.h>


#include "xtv1_037.h"
#include "appbase.h"
#include "streamstate.h"
#include "remoteaction.h"
#include "vws_test_util.h"
/**
 *  Unit test cases for "/userProfiles" uri patterns of the REF apis.
 *
 *
 **********************************************************************
 * "Get User Profile" uri patterns:
 *-----------------------------
 * url pattern 1 : "/UserProfiles"
 **********************************************************************
 * "playout" uri patterns:
 *------------------------
 * url pattern 1 : "/userProfiles/0/settings"
 *
 *
 * url pattern 2 : "/userProfiles/0/settings/favoriteChannels"

*/

#if 0
    #define TEST_PRINT(msg)         printf("userProfiles test suite FUN %s:Line %d ", __FUNCTION__, __LINE__);printf msg;printf("\n");
#else
    #define TEST_PRINT(msg)
#endif

#define DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV  "/userProfiles/0/settings/favoriteChannels"
#define DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_FAV_1  "/userProfiles/0/settings/favoriteChannelssss"
#define DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_FAV_2  "/userProfiles/0/settingsqw/favoriteChannels"
#define DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_FAV_3  "/userProfiles/123/settings/favoriteChannels"
#define DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_FAV_4  "/userProfiles/0/settings/"

#define DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_VALID_CHANNEL    "/userProfiles/0/settings/favoriteChannels/dvb%3A%2F%2Fac.1.1"
#define DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_INVALID_CHANNEL  "/userProfiles/0/settings/favoriteChannels/xdr"
#define DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_WITHOUT_CHANNEL  "/userProfiles/0/settings/favoriteChannels/"

#define DPA_JSON_GET_REQUEST_VALID_PATH_REF_USER_PROFILES                    "/userProfiles/0/settings"
#define DPA_JSON_GET_REQUEST_INVALID_PATH_REF_USER_PROFILES_NO_SETTINGS      "/userProfiles/0/"
#define DPA_JSON_GET_REQUEST_INVALID_PATH_REF_USER_PROFILES_NO_USER          "/userProfiles/"
#define DPA_JSON_GET_REQUEST_INVALID_PATH_REF_USER_PROFILES_INVALID_USER     "/userProfiles/5/settings"
#define DPA_JSON_GET_REQUEST_INVALID_PATH_REF_USER_PROFILES_ALL_USER_ID      "/userProfiles/253/settings"

#define REF_USER_PROFILES_FAVORITES_PAYLOAD_VALID        "[\"dvb://ac.1.1\",\"dvb://ac.2.2\",\"dvb://ac.2.4\"]"
#define REF_USER_PROFILES_FAVORITES_PAYLOAD_INVALID_1        "[\"dvb://ac.1.1\",\"dvb://ac.1.1\",\"dvb://ac1aaa.1\"]"
#define REF_USER_PROFILES_FAVORITES_PAYLOAD_INVALID_2        "[\"dvb://ac.67c.22\"]"
#define REF_USER_PROFILES_FAVORITES_PAYLOAD_INVALID_3        "[\"invalid\"]"
#define REF_USER_PROFILES_FAVORITES_PAYLOAD_EMPTY        "[]"


#define DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK  "/userProfiles/0/settings/lockedChannels"
#define DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_LOCK  "/userProfiles/0/settings/lockedChannelssss"

#define REF_USER_PROFILES_LOCKED_PAYLOAD_VALID_EMPTY     "{\"count\": 0}"
#define REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_1        "{}"
#define REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_2       "{\"count\": 3,\"lockedChannels\" :\
                                                          [{\"channelId\": \"dvb://ac.1.1\",\"isTimeLocked\": false},\
                                                          {\"channelId\": \"dvb://ac.2aaa.1a\",\"isTimeLocked\": false},\
                                                          {\"channelId\": \"dvb://ac.2.4\",\"isTimeLocked\": false}]}"
#define REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_3       "{\"count\": 1,\"lockedChannels\" :\
                                                          [{\"channelId\": \"dvb://ac.1.1\",\"isTimeLocked\": false},\
                                                          {\"channelId\": \"dvb://ac.2.2\",\"isTimeLocked\": false},\
                                                          {\"channelId\": \"dvb://ac.2.4\",\"isTimeLocked\": false}]}"
#define REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_4       "{\"count\": 3,\"lockedChannels\" :\
                                                          [{\"channelId\": \"dvb://ac.1.1\",\"isTimeLocked\": false},\
                                                          {\"channelId\": \"dvb://ac.2.2\",\"isTimeLocked\": true},\
                                                          {\"channelId\": \"dvb://ac.2.4\",\"isTimeLocked\": false}]}"

#define REF_USER_PROFILES_LOCKED_POST_VALID_PAYLOAD "{\"channelId\" : \"dvb://ac.1.1\",\"isTimeLocked\" : false,\"logicalChannelNumber\" : 1}"
#define REF_USER_PROFILES_LOCKED_POST_INVALID_PAYLOAD_1 "{\"channelId\" : \"dvb://ac.1.4\",\"isTimeLocked\" : false,\"logicalChannelNumber\" : 3}"
#define REF_USER_PROFILES_LOCKED_POST_INVALID_PAYLOAD_2 "{\"channelId\" : \"dvb://ac.1.3\",\"isTimeLocked\" :,\"logicalChannelNumber\" : 3}"

#define DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_VALID_CHANNEL    "/userProfiles/0/settings/lockedChannels/dvb%3A%2F%2Fac.1.1"
#define DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_INVALID_CHANNEL  "/userProfiles/0/settings/lockedChannels/xdr"
#define DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_WITHOUT_CHANNEL  "/userProfiles/0/settings/lockedChannels/"

#define DPA_JSON_GET_REQUEST_SETTING_NAME_UI_LANG_INVALID_PATH      "/userProfiles/0/settings/uiLanguage123"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_UI_LANG_VALID_PATH    "/userProfiles/0/settings/uiLanguage"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_AUDIO_LANG_INVALID_PATH      "/userProfiles/0/settings/audioLanguage123"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_AUDIO_LANG_VALID_PATH    "/userProfiles/0/settings/audioLanguage"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_LANG_INVALID_PATH    "/userProfiles/0/settings/subtitleLanguage123"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_LANG_VALID_PATH      "/userProfiles/0/settings/subtitleLanguage"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_STATUS_INVALID_PATH      "/userProfiles/0/settings/presentSubtitles123"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_STATUS_VALID_PATH    "/userProfiles/0/settings/presentSubtitles"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLES_INVALID_PATH    "/userProfiles/0/settings/subtitles123"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLES_VALID_PATH      "/userProfiles/0/settings/subtitles"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_PARENTAL_RATING_THRESHOLD_INVALID_PATH    "/userProfiles/0/settings/parentalRatingThreshold123"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_PARENTAL_RATING_THRESHOLD_VALID_PATH      "/userProfiles/0/settings/parentalRatingThreshold"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_DISPLAY_NAME_INVALID_PATH     "/userProfiles/0/settings/displayName123"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_DISPLAY_NAME_VALID_PATH       "/userProfiles/0/settings/displayName"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_PREF_INVALID_PATH     "/userProfiles/0/settings/subtitlePreference123"
#define DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_PREF_VALID_PATH       "/userProfiles/0/settings/subtitlePreference"


#define REF_USER_PROFILES_PATCH_EMPTY_VALID_PAYLOAD     "{}"
#define REF_USER_PROFILES_UI_LANG_PATCH_VALID_PAYLOAD   "{\"uiLanguage\" : \"eng\"}"
#define REF_USER_PROFILES_UI_LANG_PATCH_INVALID_PAYLOAD_1   "{\"uiLanguage\" : \"english\"}"
#define REF_USER_PROFILES_UI_LANG_PATCH_INVALID_PAYLOAD_2   "{\"uiLanguage\" : true}"

#define REF_USER_PROFILES_AUDIO_LANG_PATCH_EMPTY_VALID_PAYLOAD     "{}"
#define REF_USER_PROFILES_AUDIO_LANG_PATCH_VALID_PAYLOAD   "{\"audioLanguage\" : \"eng\"}"
#define REF_USER_PROFILES_AUDIO_LANG_PATCH_INVALID_PAYLOAD_1   "{\"audioLanguage\" : \"english\"}"
#define REF_USER_PROFILES_AUDIO_LANG_PATCH_INVALID_PAYLOAD_2   "{\"audioLanguage\" : true}"

#define REF_USER_PROFILES_SUBTITLE_LANG_PATCH_EMPTY_VALID_PAYLOAD "{}"
#define REF_USER_PROFILES_SUBTITLE_LANG_PATCH_VALID_PAYLOAD       "{\"subtitleLanguage\" : \"eng\"}"
#define REF_USER_PROFILES_SUBTITLE_LANG_PATCH_INVALID_PAYLOAD     "{\"subtitleLanguage\" : true}"

#define REF_USER_PROFILES_SUBTITLE_STATUS_PATCH_EMPTY_VALID_PAYLOAD "{}"
#define REF_USER_PROFILES_SUBTITLE_STATUS_PATCH_VALID_PAYLOAD       "{\"presentSubtitles\" : true}"
#define REF_USER_PROFILES_SUBTITLE_STATUS_PATCH_INVALID_PAYLOAD     "{\"presentSubtitles\" : \"xyz\"}"

#define REF_USER_PROFILES_SUBTITLES_PATCH_EMPTY_VALID_PAYLOAD "{}"
#define REF_USER_PROFILES_SUBTITLES_PATCH_VALID_PAYLOAD       "{\"subtitles\" : true}"
#define REF_USER_PROFILES_SUBTITLES_PATCH_INVALID_PAYLOAD     "{\"subtitles\" : \"xyz\"}"

#define REF_USER_PROFILES_PARENTAL_16_PUT_VALID_PAYLOAD "{\"parentalRatingThreshold\":16}"
#define REF_USER_PROFILES_PARENTAL_12_PUT_VALID_PAYLOAD "{\"parentalRatingThreshold\":12}"
#define REF_USER_PROFILES_PARENTAL_PUT_INVALID_PAYLOAD "{\"parentalRatingThreshold345\":15}"

#define REF_USER_PROFILES_SUBTITLE_PREF_PATCH_EMPTY_VALID_PAYLOAD     "{}"
#define REF_USER_PROFILES_SUBTITLE_PREF_PATCH_VALID_PAYLOAD           "{\"subtitlePreference\" : \"closed_caption\"}"
#define REF_USER_PROFILES_SUBTITLE_PREF_PATCH_INVALID_PAYLOAD_1       "{\"subtitlePreference\" : \"CLOSED_CAPTION\"}"

static void resetCallbackDefaults();

CU_TestInfo ref_user_profiles_test_suites[] = {
    {"01 - Valid request parameters and NULL payload ", Test_01_01_PUT_REF_USER_PROF_DPA},
    {"02 - Invalid method type", Test_01_02_PUT_REF_USER_PROF_DPA},
    {"03 - PUT method, Invalid url request", Test_01_03_PUT_REF_USER_PROF_DPA},
    {"04 - PUT method, Invalid url request", Test_01_04_PUT_REF_USER_PROF_DPA},
    {"05 - PUT method, Invalid url request: Url only till settings", Test_01_05_PUT_REF_USER_PROF_DPA},
    {"06 - PUT method, Invalid user profile ID request", Test_01_06_PUT_REF_USER_PROF_DPA},
    {"07 - PUT method,Invalid payload - has both valid and invalid data", Test_01_07_PUT_REF_USER_PROF_DPA},
    {"08 - PUT method, Invalid payload -only invalid data ", Test_01_08_PUT_REF_USER_PROF_DPA},
    {"09 - PUT method, Invalid payload -only invalid data  where data is invalid", Test_01_09_PUT_REF_USER_PROF_DPA},
    {"10 - GET method, Invalid URL, no settings ", Test_01_10_GET_REF_USER_PROF_DPA},
    {"11 - GET method, Invalid user id ", Test_01_11_GET_REF_USER_PROF_DPA},
    {"12 - GET method, Invalid parameters ", Test_01_12_GET_REF_USER_PROF_DPA},
    {"13 - GET method, all user id ", Test_01_13_GET_REF_USER_PROF_DPA},
    {"14 - GET method, Valid url / params ", Test_01_14_GET_REF_USER_PROF_DPA},
    {"15 - POST method, Valid url / params ", Test_01_15_POST_REF_USER_PROF_DPA},
    {"16 - POST method, Invalid url / params ", Test_01_16_POST_REF_USER_PROF_DPA},
    {"17 - POST method, Invalid url / params ", Test_01_17_POST_REF_USER_PROF_DPA},
    {"18 - DELETE method, Valid url / params ", Test_01_18_DELETE_REF_USER_PROF_DPA},
    {"19 - DELETE method, Invalid url / params ", Test_01_19_DELETE_REF_USER_PROF_DPA},
    {"20 - DELETE method, Invalid url / params ", Test_01_20_DELETE_REF_USER_PROF_DPA},
    {"21 - PUT method, Invalid payload - NULL payload ", Test_01_21_PUT_REF_USER_PROF_LOCK_DPA},
    {"22 - PUT method, Invalid locked url request ", Test_01_22_PUT_REF_USER_PROF_LOCK_DPA},
    {"23 - PUT method, Invalid payload - has both valid and invalid data", Test_01_23_PUT_REF_USER_PROF_LOCK_DPA},
    {"24 - PUT method, Invalid payload -only invalid data ", Test_01_24_PUT_REF_USER_PROF_LOCK_DPA},
    {"25 - PUT method, Invalid payload ", Test_01_25_PUT_REF_USER_PROF_LOCK_DPA},
    {"26 - DELETE method, Valid url / params ", Test_01_26_DELETE_REF_USER_PROF_LOCK_DPA},
    {"27 - DELETE method, Invalid url / params ", Test_01_27_DELETE_REF_USER_PROF_LOCK_DPA},
    {"28 - DELETE method, Invalid url / params ", Test_01_28_DELETE_REF_USER_PROF_LOCK_DPA},
    {"29 - POST method, Invalid url / params ", Test_01_29_POST_REF_USER_PROF_LOCK_DPA},
    {"30 - POST method, Invalid url / params ", Test_01_30_POST_REF_USER_PROF_LOCK_DPA},
    {"31 - POST method, Invalid payload - NULL payload ", Test_01_31_POST_REF_USER_PROF_LOCK_DPA},
    {"32 - POST method, Invalid payload - has both valid and invalid data", Test_01_32_POST_REF_USER_PROF_LOCK_DPA},
    {"33 - POST method, Invalid payload - no value for isTimeLocked ", Test_01_33_POST_REF_USER_PROF_LOCK_DPA},
    {"34 - GET method, userProfiles/{userProfileID}/settings/{settingName}", Test_01_34_GET_REF_USER_PROF_SETTING_NAME_DPA},
    {"35 - PATCH method, userProfiles/{userProfileID}/settings/", Test_01_35_PATCH_REF_USER_PROF_SETTING_DPA},
    {"36 - PUT method, userProfiles/{userProfileID}/settings/",Test_01_36_PUT_REF_USER_PROF_SETTING_DPA},
    {"37 - POST method, userProfiles/{userProfileID}/settings/",Test_01_37_POST_REF_USER_PROF_LOCK_SYNC_DPA},
    CU_TEST_INFO_NULL
    };

static bool isCallbackCalled = false;
static int *user_test_data;
static int http_status_code;
static char mydata[50] = "MyData";
static char f_SPCallback_respBuffer[1024]={0};

static ULONG f_OSQEasyPost_event = 0U;
static UBYTE f_OSQEasyPost_payload_size = 0U;
static REMOTE_ACTION_PAYLOAD f_OSQEasyPost_payload_volumeLevel = {0};
static REMOTE_ACTION_PAYLOAD f_OSQEasyPost_payload_mute = {0};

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

static void resetCallbackDefaults()
{
    isCallbackCalled = false;
    user_test_data = NULL;
    http_status_code = 0;
    sprintf(f_SPCallback_respBuffer,"%s","");
}


static int init_ref_user_profiles_test_suite()
{
    return 0;
}

static int clean_ref_user_profiles_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_ref_user_profiles_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[ REF user profiles: ]", init_ref_user_profiles_test_suite, clean_ref_user_profiles_test_suite, ref_user_profiles_test_suites};
    return &this_suit_info;
}

/*PUT method, NULL payload - payload is empty*/
void Test_01_01_PUT_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV),
                                                NULL, 0,
                                                REF_USER_PROFILES_FAVORITES_PAYLOAD_EMPTY,
                                                strlen(REF_USER_PROFILES_FAVORITES_PAYLOAD_EMPTY),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("1: [%d]\n",http_status_code));
    resetCallbackDefaults();

}

/*Invalid method type*/
void Test_01_02_PUT_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "OPTIONS", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV),
                                                NULL, 0,
                                                REF_USER_PROFILES_FAVORITES_PAYLOAD_VALID,
                                                strlen(REF_USER_PROFILES_FAVORITES_PAYLOAD_VALID),
                                                (void *)mydata,
                                                SPCallback};

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}


/*PUT method, Invalid url request*/
void Test_01_03_PUT_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_FAV_1,
                                               strlen(DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_FAV_1),
                                                NULL, 0,
                                                REF_USER_PROFILES_FAVORITES_PAYLOAD_VALID,
                                                strlen(REF_USER_PROFILES_FAVORITES_PAYLOAD_VALID),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}

/*PUT method, Invalid url request*/
void Test_01_04_PUT_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_FAV_2,
                                               strlen(DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_FAV_2),
                                                NULL, 0,
                                                REF_USER_PROFILES_FAVORITES_PAYLOAD_VALID,
                                                strlen(REF_USER_PROFILES_FAVORITES_PAYLOAD_VALID),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}

/*PUT method, Invalid url request: Url only till settings*/
void Test_01_05_PUT_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_FAV_4,
                                               strlen(DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_FAV_4),
                                                NULL, 0,
                                                REF_USER_PROFILES_FAVORITES_PAYLOAD_VALID,
                                                strlen(REF_USER_PROFILES_FAVORITES_PAYLOAD_VALID),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}



/*PUT method, Invalid user profile ID request*/
void Test_01_06_PUT_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_FAV_3,
                                               strlen(DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_FAV_3),
                                                NULL, 0,
                                                REF_USER_PROFILES_FAVORITES_PAYLOAD_VALID,
                                                strlen(REF_USER_PROFILES_FAVORITES_PAYLOAD_VALID),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("1: [%d]\n",http_status_code));
    resetCallbackDefaults();
}

/*PUT method,Invalid payload - has both valid and invalid data*/
void Test_01_07_PUT_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV),
                                                NULL, 0,
                                                REF_USER_PROFILES_FAVORITES_PAYLOAD_INVALID_1,
                                                strlen(REF_USER_PROFILES_FAVORITES_PAYLOAD_INVALID_1),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("1: [%d]\n",http_status_code));
    resetCallbackDefaults();
}

/*PUT method, Invalid payload -only invalid data */
void Test_01_08_PUT_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV),
                                                NULL, 0,
                                                REF_USER_PROFILES_FAVORITES_PAYLOAD_INVALID_2,
                                                strlen(REF_USER_PROFILES_FAVORITES_PAYLOAD_INVALID_2),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("1: [%d]\n",http_status_code));
    resetCallbackDefaults();
}

/*PUT method, Invalid payload -only invalid data  where data is "invalid"*/
void Test_01_09_PUT_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV),
                                                NULL, 0,
                                                REF_USER_PROFILES_FAVORITES_PAYLOAD_INVALID_3,
                                                strlen(REF_USER_PROFILES_FAVORITES_PAYLOAD_INVALID_3),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("1: [%d]\n",http_status_code));
    resetCallbackDefaults();
}

/* GET method, Invalid url - no settings */
void Test_01_10_GET_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", DPA_JSON_GET_REQUEST_INVALID_PATH_REF_USER_PROFILES_NO_SETTINGS,
                                               strlen(DPA_JSON_GET_REQUEST_INVALID_PATH_REF_USER_PROFILES_NO_SETTINGS),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_GET};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    resetCallbackDefaults();
}

/* GET method, no user id */
void Test_01_11_GET_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", DPA_JSON_GET_REQUEST_INVALID_PATH_REF_USER_PROFILES_NO_USER,
                                               strlen(DPA_JSON_GET_REQUEST_INVALID_PATH_REF_USER_PROFILES_NO_USER),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_GET};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    resetCallbackDefaults();
}

/* GET method, Invalid user id */
void Test_01_12_GET_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", DPA_JSON_GET_REQUEST_INVALID_PATH_REF_USER_PROFILES_INVALID_USER,
                                               strlen(DPA_JSON_GET_REQUEST_INVALID_PATH_REF_USER_PROFILES_INVALID_USER),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_GET};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    resetCallbackDefaults();
}

/* GET method, all user id */
void Test_01_13_GET_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", DPA_JSON_GET_REQUEST_INVALID_PATH_REF_USER_PROFILES_ALL_USER_ID,
                                               strlen(DPA_JSON_GET_REQUEST_INVALID_PATH_REF_USER_PROFILES_ALL_USER_ID),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_GET};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,200);
    resetCallbackDefaults();
}

/* GET method, Valid url / parameters */
void Test_01_14_GET_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", DPA_JSON_GET_REQUEST_VALID_PATH_REF_USER_PROFILES,
                                               strlen(DPA_JSON_GET_REQUEST_VALID_PATH_REF_USER_PROFILES),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_GET};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,200);
    resetCallbackDefaults();
}

/* POST method, Valid url / parameters */
void Test_01_15_POST_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_VALID_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_VALID_CHANNEL),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_POST};
    NVRAM_FAVORITE_CHANNEL fav_chanl = {0};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,200);
    resetCallbackDefaults();

    /* Valid url and initialized fav list to check fav list full scenario */
    Mock_Set_Storage_Api_FavoriteList_Value(&fav_chanl);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,403);
    resetCallbackDefaults();
}

/* POST method, Invalid url / parameters */
void Test_01_16_POST_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_INVALID_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_INVALID_CHANNEL),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_POST};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    resetCallbackDefaults();
}

/* POST method, Invalid url / parameters */
void Test_01_17_POST_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_WITHOUT_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_WITHOUT_CHANNEL),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_POST};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    resetCallbackDefaults();
}

/* DELETE method, Valid url / parameters */
void Test_01_18_DELETE_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_VALID_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_VALID_CHANNEL),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_DELETE};
    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    BOOLEAN isConnected = FALSE;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    /* Valid Payload - Favourite Channel - TLC mode*/
    general_settings_ex.cloud_sync_flag = 0x0;
    isConnected = FALSE;
    test_param = request_params;
    Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN,&isConnected);
    STORAGE_API_PutGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(general_settings_ex.cloud_sync_flag & E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK);
    resetCallbackDefaults();

    /* Valid Payload - Favourite Channel - Connected mode*/
    general_settings_ex.cloud_sync_flag = 0x0;
    isConnected = TRUE;
    test_param = request_params;
    Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN,&isConnected);
    STORAGE_API_PutGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_FALSE(general_settings_ex.cloud_sync_flag & E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK);
    resetCallbackDefaults();
}


/* DELETE method, Invalid url / parameters */
void Test_01_19_DELETE_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_INVALID_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_INVALID_CHANNEL),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_DELETE};

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    resetCallbackDefaults();
}

/* DELETE method, Invalid url / parameters */
void Test_01_20_DELETE_REF_USER_PROF_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_WITHOUT_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV_WITHOUT_CHANNEL),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_DELETE};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    resetCallbackDefaults();
}

/*PUT method, NULL payload - payload is empty*/
void Test_01_21_PUT_REF_USER_PROF_LOCK_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK),
                                                NULL, 0,
                                                REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_1,
                                                strlen(REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_1),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("1: [%d]\n",http_status_code));
    resetCallbackDefaults();
}

/*PUT method, Invalid url request*/
void Test_01_22_PUT_REF_USER_PROF_LOCK_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_LOCK,
                                               strlen(DPA_JSON_REQUEST_INVALID_PATH_REF_USER_PROFILES_LOCK),
                                                NULL, 0,
                                                REF_USER_PROFILES_LOCKED_PAYLOAD_VALID_EMPTY,
                                                strlen(REF_USER_PROFILES_LOCKED_PAYLOAD_VALID_EMPTY),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}

/*PUT method, Invalid payload request, both valid & invalid data */
void Test_01_23_PUT_REF_USER_PROF_LOCK_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK),
                                                NULL, 0,
                                                REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_2,
                                                strlen(REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_2),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}

/*PUT method, Invalid payload request, count & array size mismatch*/
void Test_01_24_PUT_REF_USER_PROF_LOCK_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK),
                                                NULL, 0,
                                                REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_3,
                                                strlen(REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_3),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}

/*PUT method, Invalid payload request, valid data & isTimeLocked true*/
void Test_01_25_PUT_REF_USER_PROF_LOCK_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK),
                                                NULL, 0,
                                                REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_4,
                                                strlen(REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_4),
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}

/* DELETE method, Valid url / parameters */
void Test_01_26_DELETE_REF_USER_PROF_LOCK_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_VALID_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_VALID_CHANNEL),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_DELETE};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    BOOLEAN isConnected = FALSE;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    /* Valid Payload - Block Channel - TLC mode*/
    general_settings_ex.cloud_sync_flag = 0x0;
    isConnected = FALSE;
    test_param = request_params;
    Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN,&isConnected);
    STORAGE_API_PutGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(general_settings_ex.cloud_sync_flag & E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK);
    resetCallbackDefaults();

    /* Valid Payload - Block Channel - Connected mode*/
    general_settings_ex.cloud_sync_flag = 0x0;
    isConnected = TRUE;
    test_param = request_params;
    Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN,&isConnected);
    STORAGE_API_PutGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_FALSE(general_settings_ex.cloud_sync_flag & E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK);
    resetCallbackDefaults();

}

/* DELETE method, Invalid url / parameters */
void Test_01_27_DELETE_REF_USER_PROF_LOCK_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_INVALID_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_INVALID_CHANNEL),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_DELETE};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    resetCallbackDefaults();
}

/* DELETE method, Invalid url / parameters */
void Test_01_28_DELETE_REF_USER_PROF_LOCK_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_WITHOUT_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_WITHOUT_CHANNEL),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_DELETE};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    resetCallbackDefaults();
}

/* POST method, Invalid url / parameters */
void Test_01_29_POST_REF_USER_PROF_LOCK_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_INVALID_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_INVALID_CHANNEL),
                                                NULL, 0, REF_USER_PROFILES_LOCKED_POST_VALID_PAYLOAD, strlen(REF_USER_PROFILES_LOCKED_POST_VALID_PAYLOAD),
                                                (void *)mydata,
                                                SPCallback, HTTP_POST};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    resetCallbackDefaults();
}

/* POST method, Invalid url / parameters */
void Test_01_30_POST_REF_USER_PROF_LOCK_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_WITHOUT_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_WITHOUT_CHANNEL),
                                                NULL, 0, REF_USER_PROFILES_LOCKED_POST_VALID_PAYLOAD,
                                                strlen(REF_USER_PROFILES_LOCKED_POST_VALID_PAYLOAD),
                                                (void *)mydata,
                                                SPCallback, HTTP_POST};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,404);
    resetCallbackDefaults();
}

/*POST method, NULL payload - payload is empty*/
void Test_01_31_POST_REF_USER_PROF_LOCK_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_VALID_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_VALID_CHANNEL),
                                                NULL, 0,
                                                REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_1,
                                                strlen(REF_USER_PROFILES_LOCKED_PAYLOAD_INVALID_1),
                                                (void *)mydata,
                                                SPCallback, HTTP_POST};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("1: [%d]\n",http_status_code));
    resetCallbackDefaults();
}


/*POST method, vaild url /Invalid payload */
void Test_01_32_POST_REF_USER_PROF_LOCK_DPA(void)
{
    g_locked_chn_post_status = true;
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_VALID_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_VALID_CHANNEL),
                                                NULL, 0,
                                                REF_USER_PROFILES_LOCKED_POST_INVALID_PAYLOAD_1,
                                                strlen(REF_USER_PROFILES_LOCKED_POST_INVALID_PAYLOAD_1),
                                                (void *)mydata,
                                                SPCallback, HTTP_POST};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
    g_locked_chn_post_status = false;
}

/*POST method, vaild url /Invalid payload - no value for isTimeLocked */
void Test_01_33_POST_REF_USER_PROF_LOCK_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_VALID_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_VALID_CHANNEL),
                                                NULL, 0,
                                                REF_USER_PROFILES_LOCKED_POST_INVALID_PAYLOAD_2,
                                                strlen(REF_USER_PROFILES_LOCKED_POST_INVALID_PAYLOAD_2),
                                                (void *)mydata,
                                                SPCallback, HTTP_POST};
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,500);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
}

void Test_01_34_GET_REF_USER_PROF_SETTING_NAME_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", DPA_JSON_GET_REQUEST_SETTING_NAME_UI_LANG_INVALID_PATH,
                                               strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_UI_LANG_INVALID_PATH),
                                                NULL, 0, NULL, 0 ,
                                                (void *)mydata,
                                                SPCallback, HTTP_GET};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Invalid URI - uiLanguage */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI - uiLanguage */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_UI_LANG_VALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_UI_LANG_VALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI - audioLanguage */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_AUDIO_LANG_INVALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_AUDIO_LANG_INVALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI - audioLanguage */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_AUDIO_LANG_VALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_AUDIO_LANG_VALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI - subtitleLanguage */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_LANG_INVALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_LANG_INVALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI - subtitleLanguage */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_LANG_VALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_LANG_VALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI - present subtitle status */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_STATUS_INVALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_STATUS_INVALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI - present subtitle status */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_STATUS_VALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_STATUS_VALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI - parentalRatingThreshold */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_PARENTAL_RATING_THRESHOLD_INVALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_PARENTAL_RATING_THRESHOLD_INVALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI - parentalRatingThreshold */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_PARENTAL_RATING_THRESHOLD_VALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_PARENTAL_RATING_THRESHOLD_VALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI - displayName */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_DISPLAY_NAME_INVALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_DISPLAY_NAME_INVALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI - displayName */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_DISPLAY_NAME_VALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_DISPLAY_NAME_VALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI - subtitle type */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLES_INVALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLES_INVALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid URI - subtitle type */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLES_VALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLES_VALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

        /* InValid URI - subtitlePreference */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_PREF_INVALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_PREF_INVALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 404);
    TEST_PRINT(("[ preference=%d]\n",http_status_code));
    resetCallbackDefaults();

        /* Valid URI - subtitlePreference */
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_PREF_VALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_SUBTITLE_PREF_VALID_PATH);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[subtitlePreference=%d]\n",http_status_code));
    resetCallbackDefaults();
}

void Test_01_35_PATCH_REF_USER_PROF_SETTING_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PATCH", DPA_JSON_GET_REQUEST_VALID_PATH_REF_USER_PROFILES,
                                               strlen(DPA_JSON_GET_REQUEST_VALID_PATH_REF_USER_PROFILES),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback, HTTP_PATCH};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    BOOLEAN isConnected = FALSE;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};
    NVRAM_GENERAL_SETTINGS gen_settings = {0};

    /* Empty Payload - uiLanguage */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid Payload - uiLanguage */
    test_param.payload = REF_USER_PROFILES_UI_LANG_PATCH_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_USER_PROFILES_UI_LANG_PATCH_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid payload - uiLanguage */
    test_param.payload = REF_USER_PROFILES_UI_LANG_PATCH_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_USER_PROFILES_UI_LANG_PATCH_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid Empty Payload - uiLanguage */
    test_param.payload = REF_USER_PROFILES_PATCH_EMPTY_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_PATCH_EMPTY_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid Payload - uiLanguage - TLC mode*/
    general_settings_ex.cloud_sync_flag = 0x0;
    isConnected = FALSE;
    test_param.payload = REF_USER_PROFILES_UI_LANG_PATCH_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_UI_LANG_PATCH_VALID_PAYLOAD);
    Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN,&isConnected);
    STORAGE_API_PutGeneralSettingsEx(&general_settings_ex);
    STORAGE_API_GetGeneralSettings(&gen_settings);
    gen_settings.box_language.lang[0]='f';
    gen_settings.box_language.lang[1]='r';
    gen_settings.box_language.lang[2]='e';
    STORAGE_API_PutGeneralSettings(&gen_settings);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_EQUAL(http_status_code, 200);
    CU_ASSERT_TRUE(general_settings_ex.cloud_sync_flag&E_NV_GSEX_CS_UI_LANG_BIT_MASK);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid Payload - uiLanguage - Connected mode*/
    general_settings_ex.cloud_sync_flag = 0x0;
    isConnected = TRUE;
    test_param.payload = REF_USER_PROFILES_UI_LANG_PATCH_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_UI_LANG_PATCH_VALID_PAYLOAD);
    Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN,&isConnected);
    STORAGE_API_PutGeneralSettingsEx(&general_settings_ex);
    STORAGE_API_GetGeneralSettings(&gen_settings);
    gen_settings.box_language.lang[0]='f';
    gen_settings.box_language.lang[1]='r';
    gen_settings.box_language.lang[2]='e';
    STORAGE_API_PutGeneralSettings(&gen_settings);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_EQUAL(http_status_code, 200);
    CU_ASSERT_FALSE(general_settings_ex.cloud_sync_flag&E_NV_GSEX_CS_UI_LANG_BIT_MASK);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Empty Payload - audioLanguage */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid Payload - audioLanguage */
    test_param.payload = REF_USER_PROFILES_AUDIO_LANG_PATCH_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_USER_PROFILES_AUDIO_LANG_PATCH_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid payload - audioLanguage */
    test_param.payload = REF_USER_PROFILES_AUDIO_LANG_PATCH_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_USER_PROFILES_AUDIO_LANG_PATCH_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid Empty Payload - audioLanguage */
    test_param.payload = REF_USER_PROFILES_AUDIO_LANG_PATCH_EMPTY_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_AUDIO_LANG_PATCH_EMPTY_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid Payload - audioLanguage */
    test_param.payload = REF_USER_PROFILES_AUDIO_LANG_PATCH_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_AUDIO_LANG_PATCH_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid payload - subtitleLanguage */
    test_param.payload = REF_USER_PROFILES_SUBTITLE_LANG_PATCH_INVALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_SUBTITLE_LANG_PATCH_INVALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid Empty payload - subtitleLanguage */
    test_param.payload = REF_USER_PROFILES_SUBTITLE_LANG_PATCH_EMPTY_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_SUBTITLE_LANG_PATCH_EMPTY_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid payload - subtitleLanguage */
    test_param.payload = REF_USER_PROFILES_SUBTITLE_LANG_PATCH_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_SUBTITLE_LANG_PATCH_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid payload - present subtitle status */
    test_param.payload = REF_USER_PROFILES_SUBTITLE_STATUS_PATCH_INVALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_SUBTITLE_STATUS_PATCH_INVALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid Empty payload - present subtitle status */
    test_param.payload = REF_USER_PROFILES_SUBTITLE_STATUS_PATCH_EMPTY_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_SUBTITLE_STATUS_PATCH_EMPTY_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid payload - present subtitle status */
    test_param.payload = REF_USER_PROFILES_SUBTITLE_STATUS_PATCH_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_SUBTITLE_STATUS_PATCH_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Invalid payload - subtitle type */
    test_param.payload = REF_USER_PROFILES_SUBTITLES_PATCH_INVALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_SUBTITLES_PATCH_INVALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid Empty payload - subtitle type */
    test_param.payload = REF_USER_PROFILES_SUBTITLE_STATUS_PATCH_EMPTY_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_SUBTITLES_PATCH_EMPTY_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid payload - subtitle type */
    test_param.payload = REF_USER_PROFILES_SUBTITLE_STATUS_PATCH_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_SUBTITLES_PATCH_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

        /* Invalid payload - subtitle preference */
    test_param.payload = REF_USER_PROFILES_SUBTITLE_PREF_PATCH_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_USER_PROFILES_SUBTITLE_PREF_PATCH_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[preference= %d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid Empty payload - subtitle preference */
    test_param.payload = REF_USER_PROFILES_SUBTITLE_PREF_PATCH_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_SUBTITLE_PREF_PATCH_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[preference=%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid payload - subtitle preference */
    test_param.payload = REF_USER_PROFILES_SUBTITLE_PREF_PATCH_EMPTY_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_SUBTITLE_PREF_PATCH_EMPTY_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[preference=%d]\n",http_status_code));
    resetCallbackDefaults();
}

void Test_01_36_PUT_REF_USER_PROF_SETTING_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", DPA_JSON_GET_REQUEST_SETTING_NAME_PARENTAL_RATING_THRESHOLD_VALID_PATH,
                                               strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_PARENTAL_RATING_THRESHOLD_VALID_PATH),
                                                NULL, 0, NULL, 0,
                                                (void *)mydata,
                                                SPCallback, HTTP_PUT};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    BOOLEAN isConnected = FALSE;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    /*  Invalid URI - parental rating threshold*/
    test_param = request_params;
    test_param.path = DPA_JSON_GET_REQUEST_SETTING_NAME_PARENTAL_RATING_THRESHOLD_INVALID_PATH;
    test_param.path_length = strlen(DPA_JSON_GET_REQUEST_SETTING_NAME_PARENTAL_RATING_THRESHOLD_INVALID_PATH);
    CU_ASSERT_TRUE(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param));
    CU_ASSERT_EQUAL(http_status_code, 404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Bad request as input is missing*/
    test_param = request_params;
    CU_ASSERT_TRUE(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* inValid Payload - parentalRatingThreshold */
    test_param.payload = REF_USER_PROFILES_PARENTAL_PUT_INVALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_PARENTAL_PUT_INVALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid Payload - parentalRatingThreshold - TLC mode*/
    general_settings_ex.cloud_sync_flag = 0x0;
    isConnected = FALSE;
    test_param.payload = REF_USER_PROFILES_PARENTAL_12_PUT_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_PARENTAL_12_PUT_VALID_PAYLOAD);
    Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN,&isConnected);
    STORAGE_API_PutGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(general_settings_ex.cloud_sync_flag & E_NV_GSEX_CS_PARENTAL_RATING_BIT_MASK);
    resetCallbackDefaults();

    /* Valid Payload - parentalRatingThreshold - Connected mode*/
    general_settings_ex.cloud_sync_flag = 0x0;
    isConnected = TRUE;
    test_param.payload = REF_USER_PROFILES_PARENTAL_16_PUT_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_USER_PROFILES_PARENTAL_16_PUT_VALID_PAYLOAD);
    Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN,&isConnected);
    STORAGE_API_PutGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_FALSE(general_settings_ex.cloud_sync_flag & E_NV_GSEX_CS_PARENTAL_RATING_BIT_MASK);
    resetCallbackDefaults();
}

void Test_01_37_POST_REF_USER_PROF_LOCK_SYNC_DPA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_VALID_CHANNEL,
                                               strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LOCK_VALID_CHANNEL),
                                                NULL, 0, REF_USER_PROFILES_LOCKED_POST_VALID_PAYLOAD,
                                                strlen(REF_USER_PROFILES_LOCKED_POST_VALID_PAYLOAD),
                                                (void *)mydata,
                                                SPCallback, HTTP_POST};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    BOOLEAN isConnected = FALSE;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    g_locked_chn_post_status = true;
    /* Valid Payload - Block Channel - TLC mode*/
    general_settings_ex.cloud_sync_flag = 0x0;
    isConnected = FALSE;
    test_param = request_params;
    Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN,&isConnected);
    STORAGE_API_PutGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(general_settings_ex.cloud_sync_flag & E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK);
    resetCallbackDefaults();

    /* Valid Payload - Block Channel - Connected mode*/
    general_settings_ex.cloud_sync_flag = 0x0;
    isConnected = TRUE;
    test_param = request_params;
    Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN,&isConnected);
    STORAGE_API_PutGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_User_Profiles_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 200);
    TEST_PRINT(("[%d]\n",http_status_code));
    STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_FALSE(general_settings_ex.cloud_sync_flag & E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK);
    resetCallbackDefaults();
    g_locked_chn_post_status = false;

}

