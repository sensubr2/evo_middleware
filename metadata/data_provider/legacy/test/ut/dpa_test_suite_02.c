#include "db_test_internal.h"

static char mydata[50] = "MyData";

static void MyCallback(void *userData,
                       uint32_t httpCode, int32_t respSize, const char* contentType,
                       bool completed, const char *respBuffer,
                       uint32_t respBufferSize)
{
    printf("%s - %d\n", __func__, __LINE__);
}

/* 01 - Content List - Null Query */
void Test_02_01_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        NULL, 0, NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_01_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_01_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_MANDATORY_PARAMETER);
}

/* 02 - Content List - with valid Region i.e., [...]/cmdc/content?region=0 (list of events for all services)
                       Note: region value of zero is default valid value for testcases */
void Test_02_02_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                query[MAX_QUERY_SIZE] = "region=0";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_02_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_02_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);

    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/* "03 - Content List - with valid region & serviceList
    i.e., [...]/cmdc/content?region=0&serviceList=dvb://00AC.000B.1234 (list of events for given service/s)" */
void Test_02_03_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                query[MAX_QUERY_SIZE] = "region=0&serviceList=dvb://00AC.000B.1234";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_03_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_03_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);

    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/* "04 - Content List - with valid region & serviceList & broadCastDateTime" */
void Test_02_04_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                query[MAX_QUERY_SIZE] = "region=0&serviceList=dvb://00AC.000B.1234&broadcastDateTime=1435208109000~1435211709000";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_04_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_04_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/* "05 - Content List - with valid region & broadCastDateTime" */
void Test_02_05_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                query[MAX_QUERY_SIZE] = "region=0&broadcastDateTime=1435208109000~1435211709000";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_05_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_05_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/* "06 - Content List - with valid region & serviceList & broadCastDateTime & locator" */
void Test_02_06_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                query[MAX_QUERY_SIZE] = "region=0&serviceList=dvb://00AC.000B.1234&broadcastDateTime=1435208109000~1435211709000" \
                                                "&locator=dvb://00AC.000B.1234.1234.12345678";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_06_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_06_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/* "07 - Content List - with only locator without parent parameters" */
void Test_02_07_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                query[MAX_QUERY_SIZE] = "region=0&locator=dvb://00AC.000B.1234.1234.12345678";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_07_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_07_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

/* "08 - Content List - with valid region,serviceList,broadCastDateTime and invalid skipIndex without locator" */
void Test_02_08_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                query[MAX_QUERY_SIZE] = "region=0&serviceList=dvb://00AC.000B.1234&broadcastDateTime=1435208109000~1435211709000" \
                                                "&skipIndex=10";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_08_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_08_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_MANDATORY_PARAMETER);
}

/* "09 - Content List - with valid region,serviceList,broadCastDateTime,locator and count" */
void Test_02_09_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                query[MAX_QUERY_SIZE] = "region=0&serviceList=dvb://00AC.000B.1234&broadcastDateTime=1435208109000~1435211709000" \
                                                "&locator=dvb://00AC.000B.1234.1234.12345678&count=10";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_09_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_09_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/* "10 - Content Detail - with valid content_id" */
void Test_02_10_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                path[MAX_QUERY_SIZE] = DPA_JSON_REQUEST_PATH_CONTENT"/dvb://00AC.000B.1234.1234~dvb://00AC.000B.1234.1234";
    char                query[MAX_QUERY_SIZE] = "region=0";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_10_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_10_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/* "11 - Content Detail - with comma seperated multiple content_id" */
void Test_02_11_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                path[MAX_QUERY_SIZE] = DPA_JSON_REQUEST_PATH_CONTENT"/dvb://00AC.000B.1234.1234~dvb://00AC.000B.1234.1234,dvb://00AC.000B.1234.1234~dvb://00AC.000B.1234.1234";
    char                query[MAX_QUERY_SIZE] = "region=0";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_11_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_11_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_INVALID_PARAMETER);
}

/* "12 - Content List - with valid region & serviceList & broadCastDateTime & locator & skipIndex" */
void Test_02_12_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                query[MAX_QUERY_SIZE] = "region=0&serviceList=dvb://00AC.000B.1234&broadcastDateTime=1435208109000~1435211709000" \
                                                "&locator=dvb://00AC.000B.1234.1234.12345678&skipIndex=2";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_03_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_06_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}

/* "13 - Content List - with valid region & serviceList & broadCastDateTime & locator & skipIndex & count" */
void Test_02_13_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                query[MAX_QUERY_SIZE] = "region=0&serviceList=dvb://00AC.000B.1234&broadcastDateTime=1435208109000~1435211709000" \
                                                "&locator=dvb://00AC.000B.1234.1234.12345678&skipIndex=2&count=3";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), NULL, 0,(void *)mydata, MyCallback};
    DP_DECLARE_FUNCTION("Test_02_03_DPA");

    DP_LOG_INFO1(("***** executing test case Test_02_06_DPA *****"));
    return_status = DPA_JSON_GetContentList(&req_params);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);
}
