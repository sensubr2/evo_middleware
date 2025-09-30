#include "db_test_internal.h"

#define DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV "/userProfiles/0/settings/favoriteChannels"
#define DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_BLK "/userProfiles/0/settings/lockedChannels"
static char mydata[50] = "MyData";
static int http_status_code;
static bool isCallbackCalled = false;

#if 1
    #define TEST_PRINT(msg)         printf("%s:%d: ",__FUNCTION__,__LINE__);printf msg;printf("\n");
#else
    #define TEST_PRINT(msg)
#endif



/* HTTP Server Callback function */
static void MyCallback(void *userData, uint32_t httpCode, int32_t respSize,
        const char* contentType,
        bool completed, const char *respBuffer, uint32_t respBufferSize)
{
    /* Print a log and continue */
    printf("%s - %d\n", __func__, __LINE__);
    isCallbackCalled = true;
    http_status_code = httpCode;
}

static void resetCallbackDefaults()
{
    isCallbackCalled = false;
    http_status_code = 0;
}


/* 01 - Ref API  User Profiles - Null Query (Full Favorites List) */
void Test_01_01_REF_USER_PROF_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV,
            strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV),
            NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_GetRefUserProfiles(&req_params);

    if (!(DP_API_STATUS_SUCCESS_NO_DATA ==return_status))
    {
        CU_FAIL("DPA_JSON_GetRefUserProfiles Failed !!!!");
    }
    /*if empty fav list https status code is  204 */
    CU_ASSERT_EQUAL(http_status_code,204);
    TEST_PRINT(("1: http_status_code :[%d]\n",http_status_code));
    resetCallbackDefaults();
}

/* 02 - Ref API  User Profiles - Invalid HTTP Method */
void Test_01_02_REF_USER_PROF_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "DUMMY",
            DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV,
            strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_FAV),
            NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_GetRefUserProfiles(&req_params);

    if (SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefUserProfiles Failed - Invalid HTTP Method!!!!");
    }
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("2: http_status_code :[%d]\n",http_status_code));
    resetCallbackDefaults();
}

/* 03 - Ref API  User Profiles Favorites - Invalid URL */
void Test_01_03_REF_USER_PROF_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    const char * invalid_url = "/userProfiles/0/settinggsgs/favoriteChannelss";
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", invalid_url, strlen(
            invalid_url),
    NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_GetRefUserProfiles(&req_params);

    if (SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefUserProfiles Failed - Invalid URL!!!!");
    }
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("3: http_status_code :[%d]\n",http_status_code));
    resetCallbackDefaults();
}


/* 04 - Ref API  User Profiles Favorites - Invalid URL */
void Test_01_04_REF_USER_PROF_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    const char * invalid_url = "/userProfiles/0/settings/favoriteChannelsss";
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", invalid_url, strlen(
            invalid_url),
    NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_GetRefUserProfiles(&req_params);

    if (SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefUserProfiles Failed - Invalid URL!!!!");
    }
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("4: http_status_code :[%d]\n",http_status_code));
    resetCallbackDefaults();
}

/* 05 - Ref API  User Profiles Favorites - Invalid user profile ID */
void Test_01_05_REF_USER_PROF_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    const char * invalid_url = "/userProfiles/123/settings/favoriteChannels";
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", invalid_url, strlen(
            invalid_url),
    NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_GetRefUserProfiles(&req_params);

    if (SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefUserProfiles Failed - Invalid User Profile ID!!!!");
    }
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("5: http_status_code :[%d]\n",http_status_code));
    resetCallbackDefaults();
}

/* 06 - Ref API  User Profiles -  (Full Blocked List) */
void Test_01_06_REF_USER_PROF_BLK_DPA (void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_BLK,
            strlen(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_BLK),
            NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_GetRefUserProfiles(&req_params);

    if (!(DP_API_STATUS_SUCCESS_NO_DATA ==return_status))
    {
        CU_FAIL("DPA_JSON_GetRefUserProfiles Failed !!!!");
    }
    /*if empty blk list https status code is  204 */
    CU_ASSERT_EQUAL(http_status_code,204);
    TEST_PRINT(("1: http_status_code :[%d]\n",http_status_code));
    resetCallbackDefaults();
}

