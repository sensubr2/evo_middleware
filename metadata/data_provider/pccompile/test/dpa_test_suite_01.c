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

void Test_01_01_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        NULL, 0, (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_02_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "count=10";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_03_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "count=10&locator=10/58/4246";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_04_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "count=10&locator=65/58/4246";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_05_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "count=10&locator=58/58/4246&direction=backward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_06_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 query[MAX_QUERY_SIZE] = "count=10&locator=4/58/4246&direction=forward";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_07_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "filter=type~1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_08_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE               query[MAX_QUERY_SIZE] = "filter=adult~true";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_09_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "filter=adult~false";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_10_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE               query[MAX_QUERY_SIZE] = "isPlayable";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_11_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "q=name~Euro";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_12_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE               query[MAX_QUERY_SIZE] = "qs=name~Euro";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_13_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "q=description~Euro";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_14_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "qs=description~Euro";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_15_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "q=Euro";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_16_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "qs=Euro";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_17_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "serviceList=dvb://AC.2.190";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_18_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "sort=logicalChannelNumber";
    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_19_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "sort=-logicalChannelNumber";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}

void Test_01_20_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    UBYTE                query[MAX_QUERY_SIZE] = "count=10&skipIndex=1";

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", DPA_JSON_REQUEST_PATH_SERVICE, DPA_JSON_REQUEST_PATH_SERVICE_LEN,
                                        query, strlen(query), (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetServiceList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetServiceList Failed !!!!");
    }
}


