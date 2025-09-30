#include "db_test_internal.h"


static void MyCallback(void *userData,
                                                 uint32_t httpCode, int32_t respSize, const char* contentType,
                                                 bool completed, const char *respBuffer,
                                                 uint32_t respBufferSize)
{
    printf("%s - %d\n", __func__, __LINE__);
    //do nothing
}


static char mydata[50] = "MyData";



void Test_02_01_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        NULL, 0, (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_02_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "count=10";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_03_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "count=10&locator=8/832/7568";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_04_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "count=10&locator=835/832/7568";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_05_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "count=10&locator=832/832/7568&direction=backward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_06_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "count=10&locator=4/832/7568&direction=backward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

    void Test_02_07_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&sort=broadcastDateTime";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_08_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&skipIndex=10";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_09_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&deliveryType=1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_10_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&serviceId=500";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_11_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&parentalRating=10";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_12_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&carousel=false&direction=forward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_13_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&carousel=true&direction=forward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_14_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&carousel=true&direction=backward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_15_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&serviceList=500";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_16_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&genre=5&searchCriterion=hello";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_17_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&tariff=pay";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_18_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&tariff=free";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_19_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&lang=eng&region=25264";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_20_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&region=25264";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

void Test_02_21_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE query[MAX_QUERY_SIZE] = "count=10&lang=eng&region=25264&sort=title";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_CONTENT, DPA_JSON_REQUEST_PATH_CONTENT_LEN,
                                          query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetContentList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetContentList Failed !!!!");
    }
}

